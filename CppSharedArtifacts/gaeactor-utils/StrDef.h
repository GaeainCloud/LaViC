
#pragma once
namespace aosStream {
#ifndef WIN32
#pragma message("not define TCHAR")
#define MAX_PATH (256)
#ifdef _UNICODE
typedef wchar_t     TCHAR;
#define _T(x)      L ## x
#define _tprintf        wprintf
#define _tcscat         wcscat
#define _tcslen         wcslen
#define _tcsncpy        wcsncpy
#define _tcsncat        wcsncat
#define _tfopen         _wfopen
#else //_UNICODE
//w.g这里与aos-ustream-log/src/API/aosLog.h中的#define TCHAR char冲突
//typedef char     TCHAR;
#define TCHAR     char
#define _T(x)      x
#define _tprintf        printf
#define _tcscat         strcat
#define _tcslen         strlen
#define _tcsncpy        strncpy
#define _tcsncat        strncat
#define _tfopen         fopen
#endif //_UNICODE
#endif //WIN32

#ifdef _UNICODE
#define string_t wstring
#else
#define string_t string
#endif
}
