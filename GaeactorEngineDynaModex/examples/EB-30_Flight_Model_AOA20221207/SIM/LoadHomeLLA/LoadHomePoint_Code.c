/* $Revision: 1.5 $ $Date: 2012/6/25 $ */
/* simd_mq_cpu.c - inlined S-function for
 *                 CPU logic function.
 *   author: xudy
 */
/* Copyright 1994-2009 The MathWorks, Inc. */
#define         S_FUNCTION_LEVEL        2
#undef          S_FUNCTION_NAME
#define         S_FUNCTION_NAME         LoadHomePoint_Code
#ifndef         MATLAB_MEX_FILE
#define         MATLAB_MEX_FILE
#endif

#include        <stdio.h>
#include        <stddef.h>
#include        <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <sstream>

#include        "simstruc.h"

// #include        "LoadHomePoint_Code_Trans.h"

#ifdef          MATLAB_MEX_FILE
#include        "mex.h"
//#include        "userVarInterface.h"  //控制律仿真，内部变量调参调用
#endif

/* Input Arguments */
#define NUMBER_OF_ARGS          (0)
#define SAMP_TIME_IND           (0)
#define BASE_ADDR_IND           (0)
#define NO_I_WORKS              (0)
#define NO_R_WORKS              (0)
#define NO_P_WORKS              (0)

#ifndef MATLAB_MEX_FILE
/* Since we have a target file for this S-function, declare an error here
 * so that, if for some reason this file is being used (instead of the
 * target file) for code generation, we can trap this problem at compile
 * time. */
#error This_file_can_be_used_only_during_simulation_inside_Simulink
#endif


#define NAME_MAX_SIZE			(25)

static char_T msg[256];

//系统计数
char sim_count = 1;

//控制律内部变量调参用
#ifndef	MATLAB_MEX_FILE
//extern short parm;
#endif

#ifndef _DEFINED_TYPEDEF_FOR_BUS_HOME_INTERFACE_
#define _DEFINED_TYPEDEF_FOR_BUS_HOME_INTERFACE_
typedef struct {
    double homelon[1];
    double homelat[1];
    double homealt[1];
    double homeroll[1];
    double homepitch[1];
    double homeyaw[1];
} BUS_HOME_INTERFACE;
#endif

BUS_HOME_INTERFACE HomeLLA;

extern "C" {
void readFile_init();
void HomeLLA_output(void *valArg);
}

static void readFile_init() {
    using namespace std;
    // 航路文件格式
    double home_lla[6];

    ifstream         ifs;
    string           line;
    int              row, pos, len;
    string::iterator itStr;

    ifs.open("home.ini");
    getline(ifs, line);
    for (int i = 0; i < 6; i++) {
        getline(ifs, line);

        pos = 0;
        len = 0;

        itStr = line.begin();
        while (*itStr != '=') {
            ++itStr;
            ++pos;
        }
        while (itStr != line.end()) {
            ++itStr;
            ++len;
        }
        string temp = line.substr(pos + 1, pos + len - 1);
        sscanf(temp.c_str(), "%lf", &home_lla[i]);
    }
    HomeLLA.homelon[0] = home_lla[0];
    HomeLLA.homelat[0] = home_lla[1];
    HomeLLA.homealt[0] = home_lla[2];
    HomeLLA.homeroll[0] = home_lla[3];
    HomeLLA.homepitch[0] = home_lla[4];
    HomeLLA.homeyaw[0] = home_lla[5];
    ifs.close();
}

static void HomeLLA_output(void *valArg) {
    BUS_HOME_INTERFACE *homella_out_states = (BUS_HOME_INTERFACE *)valArg;

    memcpy(homella_out_states->homelon, HomeLLA.homelon, 8);
    memcpy(homella_out_states->homelat, HomeLLA.homelat, 8);
    memcpy(homella_out_states->homealt, HomeLLA.homealt, 8);
    memcpy(homella_out_states->homeroll, HomeLLA.homeroll, 8);
    memcpy(homella_out_states->homepitch, HomeLLA.homepitch, 8);
    memcpy(homella_out_states->homeyaw, HomeLLA.homeyaw, 8);
}

/*====================*
 * S-function methods *
 *====================*/
#define MDL_CHECK_PARAMETERS
static void mdlCheckParameters(SimStruct *S)
{
	return;
}

static void mdlInitializeSizes(SimStruct * S) {
	int num = 0;
	int size = 0;
	//DTypeId dtype;
    
    /*INPUT BUS*/
//    char bus_vmcSensIn[NAME_MAX_SIZE] = "BUS_VMC_SENS";
   
    /*OUTPUT BUS*/
    //char bus_vmcCmdOut[NAME_MAX_SIZE] = "BUS_VMC_CMD_OUT";

    ssSetNumSFcnParams(S, NUMBER_OF_ARGS);
	if (ssGetNumSFcnParams(S) == ssGetSFcnParamsCount(S)) {
		mdlCheckParameters(S);
		if (ssGetErrorStatus(S) != NULL)
		{
			return;
		}
	} else {
		sprintf(msg, "Wrong number of input arguments passed.\n"
				"%d arguments are expected\n", NUMBER_OF_ARGS);
		ssSetErrorStatus(S, msg);
		return;
	}

	for (num = 0; num < NUMBER_OF_ARGS; num++) {
    	ssSetSFcnParamNotTunable( S, num);
	}

    ssSetNumContStates(S, 0);
    ssSetNumDiscStates(S, 0);

    /* 所有输入端口设置 */
	/* 设置输入代码封装模块输入端口个数 */
   // ssSetNumInputPorts(S, 0);
 
	/* 输入端口0设置为总线BUS_VMC_SENS */
// 	ssSetInputPortComplexSignal(S, 0, COMPLEX_INHERITED);
// 	ssRegisterTypeFromNamedObject(S, bus_vmcSensIn, &dtype);
// 	ssSetDataTypeSize(S, dtype, sizeof(BUS_VMC_SENS_INTERFACE));
//    ssSetInputPortWidth(S, 0, DYNAMICALLY_SIZED);
//    ssSetInputPortDataType(S, 0, DYNAMICALLY_TYPED);
//    ssSetInputPortDirectFeedThrough(S, 0, 1);
//    ssSetInputPortRequiredContiguous(S, 0, 1);
//	ssSetBusInputAsStruct(S, 0, 1);
    
    /* 所有输出端口设置 */
    /* 输出端口个数设置*/
    ssSetNumOutputPorts(S, 1);
    
    /* 输出端口0设置为总线BUS_VMC_CMD */
 	//ssRegisterTypeFromNamedObject(S, bus_vmcCmdOut, &dtype);
 	//ssSetDataTypeSize(S, dtype, sizeof(BUS_VMC_OUT_INTERFACE));
//     ssSetOutputPortDataType(S, 0, DYNAMICALLY_TYPED);
//     ssSetOutputPortWidth(S, 0, 12 * WPNUM);
 	//ssSetBusOutputObjectName(S, 0, bus_vmcCmdOut);
    
    /* 输出端口1设置为总线BUS_VMC_CMD */
    ssSetOutputPortDataType(S, 0, DYNAMICALLY_TYPED);
    ssSetOutputPortWidth(S, 0, 6);
    
     
#ifndef	MATLAB_MEX_FILE
    //控制律内部调参用
	//InsertUserVars("MRef_Sys","parm",uvt_short,&parm,1,0);

#endif
    return;
}

#define MDL_SET_INPUT_PORT_WIDTH
static void mdlSetInputPortWidth(SimStruct *S, int portIndex, int inWidth) {
    ssSetInputPortWidth(S, portIndex, inWidth);
	return;
}

#define MDL_SET_OUTPUT_PORT_WIDTH
static void mdlSetOutputPortWidth(SimStruct *S, int portIndex, int outWidth) {
    ssSetOutputPortWidth(S, portIndex, outWidth);
	return;
}

#define MDL_SET_DEFAULT_PORT_WIDTH
/* 设置所有端口宽度 */
static void mdlSetDefaultPortWidth(SimStruct *S) {
//    ssSetInputPortWidth(S, 0, 1);

    ssSetOutputPortWidth(S, 0, 1);
//     ssSetOutputPortWidth(S, 1, 1);
	return;
}

static void mdlInitializeSampleTimes(SimStruct *S) {
    ssSetSampleTime(S, 0, INHERITED_SAMPLE_TIME);
    ssSetOffsetTime(S, 0, 0.0);
    ssSetModelReferenceSampleTimeDefaultInheritance(S);
}

#define MDL_START/* 启动函数初始化非控制律和控制律变量 */
static void mdlStart(SimStruct *S) {
	/* run for initialize */
	readFile_init();
    return;
}
/* 接收总线数据，调用非控制律和控制律接口，输出数据到总线*/
static void mdlOutputs(SimStruct *S, int_T tid) {
    
    HomeLLA_output((void*) ssGetOutputPortSignal(S, 0));
	return;
}

static void mdlTerminate(SimStruct *S) {
    sim_count = 0;
    
    //readFile_stop();

	return;
}

#define MDL_RTW
static void mdlRTW(SimStruct *S) {
	return;
}

#ifdef MATLAB_MEX_FILE     /* Is this file being compiled as a MEX-file? */
#include "simulink.c"      /* Mex glue */
#else
#include "cg_sfun.h"       /* Code generation glue */
#endif
