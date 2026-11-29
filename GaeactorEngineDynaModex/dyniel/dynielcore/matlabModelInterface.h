/************************************************************************/
/* 定义模型的各种接口元素                                               */
/************************************************************************/

#ifndef MATALB_MODEL_ERT_INTERFACE_H
#define MATALB_MODEL_ERT_INTERFACE_H
#include "rtw_modelmap.h"
#include "stdlib.h"
#include <string.h>
#define MDS_MODEL_INTERFACE_VERSION    3                         /*模型接口版本信息*/

/*用户自定义变量描述结构*/
typedef struct __UserVar {
  char * pPath;                        /*变量所在路径*/
  char * pName;                        /*变量名称*/
  unsigned char type;                  /*用户变量的类型*/
  void * pData;                        /*用户变量指针*/
  unsigned int dataItemCnt;            /*用于变量的维数*/
  unsigned char isSignal;
                  /*是否是信号，如果不是那么则是参数，参数可改，信号理论上不行*/
  unsigned char isBelongToModel;       /*是否归属模型*/
  struct __UserVar * pNext;            /*指向下一个用户变量*/
} UserVar;

typedef void (*P_MODEL_INIT_FUNC) (void);
typedef void (*P_MODEL_SETP_FUNC) (void);
typedef void (*P_MODEL_STOP_FUNC) (void);
typedef int (*P_INSERT_USER_VARS_FUNC) (char * pPath, char * pName, unsigned
  char type, void * pData, unsigned int dataItemCnt, unsigned char isSignal);
typedef void (*P_DELETE_ALL_USER_VARS_FUNC) ();
typedef void (*P_SET_USER_VAR_ADD_ENABLE_FUNC) (unsigned int flag);
typedef struct {
  P_MODEL_INIT_FUNC pModelInitFunc;    /* 模型初始化函数               */
  P_MODEL_SETP_FUNC pModelStepFunc;    /* 模型单步函数                 */
  P_MODEL_STOP_FUNC pModelTerminalFunc;/* 模型结束函数                 */
  double modelBaseTime;                /* 模型基础采样率               */
  rtwCAPI_ModelMappingInfo * pmmi;     /* 模型CAPI接口函数指针         */
  P_INSERT_USER_VARS_FUNC pInserUserVarsFunc;/* 指向用户插入变量描述的函数   */
  P_DELETE_ALL_USER_VARS_FUNC pDeleteAllUserVarsFunc;/* 删除所有用户变量描述的函数   */
  P_SET_USER_VAR_ADD_ENABLE_FUNC pSetUserVarAddEnableFunc;/* 使能用户变量插入函数         */
  UserVar ** ppUserVarDesList;         /* 用户描述变量的列表指针的指针 */
} ModelInterface_t;

typedef ModelInterface_t * (*P_MODEL_INTERFACE_FUNC) (void);
typedef void (*P_GET_INTERFACE_VERSION_FUNC)(unsigned int * majorNo, unsigned
  int * minorNo);

#endif
