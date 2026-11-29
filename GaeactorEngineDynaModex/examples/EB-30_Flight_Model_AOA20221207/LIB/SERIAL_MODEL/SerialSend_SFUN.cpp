/* 串口发送 */


#define S_FUNCTION_LEVEL    2
#define S_FUNCTION_NAME     SerialSend_SFUN

/*通用头文件*/
#include <stddef.h>
#include <stdlib.h>
#include <math.h>
#include <tmwtypes.h>
#include <simstruc.h>
#include "CrossPlatformCriticalSection.h"
#include "SerialManager.h"

#ifdef  MATLAB_MEX_FILE
#include "mex.h"	
#endif



static CCrossPlatformCriticalSection criticalSection;

/*=========================================================================*
* Number of S-function Parameters and macros to access from the SimStruct *
*=========================================================================*/
#define NUM_PARAMS                  (7)
#define COM_PORT_ARG                ssGetSFcnParam(S,0)                     /* 串口号           */
#define BAUDRATE_ARG                ssGetSFcnParam(S,1)                     /* 波特率           */
#define DATABIT_ARG                 ssGetSFcnParam(S,2)                     /* 数据位           */
#define STOPBIT_ARG                 ssGetSFcnParam(S,3)                     /* 停止位           */
#define PARITY_ARG                  ssGetSFcnParam(S,4)                     /* 校验             */
#define SAMPLE_TIME_ARG             ssGetSFcnParam(S,5)                     /* 采样时间         */
#define SAMPLE_TIME_OFFSET_ARG      ssGetSFcnParam(S,6)                     /* 采样时间偏移     */

/*==================================================*
* Macros to access the S-function parameter values *
*==================================================*/
#define COM_PORT                   ((uint_T) mxGetPr(COM_PORT_ARG)[0])
#define BAUDRATE                   ((uint_T) mxGetPr(BAUDRATE_ARG)[0])	
#define DATABIT                    ((uint_T) mxGetPr(DATABIT_ARG)[0])
#define STOPBIT                    ((uint_T) mxGetPr(STOPBIT_ARG)[0])
#define PARITY                     ((uint_T) mxGetPr(PARITY_ARG)[0])	
#define SAMPLE_TIME                ((real_T) mxGetPr(SAMPLE_TIME_ARG)[0])	
#define SAMPLE_TIME_OFFSET         ((real_T) mxGetPr(SAMPLE_TIME_OFFSET_ARG)[0])	

/*======================*
*用户宏定义*
*======================*/
#define NO_I_WORKS                  (2)
#define NO_R_WORKS                  (0)
#define NO_P_WORKS                  (1)

/*====================*
* S-function methods *
*====================*/
#define MDL_CHECK_PARAMETERS   /* Change to #undef to remove function */
/* Function: mdlCheckParameters ===============================================
*
*/
static void mdlCheckParameters(SimStruct *S)
{
    #if defined(MDL_CHECK_PARAMETERS) && defined(MATLAB_MEX_FILE)
    char msg[256];
	boolean_T allParamsOK = 1;


	/*
	* Sample Time
	*/
	if (mxGetNumberOfElements(SAMPLE_TIME_ARG) != 1) 
	{
        sprintf(msg, "Sample Time must be one dimension.\n");
		allParamsOK = 0;
		ssSetErrorStatus(S, msg);
	}    

	/*
	* Sample Time Offset
	*/
	if ((mxGetNumberOfElements(SAMPLE_TIME_OFFSET_ARG) != 1) || (SAMPLE_TIME_OFFSET<0))
	{
		sprintf(msg, "Sample Time Offset must be a positive scalar.\n");
		allParamsOK = 0;
		ssSetErrorStatus(S, msg);
	}    

#endif /* MDL_CHECK_PARAMETERS */
}

/* Function: mdlInitializeSizes ===============================================
*
*/
static void mdlInitializeSizes(SimStruct *S)
{
    char msg[256];
	ssSetNumSFcnParams(S, NUM_PARAMS);
	if (ssGetNumSFcnParams(S) == ssGetSFcnParamsCount(S)) 
	{
		mdlCheckParameters(S);
		if (ssGetErrorStatus(S) != NULL) 
		{      	
			return;        /* Error reed in mdlCheckParameters */
		}
	} 
	else 
	{
		sprintf(msg, "Wrong number of input arguments passed.\n"
			"%d arguments are expected\n", NUM_PARAMS);
		ssSetErrorStatus(S, msg);      	
		return; /* Parameter mismatch will be reported by Simulink */
	}    

	ssSetNumContStates(S, 0);
	ssSetNumDiscStates(S, 0);

	ssSetNumOutputPorts(S, 0);

	ssSetNumInputPorts(S, 1);
	ssSetInputPortWidth(S, 0, DYNAMICALLY_SIZED);
	ssSetInputPortDataType(S, 0, SS_UINT8);
	ssSetInputPortDirectFeedThrough(S, 0, 1);
	ssSetInputPortRequiredContiguous(S, 0, 1);

	ssSetNumSampleTimes(S, 1);

	ssSetNumRWork(S, NO_R_WORKS);
	ssSetNumIWork(S, NO_I_WORKS);
	ssSetNumPWork(S, NO_P_WORKS);

	ssSetNumModes(S, 0);
	ssSetNumNonsampledZCs(S, 0);

	ssSetOptions(S, SS_OPTION_EXCEPTION_FREE_CODE | SS_OPTION_PLACE_ASAP);

	/*need to be modified*/	
}


/* Function: mdlInitializeSampleTimes =========================================
*
*/
static void mdlInitializeSampleTimes(SimStruct *S)
{
	ssSetSampleTime(S, 0, SAMPLE_TIME);//
	ssSetOffsetTime(S, 0, mxGetPr(SAMPLE_TIME_OFFSET_ARG)[0]);
}

/**************************************************************************** 
* Function: mdlStart 
* Abstract:
*    This function is called once at start of model execution. If you
*    have states that should be initialized once, this is the place
*    to do it.
*/
#define MDL_START  /* Change to #undef to remove function */
#if defined(MDL_START) 
static void mdlStart(SimStruct *S)
{
	int_T port, noBytes ;
    char msg[256];
	void *buffer;
	int baud;
	unsigned char databit = 0;
	unsigned char stopbit = 0;
	unsigned char parity = 0;
	int mode;  
    criticalSection.Lock();

    uint_T baudRate = (uint_T) mxGetPr(BAUDRATE_ARG)[0];

	port = (uint_T) mxGetPr(COM_PORT_ARG)[0]; 
	ssSetIWorkValue(S, 0, port);

	//字节数
	noBytes = ssGetInputPortWidth(S, 0);
	ssSetIWorkValue(S, 1, noBytes);

	//开辟缓冲区
	buffer = malloc(noBytes);
	if (buffer == NULL) 
	{
		sprintf(msg, "Error in udpcharsend: memory allocation failed");
		ssSetErrorStatus(S, msg);
        criticalSection.Unlock();
		return;
	}


	// initialize buffer with zeros
    memset((void *)buffer, 0, noBytes);
	ssSetPWorkValue(S, 0, buffer);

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
 
     if (STOPBIT==2) {
 		stopbit = STOP_2;//2 stop bits
     } else {
 		stopbit = STOP_1;//1 stop bits
     }
 
     switch (PARITY) {
 	case 2:
 		parity = P_EVEN; break;//even         
 	case 3:
 		parity = P_ODD; break;//odd        
     case 1:
 	default:
 		parity = P_NONE; break;//none
 	}
 
 	mode = databit|stopbit|parity;


 	//打开端口
    int ret = SerialOpen(port, baud, mode);
    if (ret == 0)
    {
        printf("Serial com%d open success\n", port);
    }
    else if (ret == -1)
    {
        //printf("Serial com%d has been opened\n", port);
    }
    else
    {
        printf("Serial com%d open failed\n", port);
    }


    criticalSection.Unlock();

}
#endif /*  MDL_START */


/* Function: mdlOutputs =======================================================
*
*/
static void mdlOutputs(SimStruct *S, int_T tid)
{    
    criticalSection.Lock();

	int_T    inputWidth = ssGetInputPortWidth(S,0);
	int_T    com_port   = ssGetIWorkValue(S, 0);
	int_T    noBytes    = ssGetIWorkValue(S, 1);
    void*    buffer     = ssGetPWorkValue(S, 0);
    
    int      ret = 0;

    if (NULL == buffer)
    {
        criticalSection.Unlock();
        return;
    }

	memcpy(buffer, ssGetInputPortSignal(S, 0), noBytes);
   
    
	ret = SerialWrite(com_port, buffer, noBytes);
    //printf("port = %d, send data len = %d ,data = %d \n", com_port, noBytes, *(uint8_T*)buffer);
	
	if (ret < 0) {
        printf("Serial com%d Send out error %d.\n", com_port, ret);
        criticalSection.Unlock();
		return;
    }    
    
    criticalSection.Unlock();
}

/*******************************************************************************
* Function: mdlTerminate 
*
*/
static void mdlTerminate(SimStruct *S)
{
    criticalSection.Lock();

    int_T   com_port = ssGetIWorkValue(S, 0);

    void *  buffer   = ssGetPWorkValue(S, 0);


    int ret = SerialClose(com_port);
    if (0 == ret)
    {
        printf("Serial com%d closed success!\n", com_port);
    }
    else if (-3 == ret || -1 == ret)
    {
        printf("Serial com%d closed failed!\n", com_port);
    }

    if (buffer != NULL) {
        free(buffer);
        buffer = NULL;
        ssSetPWorkValue(S, 0, buffer);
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