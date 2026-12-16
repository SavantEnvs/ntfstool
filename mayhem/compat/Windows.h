// Minimal Win32 compatibility layer so ntfstool's file-image code paths build on Linux.
// Compiled with -fshort-wchar so wchar_t matches Windows' 16-bit UTF-16 code units
// (NTFS names are cast straight to PWCHAR upstream).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <strings.h>
#include <wchar.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <algorithm>
#include <string>
#include <sstream>
#include <iostream>
#include <memory>
#include <vector>

#ifndef __cdecl
#define __cdecl
#endif
#define WINAPI
#define CALLBACK
#define NTAPI
#define APIENTRY
#define _In_
#define _Out_
#define _In_opt_
#define _Out_opt_
#define _Inout_
#define IN
#define OUT
#define OPTIONAL
#define UNREFERENCED_PARAMETER(x) (void)(x)
#define __forceinline inline
#define DUMMYUNIONNAME
#define DUMMYUNIONNAME2
#define DUMMYSTRUCTNAME
#define DUMMYSTRUCTNAME2
#define IO_REPARSE_TAG_WOF 0x80000017u
#define IO_REPARSE_TAG_SYMLINK 0xA000000Cu
#define IO_REPARSE_TAG_MOUNT_POINT 0xA0000003u
// MSVC resolves these names late; clang needs them declared before ntfs_mft_record.h uses them.
class MFT;
class MFTRecord;
class NTFSExplorer;

typedef uint8_t BYTE, UCHAR, BOOLEAN, *PBYTE, *LPBYTE, *PUCHAR, *PBOOLEAN;
typedef char CHAR, *PCHAR, *LPSTR, *PSTR;
typedef const char *LPCSTR, *PCSTR;
typedef int16_t SHORT;
typedef uint16_t WORD, USHORT, *PWORD, *PUSHORT;
typedef int32_t INT, LONG, BOOL, *PLONG, *PBOOL, *LPBOOL;
typedef uint32_t UINT, DWORD, ULONG, DWORD32, UINT32, *PDWORD, *LPDWORD, *PULONG, *PUINT;
// On Windows ULONG32 (unsigned int) and DWORD (unsigned long) are distinct types and upstream
// overloads on both; on LP64 the only 32-bit unsigned builtin is unsigned int, so ULONG32 is a
// layout-compatible 4-byte wrapper that converts to/from uint32_t implicitly.
struct ULONG32 {
	uint32_t v;
	ULONG32() = default;
	constexpr ULONG32(uint64_t x) : v((uint32_t)x) {}
	constexpr ULONG32(int64_t x) : v((uint32_t)x) {}
	constexpr ULONG32(uint32_t x) : v(x) {}
	constexpr ULONG32(int32_t x) : v((uint32_t)x) {}
	constexpr ULONG32(uint16_t x) : v(x) {}
	constexpr ULONG32(uint8_t x) : v(x) {}
	constexpr operator uint32_t() const { return v; }
	ULONG32& operator+=(uint32_t x) { v += x; return *this; }
	ULONG32& operator-=(uint32_t x) { v -= x; return *this; }
	ULONG32& operator*=(uint32_t x) { v *= x; return *this; }
	ULONG32& operator/=(uint32_t x) { v /= x; return *this; }
	ULONG32& operator|=(uint32_t x) { v |= x; return *this; }
	ULONG32& operator&=(uint32_t x) { v &= x; return *this; }
	ULONG32& operator^=(uint32_t x) { v ^= x; return *this; }
	ULONG32& operator<<=(uint32_t x) { v <<= x; return *this; }
	ULONG32& operator>>=(uint32_t x) { v >>= x; return *this; }
	ULONG32& operator++() { ++v; return *this; }
	ULONG32 operator++(int) { ULONG32 t = *this; ++v; return t; }
	ULONG32& operator--() { --v; return *this; }
	ULONG32 operator--(int) { ULONG32 t = *this; --v; return t; }
};
static_assert(sizeof(ULONG32) == 4, "ULONG32 must stay 4 bytes");
typedef ULONG32 *PULONG32;
typedef int8_t INT8, CCHAR;
typedef uint8_t UINT8;
typedef int16_t INT16;
typedef uint16_t UINT16;
typedef int32_t INT32, LONG32;
typedef int64_t LONGLONG, LONG64, INT64, *PLONGLONG, *PLONG64;
typedef uint64_t ULONGLONG, ULONG64, DWORD64, UINT64, DWORDLONG, *PULONGLONG, *PULONG64, *PDWORD64;
typedef uintptr_t ULONG_PTR, DWORD_PTR, UINT_PTR, SIZE_T, *PSIZE_T;
typedef intptr_t LONG_PTR, INT_PTR;
typedef void VOID, *PVOID, *LPVOID, *HANDLE, *HMODULE, *HINSTANCE, *PSID, *HKEY, *HWND, *FARPROC;
typedef const void *LPCVOID;
typedef HANDLE *PHANDLE;
typedef wchar_t WCHAR, *PWCHAR, *LPWSTR, *PWSTR;
typedef const wchar_t *LPCWSTR, *PCWSTR;
typedef char TCHAR, *LPTSTR;
typedef const char *LPCTSTR;
typedef LONG NTSTATUS;
typedef LONG HRESULT;

#define TRUE 1
#define FALSE 0
#ifndef NULL
#define NULL 0
#endif
#define MAX_PATH 260
#define TEXT(x) x
#define _T(x) x
#define ARRAYSIZE(a) (sizeof(a) / sizeof((a)[0]))
#define _countof(a) (sizeof(a) / sizeof((a)[0]))
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define GENERIC_READ 0x80000000u
#define GENERIC_WRITE 0x40000000u
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define FILE_SHARE_DELETE 4
#define OPEN_EXISTING 3
#define CREATE_ALWAYS 2
#define CREATE_NEW 1
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_FLAG_NO_BUFFERING 0x20000000
#define FILE_BEGIN 0
#define FILE_CURRENT 1
#define FILE_END 2
#define DUPLICATE_SAME_ACCESS 2
#define CP_ACP 0
#define CP_UTF8 65001
#define CP_OEMCP 1
#define ERROR_SUCCESS 0
#define ERROR_INSUFFICIENT_BUFFER 122
#define ERROR_MORE_DATA 234
#define ERROR_NO_MORE_FILES 18
#define S_OK 0
#define COMPRESSION_FORMAT_NONE 0
#define COMPRESSION_FORMAT_DEFAULT 1
#define COMPRESSION_FORMAT_LZNT1 2
#define COMPRESSION_FORMAT_XPRESS 3
#define COMPRESSION_FORMAT_XPRESS_HUFF 4
#define COMPRESSION_ENGINE_STANDARD 0
#define COMPRESSION_ENGINE_MAXIMUM 0x100
#define FAILED(hr) (((HRESULT)(hr)) < 0)
#define SUCCEEDED(hr) (((HRESULT)(hr)) >= 0)
#define STATUS_SUCCESS 0
#define NT_SUCCESS(s) (((NTSTATUS)(s)) >= 0)
#define ANYSIZE_ARRAY 1
#define LOBYTE(w) ((BYTE)((w) & 0xff))
#define HIBYTE(w) ((BYTE)(((w) >> 8) & 0xff))
#define LOWORD(l) ((WORD)((l) & 0xffff))
#define HIWORD(l) ((WORD)(((l) >> 16) & 0xffff))
#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#define ZeroMemory(d, l) memset((d), 0, (l))
#define RtlZeroMemory(d, l) memset((d), 0, (l))
#define CopyMemory(d, s, l) memcpy((d), (s), (l))
#define RtlCopyMemory(d, s, l) memcpy((d), (s), (l))
#define FillMemory(d, l, f) memset((d), (f), (l))
#define _strcmpi strcasecmp
#define _stricmp strcasecmp
#define _strnicmp strncasecmp
#define strcpy_s(d, n, s) strncpy((d), (s), (n))
#define sprintf_s snprintf
#define sscanf_s sscanf  // only numeric conversions are used upstream
#define _snprintf snprintf
#define _stprintf_s(buf, ...) snprintf((buf), sizeof(buf), __VA_ARGS__)
#define __debugbreak() __builtin_trap()

// Windows' min/max macros accept mixed argument types.
template <class A, class B> constexpr auto min(A a, B b) -> decltype(true ? +a : +b) { return (+a < +b) ? +a : +b; }
template <class A, class B> constexpr auto max(A a, B b) -> decltype(true ? +a : +b) { return (+a > +b) ? +a : +b; }

static inline int memcpy_s(void* d, size_t dn, const void* s, size_t n)
{
	if (n > dn) n = dn;
	memcpy(d, s, n);
	return 0;
}

typedef union _LARGE_INTEGER {
	struct { DWORD LowPart; LONG HighPart; };
	struct { DWORD LowPart; LONG HighPart; } u;
	LONGLONG QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;
typedef union _ULARGE_INTEGER {
	struct { DWORD LowPart; DWORD HighPart; };
	struct { DWORD LowPart; DWORD HighPart; } u;
	ULONGLONG QuadPart;
} ULARGE_INTEGER, *PULARGE_INTEGER;

typedef struct _GUID {
	uint32_t Data1;
	uint16_t Data2;
	uint16_t Data3;
	uint8_t Data4[8];
} GUID, *PGUID, *LPGUID, UUID, IID, CLSID;
typedef const GUID& REFGUID;
static inline bool IsEqualGUID(const GUID& a, const GUID& b) { return memcmp(&a, &b, sizeof(GUID)) == 0; }
static inline bool operator==(const GUID& a, const GUID& b) { return IsEqualGUID(a, b); }
static inline bool operator!=(const GUID& a, const GUID& b) { return !IsEqualGUID(a, b); }
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
	static const GUID name = { l, w1, w2, { b1, b2, b3, b4, b5, b6, b7, b8 } }

typedef struct _FILETIME { DWORD dwLowDateTime; DWORD dwHighDateTime; } FILETIME, *PFILETIME, *LPFILETIME;
typedef struct _SYSTEMTIME {
	WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME, *PSYSTEMTIME, *LPSYSTEMTIME;
typedef struct _TIME_ZONE_INFORMATION { LONG Bias; } TIME_ZONE_INFORMATION;

// ---- file I/O over POSIX fds (HANDLE = fd + 1, so NULL is never a valid handle) ----
static inline HANDLE compat_fd_to_handle(int fd) { return fd < 0 ? INVALID_HANDLE_VALUE : (HANDLE)(intptr_t)(fd + 1); }
static inline int compat_handle_to_fd(HANDLE h) { return (int)((intptr_t)h - 1); }
std::string compat_wide_to_utf8(const wchar_t* s, size_t n = (size_t)-1);
DWORD GetLastError();
void SetLastError(DWORD e);
HANDLE CreateFileW(LPCWSTR name, DWORD access, DWORD share, void* sa, DWORD disposition, DWORD flags, HANDLE tmpl);
HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, void* sa, DWORD disposition, DWORD flags, HANDLE tmpl);
BOOL ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD read, void* ov);
BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD written, void* ov);
BOOL SetFilePointerEx(HANDLE h, LARGE_INTEGER dist, PLARGE_INTEGER newpos, DWORD method);
DWORD SetFilePointer(HANDLE h, LONG dist, PLONG high, DWORD method);
#define INVALID_FILE_SIZE 0xffffffffu
DWORD GetFileSize(HANDLE h, LPDWORD high);
BOOL GetFileSizeEx(HANDLE h, PLARGE_INTEGER size);
BOOL CloseHandle(HANDLE h);
HANDLE GetCurrentProcess();
BOOL DuplicateHandle(HANDLE sp, HANDLE src, HANDLE tp, PHANDLE dst, DWORD access, BOOL inherit, DWORD opts);
BOOL DeviceIoControl(HANDLE h, DWORD code, LPVOID in, DWORD inn, LPVOID out, DWORD outn, LPDWORD ret, void* ov);
HANDLE FindFirstVolumeW(LPWSTR name, DWORD n);
BOOL FindNextVolumeW(HANDLE h, LPWSTR name, DWORD n);
BOOL FindVolumeClose(HANDLE h);
BOOL GetVolumePathNamesForVolumeNameW(LPCWSTR v, LPWSTR names, DWORD n, PDWORD ret);
BOOL GetVolumeInformationW(LPCWSTR root, LPWSTR label, DWORD ln, LPDWORD serial, LPDWORD maxc, LPDWORD flags, LPWSTR fs, DWORD fsn);
DWORD QueryDosDeviceW(LPCWSTR dev, LPWSTR target, DWORD n);
BOOL GetDiskFreeSpaceExW(LPCWSTR d, PULARGE_INTEGER a, PULARGE_INTEGER b, PULARGE_INTEGER c);
int WideCharToMultiByte(UINT cp, DWORD flags, LPCWSTR w, int wn, LPSTR s, int sn, LPCSTR def, LPBOOL used);
int MultiByteToWideChar(UINT cp, DWORD flags, LPCSTR s, int sn, LPWSTR w, int wn);
BOOL FileTimeToSystemTime(const FILETIME* ft, LPSYSTEMTIME st);
BOOL SystemTimeToTzSpecificLocalTime(void* tz, const SYSTEMTIME* in, LPSYSTEMTIME out);
BOOL FileTimeToLocalFileTime(const FILETIME* in, LPFILETIME out);
HMODULE GetModuleHandleA(LPCSTR n);
HMODULE GetModuleHandleW(LPCWSTR n);
HMODULE LoadLibraryA(LPCSTR n);
FARPROC GetProcAddress(HMODULE m, LPCSTR n);
#define GetModuleHandle GetModuleHandleA
#define LoadLibrary LoadLibraryA
DWORD GetTempPathA(DWORD n, LPSTR buf);
BOOL ConvertSidToStringSidA(PSID sid, LPSTR* out);
void* LocalFree(void* p);
DWORD GetCurrentProcessId();

// ---- UTF-16 string helpers (libc wide functions assume 32-bit wchar_t) ----
#include "wchar16.h"
static inline wchar_t compat_towupper(wchar_t c) { return (c >= 'a' && c <= 'z') ? (wchar_t)(c - 32) : c; }
static inline int compat_wcsicmp(const wchar_t* a, const wchar_t* b)
{
	for (;; a++, b++) {
		wchar_t x = compat_towupper(*a), y = compat_towupper(*b);
		if (x != y) return x < y ? -1 : 1;
		if (!x) return 0;
	}
}
int compat_wprintf(const wchar_t* fmt, ...);
int compat_swprintf(wchar_t* buf, size_t n, const wchar_t* fmt, ...);
#define _wcsicmp compat_wcsicmp
#define wprintf compat_wprintf
#define _swprintf_p compat_swprintf
#define swprintf_s compat_swprintf

// ---- process / OS / SID APIs: no Windows identity on Linux, every call fails cleanly ----
typedef struct _TOKEN_ELEVATION { DWORD TokenIsElevated; } TOKEN_ELEVATION;
typedef enum _TOKEN_INFORMATION_CLASS { TokenElevation = 20 } TOKEN_INFORMATION_CLASS;
#define TOKEN_QUERY 0x0008
typedef enum _SID_NAME_USE { SidTypeUser = 1 } SID_NAME_USE;
typedef struct _OSVERSIONINFOA {
	DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId; CHAR szCSDVersion[128];
} OSVERSIONINFO;
typedef struct _OSVERSIONINFOEXA {
	DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId; CHAR szCSDVersion[128];
	WORD wServicePackMajor, wServicePackMinor, wSuiteMask; BYTE wProductType, wReserved;
} OSVERSIONINFOEX;
typedef struct _SYSTEM_INFO {
	WORD wProcessorArchitecture, wReserved; DWORD dwPageSize; LPVOID lpMinimumApplicationAddress, lpMaximumApplicationAddress;
	DWORD_PTR dwActiveProcessorMask; DWORD dwNumberOfProcessors, dwProcessorType, dwAllocationGranularity; WORD wProcessorLevel, wProcessorRevision;
} SYSTEM_INFO;
BOOL OpenProcessToken(HANDLE p, DWORD access, PHANDLE tok);
BOOL GetTokenInformation(HANDLE tok, TOKEN_INFORMATION_CLASS c, LPVOID info, DWORD n, PDWORD ret);
BOOL ConvertStringSidToSidA(LPCSTR s, PSID* sid);
BOOL LookupAccountSidA(LPCSTR sys, PSID sid, LPSTR name, LPDWORD nn, LPSTR dom, LPDWORD dn, SID_NAME_USE* use);
PVOID FreeSid(PSID sid);
BOOL GetVersionExA(OSVERSIONINFO* v);
#define GetVersionEx GetVersionExA
void GetNativeSystemInfo(SYSTEM_INFO* si);
BOOL GetProductInfo(DWORD a, DWORD b, DWORD c, DWORD d, PDWORD t);
#define GetTempPath GetTempPathA
static inline size_t strnlen_s(const char* s, size_t n) { return s ? strnlen(s, n) : 0; }
static inline HRESULT SizeTToInt(size_t v, int* out) { if (v > 0x7fffffff) { *out = -1; return (HRESULT)0x80070216; } *out = (int)v; return S_OK; }
#define _byteswap_uint64 __builtin_bswap64
#define _byteswap_ulong __builtin_bswap32
#define _byteswap_ushort __builtin_bswap16

// ---- security descriptors: rendered as a fixed placeholder (no SDDL formatter on Linux) ----
typedef PVOID PSECURITY_DESCRIPTOR;
typedef struct _ACL { BYTE AclRevision; BYTE Sbz1; WORD AclSize; WORD AceCount; WORD Sbz2; } ACL, *PACL;
typedef DWORD SECURITY_INFORMATION;
#define SDDL_REVISION_1 1
#define OWNER_SECURITY_INFORMATION 0x1
#define GROUP_SECURITY_INFORMATION 0x2
#define DACL_SECURITY_INFORMATION 0x4
#define SACL_SECURITY_INFORMATION 0x8
BOOL ConvertSecurityDescriptorToStringSecurityDescriptorA(PSECURITY_DESCRIPTOR sd, DWORD rev, SECURITY_INFORMATION si, LPSTR* out, PULONG len);
#define ConvertSecurityDescriptorToStringSecurityDescriptor ConvertSecurityDescriptorToStringSecurityDescriptorA
DWORD GetModuleFileNameA(HMODULE m, LPSTR buf, DWORD n);
#define GetModuleFileName GetModuleFileNameA
BOOL SetConsoleOutputCP(UINT cp);

#include "winioctl_compat.h"
#include "win_constants.h"
