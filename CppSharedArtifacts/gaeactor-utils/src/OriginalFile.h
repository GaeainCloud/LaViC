#ifndef ORIGINALFILE_H
#define ORIGINALFILE_H
# define __USE_FILE_OFFSET64
#include <cstdio>
#include <iostream>
#ifdef WIN32 //windows 下，纯 C 锁操作的方法
typedef errno_t ERROR_T;
#else // not WIN32 //非 Win 情况下，实现锁操作的方法
typedef error_t ERROR_T;
#endif
#include "../gaeactor_utils_global.h"
namespace stdutils {
class GAEACTOR_UTILS_EXPORT OriFile
{
public:
    enum E_OPEN_MODE
    {
        E_OPEN_MODE_READONLY = 0x01,
        E_OPEN_MODE_WRITEONLY = 0x02,
        E_OPEN_MODE_READWRITE = E_OPEN_MODE_READONLY|E_OPEN_MODE_WRITEONLY,
        E_OPEN_MODE_APPEND = 0x04,
        E_OPEN_MODE_TRUNCATE = 0x08,
        E_OPEN_MODE_BINARY = 0x10,
        E_OPEN_MODE_TEXT = 0x20
    };
    OriFile();
    ~OriFile();
    bool open(E_OPEN_MODE eOpenMode,const std::string & filepath);
    bool open(E_OPEN_MODE eOpenMode);
    uint64_t write(const char *data,uint64_t datalen);
    uint64_t read(char *data, uint64_t _BufferSize, uint64_t maxlen);
    bool close();
    int64_t size() const;
    int64_t pos() const;
    bool seek(int64_t offset);
    bool atEnd();
    bool atBegin();

    std::string fileName() const ;
    void setFileName(const std::string &name);

    bool exists() const;
    bool canRead() const;
    bool canWrite() const;
    bool canExec() const;

    bool flush();
    bool isOpen() const;
    bool isReadable() const;
    bool isWritable() const;
private:
    FILE *m_fp;
    int64_t m_filesize;
    ERROR_T m_openret;
    fpos_t m_posBegin;//存储文件指针位置
    fpos_t m_posEnd;

    std::string m_filepath;

    E_OPEN_MODE m_eOpenMode;
};
}
#endif
