#include"OriginalDir.h"

#define BUFSIZE (4096)
#define EXIST (0)
#define READABLE (2)
#define WRITEABLE (4)
#define EXECUTABLE (6)

#include "OriginalPlatform.h"

#ifdef WIN32
#else
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#endif
#include <iostream>

namespace stdutils {

OriDir::OriDir(const std::string& path)
{
    m_path = path;
#ifdef WIN32
    try
    {
        intptr_t hFile=_findfirsti64(m_path.c_str(), &fileInfo);
        _findclose(hFile);
    }
    catch(...)
    {

    }
#else

#endif
}
OriDir::~OriDir() {}


std::string OriDir::getPath() {
    return m_path;
}

bool OriDir::isDirectory() {
    if(exists())
    {
#ifdef WIN32
        return fileInfo.attrib==_A_SUBDIR;
#else
        struct stat statbuf;
        lstat(ptr->d_name,&statbuf);
        return !S_ISDIR(statbuf.st_mode);
#endif
    }
    return false;
}

bool OriDir::isHidden() {
    if (exists())
    {
#ifdef WIN32
        return fileInfo.attrib == _A_HIDDEN;
#else
        struct stat statbuf;
        lstat(ptr->d_name,&statbuf);
        return !S_ISDIR(statbuf.st_mode);
#endif
    }
    return false;
}

bool OriDir::exists()
{
    return !ACCESS(m_path.c_str(),EXIST);
}

bool OriDir::canRead()
{
    if (exists())
    {
        return !ACCESS(m_path.c_str(),READABLE);
    }
    return false;
}

bool OriDir::canWrite()
{
    if (exists())
    {
        return !ACCESS(m_path.c_str(),WRITEABLE);
    }
    return false;
}

bool OriDir::canRun()
{
    if (exists())
    {
        return !ACCESS(m_path.c_str(),EXECUTABLE);
    }
    return false;
}

bool OriDir::isFile()
{
    if (exists())
    {
#ifdef WIN32
        return fileInfo.attrib == _A_ARCH;
#else
    return (ptr->d_type == 8 || ptr->d_type == 10);
#endif
    }
    return false;
}

bool OriDir::chdir()
{
    int flag=CHDIR(m_path.c_str());
    if (flag == 0)
    {
        return true;
    }
    return false;
}

bool OriDir::mkdir()
{
#ifdef WIN32
        int flag=_mkdir(m_path.c_str());
#else
        int flag=::mkdir(m_path.c_str(), 0777);
#endif

    if (flag == 0)
    {
        return true;
    }
    return false;
}

bool OriDir::rmdir()
{
    int flag=RMDIR(m_path.c_str());
    if (flag == 0)
    {
        return true;
    }
    return false;
}

bool OriDir::mkpath(const std::string &path)
{
    std::string folder_builder;
    std::string sub;
    sub.reserve(path.size());
    for (auto it = path.begin(); it != path.end(); ++it)
    {
        const char c = *it;
        sub.push_back(c);
#ifdef WIN32
        if (c == '\\' || it == path.end() - 1)
        {
            folder_builder.append(sub);
            if (0 !=ACCESS(folder_builder.c_str(), 0))
            {
                // this folder not exist
                if (0 != ::_mkdir(folder_builder.c_str()))
                {
                    // create failed
                    return false;
                }
            }
            sub.clear();
        }
#else
        if (c == '/' || it == path.end() - 1)
        {
            folder_builder.append(sub);
            if (0 != ACCESS(folder_builder.c_str(), 0))
            {
                // this folder not exist
                if (0 != ::mkdir(folder_builder.c_str(),0777))
                {
                    // create failed
                    return false;
                }
            }
            sub.clear();
        }
#endif
    }
    return true;
}

bool OriDir::rmpath(const std::string &path)
{
    int flag=RMDIR(path.c_str());
    if (flag == 0)
    {
        return true;
    }
    return false;
}

std::string OriDir::toNativeSeparators(const std::string &pathName)
{
    std::size_t pos_first = pathName.find_first_of('/');
    if(pos_first !=  std::string::npos)
    {
        std::string n(pathName);
        char * const val =  const_cast<char * const>(n.data()) ;
        val[pos_first++] = ('\\');
        for (; pos_first < n.length(); ++pos_first) {
            if (val[pos_first] == '/')
                val[pos_first] = '\\';
        }
        return n;
    }
    return pathName;
}

std::string OriDir::fromNativeSeparators(const std::string &pathName)
{
    std::size_t pos_first = pathName.find_first_of('\\');
    if(pos_first !=  std::string::npos)
    {
        std::string n(pathName);
        char * const val =  const_cast<char * const>(n.data()) ;
        val[pos_first++] = ('/');
        for (; pos_first < n.length(); ++pos_first) {
            if (val[pos_first] == '\\')
                val[pos_first] = '/';
        }
        return n;
    }
    return pathName;
}

bool OriDir::chpath(const std::string &path)
{
    int flag=CHDIR(path.c_str());
    if (flag == 0)
    {
        return true;
    }
    return false;
}

bool OriDir::renameTo(const std::string& newPath)
{
    if (exists()&&rename(m_path.c_str(), newPath.c_str()))
    {
        return true;
    }
    return false;
}

bool OriDir::Delete()
{
    if (exists() && remove(m_path.c_str()))
    {
        return true;
    }
    return false;
}

long long OriDir::length()
{
#ifdef WIN32
    return fileInfo.size;
#else
    struct stat statbuf;
    lstat(ptr->d_name,&statbuf);
    return statbuf.st_size;
#endif
}

std::vector<std::string> OriDir::list()
{
    std::vector<std::string> list;
#ifdef WIN32
    if (isDirectory())
    {
        _finddatai64_t temp;
        intptr_t find = _findfirsti64((m_path+"\\*").c_str(), &temp);
        _findnexti64(find, &temp); //去除2个超链接
        _findnexti64(find, &temp);
        do
        {
            list.push_back(temp.name);
        } while (_findnexti64(find, &temp) == 0);
        _findclose(find);
    }
#else
    DIR *dir;
    struct dirent *ptr;
    char base[1000];
 
    if ((dir=opendir(m_path.c_str())) == NULL)
    {
        perror("Open dir error...");
        return list;
    }
 
    while ((ptr=readdir(dir)) != NULL)
    {
        if(strcmp(ptr->d_name,".")==0 || strcmp(ptr->d_name,"..")==0)    ///current dir OR parrent dir
            continue;
        else if(ptr->d_type == 8)    ///file
        {
            memset(base,'\0',sizeof(base));
            printf("d_name:%s/%s\n",m_path.c_str(),ptr->d_name);
            memset(base,'\0',sizeof(base));
            strcpy(base,m_path.c_str());
            strcat(base,"/");
            strcat(base,ptr->d_name);
            list.push_back(std::string(base));
        }
        else
        {
            printf("d_name:%s/%s is not file\n",m_path.c_str(),ptr->d_name);
        }
    }
    closedir(dir);
#endif
    return list;
}

std::vector<OriDir> OriDir::listFile()
{
    std::vector<OriDir> listFile;
    if (isDirectory())
    {
        for (auto &it : list())
        {
            listFile.push_back(OriDir(m_path + "\\" + it));
        }
    }
    return listFile;
}

std::vector<OriDir::tagFileInfo> OriDir::entryInfoList()
{
    std::vector<tagFileInfo> ret;
    listFoldler(m_path.c_str(),ret);
    return ret;
}

void OriDir::listFoldler(const char *file, std::vector<tagFileInfo> &ret)
{
#ifdef WIN32
    intptr_t	Handle;
    // 文件的结构体，不用初始化，但必须开辟空间
    struct _finddatai64_t FileInfo;
    // 编辑查询文件的名称
    std::string filepath(file);
    filepath += "\\*.*";
    // _findfirst( char *filespec, struct _finddata_t *fileinfo ),返回值：如果查找成功的话，将返回一个long型的唯一的查找用的句柄（就是一个唯一编号）。这个句柄将在_findnext函数中被使用。若失败，则返回-1。
    if((Handle=_findfirsti64(filepath.c_str(),&FileInfo))!=-1L)
    {
        // 返回值：若成功返回0，否则返回-1。
        while( _findnexti64(Handle,&FileInfo) == 0)
        {            // . 表示当前目录 .. 表示当前目录的父目录
            if (strcmp(FileInfo.name,".") == 0 || strcmp(FileInfo.name,"..") == 0)
                continue;
           if (FileInfo.attrib == _A_SUBDIR)
            {
                printf("%s dir\n",FileInfo.name);
                // 将子文件夹改成符合listFoldler()函数参数的名称样式
                tagFileInfo item = tagFileInfo(file,FileInfo.name,false);
                ret.push_back(item);
                listFoldler(item.m_filepath.c_str(),ret);
            }
            else
            {
               tagFileInfo item = tagFileInfo(file,FileInfo.name,true);
               ret.push_back(item);
//               listFoldler(item.m_filepath.c_str(),ret);
//                std::cout << item.m_filepath.c_str()<<std::endl;
            }
        }
        // 关闭以前创建的一个搜索句柄
        _findclose(Handle);
    }
#else
DIR *dir;
    struct dirent *ptr;
    char base[1000];
 
    if ((dir=opendir(file)) == NULL)
    {
        perror("Open dir error...");
        return;
    }
 
    while ((ptr=readdir(dir)) != NULL)
    {
        if(strcmp(ptr->d_name,".")==0 || strcmp(ptr->d_name,"..")==0)    ///current dir OR parrent dir
        {
            continue;
        }
        else if(ptr->d_type == 8)    ///file
        {
            printf("d_name:%s/%s\n",file,ptr->d_name);
            memset(base,'\0',sizeof(base));
            strcpy(base,file);
            strcat(base,"/");
            strcat(base,ptr->d_name);

            tagFileInfo item = tagFileInfo(file,ptr->d_name,true);
            ret.push_back(item);
        }
        else if(ptr->d_type == 10)    ///link file
        {
            printf("d_name:%s/%s\n",file,ptr->d_name);
        }
        else if(ptr->d_type == 4)    ///dir
        {
            tagFileInfo item = tagFileInfo(file,ptr->d_name,false);
            ret.push_back(item);
            listFoldler(item.m_filepath.c_str(),ret);
        }
    }
    closedir(dir);
    return ;

#endif
}
}
