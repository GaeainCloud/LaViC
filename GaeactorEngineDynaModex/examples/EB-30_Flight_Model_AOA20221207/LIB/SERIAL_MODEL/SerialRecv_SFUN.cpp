/* 流式串口接收 */

#define S_FUNCTION_LEVEL    2
#define S_FUNCTION_NAME     SerialRecv_SFUN

#include <Windows.h>
#include <stddef.h>
#include <stdlib.h>
#include <simstruc.h>
#include <math.h>
#include <sstream>
#include "CrossPlatformCriticalSection.h"
#include "SerialManager.h"

#ifdef MATLAB_MEX_FILE
#include "mex.h"
#endif

using namespace std;
static CCrossPlatformCriticalSection criticalSection;




/*=========================================================================*
* Number of S-function Parameters and macros to access from the SimStruct *
*=========================================================================*/
#define NUM_PARAMS                  (10)
#define PORT_ARG                    ssGetSFcnParam(S,0)
#define BAUDRATE_ARG                ssGetSFcnParam(S,1)
#define DATABIT_ARG                 ssGetSFcnParam(S,2)
#define STOPBIT_ARG                 ssGetSFcnParam(S,3)
#define PARITY_ARG                  ssGetSFcnParam(S,4)
#define SAMPLE_TIME_ARG             ssGetSFcnParam(S,5)
#define PKG_LENGTH_ARG              ssGetSFcnParam(S,6)
#define PKG_HEAD_ARG                ssGetSFcnParam(S,7)
#define CHECK_MODE_ARG              ssGetSFcnParam(S,8)
#define SAMPLE_TIME_OFFSET_ARG      ssGetSFcnParam(S,9)

/*==================================================*
* Macros to access the S-function parameter values *
*==================================================*/
#define PORT                       ((uint_T) mxGetPr(PORT_ARG)[0])
#define BAUDRATE                   ((uint_T) mxGetPr(BAUDRATE_ARG)[0])	
#define DATABIT                    ((uint_T) mxGetPr(DATABIT_ARG)[0])
#define STOPBIT                    ((uint_T) mxGetPr(STOPBIT_ARG)[0])
#define PARITY                     ((uint_T) mxGetPr(PARITY_ARG)[0])	
#define CHECK_MODE                 ((uint_T) mxGetPr(CHECK_MODE_ARG)[0]-1)
#define PKG_LENGTH                 ((uint_T) mxGetPr(PKG_LENGTH_ARG)[0])
#define SAMPLE_TIME                ((real_T) mxGetPr(SAMPLE_TIME_ARG)[0])
#define SAMPLE_TIME_OFFSET         ((real_T) mxGetPr(SAMPLE_TIME_OFFSET_ARG)[0])

/*======================*
*用户宏定义
*======================*/

#define NO_I_WORKS              (8)     /* 串口号、 帧长、包头长、当前解包位置、上一次校验和状态、刷新计数、烂数据计数、上次记录使能状态*/
#define NO_R_WORKS              (0)
#define NO_P_WORKS              (5)     /* 帧缓冲区、 原始数据缓冲区、 包头缓冲区、上一拍数据、记录文件句柄  */

/* 静态可重入CRC16位校验 */
static uint16_T serial_crc16(uint8_T *ptr,  uint8_T len) {
	uint16_T crc;
	uint8_T  da;
	uint16_T crc_ta[256]= {  
		0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5, 0x60c6, 0x70e7,
		0x8108, 0x9129, 0xa14a, 0xb16b, 0xc18c, 0xd1ad, 0xe1ce, 0xf1ef,
		0x1231, 0x0210, 0x3273, 0x2252, 0x52b5, 0x4294, 0x72f7, 0x62d6,
		0x9339, 0x8318, 0xb37b, 0xa35a, 0xd3bd, 0xc39c, 0xf3ff, 0xe3de,
		0x2462, 0x3443, 0x0420, 0x1401, 0x64e6, 0x74c7, 0x44a4, 0x5485,
		0xa56a, 0xb54b, 0x8528, 0x9509, 0xe5ee, 0xf5cf, 0xc5ac, 0xd58d,
		0x3653, 0x2672, 0x1611, 0x0630, 0x76d7, 0x66f6, 0x5695, 0x46b4,
		0xb75b, 0xa77a, 0x9719, 0x8738, 0xf7df, 0xe7fe, 0xd79d, 0xc7bc,
		0x48c4, 0x58e5, 0x6886, 0x78a7, 0x0840, 0x1861, 0x2802, 0x3823,
		0xc9cc, 0xd9ed, 0xe98e, 0xf9af, 0x8948, 0x9969, 0xa90a, 0xb92b,
		0x5af5, 0x4ad4, 0x7ab7, 0x6a96, 0x1a71, 0x0a50, 0x3a33, 0x2a12,
		0xdbfd, 0xcbdc, 0xfbbf, 0xeb9e, 0x9b79, 0x8b58, 0xbb3b, 0xab1a,
		0x6ca6, 0x7c87, 0x4ce4, 0x5cc5, 0x2c22, 0x3c03, 0x0c60, 0x1c41,
		0xedae, 0xfd8f, 0xcdec, 0xddcd, 0xad2a, 0xbd0b, 0x8d68, 0x9d49,
		0x7e97, 0x6eb6, 0x5ed5, 0x4ef4, 0x3e13, 0x2e32, 0x1e51, 0x0e70,
		0xff9f, 0xefbe, 0xdfdd, 0xcffc, 0xbf1b, 0xaf3a, 0x9f59, 0x8f78,
		0x9188, 0x81a9, 0xb1ca, 0xa1eb, 0xd10c, 0xc12d, 0xf14e, 0xe16f,
		0x1080, 0x00a1, 0x30c2, 0x20e3, 0x5004, 0x4025, 0x7046, 0x6067,
		0x83b9, 0x9398, 0xa3fb, 0xb3da, 0xc33d, 0xd31c, 0xe37f, 0xf35e,
		0x02b1, 0x1290, 0x22f3, 0x32d2, 0x4235, 0x5214, 0x6277, 0x7256,
		0xb5ea, 0xa5cb, 0x95a8, 0x8589, 0xf56e, 0xe54f, 0xd52c, 0xc50d,
		0x34e2, 0x24c3, 0x14a0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
		0xa7db, 0xb7fa, 0x8799, 0x97b8, 0xe75f, 0xf77e, 0xc71d, 0xd73c,
		0x26d3, 0x36f2, 0x0691, 0x16b0, 0x6657, 0x7676, 0x4615, 0x5634,
		0xd94c, 0xc96d, 0xf90e, 0xe92f, 0x99c8, 0x89e9, 0xb98a, 0xa9ab,
		0x5844, 0x4865, 0x7806, 0x6827, 0x18c0, 0x08e1, 0x3882, 0x28a3,
		0xcb7d, 0xdb5c, 0xeb3f, 0xfb1e, 0x8bf9, 0x9bd8, 0xabbb, 0xbb9a,
		0x4a75, 0x5a54, 0x6a37, 0x7a16, 0x0af1, 0x1ad0, 0x2ab3, 0x3a92,
		0xfd2e, 0xed0f, 0xdd6c, 0xcd4d, 0xbdaa, 0xad8b, 0x9de8, 0x8dc9,
		0x7c26, 0x6c07, 0x5c64, 0x4c45, 0x3ca2, 0x2c83, 0x1ce0, 0x0cc1,
		0xef1f, 0xff3e, 0xcf5d, 0xdf7c, 0xaf9b, 0xbfba, 0x8fd9, 0x9ff8,
		0x6e17, 0x7e36, 0x4e55, 0x5e74, 0x2e93, 0x3eb2, 0x0ed1, 0x1ef0
	};

	crc=0;
	while(len--!=0)
	{
		da=(uint8_T) (crc/256);    
		crc<<=8;             
		crc^=crc_ta[da^*ptr];  
		ptr++;
	}
	return(crc);
}

/************************************************************************************************/
/* 参数检查宏，定义则检查输入参数 */
#define MDL_CHECK_PARAMETERS  

/* 参数检查*/
static void mdlCheckParameters(SimStruct *S)
{
#if defined(MDL_CHECK_PARAMETERS) && defined(MATLAB_MEX_FILE)

    char msg[256];
    int_T  noBytes=0;
    boolean_T allParamsOK = 1;

    memset(msg,0,256);

    /*
    * 帧头
    */
    if (!mxIsChar(PKG_HEAD_ARG)) 
    {
        sprintf(msg, "Frame head must be a string.\n");
        allParamsOK = 0;
        goto EXIT_POINT;
    }

    /*
    * 包长
    */    
    if ((mxGetNumberOfElements(PKG_LENGTH_ARG) != 1) || ( PKG_LENGTH_ARG <= 0 ))
    {
        sprintf(msg, "Frame length must be a positive scalar.\n");
        allParamsOK = 0;
        goto EXIT_POINT;
    }

    /*
    * Sample Time
    */
    if (mxGetNumberOfElements(SAMPLE_TIME_ARG) != 1) 
    {
        sprintf(msg, "Sample Time must be one dimension.\n");
        allParamsOK = 0;
        goto EXIT_POINT;
    }    

    /*
    * Sample Time Offset
    */
    if (mxGetNumberOfElements(SAMPLE_TIME_OFFSET_ARG) != 1) 
    {
        sprintf(msg, "Sample Time must be one dimension.\n");
        allParamsOK = 0;
        goto EXIT_POINT;
    }  

 /* MDL_CHECK_PARAMETERS */
EXIT_POINT:
    if (!allParamsOK) 
    {
        ssSetErrorStatus(S, msg);
    }
#endif
}

/* Function: mdlInitializeSizes ===============================================
*
*/
static void mdlInitializeSizes(SimStruct *S)
{
    char msg[256];
	uint32_T  i = 0;

	ssSetNumSFcnParams(S, NUM_PARAMS);

	if (ssGetNumSFcnParams(S) == ssGetSFcnParamsCount(S)) {
		if (ssGetErrorStatus(S) != NULL) {
			return;        /* Error reed in mdlCheckParameters */
		}
	} else {
		sprintf(msg, "Wrong number of input arguments passed.\n"
			"%d arguments are expected\n", NUM_PARAMS);
		ssSetErrorStatus(S, msg);      	
		return; /* Parameter mismatch will be reported by Simulink */
	}

	/* None of this s-functions's parameters are tunable during simulation */
	for (i=0; i < NUM_PARAMS; i++) 
	{
		ssSetSFcnParamNotTunable(S, i);
	}

	ssSetNumContStates(S, 0);
	ssSetNumDiscStates(S, 0);

	ssSetNumOutputPorts(S, 6);
	ssSetOutputPortWidth(S, 0, PKG_LENGTH);             //正确数据包
	ssSetOutputPortDataType(S, 0, SS_UINT8);
	ssSetOutputPortWidth(S, 1, 1);                      //数据刷新标志
    ssSetOutputPortDataType(S, 1, SS_UINT8);
    ssSetOutputPortWidth(S, 2, 1);                      //校验和标志
    ssSetOutputPortDataType(S, 2, SS_UINT8);
    ssSetOutputPortWidth(S, 3, 1);                      //收到的数据包计数
    ssSetOutputPortDataType(S, 3, SS_UINT32);
    ssSetOutputPortWidth(S, 4, 1);                      //错误数据包计数
    ssSetOutputPortDataType(S, 4, SS_UINT32);
    ssSetOutputPortWidth(S, 5, 1);                      //记录状态
    ssSetOutputPortDataType(S, 5, SS_UINT8);

    ssSetNumInputPorts(S, 2);
    ssSetInputPortWidth(S, 0, 1);			                    /* 数据计数清零、设置输入端口数据宽度     */
    ssSetInputPortDataType(S, 0, SS_UINT8);			            /* 设置输入数据类型         */
    ssSetInputPortWidth(S, 1, 1);			                    /* 记录原始数据、设置输入端口数据宽度     */
    ssSetInputPortDataType(S, 1, SS_UINT8);			            /* 设置输入数据类型         */

    ssSetInputPortDirectFeedThrough(S, 0, 1);		            /* 设置端口直接馈入状态     */					
    ssSetInputPortRequiredContiguous(S, 0, 1);		            /* 设置输入信号必须连续     */

    ssSetInputPortDirectFeedThrough(S, 1, 1);		            /* 设置端口直接馈入状态     */					
    ssSetInputPortRequiredContiguous(S, 1, 1);		            /* 设置输入信号必须连续     */

	ssSetNumSampleTimes(S, 1);

	ssSetNumRWork(S, NO_R_WORKS);
	ssSetNumIWork(S, NO_I_WORKS);
	ssSetNumPWork(S, NO_P_WORKS);

	ssSetNumModes(S, 0);
	ssSetNumNonsampledZCs(S, 0);

	ssSetOptions(S, SS_OPTION_EXCEPTION_FREE_CODE | SS_OPTION_PLACE_ASAP);
}


/* Function: mdlInitializeSampleTimes =========================================
*
*/
static void mdlInitializeSampleTimes(SimStruct *S)
{
	ssSetSampleTime(S, 0, SAMPLE_TIME);
	ssSetOffsetTime(S, 0, SAMPLE_TIME_OFFSET);
}

/**************************************************************************** 
* Function: mdlStart 
* Abstract:
*    This function is called once at start of model execution. If you
*    have states that should be initialized once, this is the place
*    to do it.
*/
#define MDL_START  /* Change to #undef to remove function */

static void mdlStart(SimStruct *S)
{
	uint_T           serialPort = (uint_T) mxGetPr(PORT_ARG)[0];      
    uint_T           baudRate = (uint_T) mxGetPr(BAUDRATE_ARG)[0];
    int_T           noBytes = PKG_LENGTH;               
	
	int             baud    = 0;                    
	unsigned char   databit = 0;                    
	unsigned char   stopbit = 0;
	unsigned char   parity  = 0;                    
	int             mode    = 0;                    

    char   checkHeadString[1024] = {0};    
    int             checkHeadLen = 0;               
    int32_T         i = 0;                          
    int32_T         g = 0;                          

    uint8_T *       checkHeadBuff   = NULL;           
	uint8_T *       streamBuf       = NULL;                   
    uint8_T *       buffer          = NULL;   
    uint8_T *       oldBuffer       = NULL;   

    char msg[256];

    criticalSection.Lock();

    //帧头缓冲区
	checkHeadLen = (mxGetN(PKG_HEAD_ARG)+2)/5;
    checkHeadBuff = (uint8_T *) malloc(checkHeadLen);
    if (checkHeadBuff == NULL) {
        sprintf(msg, "Error in udpcharsend: memory allocation1 failed");
        ssSetErrorStatus(S, msg);
        criticalSection.Unlock();
        return;
    }
    memset(checkHeadBuff, 0, checkHeadLen);

    /* 读取帧头，由于C语言的缺陷，所以减少了帧头字符串的容错性，简化了代码设计 */
	mxGetString(PKG_HEAD_ARG, checkHeadString, mxGetN(PKG_HEAD_ARG)+1);
	while(i < checkHeadLen) {
		sscanf(&checkHeadString[g],"%x",checkHeadBuff +i);
		g+=5;
		i++;
	} 
	
    //for (int i = 0; i < checkHeadLen; ++i)
    //{
    //    printf("%x ", checkHeadBuff[i]);
    //}
    //printf("\n");
    
	//解包后帧缓冲区
	buffer = (uint8_T *) malloc(noBytes);
    if (buffer == NULL) {
        sprintf(msg, "Error in udpcharsend: memory allocation1 failed");
        ssSetErrorStatus(S, msg);
        criticalSection.Unlock();
        return;
    }
    memset(buffer, 0, noBytes);

    //原始数据缓冲区
	streamBuf = (uint8_T *) malloc(1024);
    if (streamBuf == NULL) {
        sprintf(msg, "Error in udpcharsend: memory allocation2 failed");
        ssSetErrorStatus(S, msg);
        criticalSection.Unlock();
        return;
    }
    memset(streamBuf,0,1024);

    //上一拍数据缓冲区
	oldBuffer = (uint8_T *) malloc(noBytes);
    if (oldBuffer == NULL) {
        sprintf(msg, "Error in udpcharsend: memory allocation2 failed");
        ssSetErrorStatus(S, msg);
        criticalSection.Unlock();
        return;
    }
    memset(oldBuffer,0,noBytes);

     //波特率
 	switch(baudRate)//判断波特率
 	{
 	case 1:
 		//send_bps=600;
 		baud = B600;
 		break;
 	case 2:
 		//send_bps=1200;
 		baud = B1200;
 		break;
 	case 3:
 		//send_bps=2400;
 		baud = B2400;
 		break;
 	case 4:
 		//send_bps=4800;
 		baud = B4800;
 		break;
 	case 5:
 		//send_bps=9600;
 		baud = B9600;
 		break;
 	case 6:
 		//send_bps=19200;
 		baud = B19200;
 		break;
 	case 7:
 		//send_bps=38400;
 		baud = B38400;
 		break; 
 	case 8:
 		//send_bps=57600;
 		baud = B57600;
 		break;  
 	case 9:
 		//send_bps=115200;
 		baud = B115200;
 		break;   
     case 10:
         //send_bps=115200;
         baud = B230400;
         break; 
     case 11:
         //send_bps=115200;
         baud = B460800;
         break; 
     case 12:
         //send_bps=115200;
         baud = B921600;
         break; 
 	}
 
 	switch (DATABIT)       
 	{
 	case 1:
 		databit = BIT_5; break;//5 data bits
 	case 2:
 		databit = BIT_6; break;//6 data bits
 	case 3:
 		databit = BIT_7; break;//7 data bits
 	case 4:
 		databit = BIT_8; break;//8 data bits
 	default:
 		databit = BIT_8;
 		break;
 	}
 
 	if (STOPBIT==2)
 		stopbit = STOP_2;//2 stop bits
 	else
 		stopbit = STOP_1;//1 stop bits
 
 	switch (PARITY)        
 	{
 	case 2:
 		parity = P_EVEN; break;//even         
 	case 3:
 		parity = P_ODD; break;//odd        
 	default:
 	case 1:
 		parity = P_NONE; break;//none
 	}
 
 	mode = databit|stopbit|parity;

    ssSetPWorkValue(S, 0, buffer);
    ssSetPWorkValue(S, 1, streamBuf);
    ssSetPWorkValue(S, 2, checkHeadBuff);
    ssSetPWorkValue(S, 3, oldBuffer);
    ssSetPWorkValue(S, 4, NULL);

    ssSetIWorkValue(S, 0, serialPort);
    ssSetIWorkValue(S, 1, noBytes);
    ssSetIWorkValue(S, 2, checkHeadLen);
    ssSetIWorkValue(S, 3, 0);
    ssSetIWorkValue(S, 4, 0);
    ssSetIWorkValue(S, 5, 0);   //刷新计数
    ssSetIWorkValue(S, 6, 0);   //烂数据计数
    ssSetIWorkValue(S, 7, 0);   //上次记录使能

 	//打开端口
    int ret = SerialOpen(serialPort, baud, mode);
    if (ret == 0)
    {
        printf("Serial com%d open success\n", serialPort);
    }
    else if (ret == -1)
    {
        //printf("Serial send com%d has been opened\n", port);
    }
    else
    {
        printf("Serial com%d open failed\n", serialPort);
    }

    criticalSection.Unlock();
}  

/* Function: mdlOutputs =======================================================
*
*/
static void mdlOutputs(SimStruct *S, int_T tid) {
	
    criticalSection.Lock();

    uint8_T * recvDataBuf  = (uint8_T *) ssGetPWorkValue(S, 0); 
    uint8_T * streamDataBuf= (uint8_T *) ssGetPWorkValue(S, 1); 
    uint8_T * checkHeadBuff= (uint8_T *) ssGetPWorkValue(S, 2);
    uint8_T * oldBuffer    = (uint8_T *) ssGetPWorkValue(S, 3);
    FILE    * fileHandle   = (FILE*)     ssGetPWorkValue(S, 4);

    int_T     port          = ssGetIWorkValue(S, 0);
    int_T     noBytes       = ssGetIWorkValue(S, 1);
    int_T     checkHeadLen  = ssGetIWorkValue(S, 2);
    int_T     recvCurIndex  = ssGetIWorkValue(S, 3);
    uint8_T   oldPkgCrcState= ssGetIWorkValue(S, 4);           /* 上一包数据的校验和状态   */
    uint8_T   lastLogEnable = ssGetIWorkValue(S, 7);           /* 上次记录使能   */

    int_T     checkmode    = CHECK_MODE;

    int_T     i            = 0;
    int_T     g            = 0;
	int       recvCount    = 0;
    uint8_T*  pRefreshFlag = (uint8_T*)ssGetOutputPortSignal(S,1);   /* 刷新 */
    uint8_T*  pCheckSum    = (uint8_T*)ssGetOutputPortSignal(S,2);   /* 校验 */
    uint32_T* pRefreshCount= (uint32_T*)ssGetOutputPortSignal(S,3);  /* 刷新计数 */
    uint32_T* pErrCount    = (uint32_T*)ssGetOutputPortSignal(S,4);  /* 烂数据计数 */
    uint8_T*  pLogStatus   = (uint8_T*)ssGetOutputPortSignal(S,5);   /* 数据记录状态 */

    uint8_T*  pResetCount = (uint8_T*)ssGetInputPortSignal(S, 0);     /* 计数清零 */
    uint8_T*  pLogEnable  = (uint8_T*)ssGetInputPortSignal(S, 1);     /* 记录使能 */

    if (*pResetCount == 1)
    {
        ssSetIWorkValue(S, 5, 0);
        ssSetIWorkValue(S, 6, 0);
    }

    *pLogStatus = 0;

    if (NULL == recvDataBuf || NULL == streamDataBuf || NULL == checkHeadBuff || NULL == oldBuffer)
    {
        criticalSection.Unlock();
        return;
    }


    /* 接收数据 */
	recvCount = SerialRead(port, streamDataBuf, 1024);
     
	if (recvCount <= 0) {
        //printf("Recv the Com%d data error.\n", port);
        pRefreshFlag[0] = 0;
        pCheckSum[0] = oldPkgCrcState;
        criticalSection.Unlock();
		return;
	}

    //开始记录原始数据
    if (*pLogEnable == 1 && lastLogEnable == 0)
    {
        SYSTEMTIME systime;
        GetLocalTime(&systime);
        ostringstream tempRecordFileName;
        tempRecordFileName<<"Com"<<port<<","<<systime.wYear<<"-"<<systime.wMonth<<"-"<<systime.wDay<<","<<systime.wHour<<"."<<systime.wMinute<<"."<<systime.wSecond<<".rawdata";

        fileHandle = fopen(tempRecordFileName.str().c_str(), "wb");
        if (NULL == fileHandle)
        {
            printf("open record file%s failed!\n", tempRecordFileName.str().c_str());
            *pLogStatus = 0;
        }
        else
        {
            printf("Com%d Log Start\n", port);
            *pLogStatus = 1;
        }           
        ssSetPWorkValue(S, 4, fileHandle);

    }

    if (*pLogEnable == 1)
    {
        if (fileHandle != NULL)
        {
            fwrite((char*)streamDataBuf, sizeof(char), recvCount, fileHandle);
            *pLogStatus = 1;
        }
        else
        {
            *pLogStatus = 0;
        }
    }

    //停止记录原始数据
    if (*pLogEnable == 0 && lastLogEnable == 1)
    {
        fclose(fileHandle);
        fileHandle = NULL;
        ssSetPWorkValue(S, 4, fileHandle);
        printf("Com%d Log End\n", port);
        *pLogStatus = 0;
    }

    ssSetIWorkValue(S, 7, *pLogEnable);          


    for (i = 0; i < recvCount; ++i) {
        if ((recvCurIndex >= 0) && (recvCurIndex < checkHeadLen)) 
        {
            if (streamDataBuf[i] == checkHeadBuff[recvCurIndex])
            {
                recvDataBuf[recvCurIndex++] = streamDataBuf[i];
            }
            else
            {
                recvCurIndex = 0;
            }
            continue;
        }

        if ((recvCurIndex >= checkHeadLen) && (recvCurIndex < noBytes))
        {
            recvDataBuf[recvCurIndex++] = streamDataBuf[i];
        }

        if (recvCurIndex == noBytes)
        {
//                 if (port == 24)
//     {  
//              printf("get a pack ,port = %d, read data len = %d data = ", port, noBytes);
//              for (int i = 0; i < noBytes; ++i)
//              {
//                  printf("%d ", recvDataBuf[i]);
//              }
//              printf("\n");
//     }  
            /* 收到一包数据，进行校验，然后输出 */
            //校验检查
            switch (checkmode) {
            case 1://256补码
                {
                    uint8_T checksum=0;
                    for(g=0; g<noBytes-1; g++) {
                        checksum += recvDataBuf[g]&0xff;
                    }
                    checksum =~ checksum+1;

                    if( checksum == recvDataBuf[noBytes-1]) {
                        //校验正确
                        memcpy(oldBuffer, recvDataBuf, noBytes);
                        pCheckSum[0] = 1;
                        ssSetIWorkValue(S, 4, 1);
                    }
                    else
                    {
                        pCheckSum[0] = 0;
                        ssSetIWorkValue(S, 4, 0);
                        int errCount = ssGetIWorkValue(S, 6);
                        ++errCount;
                        *pErrCount = errCount;
                        ssSetIWorkValue(S, 6, errCount);              
                    }

                    break;
                }
            case 2://mod256
                {
                    uint8_T checksum=0;
                    for(i=0;i<noBytes-1;i++) {
                        checksum += recvDataBuf[i]&0xff;  
                    } 

                    if( checksum == recvDataBuf[noBytes-1]) {
                        //校验正确
                        memcpy(oldBuffer, recvDataBuf, noBytes);
                        pCheckSum[0] = 1;
                        ssSetIWorkValue(S, 4, 1);
                    }
                    else
                    {
                        pCheckSum[0] = 0;
                        ssSetIWorkValue(S, 4, 0);
                        int errCount = ssGetIWorkValue(S, 6);
                        ++errCount;
                        *pErrCount = errCount;
                        ssSetIWorkValue(S, 6, errCount);
                     
                    }

                    break;
                }
            case 3://二进制16
                {
                    uint16_T checksum=0;

                    for(i=0;i<noBytes-2;i++) {
                        checksum += recvDataBuf[i]&0xffff;
                    }   

                    if( checksum == (recvDataBuf[noBytes-2]+recvDataBuf[noBytes-1]*256)) {
                        //校验正确
                        memcpy(oldBuffer, recvDataBuf, noBytes);
                        pCheckSum[0] = 1;
                        ssSetIWorkValue(S, 4, 1);
                    }
                    else
                    {
                        pCheckSum[0] = 0;
                        ssSetIWorkValue(S, 4, 0);
                        int errCount = ssGetIWorkValue(S, 6);
                        ++errCount;
                        *pErrCount = errCount;
                        ssSetIWorkValue(S, 6, errCount);
                    }

                    break;
                }
            case 4://crc16
                {
                    uint16_T checksum=0;
                    uint8_T len = 0;

                    checksum = serial_crc16(recvDataBuf, noBytes-2);
                    if( checksum == recvDataBuf[noBytes-2]+recvDataBuf[noBytes-1]*256) {
                        //校验正确
                        memcpy(oldBuffer, recvDataBuf, noBytes);
                        pCheckSum[0] = 1;
                        ssSetIWorkValue(S, 4, 1);
                    }
                    else
                    {
                        pCheckSum[0] = 0;
                        ssSetIWorkValue(S, 4, 0);
                        int errCount = ssGetIWorkValue(S, 6);
                        ++errCount;
                        *pErrCount = errCount;
                        ssSetIWorkValue(S, 6, errCount);
                    }

                    break;
                }
            case 0:
            default:
                {
                    memcpy(oldBuffer, recvDataBuf, noBytes);
                    pCheckSum[0] = 1;
                    ssSetIWorkValue(S, 4, 1);
                    break;
                }
            }


            pRefreshFlag[0] = 1;
            int refreshCount = ssGetIWorkValue(S, 5);
            ++refreshCount;
            ssSetIWorkValue(S, 5, refreshCount);
            *pRefreshCount = refreshCount;
            memcpy(ssGetOutputPortSignal(S, 0), oldBuffer, noBytes);
            recvCurIndex = 0;
        }
    }

    
    //保存当前的解包偏移量
    ssSetIWorkValue(S, 3, recvCurIndex);

    criticalSection.Unlock();
}

/*******************************************************************************
* Function: mdlTerminate 
*
*/
static void mdlTerminate(SimStruct *S)
{
    criticalSection.Lock();
    uint8_T * recvDataBuf  = (uint8_T *) ssGetPWorkValue(S, 0); 
    uint8_T * streamDataBuf= (uint8_T *) ssGetPWorkValue(S, 1); 
    uint8_T * checkHeadBuff= (uint8_T *) ssGetPWorkValue(S, 2);
    uint8_T * oldBuffer    = (uint8_T *) ssGetPWorkValue(S, 3);

    int_T     port         = ssGetIWorkValue(S, 0);
   
    
    int ret = SerialClose(port);
    if (0 == ret)
    {
        printf("Serial com%d closed success!\n", port);
    }
    else if (-3 == ret || -1 == ret)
    {
        printf("Serial com%d closed failed!\n", port);
    }


    if (recvDataBuf != NULL) 
    {
        free(recvDataBuf);
        recvDataBuf = NULL;
        ssSetPWorkValue(S, 0, recvDataBuf);
    }

    if (streamDataBuf != NULL) 
    {
        free(streamDataBuf);
        streamDataBuf = NULL;
        ssSetPWorkValue(S, 1, streamDataBuf);
    }

    if (checkHeadBuff != NULL) 
	{
		free(checkHeadBuff);
        checkHeadBuff = NULL;
        ssSetPWorkValue(S, 2, checkHeadBuff);
	}

	if (oldBuffer != NULL)
	{
		free(oldBuffer);
        oldBuffer = NULL;
        ssSetPWorkValue(S, 3, oldBuffer);
	}

    criticalSection.Unlock();

}

/*=============================*
* Required S-function trailer *
*=============================*/

#ifdef  MATLAB_MEX_FILE    /* Is this file being compiled as a MEX-file? */
#include "simulink.c"      /* MEX-file interface mechanism */
#else
#include "cg_sfun.h"       /* Code generation registration function */
#endif

