// Linux implementations of the Win32 calls ntfstool makes. File handles are POSIX fds; device,
// volume-enumeration, identity and ntdll APIs fail cleanly (images are files, not devices).
#include "Windows.h"
#include <stdarg.h>
#include <string>
#include <time.h>

static thread_local DWORD g_last_error = 0;
DWORD GetLastError() { return g_last_error; }
void SetLastError(DWORD e) { g_last_error = e; }

std::string compat_wide_to_utf8(const wchar_t* s, size_t n)
{
	std::string out;
	if (!s) return out;
	for (size_t i = 0; i < n && s[i]; i++) {
		uint32_t c = (uint16_t)s[i];
		if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && (uint16_t)s[i + 1] >= 0xDC00 && (uint16_t)s[i + 1] < 0xE000) {
			c = 0x10000 + ((c - 0xD800) << 10) + ((uint16_t)s[i + 1] - 0xDC00);
			i++;
		}
		if (c < 0x80) out += (char)c;
		else if (c < 0x800) { out += (char)(0xC0 | (c >> 6)); out += (char)(0x80 | (c & 0x3F)); }
		else if (c < 0x10000) { out += (char)(0xE0 | (c >> 12)); out += (char)(0x80 | ((c >> 6) & 0x3F)); out += (char)(0x80 | (c & 0x3F)); }
		else { out += (char)(0xF0 | (c >> 18)); out += (char)(0x80 | ((c >> 12) & 0x3F)); out += (char)(0x80 | ((c >> 6) & 0x3F)); out += (char)(0x80 | (c & 0x3F)); }
	}
	return out;
}

static std::u16string utf8_to_utf16(const char* s, size_t n)
{
	std::u16string out;
	size_t i = 0;
	while (i < n) {
		uint8_t b = (uint8_t)s[i];
		uint32_t c; int extra;
		if (b < 0x80) { c = b; extra = 0; }
		else if ((b & 0xE0) == 0xC0) { c = b & 0x1F; extra = 1; }
		else if ((b & 0xF0) == 0xE0) { c = b & 0x0F; extra = 2; }
		else if ((b & 0xF8) == 0xF0) { c = b & 0x07; extra = 3; }
		else { c = 0xFFFD; extra = 0; }
		i++;
		for (int k = 0; k < extra && i < n; k++, i++) c = (c << 6) | ((uint8_t)s[i] & 0x3F);
		if (c >= 0x10000) { c -= 0x10000; out += (char16_t)(0xD800 + (c >> 10)); out += (char16_t)(0xDC00 + (c & 0x3FF)); }
		else out += (char16_t)c;
	}
	return out;
}

int WideCharToMultiByte(UINT, DWORD, LPCWSTR w, int wn, LPSTR s, int sn, LPCSTR, LPBOOL used)
{
	if (used) *used = FALSE;
	size_t len = wn < 0 ? compat_wcslen(w) + 1 : (size_t)wn;
	std::string u;
	for (size_t i = 0; i < len; i++) {
		if (w[i] == 0) u.push_back('\0');
		else {
			size_t j = i;
			while (j < len && w[j]) j++;
			u += compat_wide_to_utf8(w + i, j - i);
			i = j - 1;
		}
	}
	if (sn == 0) return (int)u.size();
	if ((int)u.size() > sn) { SetLastError(ERROR_INSUFFICIENT_BUFFER); return 0; }
	memcpy(s, u.data(), u.size());
	return (int)u.size();
}

int MultiByteToWideChar(UINT, DWORD, LPCSTR s, int sn, LPWSTR w, int wn)
{
	size_t len = sn < 0 ? strlen(s) + 1 : (size_t)sn;
	std::u16string u = utf8_to_utf16(s, len);
	if (wn == 0) return (int)u.size();
	if ((int)u.size() > wn) { SetLastError(ERROR_INSUFFICIENT_BUFFER); return 0; }
	memcpy(w, u.data(), u.size() * sizeof(wchar_t));
	return (int)u.size();
}

static HANDLE open_path(const std::string& path, DWORD access, DWORD disposition)
{
	int flags = (access & GENERIC_WRITE) ? ((access & GENERIC_READ) ? O_RDWR : O_WRONLY) : O_RDONLY;
	if (disposition == CREATE_ALWAYS) flags |= O_CREAT | O_TRUNC;
	else if (disposition == CREATE_NEW) flags |= O_CREAT | O_EXCL;
	else if (disposition == OPEN_ALWAYS) flags |= O_CREAT;
	int fd = open(path.c_str(), flags | O_CLOEXEC, 0644);
	if (fd < 0) { SetLastError(errno); return INVALID_HANDLE_VALUE; }
	return compat_fd_to_handle(fd);
}

HANDLE CreateFileW(LPCWSTR name, DWORD access, DWORD, void*, DWORD disposition, DWORD, HANDLE)
{
	std::string p = compat_wide_to_utf8(name);
	if (p.rfind("\\\\.\\", 0) == 0 || p.rfind("\\\\?\\", 0) == 0) { SetLastError(2); return INVALID_HANDLE_VALUE; }
	return open_path(p, access, disposition);
}

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD, void*, DWORD disposition, DWORD, HANDLE)
{
	return open_path(name, access, disposition);
}

BOOL ReadFile(HANDLE h, LPVOID buf, DWORD n, LPDWORD read_bytes, void*)
{
	size_t total = 0;
	while (total < n) {
		ssize_t r = read(compat_handle_to_fd(h), (char*)buf + total, n - total);
		if (r < 0) { if (errno == EINTR) continue; SetLastError(errno); if (read_bytes) *read_bytes = (DWORD)total; return FALSE; }
		if (r == 0) break;
		total += (size_t)r;
	}
	if (read_bytes) *read_bytes = (DWORD)total;
	return TRUE;
}

BOOL WriteFile(HANDLE h, LPCVOID buf, DWORD n, LPDWORD written, void*)
{
	ssize_t r = write(compat_handle_to_fd(h), buf, n);
	if (r < 0) { SetLastError(errno); if (written) *written = 0; return FALSE; }
	if (written) *written = (DWORD)r;
	return TRUE;
}

BOOL SetFilePointerEx(HANDLE h, LARGE_INTEGER dist, PLARGE_INTEGER newpos, DWORD method)
{
	int whence = method == FILE_END ? SEEK_END : method == FILE_CURRENT ? SEEK_CUR : SEEK_SET;
	off_t r = lseek(compat_handle_to_fd(h), (off_t)dist.QuadPart, whence);
	if (r < 0) { SetLastError(errno); return FALSE; }
	if (newpos) newpos->QuadPart = r;
	return TRUE;
}

DWORD SetFilePointer(HANDLE h, LONG dist, PLONG high, DWORD method)
{
	LARGE_INTEGER d, r;
	d.QuadPart = high ? (((LONGLONG)*high) << 32) | (DWORD)dist : dist;
	if (!SetFilePointerEx(h, d, &r, method)) return 0xffffffffu;
	if (high) *high = r.HighPart;
	return r.LowPart;
}

BOOL GetFileSizeEx(HANDLE h, PLARGE_INTEGER size)
{
	struct stat st;
	if (fstat(compat_handle_to_fd(h), &st) != 0) { SetLastError(errno); return FALSE; }
	size->QuadPart = st.st_size;
	return TRUE;
}

DWORD GetFileSize(HANDLE h, LPDWORD high)
{
	LARGE_INTEGER s;
	if (!GetFileSizeEx(h, &s)) return INVALID_FILE_SIZE;
	if (high) *high = (DWORD)s.HighPart;
	return s.LowPart;
}

BOOL CloseHandle(HANDLE h)
{
	if (h == INVALID_HANDLE_VALUE || h == NULL) return FALSE;
	return close(compat_handle_to_fd(h)) == 0;
}

HANDLE GetCurrentProcess() { return (HANDLE)(intptr_t)-1; }
DWORD GetCurrentProcessId() { return (DWORD)getpid(); }

BOOL DuplicateHandle(HANDLE, HANDLE src, HANDLE, PHANDLE dst, DWORD, BOOL, DWORD)
{
	int fd = dup(compat_handle_to_fd(src));
	if (fd < 0) { *dst = INVALID_HANDLE_VALUE; return FALSE; }
	*dst = compat_fd_to_handle(fd);
	return TRUE;
}

BOOL DeviceIoControl(HANDLE, DWORD, LPVOID, DWORD, LPVOID, DWORD, LPDWORD ret, void*)
{
	if (ret) *ret = 0;
	SetLastError(1);
	return FALSE;
}

HANDLE FindFirstVolumeW(LPWSTR, DWORD) { SetLastError(ERROR_NO_MORE_FILES); return INVALID_HANDLE_VALUE; }
BOOL FindNextVolumeW(HANDLE, LPWSTR, DWORD) { SetLastError(ERROR_NO_MORE_FILES); return FALSE; }
BOOL FindVolumeClose(HANDLE) { return TRUE; }
BOOL GetVolumePathNamesForVolumeNameW(LPCWSTR, LPWSTR names, DWORD n, PDWORD ret)
{
	if (names && n >= 2) { names[0] = 0; names[1] = 0; }
	if (ret) *ret = 2;
	return FALSE;
}
BOOL GetVolumeInformationW(LPCWSTR, LPWSTR label, DWORD ln, LPDWORD serial, LPDWORD maxc, LPDWORD flags, LPWSTR fs, DWORD fsn)
{
	if (label && ln) label[0] = 0;
	if (fs && fsn) fs[0] = 0;
	if (serial) *serial = 0;
	if (maxc) *maxc = 0;
	if (flags) *flags = 0;
	return FALSE;
}
DWORD QueryDosDeviceW(LPCWSTR, LPWSTR target, DWORD n) { if (target && n) target[0] = 0; return 0; }
BOOL GetDiskFreeSpaceExW(LPCWSTR, PULARGE_INTEGER a, PULARGE_INTEGER b, PULARGE_INTEGER c)
{
	if (a) a->QuadPart = 0;
	if (b) b->QuadPart = 0;
	if (c) c->QuadPart = 0;
	return FALSE;
}
UINT GetDriveTypeW(LPCWSTR) { return DRIVE_UNKNOWN; }

BOOL FileTimeToSystemTime(const FILETIME* ft, LPSYSTEMTIME st)
{
	uint64_t t = ((uint64_t)ft->dwHighDateTime << 32) | ft->dwLowDateTime;
	if (t >= 0x8000000000000000ull) return FALSE;
	uint64_t ms = (t / 10000) % 1000;
	int64_t secs = (int64_t)(t / 10000000ull);
	int64_t days = secs / 86400, rem = secs % 86400;
	(void)days; (void)rem;
	time_t unix_secs = (time_t)(secs - 11644473600LL);
	struct tm tm;
	if (!gmtime_r(&unix_secs, &tm)) return FALSE;
	st->wYear = (WORD)(tm.tm_year + 1900);
	st->wMonth = (WORD)(tm.tm_mon + 1);
	st->wDay = (WORD)tm.tm_mday;
	st->wDayOfWeek = (WORD)tm.tm_wday;
	st->wHour = (WORD)tm.tm_hour;
	st->wMinute = (WORD)tm.tm_min;
	st->wSecond = (WORD)tm.tm_sec;
	st->wMilliseconds = (WORD)ms;
	return TRUE;
}
BOOL SystemTimeToTzSpecificLocalTime(void*, const SYSTEMTIME* in, LPSYSTEMTIME out) { *out = *in; return TRUE; }
BOOL FileTimeToLocalFileTime(const FILETIME* in, LPFILETIME out) { *out = *in; return TRUE; }

HMODULE GetModuleHandleA(LPCSTR) { return NULL; }
HMODULE GetModuleHandleW(LPCWSTR) { return NULL; }
HMODULE LoadLibraryA(LPCSTR) { return NULL; }
FARPROC GetProcAddress(HMODULE, LPCSTR) { return NULL; }

DWORD GetTempPathA(DWORD n, LPSTR buf)
{
	const char* t = getenv("TMPDIR");
	std::string p = std::string(t && *t ? t : "/tmp") + "/";
	if (p.size() + 1 > n) return (DWORD)(p.size() + 1);
	memcpy(buf, p.c_str(), p.size() + 1);
	return (DWORD)p.size();
}

BOOL ConvertSidToStringSidA(PSID, LPSTR*) { return FALSE; }
BOOL ConvertStringSidToSidA(LPCSTR, PSID*) { return FALSE; }
BOOL LookupAccountSidA(LPCSTR, PSID, LPSTR, LPDWORD, LPSTR, LPDWORD, SID_NAME_USE*) { return FALSE; }
PVOID FreeSid(PSID) { return NULL; }
void* LocalFree(void* p) { free(p); return NULL; }
BOOL OpenProcessToken(HANDLE, DWORD, PHANDLE) { return FALSE; }
BOOL GetTokenInformation(HANDLE, TOKEN_INFORMATION_CLASS, LPVOID, DWORD, PDWORD) { return FALSE; }
BOOL GetVersionExA(OSVERSIONINFO* v) { v->dwMajorVersion = 10; v->dwMinorVersion = 0; v->dwPlatformId = 2; return TRUE; }
void GetNativeSystemInfo(SYSTEM_INFO* si) { memset(si, 0, sizeof(*si)); }
BOOL GetProductInfo(DWORD, DWORD, DWORD, DWORD, PDWORD t) { *t = 0; return FALSE; }

// wprintf/swprintf over UTF-16 format strings: only the literal text and %d/%s-free formats are used
// upstream; convert to UTF-8 and print via the narrow functions.
int compat_wprintf(const wchar_t* fmt, ...)
{
	std::string f = compat_wide_to_utf8(fmt);
	va_list ap;
	va_start(ap, fmt);
	int r = vprintf(f.c_str(), ap);
	va_end(ap);
	return r;
}

int compat_swprintf(wchar_t* buf, size_t n, const wchar_t* fmt, ...)
{
	std::string f = compat_wide_to_utf8(fmt);
	char tmp[1024];
	va_list ap;
	va_start(ap, fmt);
	int r = vsnprintf(tmp, sizeof(tmp), f.c_str(), ap);
	va_end(ap);
	std::u16string w = utf8_to_utf16(tmp, strlen(tmp));
	size_t k = std::min(w.size(), n ? n - 1 : 0);
	memcpy(buf, w.data(), k * sizeof(wchar_t));
	if (n) buf[k] = 0;
	return r;
}

BOOL ConvertSecurityDescriptorToStringSecurityDescriptorA(PSECURITY_DESCRIPTOR, DWORD, SECURITY_INFORMATION, LPSTR* out, PULONG len)
{
	static const char kText[] = "(SDDL rendering not available)";
	*out = (LPSTR)malloc(sizeof(kText));
	memcpy(*out, kText, sizeof(kText));
	if (len) *len = sizeof(kText);
	return TRUE;
}

DWORD GetModuleFileNameA(HMODULE, LPSTR buf, DWORD n)
{
	static const char kName[] = "ntfstool";
	if (n < sizeof(kName)) return 0;
	memcpy(buf, kName, sizeof(kName));
	return sizeof(kName) - 1;
}

BOOL SetConsoleOutputCP(UINT) { return TRUE; }
