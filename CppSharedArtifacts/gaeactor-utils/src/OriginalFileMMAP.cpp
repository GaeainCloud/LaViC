#include "OriginalFileMMAP.h"
#include <algorithm>

#ifdef _MSC_VER
#include <Windows.h>
#else
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#endif
namespace stdutils {
OriFileMMAP::OriFileMMAP()
    : m_mmapSize(0),
      m_pMmap(nullptr),
      m_handle(nullptr),
      m_filesize(0)
{
}

OriFileMMAP::~OriFileMMAP(){
}


bool OriFileMMAP::open(OriFileMMAP::E_OPEN_MODE eOpenMode)
{
    m_bOpen = createMapFile(m_fileName.c_str());
    return m_bOpen;
}

bool OriFileMMAP::close()
{
    m_bOpen = false;
    return destroyMapView();
}

int64_t OriFileMMAP::size() const
{
    return m_filesize;
}

::std::string OriFileMMAP::fileName() const
{
    return m_fileName;
}

void OriFileMMAP::setFileName(const ::std::string &name)
{
    m_fileName = name;
}

unsigned char *OriFileMMAP::map(int64_t offset, int64_t size)
{
#ifdef _MSC_VER
    void* pData = MapViewOfFile(m_handle, FILE_MAP_WRITE | FILE_MAP_READ,(DWORD)(offset >> 32), (DWORD)(offset & 0xFFFFFFFF), size);
    if (!pData)
    {
        CloseHandle(m_handle);
        return nullptr;
    }
#else
    MMHandle hMap = mmap(NULL, size, PROT_READ, MAP_SHARED, fd, offset);
    if (hMap == MAP_FAILED)
    {
        return nullptr;
    }
#endif
#ifdef _MSC_VER
    m_pMmap = (char*)pData;
#else
    m_pMmap = (char*)hMap;
#endif
    m_mmapSize = size;

    if (m_filesize == 0)
    {
        *((int32_t*)m_pMmap) = 0;
    }
    return (unsigned char *)m_pMmap;
}

bool OriFileMMAP::unmap(unsigned char *address)
{
#ifdef _MSC_VER
    if (address) UnmapViewOfFile(address);
#else
    if (m_pMmap) munmap(m_pMmap, m_mmapSize);
#endif
    m_pMmap = nullptr;
    m_mmapSize = 0;
    return true;
}

bool OriFileMMAP::isOpen() const
{
    return m_bOpen;
}

bool OriFileMMAP::isReadable() const
{
    return m_bOpen;
}



bool OriFileMMAP::createMapFile(const char *filename)
{
    if(!filename)
    {
        return false;
    }
#ifdef _MSC_VER
    HANDLE hFile = CreateFileA(filename, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    uint32_t fileLen = ::GetFileSize(hFile, nullptr);
#else
    fd = ::open64(filename, O_RDWR);
    if (fd < 0)
    {
        return false;
    }
    struct stat fileStat;
    if (fstat(fd, &fileStat) == -1)
    {
        return false;
    }
    uint32_t fileLen = fileStat.st_size;
#endif
    m_filesize = fileLen;
#ifdef _MSC_VER
    MMHandle hMap = CreateFileMapping(hFile, nullptr, PAGE_READWRITE, 0, 0, nullptr);
    if (!hMap)
    {
        CloseHandle(hFile);
        return false;
    }
    CloseHandle(hFile);
    m_handle = hMap;
#else
#endif

    return true;
}


int64_t OriFileMMAP::getMapSize()
{
    return m_mmapSize;
}

uint32_t OriFileMMAP::getGranularitySize()
{
    //65536
#ifdef _MSC_VER
    // 得到系统分配粒度
    SYSTEM_INFO SysInfo;
    GetSystemInfo(&SysInfo);
    DWORD dwGran = SysInfo.dwAllocationGranularity;
    return dwGran;
#else
    return sysconf(_SC_PAGESIZE)*16;
#endif
}

bool OriFileMMAP::destroyMapView()
{
#ifdef _MSC_VER
    if (m_pMmap) UnmapViewOfFile(m_pMmap);
    if (m_handle) CloseHandle(m_handle);
#else
    if (m_pMmap) munmap(m_pMmap, m_mmapSize);
#endif
    m_pMmap = nullptr;
    m_mmapSize = 0;
    m_handle = nullptr;
#ifdef _MSC_VER
#else
    ::close(fd);
#endif
    return true;
}


}


