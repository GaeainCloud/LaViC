#include "OriginalFile.h"

#define OPEN_SUCCEED (0)
#define OPEN_INVALID (-1)

#include "OriginalPlatform.h"

namespace stdutils {

OriFile::OriFile()
    :m_fp(nullptr),
      m_filesize(0),
      m_openret(OPEN_INVALID)
#ifdef WIN32 //windows 下
      ,m_posBegin(0)
      ,m_posEnd(0)
#else // not WIN32 //非 Win 情况下

#endif
{
#ifdef WIN32 //windows 下
#else // not WIN32 //非 Win 情况下
    m_posBegin.__pos = 0;
    m_posBegin.__state.__count = 0;

    m_posEnd.__pos = 0;
    m_posEnd.__state.__count = 0;

//    memset(&m_posBegin,0,sizeof (m_posBegin));
//    memset(&m_posEnd,0,sizeof (m_posEnd));
#endif

}

OriFile::~OriFile()
{
    if(isOpen())
    {
        close();
    }
}

bool OriFile::open(E_OPEN_MODE eOpenMode,const std::string &filepath)
{
    setFileName(filepath);
    return open(eOpenMode);
}

bool OriFile::open(OriFile::E_OPEN_MODE eOpenMode)
{
    if(isOpen())
    {
        if(!close())
        {
            return false;
        }
    }
    m_eOpenMode = eOpenMode;
    std::string mode="";
    std::string mode_format="b";
    // 以追加写的方式打开
    if(eOpenMode & E_OPEN_MODE_APPEND)
    {
        mode="a";
        //检查是否可读
        if(eOpenMode & E_OPEN_MODE_READONLY)
        {
            mode += "+";
        }
    }
    else
    {
        //检查是否可写
        if(eOpenMode & E_OPEN_MODE_WRITEONLY)
        {
            mode="w";
            //检查是否清空已存在内容
            if(eOpenMode & E_OPEN_MODE_TRUNCATE)
            {
                //检查是否可读
                if(eOpenMode & E_OPEN_MODE_READONLY)
                {
                    mode="w+";
                }
            }
            else
            {
                //检查是否可读
                if(eOpenMode & E_OPEN_MODE_READONLY)
                {
                    mode="r+";
                }
            }
        }
        else
        {
            //检查是否可读
            if(eOpenMode & E_OPEN_MODE_READONLY)
            {
                mode="r";
            }
        }
    }
    //确认打开文件格式
    if(eOpenMode & E_OPEN_MODE_TEXT)
    {
        mode_format="t";
    }
    if(eOpenMode & E_OPEN_MODE_BINARY)
    {
        mode_format="b";
    }
    std::string openmode= mode+mode_format;
#if 1
#ifdef WIN32 //windows 下
    m_fp = _fsopen(m_filepath.c_str(),openmode.c_str(),_SH_DENYNO);
#else // not WIN32 //非 Win 情况下
    m_fp = fopen(m_filepath.c_str(),openmode.c_str());
#endif
    if(!m_fp)
    {
        return false;
    }
    m_openret = OPEN_SUCCEED;
#else
    m_openret = fopen_s(&m_fp,m_filepath.c_str(),openmode.c_str());
#endif
    if(OPEN_SUCCEED != m_openret){
        return false;
    }
    FSEEK64(m_fp,0,SEEK_SET);//定位在文件开头
    fgetpos(m_fp,&m_posBegin);//获取指针地址
    FSEEK64(m_fp,0,SEEK_END);//定位在文件尾部
    fgetpos(m_fp,&m_posEnd);//获取指针地址
    m_filesize = FTELL64(m_fp);
    rewind(m_fp);
    return true;
}

uint64_t OriFile::write(const char *data, uint64_t datalen)
{
    uint64_t iwriteCount = 0;
    if(OPEN_SUCCEED == m_openret)
    {
        iwriteCount = fwrite(data,sizeof (unsigned char),datalen,m_fp);
    }
    return iwriteCount;
}

uint64_t OriFile::read(char *data, uint64_t _BufferSize, uint64_t maxlen)
{
    uint64_t ireadCount = 0;
    if(OPEN_SUCCEED == m_openret)
    {
#ifdef WIN32 //windows 下
        ireadCount = fread_s(data,_BufferSize,sizeof (unsigned char),maxlen,m_fp);
#else // not WIN32 //非 Win 情况下
        ireadCount = fread(data,sizeof (unsigned char),maxlen,m_fp);
#endif
    }
    return ireadCount;
}

bool OriFile::close()
{
    if(OPEN_SUCCEED == m_openret)
    {
        if(fclose(m_fp) == OPEN_SUCCEED)
        {
            m_openret = OPEN_INVALID;
        }
        else
        {
            return false;
        }
    }
    return true;
}

int64_t OriFile::size() const
{
    return m_filesize;
}

int64_t OriFile::pos() const
{
    int64_t filesizecurrent = 0;
    if(OPEN_SUCCEED == m_openret)
    {
        filesizecurrent = FTELL64(m_fp);
    }
    return filesizecurrent;
}

bool OriFile::seek(int64_t offset)
{
    if(OPEN_SUCCEED == m_openret)
    {
//        fpos_t foffset = m_posBegin+offset;
//        fsetpos(m_fp,&foffset);
        FSEEK64(m_fp,offset,SEEK_SET);
        int64_t position = FTELL64(m_fp);
        return (position == offset) ? true : false;
    }
    return false;
}

bool OriFile::atEnd()
{
    if(OPEN_SUCCEED == m_openret)
    {
#ifdef WIN32 //windows 下
        fpos_t position = 0;
#else // not WIN32 //非 Win 情况下
        fpos_t position;
        position.__pos = 0;
        position.__state.__count = 0;
//        memset(&position,0,sizeof (position));
#endif
        fgetpos(m_fp,&position);
#ifdef WIN32 //windows 下
        return (position == m_posEnd) ? true : false;
#else // not WIN32 //非 Win 情况下
        return (position.__pos == m_posEnd.__pos) ? true : false;
#endif
    }
    return false;
}

bool OriFile::atBegin()
{
    if(OPEN_SUCCEED == m_openret)
    {
#ifdef WIN32 //windows 下
        fpos_t position = 0;
#else // not WIN32 //非 Win 情况下
        fpos_t position;
        position.__pos = 0;
        position.__state.__count = 0;
//        memset(&position,0,sizeof (position));
#endif
        fgetpos(m_fp,&position);
#ifdef WIN32 //windows 下
        return (position == m_posBegin) ? true : false;
#else // not WIN32 //非 Win 情况下
        return (position.__pos == m_posBegin.__pos) ? true : false;
#endif
    }
    return false;
}

std::string OriFile::fileName() const
{
    return m_filepath;
}

void OriFile::setFileName(const std::string &name)
{
    m_filepath = name;
}

bool OriFile::exists() const
{
    return (OPEN_SUCCEED == ACCESS(m_filepath.c_str(),0)) ?  true : false;
}

bool OriFile::canRead() const
{
    return (OPEN_SUCCEED == ACCESS(m_filepath.c_str(),2)) ?  true : false;
}

bool OriFile::canWrite() const
{
    return (OPEN_SUCCEED == ACCESS(m_filepath.c_str(),4)) ?  true : false;
}

bool OriFile::canExec() const
{
    return (OPEN_SUCCEED == ACCESS(m_filepath.c_str(),6)) ?  true : false;
}

bool OriFile::flush()
{
    if(OPEN_SUCCEED == m_openret)
    {
        int ret = fflush(m_fp);
        return (OPEN_SUCCEED == ret) ? true : false;
    }
    return false;
}

bool OriFile::isOpen() const
{
    if(OPEN_SUCCEED == m_openret)
    {
        return true;
    }
    return false;
}

bool OriFile::isReadable() const
{
    return (m_eOpenMode & E_OPEN_MODE_READONLY) != 0;
}

bool OriFile::isWritable() const
{
    return (m_eOpenMode & E_OPEN_MODE_WRITEONLY) != 0;
}


}


