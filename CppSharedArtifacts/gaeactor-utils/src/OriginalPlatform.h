#ifndef ORIGINALPLATFROM_H
#define ORIGINALPLATFROM_H

#ifdef _MSC_VER
    // headers
    #include <WinSock2.h>
    #include <WS2tcpip.h>   // for inet_pton,inet_ntop
    #include <Windows.h>
    #include <process.h>    // for getpid,exec
    #include <direct.h>     // for mkdir,rmdir,chdir,getcwd
    #include <io.h>         // for open,close,read,write,lseek,tell

    #define hv_sleep(s)     Sleep((s) * 1000)
    #define hv_msleep(ms)   Sleep(ms)
    #define hv_usleep(us)   Sleep((us) / 1000)
    #define hv_delay(ms)    hv_msleep(ms)
    #define hv_mkdir(dir)   mkdir(dir)

    // access
    #ifndef F_OK
    #define F_OK            0       /* test for existence of file */
    #endif
    #ifndef X_OK
    #define X_OK            (1<<0)  /* test for execute or search permission */
    #endif
    #ifndef W_OK
    #define W_OK            (1<<1)  /* test for write permission */
    #endif
    #ifndef R_OK
    #define R_OK            (1<<2)  /* test for read permission */
    #endif

typedef SOCKET SOCKET_HANDLE;
#define SOCKET_HANDLE_INVALID INVALID_SOCKET

//#pragma comment(lib, "ws2_32.lib")

#define closefd(fd) ::closesocket(fd)


#include <io.h>
#define FSEEK64 ::_fseeki64
#define FTELL64 ::_ftelli64
#define ACCESS ::_access
#define CHDIR ::_chdir
#define MKDIR ::_mkdir
#define RMDIR ::_rmdir

#else
    #include <unistd.h>
    #include <dirent.h>     // for mkdir,rmdir,chdir,getcwd

    // socket
    #include <sys/socket.h>
    #include <sys/select.h>
    #include <arpa/inet.h>
    #include <netinet/in.h>
    #include <netinet/tcp.h>
    #include <netinet/udp.h>
    #include <netdb.h>  // for gethostbyname

    #include <fcntl.h>
    #include <errno.h>
    #include <sys/types.h>
    #include <sys/epoll.h>

    #define hv_sleep(s)     sleep(s)
    #define hv_msleep(ms)   usleep((ms) * 1000)
    #define hv_usleep(us)   usleep(us)
    #define hv_delay(ms)    hv_msleep(ms)
    #define hv_mkdir(dir)   mkdir(dir, 0777)
typedef int SOCKET_HANDLE;
#define SOCKET_HANDLE_INVALID -1
#define closefd(fd) ::close(fd)

#define SOCKET_ERROR -1

#define EPOLL_SIZE (256)

#include <unistd.h>
#define FSEEK64 ::fseeko64
#define FTELL64 ::ftello64
#define ACCESS ::access
#define CHDIR ::chdir
#define MKDIR ::mkdir
#define RMDIR ::rmdir
#include <bits/types/__fpos64_t.h>
#include <bits/types/__fpos_t.h>
#endif
#endif
