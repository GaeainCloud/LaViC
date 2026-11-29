#ifndef ORIGINALDIR_H
#define ORIGINALDIR_H

#include<string>
#include<vector>
#include<time.h>
#include <locale>
#include <codecvt>
#ifdef WIN32 //windows 下
//#include <Windows.h>
#include <io.h>
#include <direct.h>
/* non-windows, e.g Linux */
#else // not WIN32 //非 Win 情况下
#include <dirent.h>
#endif

#include "../gaeactor_utils_global.h"
namespace stdutils {
class GAEACTOR_UTILS_EXPORT OriDir
{
public:
    struct tagFileInfo
    {
       std::string m_filename;
       std::string m_path;
       std::string m_filepath;
       bool bFile;
       tagFileInfo(const char* path,const char* file,bool isfile)
       {
           m_filename = file;
           m_path = path;
           m_filepath = path;
#ifdef WIN32 //windows 下
           m_filepath += "\\";
#else // not WIN32 //非 Win 情况下
           m_filepath += "/";
#endif
           m_filepath += m_filename;
           bFile = isfile;
       }
       std::string fileName()
       {
           return m_filename;
       }
       std::string absoluteFilePath()
       {
           return m_filepath;
       }
       bool isFile()
       {
           return bFile;
       }
    };
    OriDir(const std::string &pathname);
    ~OriDir();
    std::string getPath();    //获取路径
    bool canRead();					 //判断是否可读
    bool canWrite();                 //判断是否可写
    bool canRun();                   //判断是否可执行
    bool exists();					 //判断是否存在
    bool isDirectory();              //判断是否为目录
    bool isFile();					 //判断是否为文档
    bool isHidden();                 //判断是否隐藏
    long long length();              //获取文件字节大小
    bool Delete();                   //删除文件
    std::vector<std::string> list(); //获取子文件列表
    std::vector<OriDir> listFile();    //获取子文件的File对象列表
    std::vector<tagFileInfo> entryInfoList();
    void listFoldler(const char *file,std::vector<tagFileInfo> & ret);
    bool chdir();
    bool mkdir();                    //创建新目录
    bool rmdir();                    //创建新目录
    bool renameTo(const std::string& newPath);  //重命名
public:
    static bool chpath(const std::string &path);                    //创建新目录
    static bool mkpath(const std::string &path);                    //创建新目录
    static bool rmpath(const std::string &path);                    //创建新目录
    static std::string toNativeSeparators(const std::string &pathName);
    static std::string fromNativeSeparators(const std::string &pathName);
private:
#ifdef WIN32 //windows 下
    _finddatai64_t fileInfo;
#else // not WIN32 //非 Win 情况下
    struct dirent *ptr;
#endif
    std::string m_path;
};

#if 0

#include <codecvt>
#include <string>
 
std::wstring s2ws(const std::string& str)
{
    using convert_typeX = std::codecvt_utf8<wchar_t>;
    std::wstring_convert<convert_typeX, wchar_t> converterX;
 
    return converterX.from_bytes(str);
}
 
std::string ws2s(const std::wstring& wstr)
{
    using convert_typeX = std::codecvt_utf8<wchar_t>;
    std::wstring_convert<convert_typeX, wchar_t> converterX;
 
    return converterX.to_bytes(wstr);
}


#include <cstdlib>
#include <memory>
#include <string>
 
std::wstring s2ws(const std::string& str) {
  if (str.empty()) {
    return L"";
  }
  unsigned len = str.size() + 1;
  setlocale(LC_CTYPE, "en_US.UTF-8");
  std::unique_ptr<wchar_t[]> p(new wchar_t[len]);
  mbstowcs(p.get(), str.c_str(), len);
  std::wstring w_str(p.get());
  return w_str;
}
 
std::string ws2s(const std::wstring& w_str) {
    if (w_str.empty()) {
      return "";
    }
    unsigned len = w_str.size() * 4 + 1;
    setlocale(LC_CTYPE, "en_US.UTF-8");
    std::unique_ptr<char[]> p(new char[len]);
    wcstombs(p.get(), w_str.c_str(), len);
    std::string str(p.get());
    return str;
}


#include <cstdlib>
#include <string>
 
std::wstring s2ws(const std::string& str) {
  if (str.empty()) {
    return L"";
  }
  unsigned len = str.size() + 1;
  setlocale(LC_CTYPE, "en_US.UTF-8");
  wchar_t *p = new wchar_t[len];
  mbstowcs(p, str.c_str(), len);
  std::wstring w_str(p);
  delete[] p;
  return w_str;
}
 
std::string ws2s(const std::wstring& w_str) {
    if (w_str.empty()) {
      return "";
    }
    unsigned len = w_str.size() * 4 + 1;
    setlocale(LC_CTYPE, "en_US.UTF-8");
    char *p = new char[len];
    wcstombs(p, w_str.c_str(), len);
    std::string str(p);
    delete[] p;
    return str;
}
#endif
}
#endif
