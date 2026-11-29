/* UDP接收模块 */

#define S_FUNCTION_LEVEL 2
#undef S_FUNCTION_NAME
#define S_FUNCTION_NAME udpsend

#ifdef MATLAB_MEX_FILE

#ifdef WIN32
#include <WINSOCK2.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
#elif __linux__
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

#else

#ifdef WIN32
#include <WINSOCK2.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
#elif QNX
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#elif __linux__
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#endif
#endif

#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "simstruc.h"

#ifdef MATLAB_MEX_FILE
#include "mex.h"
#endif

/* Input Arguments */
#define NUMBER_OF_ARGS (16)
#define LOCAL_IP_ADDRESS ssGetSFcnParam(S, 0) /*IP地址，字符串*/
#define IP_ADDRESS ssGetSFcnParam(S, 1)       /*IP地址，字符串*/
#define IP_PORT ssGetSFcnParam(S, 2)          /*IP端口，字符串*/
#define PACK_HEAD_LEN ssGetSFcnParam(S, 5)    /*包头*/
#define NUM_VAR ssGetSFcnParam(S, 3)          /*变量个数，字符串*/
#define SAMPLE_TIME ssGetSFcnParam(S, 4)      /*采样时间，字符串*/
#define SRC_ENDIAN ssGetSFcnParam(S, 14) /*源内存排列模式，字符串*/
#define TARGET_ENDIAN ssGetSFcnParam(S, 15) /*目标内存排列模式，字符串*/

#define MAX_HEAD_LEN 8       /*最大的包头长度*/
#define HEAD_DATA_OFFSET (6) /*包头数据偏移地址*/

#define NO_I_WORKS                     \
    (6) /*申请多个整数空间     \
         * 1: 包头长度             \
         * 2: 变量个数             \
         * 3: 包长度                \
         * 4: 源内存排列模式    \
         * 5: 目标内存排列模式 \
         * 7: 网络接口句柄       \
         */
#define NO_R_WORKS (0)
#define NO_P_WORKS               \
    (4) /*申请指针空间     \
         * 1: 数据长度列表 \
         * 2: 数据区缓冲区 \
         * 3: 发送目标地址 \
         * 4: 数据类型列表 \
         */

typedef signed char            int8_t;   /**< 有符号8位整数      */
typedef unsigned char          uint8_t;  /**< 无符号8位整数      */
typedef short                  int16_t;  /**< 有符号16位整数     */
typedef unsigned short         uint16_t; /**< 无符号16位整数     */
typedef int                    int32_t;  /**< 有符号32位整数     */
typedef unsigned int           uint32_t; /**< 无符号32位整数     */
#ifndef __linux__
typedef long long int          int64_t;  /**< 有符号64位整数     */
typedef unsigned long long int uint64_t; /**< 无符号64位整数     */
#endif
typedef float                  float_t;  /**< 32位单精度浮点数   */
typedef double                 double_t; /**< 64位双精度浮点数   */
typedef float                  real32_t; /**< 32位单精度浮点数   */
typedef double                 real64_t; /**< 64位双精度浮点数   */

/* @note CRC16 计算矩阵 CCITT 标准 */
static const uint16_t crc16tab[256] = {
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7, 0x8108,
    0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF, 0x1231, 0x0210,
    0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6, 0x9339, 0x8318, 0xB37B,
    0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE, 0x2462, 0x3443, 0x0420, 0x1401,
    0x64E6, 0x74C7, 0x44A4, 0x5485, 0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE,
    0xF5CF, 0xC5AC, 0xD58D, 0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6,
    0x5695, 0x46B4, 0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D,
    0xC7BC, 0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
    0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B, 0x5AF5,
    0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12, 0xDBFD, 0xCBDC,
    0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A, 0x6CA6, 0x7C87, 0x4CE4,
    0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41, 0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD,
    0xAD2A, 0xBD0B, 0x8D68, 0x9D49, 0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13,
    0x2E32, 0x1E51, 0x0E70, 0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A,
    0x9F59, 0x8F78, 0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E,
    0xE16F, 0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E, 0x02B1,
    0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256, 0xB5EA, 0xA5CB,
    0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D, 0x34E2, 0x24C3, 0x14A0,
    0x0481, 0x7466, 0x6447, 0x5424, 0x4405, 0xA7DB, 0xB7FA, 0x8799, 0x97B8,
    0xE75F, 0xF77E, 0xC71D, 0xD73C, 0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657,
    0x7676, 0x4615, 0x5634, 0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9,
    0xB98A, 0xA9AB, 0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882,
    0x28A3, 0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
    0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92, 0xFD2E,
    0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9, 0x7C26, 0x6C07,
    0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1, 0xEF1F, 0xFF3E, 0xCF5D,
    0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8, 0x6E17, 0x7E36, 0x4E55, 0x5E74,
    0x2E93, 0x3EB2, 0x0ED1, 0x1EF0};

/**
 * @param [in]  data  数据包
 * @param [in]  len   数据包长度
 * @param [in]  crc   起始的CRC
 * @return CRC和
 * @note 计算数据包的CRC和,CCITT算法
 */
static uint16_t crc_ccitt(uint8_t *buf, uint32_t len, uint16_t crc) {
    uint32_t i = 0;
    uint16_t _crc = crc;
    for (i = 0; i < len; i++)
        _crc = (_crc << 8) ^ crc16tab[((_crc >> 8) ^ *buf++) & 0x00FF];
    return _crc;
}

/*字节流转换函数*/
static void changeByteEndian(void *pData, unsigned int len) {
    if (len < 2) return;
    uint8_T *p = (uint8_T *)pData;
    for (unsigned int i = 0; i < len / 2; ++i) {
        uint8_T tmp = *(p + i);
        *(p + i) = *(p + len - 1 - i);
        *(p + len - 1 - i) = tmp;
    }
}

static void mdlInitializeSizes(SimStruct *S) {
    int  i = 0;
    char msg[256] = {0};

    /*判断界面Mask的参数数量和Sfunction的参数数量，如果不同报错*/
    ssSetNumSFcnParams(S, NUMBER_OF_ARGS);
    if (ssGetNumSFcnParams(S) != ssGetSFcnParamsCount(S)) {
        sprintf(msg,
                "Wrong number of input arguments passed.\n"
                "%d arguments are expected\n",
                NUMBER_OF_ARGS);
        ssSetErrorStatus(S, msg);
        printf("error at arg amount!\n");
        return;
    }

    /*获取包头个数*/
    int headLen = (int)mxGetPr(PACK_HEAD_LEN)[0];
    if (headLen > MAX_HEAD_LEN) {
        sprintf(msg, "The pkd head length flow 8.");
        ssSetErrorStatus(S, msg);
        return;
    }

    /*获取变量个数*/
    int numVar = (int)mxGetPr(NUM_VAR)[0];

    if (numVar <= 0) {
        sprintf(msg, "The data item amount can't be zero or negative.");
        ssSetErrorStatus(S, msg);
        return;
    }

    /*连续和离散状态变量为0*/
    ssSetNumContStates(S, 0);
    ssSetNumDiscStates(S, 0);

    /*设置输出接口的数量和类型*/
    if (!ssSetNumInputPorts(S, numVar)) return;
    for (int i = 0; i < numVar; ++i) {
        DimsInfo_T dim = {-1, -1, NULL, NULL};
        ssSetInputPortDimensionInfo(S, i, &dim);
        ssSetInputPortDataType(S, i, DYNAMICALLY_TYPED);
        ssSetInputPortDirectFeedThrough(S, i, 1);
        ssSetInputPortRequiredContiguous(S, i, 1);
    }
    if (!ssSetNumOutputPorts(S, 0)) return;

    ssSetNumSampleTimes(S, 1);

    ssSetNumRWork(S, NO_R_WORKS);
    ssSetNumIWork(S, NO_I_WORKS);
    ssSetNumPWork(S, NO_P_WORKS);

    ssSetNumModes(S, 0);
    ssSetNumNonsampledZCs(S, 0);

    ssSetSimStateCompliance(S, DISALLOW_SIM_STATE);

    for (i = 0; i < NUMBER_OF_ARGS; i++) {
        ssSetSFcnParamTunable(S, i, 0); /* None of the parameters are tunable */
    }
    ssSetOptions(S, SS_OPTION_DISALLOW_CONSTANT_SAMPLE_TIME |
                        SS_OPTION_EXCEPTION_FREE_CODE);
}

static void mdlInitializeSampleTimes(SimStruct *S) {
    ssSetSampleTime(S, 0, mxGetPr(SAMPLE_TIME)[0]);
    ssSetOffsetTime(S, 0, 0.0);
}

#define MDL_SET_INPUT_PORT_DIMENSION_INFO
void mdlSetInputPortDimensionInfo(SimStruct *S, int_T port,
                                  const DimsInfo_T *dimsInfo) {
    ssSetInputPortDimensionInfo(S, port, dimsInfo);
}

#define MDL_START
static void mdlStart(SimStruct *S) {
    char               localIpAddress[128] = {0};
    char               ipAddress[128] = {0};
    unsigned short     ipPort = 0;
    struct sockaddr_in updAddr;
    char               msg[256] = {0};
    int32_T            err = 0;

    int32_T headLen = 0;
    int32_T varNum = 0;
    int32_T srcEndian = 1; /*1表示小端，2表示大端*/
    int32_T targetEndian = 1;
    int32_T pkgLen = 0;
    int32_T socketHandle = -1;

    uint8_T headList[8] = {0};

    mxGetString(LOCAL_IP_ADDRESS, localIpAddress, 128);
    mxGetString(IP_ADDRESS, ipAddress, 128);
    ipPort = (int32_T)mxGetPr(IP_PORT)[0];
    headLen = (int32_T)mxGetPr(PACK_HEAD_LEN)[0];
    varNum = (int32_T)mxGetPr(NUM_VAR)[0];
    srcEndian = (int32_T)mxGetPr(SRC_ENDIAN)[0];
    targetEndian = (int32_T)mxGetPr(TARGET_ENDIAN)[0];

    int32_T *dataWidthList = (int32_T *)calloc(varNum, sizeof(int32_T));
    int32_T *dataTypeList = (int32_T *)calloc(varNum, sizeof(int32_T));

    if ((dataWidthList == NULL) || (dataTypeList == NULL)) {
        sprintf(msg, "Error in udprecv: memory allocation failed");
        ssSetErrorStatus(S, msg);
        return;
    }

    /*获取变量类型，没有必要全部取完，只取有效部分*/
    pkgLen = 0;
    for (int i = 0; i < varNum; ++i) {
        int typeLenList[] = {8, 4, 1, 1, 2, 2, 4, 4, 1};
        int dataType = ssGetInputPortDataType(S, i);
        dataTypeList[i] = dataType;
        dataWidthList[i] = ssGetInputPortWidth(S, i) * typeLenList[dataType];
        pkgLen += dataWidthList[i];
    }

    /*处理包头*/
    for (int i = 0; i < headLen; ++i) {
        headList[i] =
            (int32_T)mxGetPr(ssGetSFcnParam(S, HEAD_DATA_OFFSET + i))[0];
    }

    printf("Head len: %d\n", headLen);
    printf("Ip addr: %s, port: %d\n", ipAddress, ipPort);
    printf("Var Num: %d\n", varNum);
    printf("SrcEndian: %d -> TargetEndian: %d\n", srcEndian, targetEndian);
    printf("PkgLen: %d\n", pkgLen);
    for (int i = 0; i < varNum; ++i) {
        printf("Data Item %d Width : %d\n", i, dataWidthList[i]);
    }
    for (int i = 0; i < headLen; ++i) {
        printf("Pkg head %d is : %x\n", i, headList[i]);
    }

#ifdef WIN32
    /*Windows网络特定初始化*/
    /*作为库，虽然重复的初始化不会出现问题，但是可能产生，应用程序初始化的选项和这里不同，会造成问题。*/
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData)) {
        return;
    }
    if (LOBYTE(wsaData.wVersion) != 2 || HIBYTE(wsaData.wVersion) != 2) {
        WSACleanup();
        return;
    }
#endif

    /*打开网络端口，并设置网络为非阻塞模式工作*/
    socketHandle = socket(AF_INET, SOCK_DGRAM, 0);
    if (socketHandle < 0) {
        sprintf(msg, "Error: Can't create UDP socket!");
        ssSetErrorStatus(S, msg);
        return;
    }

    unsigned long iMode = 0;
#ifdef WIN32
    int ret = ioctlsocket(socketHandle, FIONBIO, &iMode);
#elif QNX
    int ret = ioctl(socketHandle, FIONBIO, &iMode);
#elif __linux__
    int ret = ioctl(socketHandle, FIONBIO, &iMode);
#endif
    if (0 > ret) {
        sprintf(msg, "Error: Can't set UDP no block mode!");
        ssSetErrorStatus(S, msg);
        printf(msg);
#ifdef WIN32
        closesocket(socketHandle);
#elif QNX
        close(socketHandle);
#elif __linux__
        close(socketHandle);
#endif
        return;
    }

    int reuse = 1;
    err = setsockopt(socketHandle, SOL_SOCKET, SO_REUSEADDR, (char *)&reuse,
                     sizeof(reuse));
    if (err < 0) {
        sprintf(msg, "UDP SEND Error: Can't reuse UDP socket ADDR!");
        // ssSetErrorStatus(S, msg);
        printf(msg);
#ifdef WIN32
        closesocket(socketHandle);
#elif QNX
        close(socketHandle);
#elif __linux__
        close(socketHandle);
#endif
        return;
    }

#ifndef WIN32
    reuse = 1;
    err = setsockopt(socketHandle, SOL_SOCKET, SO_REUSEPORT, (char *)&reuse,
                     sizeof(reuse));
    if (err < 0) {
        sprintf(msg, "UDP SEND Error: Can't reuse UDP socket PORT!");
        // ssSetErrorStatus(S, msg);
        printf(msg);
#ifdef WIN32
        closesocket(socketHandle);
#elif QNX
        close(socketHandle);
#elif __linux__
        close(socketHandle);
#endif
        return;
    }
#endif

    /*绑定到任意地址，发送的时候需要目标地址*/
    memset(&updAddr, 0, sizeof(updAddr));
    updAddr.sin_family = AF_INET;
    updAddr.sin_port = htons(ipPort);
    /*updAddr.sin_addr.s_addr = htonl(INADDR_ANY);*/
    updAddr.sin_addr.s_addr = inet_addr(localIpAddress);

    if (bind(socketHandle, (struct sockaddr *)&updAddr,
             sizeof(struct sockaddr_in)) < 0) {
        sprintf(msg,
                "UDP SEND Error: Can't bind UDP socket to local interface!");
        // ssSetErrorStatus(S, msg);
        printf(msg);
#ifdef WIN32
        closesocket(socketHandle);
#elif QNX
        close(socketHandle);
#elif __linux__
        close(socketHandle);
#endif
        return;
    }

    /*申请多个整数空间
     * 1: 包头长度
     * 2: 变量个数
     * 3: 包长度
     * 4: 源内存排列模式
     * 5: 目标内存排列模式
     * 6: 网络接口句柄
     */
    ssSetIWorkValue(S, 0, headLen);
    ssSetIWorkValue(S, 1, varNum);
    ssSetIWorkValue(S, 2, pkgLen);
    ssSetIWorkValue(S, 3, srcEndian);
    ssSetIWorkValue(S, 4, targetEndian);
    ssSetIWorkValue(S, 5, socketHandle);

    /*帧数据缓冲区，包含包头的信息的*/
    uint8_T *bufRawData =
        (uint8_T *)calloc(pkgLen + headLen + 2, sizeof(uint8_T));
    if (bufRawData == NULL) {
        sprintf(msg, "Error in udprecv: memory allocation failed");
        ssSetErrorStatus(S, msg);
        return;
    }

    memset(bufRawData, 0, (pkgLen + headLen + 2) * sizeof(uint8_T));
    memcpy(bufRawData, headList, headLen);

    struct sockaddr_in *toAddr =
        (struct sockaddr_in *)calloc(1, sizeof(struct sockaddr_in));
    toAddr->sin_family = AF_INET;
    toAddr->sin_port = htons(ipPort);
    toAddr->sin_addr.s_addr = inet_addr(ipAddress);

    if (0 == strcmp(ipAddress, "255.255.255.255")) {
        // Broadcast Packet max 512Byte;
        toAddr->sin_addr.s_addr = INADDR_BROADCAST;
        int x = 1;
        err = setsockopt(socketHandle, SOL_SOCKET, SO_BROADCAST, (char *)&x,
                         sizeof(int));
        if (err < 0) {
            sprintf(msg, "Error in udpsend: udp broadcast set error!");
            ssSetErrorStatus(S, msg);
            printf(msg);
#ifdef WIN32
            closesocket(socketHandle);
#elif QNX
            close(socketHandle);
#elif __linux__
        close(socketHandle);
#endif
            return;
        }
    }

    /*申请指针空间
     * 1: 数据长度列表
     * 2: 数据区缓冲区
     * 3: 发送目标地址
     */
    ssSetPWorkValue(S, 0, (void *)dataWidthList);
    ssSetPWorkValue(S, 1, (void *)bufRawData);
    ssSetPWorkValue(S, 2, (void *)toAddr);
    ssSetPWorkValue(S, 3, (void *)dataTypeList);
}

static void mdlOutputs(SimStruct *S, int_T tid) {
    int32_T headLen = ssGetIWorkValue(S, 0);
    int32_T varNum = ssGetIWorkValue(S, 1);
    int32_T pkgLen = ssGetIWorkValue(S, 2);
    int32_T srcEndian = ssGetIWorkValue(S, 3); /*1表示小端，2表示大端*/
    int32_T targetEndian = ssGetIWorkValue(S, 4);
    int32_T socketHandle = ssGetIWorkValue(S, 5);

    int32_T            *dataWidthList = (int32_T *)ssGetPWorkValue(S, 0);
    uint8_T            *bufRawData = (uint8_T *)ssGetPWorkValue(S, 1);
    struct sockaddr_in *toAddr = (struct sockaddr_in *)ssGetPWorkValue(S, 2);
    int32_T            *dataTypeList = (int32_T *)ssGetPWorkValue(S, 3);

    int offset = headLen;
    for (int i = 0; i < varNum; ++i) {
        const void *p = ssGetInputPortSignal(S, i);
        int         dataWidth = dataWidthList[i];
        memcpy(bufRawData + offset, p, dataWidth);

        static int typeLenList[] = {8, 4, 1, 1, 2, 2, 4, 4, 1};
        int        itemLen = typeLenList[dataTypeList[i]];

        if (srcEndian != targetEndian) {
            /*大小端内存转换*/
            for (int j = 0; j < dataWidth / itemLen; j++) {
                changeByteEndian(bufRawData + offset + j * itemLen, itemLen);
            }
        }
        offset += dataWidth;
    }

    /* cal crc */
    uint16_t crc = crc_ccitt(bufRawData, offset, 0);
    if (srcEndian != targetEndian) {
        changeByteEndian(&crc, 2);
    }
    memcpy(bufRawData + offset, &crc, 2);

    int ret = sendto(socketHandle, (char *)bufRawData, pkgLen + headLen + 2, 0,
                     (struct sockaddr *)toAddr, sizeof(struct sockaddr));

    if (ret < 0) {
        printf("SocketHandle %d, Send error: %d\n", socketHandle, ret);
    }
}

static void mdlTerminate(SimStruct *S) {
    int32_T             socketHandle = ssGetIWorkValue(S, 5);
    int32_T            *dataWidthList = (int32_T *)ssGetPWorkValue(S, 0);
    uint8_T            *bufRawData = (uint8_T *)ssGetPWorkValue(S, 1);
    struct sockaddr_in *toAddr = (struct sockaddr_in *)ssGetPWorkValue(S, 2);
    int32_T            *dataTypeList = (int32_T *)ssGetPWorkValue(S, 3);

    free(dataWidthList);
    free(bufRawData);
    free(toAddr);
    free(dataTypeList);

#ifdef WIN32
    closesocket(socketHandle);
#elif QNX
    close(socketHandle);
#elif __linux__
    close(socketHandle);
#endif
}

#ifdef MATLAB_MEX_FILE /* Is this file being compiled as a MEX-file? */
#include "simulink.c"  /* Mex glue */
#else
#include "cg_sfun.h" /* Code generation glue */
#endif
