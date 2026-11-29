/* 模型实时运行辅助模块 */

#define S_FUNCTION_LEVEL 2
#undef S_FUNCTION_NAME
#define S_FUNCTION_NAME realtimerun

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
#include <sys/time.h>        //gettimeofday()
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
#include <sys/time.h>        //gettimeofday()
#endif
#endif

#ifdef WIN32
#include <windows.h>
#elif _POSIX_C_SOURCE >= 199309L
#include <time.h>   // for nanosleep
#else
#include <unistd.h> // for usleep
#endif


#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "simstruc.h"

#ifdef MATLAB_MEX_FILE
#include "mex.h"
#endif

/* Input Arguments */
#define NUMBER_OF_ARGS (1)
#define MODEL_TS ssGetSFcnParam(S, 0) /* 模型运行周期 */

#define NO_I_WORKS (0) /* 申请整数空间 */
#define NO_R_WORKS (2) /* 申请实数空间 */
#define NO_P_WORKS (0) /* 申请指针空间 */

// reference:
// https://www.codenong.com/1157209/
void sleep_ms(int milliseconds) // cross-platform sleep function
{
#ifdef WIN32
    Sleep(milliseconds);
#elif _POSIX_C_SOURCE >= 199309L
    struct timespec ts;
    ts.tv_sec = milliseconds / 1000;
    ts.tv_nsec = (milliseconds % 1000) * 1000000;
    nanosleep(&ts, NULL);
#else
    usleep(milliseconds * 1000);
#endif
}

class H_Time {
   private:
#ifndef __linux__
    LARGE_INTEGER cpuFreq;      // CPU频率
    LARGE_INTEGER createTime;   // 对象建立时间
#else
    struct timeval tpstart;  // start timestamp
#endif
    bool          is_init;      // 是否初始化

   public:
    H_Time(void) { init_time(); }

    ~H_Time(void){};

    // 拷贝构造函数,赋值操作函数缺省

    const double getElapseTime() const   // 返回时间为ms
    {
#ifndef __linux__
        LARGE_INTEGER nowTime;   // 现在的时间

        if (QueryPerformanceCounter(&nowTime)) {
            return static_cast<double>(nowTime.QuadPart - createTime.QuadPart) /
                   cpuFreq.QuadPart * 1000;   // 从创建到调用这个函数的时间
        } else {
            return -1;   // 没有高精度性能计数器,返回-1
        }
#else
        struct timeval tnow;
        int ret = gettimeofday(&tnow,NULL);
        if (ret == 0) {
            double et = 1000.0 * (tnow.tv_sec-tpstart.tv_sec)+(tnow.tv_usec-tpstart.tv_usec) / 1000.0;
            return et;
        } else {
            return -1;
        }
        
#endif
    }

    void init_time()   // 初始化计时对象
    {
#ifndef __linux__
        if (QueryPerformanceFrequency(&cpuFreq) &&
            QueryPerformanceCounter(&createTime)) {
            is_init = true;
        } else {
            is_init = false;
            cpuFreq.QuadPart = 0;
            createTime.QuadPart = 0;
        }
#else
        int ret = gettimeofday(&tpstart,NULL);
        if (ret == 0) {
            is_init = true;
        } else {
            is_init = false;
        }
#endif
    }

    const bool isInit() const   // 查询是否初始化成功
    {
        return is_init;
    }
};

static H_Time htime;

//////////////////////////////////////////////////////////////////////////////////////////////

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
    double ts = mxGetPr(MODEL_TS)[0];
    if (ts <= 0) {
        sprintf(msg, "The model ts <= zero.");
        ssSetErrorStatus(S, msg);
        return;
    }

    /*连续和离散状态变量为0*/
    ssSetNumContStates(S, 0);
    ssSetNumDiscStates(S, 0);

    /*设置输出接口的数量和类型*/
    if (!ssSetNumInputPorts(S, 0)) return;

    ssSetNumSampleTimes(S, 1);

    ssSetNumRWork(S, NO_R_WORKS);
    ssSetNumIWork(S, NO_I_WORKS);
    ssSetNumPWork(S, NO_P_WORKS);

    ssSetNumModes(S, 0);
    ssSetNumNonsampledZCs(S, 0);

    ssSetSimStateCompliance(S, DISALLOW_SIM_STATE);

    ssSetOptions(S, SS_OPTION_DISALLOW_CONSTANT_SAMPLE_TIME |
                        SS_OPTION_EXCEPTION_FREE_CODE);
}

static void mdlInitializeSampleTimes(SimStruct *S) {
    ssSetSampleTime(S, 0, -1);
    ssSetOffsetTime(S, 0, 0.0);
}

// #define MDL_SET_INPUT_PORT_DIMENSION_INFO
// void mdlSetInputPortDimensionInfo(SimStruct *S, int_T port,
//                                   const DimsInfo_T *dimsInfo) {
//     ssSetInputPortDimensionInfo(S, port, dimsInfo);
// }

#define MDL_START
static void mdlStart(SimStruct *S) {
    char msg[256] = {0};

    /*获取包头个数*/
    double ts = mxGetPr(MODEL_TS)[0];
    if (ts <= 0) {
        sprintf(msg, "The model ts <= zero.");
        ssSetErrorStatus(S, msg);
        return;
    }

    htime.init_time();

    /*申请实数空间 */
    ssSetRWorkValue(S, 0, ts);

    double lasttime = -1;
    ssSetRWorkValue(S, 1, lasttime);
}

static void mdlOutputs(SimStruct *S, int_T tid) {
    double ts = ssGetRWorkValue(S, 0);
    double lasttime = ssGetRWorkValue(S, 1);

    double now = htime.getElapseTime() / 1000;

    if (lasttime < 0) {
        lasttime = now; /* 记录初值 */
        ssSetRWorkValue(S, 1, lasttime);
        return;
    }

    double waittime = lasttime + ts;
    while (true) {
        double now = htime.getElapseTime() / 1000;
        if (now > waittime) {
            // printf("ts %f, lasttime %f, waitime %f, now %f\n", ts, lasttime,
            // waittime, now);
            lasttime = waittime;
            ssSetRWorkValue(S, 1, lasttime);
            return;
        }
#ifndef __linux__
        Sleep(1);
#else
        sleep_ms(1);
#endif
    }
}

static void mdlTerminate(SimStruct *S) {}

#ifdef MATLAB_MEX_FILE /* Is this file being compiled as a MEX-file? */
#include "simulink.c"  /* Mex glue */
#else
#include "cg_sfun.h" /* Code generation glue */
#endif
