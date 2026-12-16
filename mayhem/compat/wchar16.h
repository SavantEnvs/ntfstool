// Force-included first in every translation unit (-include). With -fshort-wchar, wchar_t is
// 16-bit like on Windows, but glibc's wide-string functions assume 32-bit wchar_t. libstdc++'s
// char_traits<wchar_t> (std::wstring) calls them unqualified, so route those names to UTF-16
// implementations before any standard header is parsed. -D_GLIBCXX_ASSERTIONS (build.sh) makes
// libstdc++ instantiate basic_string<wchar_t> here instead of using its prebuilt 32-bit copy.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#ifdef __cplusplus
#include <cwchar>
#endif

static inline size_t compat_wcslen(const wchar_t* s) { size_t n = 0; while (s[n]) n++; return n; }
static inline int compat_wmemcmp(const wchar_t* a, const wchar_t* b, size_t n)
{
	for (size_t i = 0; i < n; i++)
		if (a[i] != b[i]) return (unsigned short)a[i] < (unsigned short)b[i] ? -1 : 1;
	return 0;
}
static inline const wchar_t* compat_wmemchr_c(const wchar_t* s, wchar_t c, size_t n)
{
	for (size_t i = 0; i < n; i++)
		if (s[i] == c) return s + i;
	return 0;
}
static inline wchar_t* compat_wmemchr(wchar_t* s, wchar_t c, size_t n) { return (wchar_t*)compat_wmemchr_c(s, c, n); }
#ifdef __cplusplus
static inline const wchar_t* compat_wmemchr(const wchar_t* s, wchar_t c, size_t n) { return compat_wmemchr_c(s, c, n); }
#endif
static inline wchar_t* compat_wmemmove(wchar_t* d, const wchar_t* s, size_t n) { return (wchar_t*)memmove(d, s, n * sizeof(wchar_t)); }
static inline wchar_t* compat_wmemcpy(wchar_t* d, const wchar_t* s, size_t n) { return (wchar_t*)memcpy(d, s, n * sizeof(wchar_t)); }
static inline wchar_t* compat_wmemset(wchar_t* d, wchar_t c, size_t n)
{
	for (size_t i = 0; i < n; i++) d[i] = c;
	return d;
}
static inline int compat_wcsncmp(const wchar_t* a, const wchar_t* b, size_t n)
{
	for (size_t i = 0; i < n; i++) {
		if (a[i] != b[i]) return (unsigned short)a[i] < (unsigned short)b[i] ? -1 : 1;
		if (!a[i]) return 0;
	}
	return 0;
}
static inline int compat_wcscmp(const wchar_t* a, const wchar_t* b) { return compat_wcsncmp(a, b, (size_t)-1); }

#define wcslen compat_wcslen
#define wmemcmp compat_wmemcmp
#define wmemchr compat_wmemchr
#define wmemmove compat_wmemmove
#define wmemcpy compat_wmemcpy
#define wmemset compat_wmemset
#define wcsncmp compat_wcsncmp
#define wcscmp compat_wcscmp
