#ifndef ORIGINALFILEMMAP_H
#define ORIGINALFILEMMAP_H
#include <stdint.h>
#include <string>
/**
* @brief 内存映射文件类
*/
#ifdef _MSC_VER
#include <Windows.h>
typedef HANDLE MMHandle;
#else
typedef void* MMHandle;
#endif
#include "../gaeactor_utils_global.h"
namespace stdutils {
class GAEACTOR_UTILS_EXPORT OriFileMMAP
{
public:
    OriFileMMAP();
    virtual ~OriFileMMAP();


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
    bool open(E_OPEN_MODE eOpenMode);
    bool close();
    int64_t size() const;

    std::string fileName() const ;
    void setFileName(const std::string &name);

    unsigned char *map(int64_t offset, int64_t size);
    bool unmap(unsigned char *address);

    bool isOpen() const;
    bool isReadable() const;

    static uint32_t getGranularitySize();
private:
    bool createMapFile(const char* filename);

    /**
    * @brief 得到内存映射文件大小
    * @return 映射文件大小
    */
    int64_t getMapSize();
    /**
    * @brief 关闭内存映射，存入磁盘
    * @return
    */
    bool destroyMapView();
protected:
    std::string m_fileName;	///>映射文件
    int64_t m_mmapSize;	///>映射大小
    char* m_pMmap;			///>映射指针位置
    MMHandle m_handle;		///>映射文件句柄
    int64_t m_filesize;
    bool m_bOpen;
    int fd;
    int64_t mmsize;
};

}

#endif
