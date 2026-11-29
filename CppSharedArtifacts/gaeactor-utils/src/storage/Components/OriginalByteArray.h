#ifndef ORIGINALBYTEARRAY_H
#define ORIGINALBYTEARRAY_H

#include <vector>
#include <string>
#ifdef WIN32 //windows 下
#include <Windows.h>
#include <io.h>
#include <direct.h>
/* non-windows, e.g Linux */
#else // not WIN32 //非 Win 情况下
#include <dirent.h>
#include <locale>
#include <codecvt>
#endif
namespace originaldatastoragestd {

typedef std::vector<char> OriByteArray;
extern OriByteArray toHex(const OriByteArray & src, char separator ='\0');
extern OriByteArray fromHex(const OriByteArray & src);
extern OriByteArray getByteArray(const char* pData, unsigned int iDataLen);
extern bool endwith(const std::string &src,const char* dst);


inline std::wstring StringToWString(const std::string& str)
{
#ifdef WIN32 //windows 下
    int len = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    wchar_t* wide = new wchar_t[len + 1];
    memset(wide, '\0', sizeof(wchar_t) * (len + 1));
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, wide, len);
    std::wstring w_str(wide);
    delete[] wide;
    return w_str;
#else // not WIN32 //非 Win 情况下
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    return converter.from_bytes(str);
#endif
}


inline std::string WString2String(const std::wstring& wstr)
{
#ifdef WIN32 //windows 下
    int len = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), wstr.size(), nullptr, 0, nullptr, nullptr);
    char* buffer = new char[len + 1];
    memset(buffer, '\0', sizeof(char) * (len + 1));
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), wstr.size(), buffer, len, nullptr, nullptr);
    std::string result(buffer);
    delete[] buffer;
    return result;
#else // not WIN32 //非 Win 情况下
    //std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    return converter.to_bytes(wstr);
#endif

}
}
#endif
