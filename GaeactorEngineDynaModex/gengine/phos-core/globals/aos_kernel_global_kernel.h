#ifndef AOS_KERNEL_GLOBAL_KERNEL_H
#define AOS_KERNEL_GLOBAL_KERNEL_H

#include "aos_kernel_global_common.h"
#include "aos_kernel_global_base.h"
namespace aos {

enum COMMAND_ACCESS_MODE {

    /**
     * KERNEL COMMAND ACCESS USER MODE
     *
     * entitlement_activated = true
     * the kernel command can only access limited functions of kernel
     * according to the entitlement settings of login usrgrp settings
     *
     */
    CMD_ACC_USER_MODE = 1,

    /**
     * KERNEL COMMAND ACCESS KERNEL MODE
     *
     * entitlement_activated = false
     * the kernel command can access all functions and command of kernel
     * no matter how the entitlement settings of login usrgrp was set
     *
     */
    CMD_ACC_KRNL_MODE = 2

};

// MACROS
#define AOSK_URL_STR_TO_HOST_ADDR(host, url) \
    host = (url == "localhost" || url == "127.0.0.1") ? QHostAddress::LocalHost : QHostAddress(url);

enum KernelStateSrcType
{
    KernelStateSrcFromFunction,
    KernelStateSrcFromUserAssigned,
    KernelStateSrcIntermediateState,
    KernelStateSrcSystemState,
    KernelStateSrcKernelConfigVariable
};

struct KernelStateSrcTypeHelper : public QMap<aos::KernelStateSrcType, QString>
{
    KernelStateSrcTypeHelper()
    {
        operator[](aos::KernelStateSrcFromFunction) = "State from Function";
        operator[](aos::KernelStateSrcFromUserAssigned) = "User Assigned State";
        operator[](aos::KernelStateSrcIntermediateState) = "Intermediate State";
        operator[](aos::KernelStateSrcSystemState) = "System State";
        operator[](aos::KernelStateSrcKernelConfigVariable) = "Kernel Config Variable State";
    }

    static QList<aos::KernelStateSrcType> list()
    {
        return QList<aos::KernelStateSrcType>()
               << KernelStateSrcFromFunction
               << KernelStateSrcFromUserAssigned
               << KernelStateSrcIntermediateState
               << KernelStateSrcSystemState
               << KernelStateSrcKernelConfigVariable
            ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelStateSrcTypeHelper , kernel_state_src_type_to_string)

enum KernelStateFetchType
{
    KernelStateClientPull = 0,
    KernelStateServerPush
};

struct KernelStateFetchTypeHelper : public QMap<aos::KernelStateFetchType, QString>
{
    KernelStateFetchTypeHelper()
    {
        operator[](aos::KernelStateClientPull) = "Client Pull";
        operator[](aos::KernelStateServerPush) = "Server Push";
    }

    static QList<aos::KernelStateFetchType> list()
    {
        return QList<aos::KernelStateFetchType>()
               << KernelStateClientPull
               << KernelStateServerPush;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelStateFetchTypeHelper , kernel_state_fetch_type_to_string)

enum KernelStateDataType
{
    KernelStateDataBool,
    KernelStateDataInteger,
    KernelStateDataNumber,
    KernelStateDataString,
    KernelStateDataBytes // bytes
};

struct KernelStateDataTypeHelper : public QMap<KernelStateDataType, QString>
{
    KernelStateDataTypeHelper()
    {
        operator[](KernelStateDataBool) = "Kernel State Bool";
        operator[](KernelStateDataInteger) = "Kernel State Integer";
        operator[](KernelStateDataNumber) = "Kernel State Number";
        operator[](KernelStateDataString) = "Kernel State String";
        operator[](KernelStateDataBytes) = "Kernel State Bytes";
    }

    static QList<KernelStateDataType> list()
    {
        return QList<KernelStateDataType>()
               << KernelStateDataBool
               << KernelStateDataInteger
               << KernelStateDataNumber
               << KernelStateDataString
               << KernelStateDataBytes
            ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelStateDataTypeHelper , kernel_state_data_type_to_string)

struct KernelStateDataTypeNameHelper : public QMap<QString, KernelStateDataType>
{
    KernelStateDataTypeNameHelper()
    {
        operator[]("Kernel State Bool") = KernelStateDataBool;
        operator[]("Kernel State Integer") = KernelStateDataInteger;
        operator[]("Kernel State Number") = KernelStateDataNumber;
        operator[]("Kernel State String") = KernelStateDataString;
        operator[]("Kernel State Bytes") = KernelStateDataBytes;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelStateDataTypeNameHelper , kernel_state_string_to_data_type)


enum StateExprIOPref
{
    StateExpressionEvalDisabled,
    StateExpressionEvalInput,
    StateExpressionEvalOutput,
    StateExpressionEvalInputOutput
};

struct StateExpressionIOPreferenceHelper : public QMap<StateExprIOPref, QString>
{
    StateExpressionIOPreferenceHelper()
    {
        operator[](StateExpressionEvalDisabled) =     "Disabled";
        operator[](StateExpressionEvalInput) =        "In  --> Expr.";
        operator[](StateExpressionEvalOutput) =       "Out <-- Expr.";
        operator[](StateExpressionEvalInputOutput) =  "I&O <-> Expr.";
    }

    static QList<StateExprIOPref> list_reactor_prefs()
    {
        return QList<StateExprIOPref>()
               << StateExpressionEvalDisabled
               << StateExpressionEvalInput
               << StateExpressionEvalOutput
               << StateExpressionEvalInputOutput;
    }

    static QList<StateExprIOPref> list_monitor_prefs()
    {
        return QList<StateExprIOPref>()
               << StateExpressionEvalDisabled
               << StateExpressionEvalInput;
    }

    static bool as_input(StateExprIOPref pref) {
        return pref == aos::StateExpressionEvalInput || pref == StateExpressionEvalInputOutput;
    }

    static bool as_output(StateExprIOPref pref) {
        return pref == aos::StateExpressionEvalOutput || pref == StateExpressionEvalInputOutput;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(StateExpressionIOPreferenceHelper , state_expr_io_pref_to_string)

/**
 * @brief The CallingFuncLabelSpecial enum
 * 一些特殊的具备功能性的FuncLabel
 */
enum CallingFuncLabelSpecial {

    FuncLabelUndefined = -1,
    FuncLabelLifeCycleStart = 0,
    FuncLabelLifeCycleStop = 1,
    FuncLabelLifeCyclePause = 2,
    FuncLabelLifeCycleReload = 3,

    FuncLabelLocationAutoInit = 10,
    FuncLabelOrientationAutoInit = 11,

    FuncLabelOperationSetInitLocation = 102,

    FuncLabelMissionMoveTo = 2000,
    FuncLabelMissionResume = 2001,
    FuncLabelMissionUploadWaypoints = 2002,

    FuncLabelPayload = 3000

};

enum CallingFreqSpecial {

    CallingFreqUndefined = 0,
    CallingFreqSeldom = 200,
    CallingFreqUsually = 500

};

const double calling_plan_default_freqhz = 10.0;
const int calling_plan_default_times = -1;

enum CallingPlanMode
{
    CallOnce = 0x00000000,     // 只调用一次
    CallByFreq = 0x00000001,   // 按照一定频率调用
    CallByChange = 0x00000002, // 状态更新事件绑定触发CallingPlan
    CallFinitely = 0x00000003   // 调用有限次
};

struct CallingPlanModeHelper : public QMap<CallingPlanMode, QString>
{
    CallingPlanModeHelper()
    {
        operator[](CallOnce) = "CallOnce(UserCall-Driven)";
        operator[](CallByFreq) = "CallByFreq(Timer-Driven)";
        operator[](CallByChange) = "CallByChange(StatePack-Driven)";
        operator[](CallFinitely) = "CallFinitely(Timer-Driven)";
    }

    static QList<CallingPlanMode> list()
    {
        QList<CallingPlanMode> l;
        l << CallOnce
          << CallByFreq
          << CallByChange
          << CallFinitely
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CallingPlanModeHelper , calling_plan_mode_name)

/**
 * @brief The CallingDtoType enum
 * 区分各种calling data transfer object的类型，
 * 主要区分的函数调用中，函数输入参数来源，函数输出参数去向的问题
 *
 * 对于函数的transfer有两类：
 * 1. inputTransfers
 * 2. outputTransfers
 *
 * 1. inputTransfers表示一个函数调用前，一部分输入参数是如何从状态StatePacks中转换刷新而来
 * 2. outputTransfers表示一个函数调用后，其输出参数是如何转换写到StatePacks中的
 *
 */
enum CallingDtoType
{
    CallingDtoWebsocket = 0, // 调用数据（输入或输出）来自或给到Websocket
    CallingDtoFunctionToState = 1, // 调用数据（输出）给到状态
    CallingDtoStateToFunction = 2  // 调用数据（输入）来自状态
};

struct CallingDtoTypeHelper : public QMap<CallingDtoType, QString>
{
    CallingDtoTypeHelper()
    {
        operator[](CallingDtoWebsocket) = "TransferByWebsocket(seldom used)";
        operator[](CallingDtoFunctionToState) = "TransferFunctionToState(function to state)";
        operator[](CallingDtoStateToFunction) = "TransferStateToFunction(state to function)";
    }

    static QList<CallingDtoType> list()
    {
        QList<CallingDtoType> l;
        l << CallingDtoWebsocket
          << CallingDtoFunctionToState
          << CallingDtoStateToFunction;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CallingDtoTypeHelper , calling_dto_type_to_string)

enum TransferSugarConversionCodeType
{

    TransferSugarConversionCodeUndefined        = 0,
    TransferSugarConversionCodeReturnTrue       = 1,
    TransferSugarConversionCodeReturnFalse      = 2,
    TransferSugarConversionCodeParamMapping     = 3,
    TransferSugarConversionCodeReturnExprtk     = 4,
    TransferSugarConversionCodeReturnInteger    = 5,
    TransferSugarConversionCodeReturnNumber     = 6
};

struct TransferSugarConversionCodeNameHelper : public QMap<QString, TransferSugarConversionCodeType>
{
    TransferSugarConversionCodeNameHelper()
    {
        operator[]("Undefined"                       ) = TransferSugarConversionCodeUndefined    ;
        operator[]("Constant True"                   ) = TransferSugarConversionCodeReturnTrue   ;
        operator[]("Constant False"                  ) = TransferSugarConversionCodeReturnFalse  ;
        operator[]("Parameter Mapping"               ) = TransferSugarConversionCodeParamMapping ;
        operator[]("Using Expression(Exprtk-Driven)" ) = TransferSugarConversionCodeReturnExprtk ;
        operator[]("Constant Integer"                ) = TransferSugarConversionCodeReturnInteger;
        operator[]("Constant Number"                 ) = TransferSugarConversionCodeReturnNumber ;
    }

    static QStringList list()
    {
        QStringList l;
        l << "Undefined"
          << "Constant True"
          << "Constant False"
          << "Parameter Mapping"
          << "Using Expression(Exprtk-Driven)"
          << "Constant Integer"
          << "Constant Number"
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(TransferSugarConversionCodeNameHelper , transfer_sugar_conversion_code_name_to_type)

struct TransferSugarConversionCodeTypeHelper : public QMap<TransferSugarConversionCodeType, QString>
{
    TransferSugarConversionCodeTypeHelper()
    {
        operator[](TransferSugarConversionCodeUndefined    ) = "Undefined";
        operator[](TransferSugarConversionCodeReturnTrue   ) = "Constant True";
        operator[](TransferSugarConversionCodeReturnFalse  ) = "Constant False";
        operator[](TransferSugarConversionCodeParamMapping ) = "Parameter Mapping";
        operator[](TransferSugarConversionCodeReturnExprtk ) = "Using Expression(Exprtk-Driven)";
        operator[](TransferSugarConversionCodeReturnInteger) = "Constant Integer";
        operator[](TransferSugarConversionCodeReturnNumber ) = "Constant Number";
    }

    static QList<TransferSugarConversionCodeType> list()
    {
        QList<TransferSugarConversionCodeType> l;
        l << TransferSugarConversionCodeUndefined
          << TransferSugarConversionCodeReturnTrue
          << TransferSugarConversionCodeReturnFalse
          << TransferSugarConversionCodeParamMapping
          << TransferSugarConversionCodeReturnExprtk
          << TransferSugarConversionCodeReturnInteger
          << TransferSugarConversionCodeReturnNumber
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(TransferSugarConversionCodeTypeHelper , transfer_sugar_conversion_code_type_to_name)

enum KernelEvent {

    KernelReady = 600,
    KernelModeChanged = 601,
    KernelCommandProcessed = 602

};

enum AosKernelResourceType {

    AosKernelResourceDefinition = 0,
    AosKernelResourceEngine = 1,
    AosKernelResourceFunction = 2,
    AosKernelResourceKernel = 3,
    AosKernelResourceMantle = 4,
    AosKernelResourceInstanceBook = 5,
    AosKernelResourceNpcBook = 6,
    AosKernelResourceBackendService = 7

};

enum RunnerType
{
    RUNNER_MANTLE = 0,
};

struct RunnerTypeToName : public QMap<RunnerType, QString>
{
    // map command string to command enum option
    RunnerTypeToName()
    {
        operator[](RUNNER_MANTLE) = "Mantle Runner";
    }

    static QList<RunnerType> list()
    {
        QList<RunnerType> l;
        l << RUNNER_MANTLE;
        return l;
    }
};
DECLARE_CONSTANT_STRUCT_TYPEDEF(RunnerTypeToName , runner_type_to_name)

enum RunnerTimingType
{
    RUNNER_TIMING_AFTER_INIT = 0,
    RUNNER_TIMING_BEFORE_INIT = 1
};

struct RunnerTimingNameToType : public QMap<QString, RunnerTimingType>
{
    // map command string to command enum option
    RunnerTimingNameToType()
    {
        operator[]("AfterInit") = RUNNER_TIMING_AFTER_INIT;
        operator[]("BeforeInit") = RUNNER_TIMING_BEFORE_INIT;
    }

    static QStringList list()
    {
        QStringList l;
        l << "AfterInit"
          << "BeforeInit";
        return l;
    }
};
DECLARE_CONSTANT_STRUCT_TYPEDEF(RunnerTimingNameToType , runner_timing_name_to_type)

struct RunnerTimingTypeToName : public QMap<RunnerTimingType, QString>
{
    // map command string to command enum option
    RunnerTimingTypeToName()
    {
        operator[](RUNNER_TIMING_AFTER_INIT) = "AfterInit";
        operator[](RUNNER_TIMING_BEFORE_INIT) = "BeforeInit";
    }

    static QList<RunnerTimingType> list()
    {
        QList<RunnerTimingType> l;
        l << RUNNER_TIMING_AFTER_INIT
          << RUNNER_TIMING_BEFORE_INIT;
        return l;
    }
};
DECLARE_CONSTANT_STRUCT_TYPEDEF(RunnerTimingTypeToName , runner_timing_type_to_name)

DECLARE_CONSTANT_QSTRING( instantiator_kernel_name_aoskernel , "aoskernel")
DECLARE_CONSTANT_QSTRING( instantiator_fmnwk_name_regex , "^fmnwk")
DECLARE_CONSTANT_QSTRING( instantiator_runner_name_regex ,  "^runner")
DECLARE_CONSTANT_QSTRING( instantiator_other_type_regex ,  aos::REGEX_COMMON_KEYWORD)

DECLARE_CONSTANT_QSTRING( instantiator_kernel_name_kernel , instantiator_kernel_name_aoskernel)
DECLARE_CONSTANT_QSTRING( instantiator_fmnwk_name_prefix , "fmnwk/")
DECLARE_CONSTANT_QSTRING( instantiator_runner_name_prefix , "runner/")
DECLARE_CONSTANT_QSTRING( instantiator_other_type_prefix , "userdef/")

DECLARE_CONSTANT_QSTRING( instance_number_wildcard , "{n}")


enum InstantiatorType {
    InstTypeKernel = 0,
    InstTypeFmnwk = 1,
    InstTypeRunner = 2,
    InstTypeOtherTypes = 999
};

DECLARE_CONSTANT_QSTRING( instantiator_display_name_kernel , "Kernel")
DECLARE_CONSTANT_QSTRING( instantiator_display_name_fmnwk , "Firmnetwork")
DECLARE_CONSTANT_QSTRING( instantiator_display_name_runner , "Runner")
DECLARE_CONSTANT_QSTRING( instantiator_display_name_userdef , "UserDefined")

struct InstantiatorNameType : public QMap<QString, InstantiatorType>
{
    InstantiatorNameType()
    {
        operator[](instantiator_display_name_kernel) = InstTypeKernel;
        operator[](instantiator_display_name_fmnwk) = InstTypeFmnwk;
        operator[](instantiator_display_name_runner) = InstTypeRunner;
        operator[](instantiator_display_name_userdef) = InstTypeOtherTypes;
    }

};
struct InstantiatorTypeName : public QMap<InstantiatorType, QString>
{
    InstantiatorTypeName()
    {
        operator[](InstTypeKernel) = instantiator_display_name_kernel;
        operator[](InstTypeFmnwk) = instantiator_display_name_fmnwk;
        operator[](InstTypeRunner) = instantiator_display_name_runner;
        operator[](InstTypeOtherTypes) = instantiator_display_name_userdef;
    }

    static QList<InstantiatorType> list()
    {
        QList<InstantiatorType> l;
        l << InstTypeKernel
          << InstTypeFmnwk
          << InstTypeRunner
          << InstTypeOtherTypes
            ;
        return l;
    }
};

enum InstantiatorPortPolicy {
    InstPortInvariant = 0,  // port value invariant
    InstPortIncrement = 1  // port increment
};

struct InstantiatorPortPolicyHelper : public QMap<InstantiatorPortPolicy, QString>
{
    InstantiatorPortPolicyHelper()
    {
        operator[](InstPortInvariant) = "Preserve";
        operator[](InstPortIncrement) = "Increment";
    }

    static QList<InstantiatorPortPolicy> list()
    {
        QList<InstantiatorPortPolicy> l;
        l << InstPortInvariant
          << InstPortIncrement
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(InstantiatorPortPolicyHelper , instantiator_port_policy_type_name)



struct InstantiatorTypeRegex : public QMap<InstantiatorType, QString>
{
    InstantiatorTypeRegex()
    {
        operator[](InstTypeKernel) = aos::instantiator_kernel_name_aoskernel;
        operator[](InstTypeFmnwk) = aos::instantiator_fmnwk_name_regex;
        operator[](InstTypeRunner) = aos::instantiator_runner_name_regex;
        operator[](InstTypeOtherTypes) = aos::instantiator_other_type_regex;
    }
};

struct InstantiatorTypePrefix : public QMap<InstantiatorType, QString>
{
    InstantiatorTypePrefix()
    {
        operator[](InstTypeKernel) = aos::instantiator_kernel_name_kernel;
        operator[](InstTypeFmnwk) = aos::instantiator_fmnwk_name_prefix;
        operator[](InstTypeRunner) = aos::instantiator_runner_name_prefix;
        operator[](InstTypeOtherTypes) = aos::instantiator_other_type_prefix;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(InstantiatorNameType , instantiator_name_to_type)
DECLARE_CONSTANT_STRUCT_TYPEDEF(InstantiatorTypeName , instantiator_type_to_name)
DECLARE_CONSTANT_STRUCT_TYPEDEF(InstantiatorTypeRegex , instantiator_name_regex)
DECLARE_CONSTANT_STRUCT_TYPEDEF(InstantiatorTypePrefix , instantiator_name_prefix)


enum KernelStatusMode {

    KernelStatusModeEmpty = 0x0000,
    KernelStartStarted = 0x0001,  // true, start else false stop
    KernelWaypointUploaded = 0x0002 // true, waypoints set else false unset

};




enum StateCheckLevel {

    StateEventNormal = 0,
    StateEventGeneralWarning = 1,
    StateEventGeneralError = 2

};


struct StateCheckLevelHelper : public QMap<StateCheckLevel, QString>
{
    // map command string to command enum option
    StateCheckLevelHelper()
    {
        operator[](StateEventNormal) = "Normal";
        operator[](StateEventGeneralWarning) = "Warning";
        operator[](StateEventGeneralError) = "Error";
    }

    static QList<StateCheckLevel> list()
    {
        QList<StateCheckLevel> l;
        l
            << StateEventNormal
            << StateEventGeneralWarning
            << StateEventGeneralError
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(StateCheckLevelHelper , state_ckeck_level_helper)


enum VdpMappingPaddingDataType {

    VdpMappingPaddingDataNoPadding = 0,
    VdpMappingPaddingDataInt8 = 8,
    VdpMappingPaddingDataUint8 = 9,
    VdpMappingPaddingDataInt16 = 16,
    VdpMappingPaddingDataUint16 = 17,
    VdpMappingPaddingDataInt32 = 32,
    VdpMappingPaddingDataUint32 = 33,
    VdpMappingPaddingDataInt64 = 64,
    VdpMappingPaddingDataUint64 = 65,
    VdpMappingPaddingDataFloat = 100,
    VdpMappingPaddingDataDouble = 200

};



struct VdpMappingPaddingDataTypeByteSize : public QMap<VdpMappingPaddingDataType, int>
{
    VdpMappingPaddingDataTypeByteSize()
    {
        operator[](VdpMappingPaddingDataNoPadding) = 0;
        operator[](VdpMappingPaddingDataInt8) = 1;
        operator[](VdpMappingPaddingDataUint8) = 1;
        operator[](VdpMappingPaddingDataInt16) = 2;
        operator[](VdpMappingPaddingDataUint16) = 2;
        operator[](VdpMappingPaddingDataInt32) = 4;
        operator[](VdpMappingPaddingDataUint32) = 4;
        operator[](VdpMappingPaddingDataInt64) = 8;
        operator[](VdpMappingPaddingDataUint64) = 8;
        operator[](VdpMappingPaddingDataFloat) = 4;
        operator[](VdpMappingPaddingDataDouble) = 8;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VdpMappingPaddingDataTypeByteSize , vdp_mapping_padding_data_byte_size)

enum VdpMappingPaddingDataPrimitiveType {

    VdpMappingPaddingDataPrimitiveNoPadding = 0,
    VdpMappingPaddingDataPrimitiveSignedInteger = 10,
    VdpMappingPaddingDataPrimitiveUnsignedInteger = 20,
    VdpMappingPaddingDataPrimitiveFloat = 30,
    VdpMappingPaddingDataPrimitiveDouble = 40

};

struct VdpMappingPaddingDataPrimitiveTypeHelper
{
    static VdpMappingPaddingDataPrimitiveType primitive_type(const VdpMappingPaddingDataType& type) {
        switch (type) {
        case VdpMappingPaddingDataNoPadding: {
            return VdpMappingPaddingDataPrimitiveNoPadding;
        }
        case VdpMappingPaddingDataInt8:
        case VdpMappingPaddingDataInt16:
        case VdpMappingPaddingDataInt32:
        case VdpMappingPaddingDataInt64: {
            return VdpMappingPaddingDataPrimitiveSignedInteger;
        }
        case VdpMappingPaddingDataUint8:
        case VdpMappingPaddingDataUint16:
        case VdpMappingPaddingDataUint32:
        case VdpMappingPaddingDataUint64: {
            return VdpMappingPaddingDataPrimitiveUnsignedInteger;
        }
        case VdpMappingPaddingDataFloat: {
            return VdpMappingPaddingDataPrimitiveFloat;
        }
        case VdpMappingPaddingDataDouble: {
            return VdpMappingPaddingDataPrimitiveDouble;
        }
        }
    }
};

struct VdpMappingPaddingDataTypeToNameHelper : public QMap<VdpMappingPaddingDataType, QString>
{
    VdpMappingPaddingDataTypeToNameHelper()
    {
        operator[](VdpMappingPaddingDataNoPadding)  = "nopadding";
        operator[](VdpMappingPaddingDataInt8)   = "int8";
        operator[](VdpMappingPaddingDataUint8)  = "uint8";
        operator[](VdpMappingPaddingDataInt16)  = "int16";
        operator[](VdpMappingPaddingDataUint16) = "uint16";
        operator[](VdpMappingPaddingDataInt32)  = "int32";
        operator[](VdpMappingPaddingDataUint32) = "uint32";
        operator[](VdpMappingPaddingDataInt64)  = "int64";
        operator[](VdpMappingPaddingDataUint64) = "uint64";
        operator[](VdpMappingPaddingDataFloat)  = "float";
        operator[](VdpMappingPaddingDataDouble) = "double";
    }

    static QList<VdpMappingPaddingDataType> list()
    {
        QList<VdpMappingPaddingDataType> l;
        l << VdpMappingPaddingDataNoPadding
          << VdpMappingPaddingDataInt8
          << VdpMappingPaddingDataUint8
          << VdpMappingPaddingDataInt16
          << VdpMappingPaddingDataUint16
          << VdpMappingPaddingDataInt32
          << VdpMappingPaddingDataUint32
          << VdpMappingPaddingDataInt64
          << VdpMappingPaddingDataUint64
          << VdpMappingPaddingDataFloat
          << VdpMappingPaddingDataDouble
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VdpMappingPaddingDataTypeToNameHelper , vdp_mapping_padding_type_to_name)

struct VdpMappingPaddingDataNameToTypeHelper : public QMap<QString, VdpMappingPaddingDataType> {

    VdpMappingPaddingDataNameToTypeHelper()
    {
        operator[]("nopadding")  = VdpMappingPaddingDataNoPadding;
        operator[]("int8")   = VdpMappingPaddingDataInt8;
        operator[]("uint8")  = VdpMappingPaddingDataUint8;
        operator[]("int16")  = VdpMappingPaddingDataInt16;
        operator[]("uint16") = VdpMappingPaddingDataUint16;
        operator[]("int32")  = VdpMappingPaddingDataInt32;
        operator[]("uint32") = VdpMappingPaddingDataUint32;
        operator[]("int64")  = VdpMappingPaddingDataInt64;
        operator[]("uint64") = VdpMappingPaddingDataUint64;
        operator[]("float")  = VdpMappingPaddingDataFloat;
        operator[]("double") = VdpMappingPaddingDataDouble;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VdpMappingPaddingDataNameToTypeHelper , vdp_mapping_padding_name_to_type)


enum VdpMappingPaddingEndiannessType {

    VdpMappingPaddingLittleEndian = 0,
    VdpMappingPaddingBigEndian = 1

};

struct VdpMappingPaddingEndiannessTypeToNameHelper : public QMap<VdpMappingPaddingEndiannessType, QString>
{
    VdpMappingPaddingEndiannessTypeToNameHelper()
    {
        operator[](VdpMappingPaddingLittleEndian)  = "LE";
        operator[](VdpMappingPaddingBigEndian)   = "BE";
    }

    static QList<VdpMappingPaddingEndiannessType> list()
    {
        QList<VdpMappingPaddingEndiannessType> l;
        l << VdpMappingPaddingLittleEndian
          << VdpMappingPaddingBigEndian
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VdpMappingPaddingEndiannessTypeToNameHelper , vdp_mapping_padding_endianness_type_to_name)

struct VdpMappingPaddingEndiannessNameToTypeHelper : public QMap<QString, VdpMappingPaddingEndiannessType>
{
    VdpMappingPaddingEndiannessNameToTypeHelper()
    {
        operator[]("LE") = VdpMappingPaddingLittleEndian;
        operator[]("BE") = VdpMappingPaddingBigEndian;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VdpMappingPaddingEndiannessNameToTypeHelper , vdp_mapping_padding_endianness_name_to_type)

const int vdp_mapping_msgkey_order_default = 1;
const int vdp_mapping_padding_order_default = 0;

DECLARE_CONSTANT_QSTRING( kernel_timeline_fprefix , "ktl")
DECLARE_CONSTANT_QSTRING( npc_timeline_fprefix , "ntl")

DECLARE_CONSTANT_QSTRING( cmd_mpdefs_in_use , "mpdefs")
DECLARE_CONSTANT_QSTRING( interf_depict_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING( interf_depict_params , "params")


DECLARE_CONSTANT_QSTRING( user_interface_sugars , "sugars")
DECLARE_CONSTANT_QSTRING( user_interface_msgkey_state_index , "staidx")
const int user_interface_msgkey_state_index_default = 0; // search the first state matching msgkey
DECLARE_CONSTANT_QSTRING( user_interface_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING( user_interface_msgkeys , "msgkeys")
DECLARE_CONSTANT_QSTRING( user_interface_submodes , "submodes")
DECLARE_CONSTANT_QSTRING( user_interface_parameters , "params")
DECLARE_CONSTANT_QSTRING( user_interface_plurality , "plural")
DECLARE_CONSTANT_QSTRING( user_interface_frame , "frame")
DECLARE_CONSTANT_QSTRING( user_interface_note , "note")
DECLARE_CONSTANT_QSTRING( user_interface_name , "name")
DECLARE_CONSTANT_QSTRING( user_interface_mkprt , "mkprt")

DECLARE_CONSTANT_QSTRING( func_interface_params , "funcParams")
DECLARE_CONSTANT_QSTRING( func_interface_example , "funcExample")
DECLARE_CONSTANT_QSTRING( func_interface_return , "funcReturn")
DECLARE_CONSTANT_QSTRING( func_interface_input , "input")
DECLARE_CONSTANT_QSTRING( func_interface_output , "output")
DECLARE_CONSTANT_QSTRING( func_interface_cmd , "cmd")
DECLARE_CONSTANT_QSTRING( func_interface_cmds , "cmds")
DECLARE_CONSTANT_QSTRING( func_interface_func_aliases , "funcAliases")
DECLARE_CONSTANT_QSTRING( func_interface_state_pack_alias , "statePackAlias");
DECLARE_CONSTANT_QSTRING( func_interface_states , "states");
DECLARE_CONSTANT_QSTRING( func_interface_kmodes , "kmodes")
DECLARE_CONSTANT_QSTRING( func_interface_cfgvars , "cfgvars")
DECLARE_CONSTANT_QSTRING( func_interface_fnwk_keys , "fkeys")
DECLARE_CONSTANT_QSTRING( func_interface_fnwk_old_settings , "fnwkOldSettings")
DECLARE_CONSTANT_QSTRING( func_interface_fnwk_new_settings , "fnwkNewSettings")
DECLARE_CONSTANT_QSTRING( func_interface_fnwk_cfg_info , "fnwkCfgInfo")
DECLARE_CONSTANT_QSTRING( func_interface_fnwk_good , "good")
DECLARE_CONSTANT_QSTRING( func_interface_obj , "obj")
DECLARE_CONSTANT_QSTRING( func_interface_objs, "objs");
DECLARE_CONSTANT_QSTRING( func_interface_opt , "opt")
DECLARE_CONSTANT_QSTRING( func_interface_doc , "doc")
DECLARE_CONSTANT_QSTRING( func_interface_funclabel , "funclabel")
DECLARE_CONSTANT_QSTRING( func_interface_func , "func")
DECLARE_CONSTANT_QSTRING( func_interface_func_timeout , "timeout")
DECLARE_CONSTANT_QSTRING( func_interface_func_timestamp , "timestamp")
DECLARE_CONSTANT_QSTRING( func_interface_detailed , "detailed")
DECLARE_CONSTANT_QSTRING( func_interface_payload , "payload")
DECLARE_CONSTANT_QSTRING( func_interface_payload_ext , "payloadExt")
DECLARE_CONSTANT_QSTRING( func_interface_payload_aux , "payloadAux")
DECLARE_CONSTANT_QSTRING( func_interface_trigger , "trigger")
DECLARE_CONSTANT_QSTRING( func_interface_result , "result")
DECLARE_CONSTANT_QSTRING( func_interface_type , "type")
DECLARE_CONSTANT_QSTRING( func_interface_results , "results")
DECLARE_CONSTANT_QSTRING( func_interface_mapping , "mapping")
DECLARE_CONSTANT_QSTRING( func_interface_is_cyphering , "iscyphering")
DECLARE_CONSTANT_QSTRING( func_interface_activated , "activated")
DECLARE_CONSTANT_QSTRING( func_interface_activated0 , "activated0")
DECLARE_CONSTANT_QSTRING( func_interface_player_pack , "playerPack")
DECLARE_CONSTANT_QSTRING( func_interface_player , "player")
DECLARE_CONSTANT_QSTRING( func_interface_player_event , "event") // 关联到player上的event，随着player更新的事件
DECLARE_CONSTANT_QSTRING( func_interface_player_events_attached , "eventsAttached") // 关联到更新事件后，需要得到请求的询问操作对话
DECLARE_CONSTANT_QSTRING( func_interface_timeline_fingerprint , "tlfp")
DECLARE_CONSTANT_QSTRING( func_interface_idsn , "idsn")
DECLARE_CONSTANT_QSTRING( func_interface_hwid , "hwid")
DECLARE_CONSTANT_QSTRING( func_interface_kernel_mode_signature , "kmsig")
DECLARE_CONSTANT_QSTRING( func_interface_epoch , "epoch")
DECLARE_CONSTANT_QSTRING( func_interface_elapsedms , "elapsedms")
DECLARE_CONSTANT_QSTRING( func_interface_download_result , "downloadResult")
DECLARE_CONSTANT_QSTRING( func_interface_upload_result , "uploadResult")
DECLARE_CONSTANT_QSTRING( func_interface_objcmd , "objcmd")
DECLARE_CONSTANT_QSTRING( func_interface_objkey , "objkey")
DECLARE_CONSTANT_QSTRING( func_interface_card_repack_rawjson , "cardrawjson")

DECLARE_CONSTANT_QSTRING( func_interface_virtuality , "virtuality")

DECLARE_CONSTANT_QSTRING( func_interface_active_only , "activeOnly")
DECLARE_CONSTANT_QSTRING( func_interface_refer_to_mode , "referToMode")
DECLARE_CONSTANT_QSTRING( func_interface_kmode , "kmode")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgrs_vardef_uri_cache , "cpsgrsVardefUriCache")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgrs , "cpsgrs")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr , "cpsgr")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_vdp , "vdp")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_popup , "popup")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_order , "order")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_combo , "combo")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_usrinputtype , "usrInputType")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_by_button , "byButton")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_by_menuaction , "byMenuAction")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_for_engaging , "forEngaging")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_has_prechecks , "hasPrechecks")
DECLARE_CONSTANT_QSTRING( func_interface_kmcpsgrs , "kmcpsgrs")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgrsig , "cpsgrsig")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgrvars , "cpsgrvars")
DECLARE_CONSTANT_QSTRING( func_interface_bypass_precheck , "bypassPrecheck")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_moded , "moded")

DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_keep_by_button_true , "keepByButtonTrue")
DECLARE_CONSTANT_QSTRING( func_interface_cpsgr_keep_by_actmenu_true , "keepByActMenuTrue")

enum KernelNarratorFeedbackActionPriority {

    KernelNarratorFeedbackActionLowest = -99999,
    KernelNarratorFeedbackAction000 = 0,
    KernelNarratorFeedbackAction001 = 1,
    KernelNarratorFeedbackAction002 = 2,
    KernelNarratorFeedbackAction003 = 3,
    KernelNarratorFeedbackAction004 = 4,
    KernelNarratorFeedbackAction005 = 5,
    KernelNarratorFeedbackActionHighest = 99999
};

struct KernelNarratorFeedbackActionPriorityHelper : public QMap<KernelNarratorFeedbackActionPriority, QString>
{
    KernelNarratorFeedbackActionPriorityHelper()
    {
        operator[](KernelNarratorFeedbackActionLowest) = "LowestResponse";
        operator[](KernelNarratorFeedbackAction000) = "Priority000";
        operator[](KernelNarratorFeedbackAction001) = "Priority001";
        operator[](KernelNarratorFeedbackAction002) = "Priority002";
        operator[](KernelNarratorFeedbackAction003) = "Priority003";
        operator[](KernelNarratorFeedbackAction004) = "Priority004";
        operator[](KernelNarratorFeedbackAction005) = "Priority005";
        operator[](KernelNarratorFeedbackActionHighest) = "HighestResponse";
    }

    static QList<KernelNarratorFeedbackActionPriority> list() {
        return QList<KernelNarratorFeedbackActionPriority>() << KernelNarratorFeedbackActionLowest
                                                             << KernelNarratorFeedbackAction000
                                                             << KernelNarratorFeedbackAction001
                                                             << KernelNarratorFeedbackAction002
                                                             << KernelNarratorFeedbackAction003
                                                             << KernelNarratorFeedbackAction004
                                                             << KernelNarratorFeedbackAction005
                                                             << KernelNarratorFeedbackActionHighest;

    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelNarratorFeedbackActionPriorityHelper , kernel_narrator_feedback_action_priority_helper)

enum KernelNarratorMultimediaType {

    KernelNarratorMultimediaTypeNone     = 0,
    KernelNarratorMultimediaTypeMsgBox   = 1,
    KernelNarratorMultimediaTypeAudio    = 2,
    KernelNarratorMultimediaTypeFlash    = 4

};

struct KernelNarratorMultimediaNameHelper : public QMap<QString, KernelNarratorMultimediaType>
{
    KernelNarratorMultimediaNameHelper()
    {
        operator[]("None"       )   = KernelNarratorMultimediaTypeNone  ;
        operator[]("Message Box")   = KernelNarratorMultimediaTypeMsgBox;
        operator[]("Audio"      )   = KernelNarratorMultimediaTypeAudio ;
        operator[]("Flash"      )   = KernelNarratorMultimediaTypeFlash ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelNarratorMultimediaNameHelper , kernel_narrator_multimedia_name_helper)


struct KernelNarratorMultimediaTypeHelper : public QMap<KernelNarratorMultimediaType, QString>
{
    KernelNarratorMultimediaTypeHelper()
    {
        operator[](KernelNarratorMultimediaTypeNone)   = "None";
        operator[](KernelNarratorMultimediaTypeMsgBox) = "Message Box";
        operator[](KernelNarratorMultimediaTypeAudio)  = "Audio";
        operator[](KernelNarratorMultimediaTypeFlash)  = "Flash";
    }

    static QList<KernelNarratorMultimediaType> list() {
        return QList<KernelNarratorMultimediaType>() << KernelNarratorMultimediaTypeNone
                                                     << KernelNarratorMultimediaTypeMsgBox
                                                     << KernelNarratorMultimediaTypeAudio
                                                     << KernelNarratorMultimediaTypeFlash
            ;

    }

    static KernelNarratorMultimediaType int2type(int data) {
        return static_cast<KernelNarratorMultimediaType>(data);
    }

    static int type2int(KernelNarratorMultimediaType type) {
        return type;
    }

    static int set_kernel_narrator_multimediatype(int option0,
                                                  KernelNarratorMultimediaType type) {
        return option0 | type;
    }

    static int unset_kernel_narrator_multimediatype(int option0,
                                                    KernelNarratorMultimediaType type) {
        return option0 & (0xffff ^ type);
    }

    static int set_kernel_narrator_multimediatypes(int option0,
                                                   QStringList options) {
        auto option_current = option0;
        for (auto option : options) {
            auto type = GET_STRUCT_INSTANCE(aos::kernel_narrator_multimedia_name_helper)[option];
            option_current = set_kernel_narrator_multimediatype(option_current, type);
        }
        return option_current;
    }

    static QList<KernelNarratorMultimediaType> int2types(int options) {
        QList<KernelNarratorMultimediaType> result;
        for (auto l : list()) {
            auto opt = static_cast<bool>(options & l);
            if (opt) {
                result.append(l);
            }
        }
        return result;
    }




};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelNarratorMultimediaTypeHelper , kernel_narrator_multimedia_type_helper)




enum StatePlayerType {

    StatePlayerKernelState = 0,
    StatePlayerPositionAttitude = 1,
    StatePlayerSensingMedia = 2,
    StatePlayerNarration = 3,
    StatePlayerPhysInfo = 4,
    StatePlayerLipper = 5,
    StatePlayerFutureCheck = 6,
    StatePlayerStateConsensuses = 7,
    StatePlayerStateRawJson = 10

};

struct StatePlayerTypeHelper : public QMap<StatePlayerType, QString>
{
    StatePlayerTypeHelper()
    {
        operator[](StatePlayerKernelState) = "--GeneralState--";
        operator[](StatePlayerPositionAttitude) = "--Position/Attitude--";
        operator[](StatePlayerSensingMedia) = "--SensingMedia--";
        operator[](StatePlayerNarration) = "--Narration--";
        operator[](StatePlayerPhysInfo) = "--PhysInfo--";
        operator[](StatePlayerLipper) = "--Lipper--";
        operator[](StatePlayerFutureCheck) = "--FutureCheck--";
        operator[](StatePlayerStateConsensuses) = "--StateConsensuses--";
        operator[](StatePlayerStateRawJson) = "--RawJSON--";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(StatePlayerTypeHelper , state_player_type_display)

const int kernel_state_board_check_code_outdated_threshold = 20; // seconds

DECLARE_CONSTANT_QSTRING( func_state_play_type , "type")
DECLARE_CONSTANT_QSTRING( func_state_play_state_pack_alias ,"packAlias")
DECLARE_CONSTANT_QSTRING( func_state_play_state_pack_states , "states")
DECLARE_CONSTANT_QSTRING( func_state_play_state_pack_checks , "checks")
DECLARE_CONSTANT_QSTRING( func_state_play_state_consensuses , "stateCnsnsss")
DECLARE_CONSTANT_QSTRING( func_state_play_state_cnsnss_state , "stateCnsnssState")
DECLARE_CONSTANT_QSTRING( func_state_play_state_cnsnss_var , "stateCnsnssVar")
DECLARE_CONSTANT_QSTRING( func_state_play_state_cnsnss_value , "stateCnsnssValue")
DECLARE_CONSTANT_QSTRING( func_state_play_state_sensing_media , "sm")
DECLARE_CONSTANT_QSTRING( func_state_play_state_sensing_medias , "snsmds")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration_cpsgrsig , "cpsgrsig")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration_packs , "nrrtnPx")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration , "nrrtn")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration_chkcd , "nrrtnChkCode")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration_chklvl , "nrrtnChkLvl")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration_i18n , "nrrtnI18n")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration_priority , "priority")
DECLARE_CONSTANT_QSTRING( func_state_play_state_narration_mmoptions , "mmoptions")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_result , "ftrChkResult")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_cpsgrsig , "ftrChkCpSgrSig")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_info , "ftrChkInfo")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_info_i18n , "ftrChkInfoI18n")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_level , "ftrChkLevel")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_multimedia_options , "ftrChkMMoptions")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_expr , "expr")
DECLARE_CONSTANT_QSTRING( func_state_play_state_future_check_error , "error")

DECLARE_CONSTANT_QSTRING( func_call_code , "code")
DECLARE_CONSTANT_QSTRING( func_call_data , "data")
DECLARE_CONSTANT_QSTRING( func_call_feed , "feed")
DECLARE_CONSTANT_QSTRING( func_call_mssg , "mssg")
DECLARE_CONSTANT_QSTRING( func_call_prechecks , "prchks")
DECLARE_CONSTANT_QSTRING( func_call_prgrss , "prgrss")
DECLARE_CONSTANT_QSTRING( func_call_func , func_interface_func)
DECLARE_CONSTANT_QSTRING( func_call_voucher , "vchr")
DECLARE_CONSTANT_QSTRING( func_call_comboleft , "comboleft")

DECLARE_CONSTANT_QSTRING( kernel_engines , "engines")
DECLARE_CONSTANT_QSTRING( kernel_functions , "functions")
DECLARE_CONSTANT_QSTRING( kernel_function_alias , "alias")
DECLARE_CONSTANT_QSTRING( kernel_function_include , "include")
//DECLARE_CONSTANT_QSTRING( kernel_function_engine , "engine")

DECLARE_CONSTANT_QSTRING( kernel_runners , "runners")
DECLARE_CONSTANT_QSTRING( kernel_runner_type , "type")

DECLARE_CONSTANT_QSTRING( kernel_configvars , "configVars")
DECLARE_CONSTANT_QSTRING( kernel_configvars_cnsnss_expr_kernel_statenames , "cnsnssExprKernelStates")
DECLARE_CONSTANT_QSTRING( kernel_configvars_cnsnss_expr , "cnsnssExpr")

DECLARE_CONSTANT_QSTRING( kernel_configvars_vardefpack , "vardefpack")
DECLARE_CONSTANT_QSTRING( kernel_configvars_variables , "variables")
DECLARE_CONSTANT_QSTRING( kernel_configvars_consensus , "consensus")

DECLARE_CONSTANT_QSTRING( kernel_state_packs , "statePacks")
DECLARE_CONSTANT_QSTRING( kernel_state_reaction_expression , "stateReaxionExpr")
DECLARE_CONSTANT_QSTRING( kernel_state_monitor_expression , "stateMonitorExpr")
DECLARE_CONSTANT_QSTRING( kernel_state_fetch_type , "fetchType")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_alias , "packAlias")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_queue_size , "queueSize")
const     int kernel_state_pack_queue_size_default = 1;
DECLARE_CONSTANT_QSTRING( kernel_state_pack_src , "packSrc")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_src_type , "packSrcType")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_src_alias , "alias")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_states , "states")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_defs , "states")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_trigger_chain , "triggerChain")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_cycle_number , "cycleNumber")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_use_timestamp , "useTimestamp")
const     int kernel_state_pack_cycle_number_default = -1;
DECLARE_CONSTANT_QSTRING( kernel_state_pack_selfchecker , "selfChecker")

DECLARE_CONSTANT_QSTRING( kernel_state_pack_lazy_update_period_power , "power");
DECLARE_CONSTANT_QSTRING( kernel_state_pack_lazy_update_period_power_level_max , "powerLevelMax");
const qint8   kernel_state_pack_lazy_update_period_power_default = -1;
const qint8   kernel_state_pack_lazy_update_period_power_min = -1;
const qint8   kernel_state_pack_lazy_update_period_power_max = 16;
const double   kernel_state_pack_lazy_update_period_power_level_default = 0.0;
const double   kernel_state_pack_lazy_update_period_power_level_default_delta = 0.01;
const double   kernel_state_pack_lazy_update_period_power_level_max_default = 0.0;

DECLARE_CONSTANT_QSTRING( kernel_state_pack_checks , "stateChecks")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_check_code , "chkCode")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_check_user_code , "chkUserCode")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_check_info , "chkInfo")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_check_info_i18n , "chkInfoI18n")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_check_level , "chkLevel")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_check_bind_state_pack , "bindStatePack")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_check_bind_state_name , "bindStateName")

DECLARE_CONSTANT_QSTRING( kernel_state_pack_narrator_settings , "narratorSettings")

DECLARE_CONSTANT_QSTRING( kernel_state_pack_narrator_core , "narratorCore")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_narrator_core_cycle_interval , "narratorCycleInterval")
const int     kernel_state_pack_narrator_core_cycle_interval_default = 500;

DECLARE_CONSTANT_QSTRING( kernel_state_pack_narrators , "narrators")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_signature , "signature")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_activated , "activated")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_activated_with_phys_wk_status , "activatedWithPhysWkStatus")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_activation_bind_kernel_states , "activationBindKernelStates")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_activated_if , "activatedIf")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_state_pace_alias , "statePackAlias")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_state_name , "stateName")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_cpsgrsig , "cpsgrsig")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_priority , "priority")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_cycle , "cycle")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_narrator_multimedia_combotype , "mmcombotype")
const int kernel_state_pack_state_narraor_cycle_default = 1;
DECLARE_CONSTANT_QSTRING( kernel_state_narrator_separator , "/")

DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_name , "name")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_note , "note")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_writing_smm , "wsmm")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_reading_smm , "rsmm")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_force_unsigned , "unsgnd")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_consensus , "cnsnss")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_type , "type")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_trsf_type , "trsfType")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_eval_io_pref , "evalIoPref")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_monitor_eval_io_pref , "monitorEvalIoPref")

DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_passivation_period_power , "power");
const qint8 kernel_state_pack_state_passivation_period_power_default = -1;

const  qint64 kernel_state_pack_timestamp_ms_default = -1;
DECLARE_CONSTANT_QSTRING( kernel_state_pack_default_value , "defaultState")
const bool    kernel_state_default_bool = false;
const int     kernel_state_default_int = 0;
const double  kernel_state_default_double = 0.0;
DECLARE_CONSTANT_QSTRING( kernel_state_default_string , "")
DECLARE_CONSTANT_QBYTEARRAY(kernel_state_default_bytes,"")

DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_trsf , "trsf")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_trsf_cycled , "repeating")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_trsf_cycle_name_suffix_size , "nameSuffixSize")
const     int kernel_state_pack_state_trsf_cycle_name_suffix_size_default = 1;
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_trsf_cycle_params , "cycleParams")




DECLARE_CONSTANT_QSTRING( kernel_state_check_code_prefix , "SC")
const int kernel_state_check_code_suffix_width = 4;

DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_expr , "expr")
DECLARE_CONSTANT_QSTRING( kernel_state_pack_state_unit , "unit")
DECLARE_CONSTANT_QSTRING( kernel_state_snapshot , "snapshot")
DECLARE_CONSTANT_QSTRING( kernel_state_snapshot_hash , "snapshotHash")

DECLARE_CONSTANT_QSTRING( kernel_calling_scheduler_matrices , "callingSchedulerMatrices")
DECLARE_CONSTANT_QSTRING( kernel_calling_scheduler_matrix_signature , "matrixSignature")
DECLARE_CONSTANT_QSTRING( kernel_calling_scheduler_scheduled_func_aliases , "scheduledFuncAliases")
DECLARE_CONSTANT_QSTRING( kernel_calling_scheduler_the_matrix , "matrix")
DECLARE_CONSTANT_QSTRING( kernel_calling_plans , "callingPlans")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_func_alias , "funcAlias")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_input_cache , "inputCache")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_calling_gate , "callingGate")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_callgate_vars , "vars")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_callgate_expr , "expr")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_plan , "callingPlan")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_plan_mode , "mode")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_plan_settings , "settings")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_plan_settings_freqhz , "freqHz")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_plan_settings_times , "times")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_plan_settings_auto_start_play , "autoStartPlay")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_plan_settings_triggers_state_pack_alias , "triggers")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_note , "note")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_simplify_stream_json , "simplifyStreamJson")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_enable_dump_input_json , "enableDumpInputJSON")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_input_trsfs , "inputTransfers")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_output_trsfs , "outputTransfers")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_mssnxrt_type , "mssnxrttype")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_using_post_eval            , "usePostEval"              );
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_post_eval_in_states        , "postEvalInStates"         );
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_post_eval_out_states       , "postEvalOutStates"        );
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_post_eval_out_state_packs  , "postEvalOutStatePacks"    );
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_post_eval_expressions      , "postEvalExpressions"      );


DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgrs , "cpSgrs")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_order , "order")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_param_var_separator , ":")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_param_var_pack_separator , "|")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_param_var_display_separator , "/")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_combo , "combo")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_separators , "separators")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_input_type , "inputType")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_enable_input_cache , "enableInputCache")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_callable_by_button , "byButton")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_callable_by_menuaction , "byMenuAction")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_signature , "sig")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_dflt_jstr , "dfltjstr")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_dflt_jtyp , "dfltjtyp")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_stylmpp , "stylmpp")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_funclabel , "funclabel")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_callingfreq , "callingfreq")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_can_shared_in_swarm , "canSharedInSwarm")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_abbrcodes , "abbrCodes")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgrgrps , "csgrgrps")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vpp_varname , "varname")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vpp_padding_type , "paddingType")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vpp_padding_endianness , "endianness")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vpp_padding_order , "order")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_chains , "chns")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_chain_order , "chnOrder")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_chain_calling_deplay , "chnDeplay")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_chain_calling_sugar_sig , "chnCsgrSig")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_trggr_kcmds , "trgkcmds")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_trggr_kcmd , "trgkcmd")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_trggr_order , "trgorder")
const int kernel_calling_plan_csgr_trggr_prepostprecheck_border = 0;
const int kernel_calling_plan_csgr_trggr_prepostprocessinput_border = 1000;

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_keyed_dfltparams , "dfltParams")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_keyed_dfltparam_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_keyed_dfltparam_params , "params")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_keyed_dfltparam_param , "param")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_keyed_dfltparam_value , "value")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_keyed_dfltparam_mksidx , "mksidx")
const int kernel_calling_plan_csgr_keyed_dfltparam_mksidx_undef = -1;

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_for_engaging , "forEngaging")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_use_ftrchk , "useFtrChk")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk , "ftrChk")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_vars , "ftrChkVars")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_expr , "ftrChkExpr")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_delay , "ftrChkDelay")
const quint32 kernel_calling_plan_csgr_ftrchk_delay_default = 50;
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_map , "ftrChkMap")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_map_result , "fcr")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_map_note , "fcrNote")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_map_note_i18n , "fcrNoteI18n")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_map_note_level , "fcrLevel")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_ftrchk_map_mmoptions , "fcrMmopts")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechks , "prechks")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechk_sig , "prechkSig")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechk_plugin , "prechkPlgn")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechk_bndspastns , "prechkBndSpastns")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechk_condition , "prechkCondition")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechk_condition_switch  , "precheckConditionSwitch")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechk_condition_vars  , "precheckVars")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechk_condition_expr  , "precheckExpr")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechks_condprocd_switch_expr , "prechksCondProcdSwitchExpr")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechks_condprocd_vars , "prechksCondProcdVars")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_prechks_condprocd_exprs , "prechksCondProcdExprs")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_style_mappings , "stylmpps")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_style_mapping_state , "smsta")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_style_mapping_jo , "smjo")

DECLARE_CONSTANT_QSTRING( kernel_entitlement_settings , "entitlements")
DECLARE_CONSTANT_QSTRING( kernel_entitlement_activated , "entitlementActivated")

enum VmpRefValueIndex {

    VmpRefValueVarName = 0,
    VmpRefValuePDataType = 1,
    VmpRefValuePEndian = 2

};

//// order -> <varname, padding data type, padding endianness>
//typedef std::tuple<QString, aos::VdpMappingPaddingDataType, aos::VdpMappingPaddingEndiannessType> VmpRefTuple;
//// variable mapping reference
//typedef QMap<int, VmpRefTuple> VmpRef;



typedef QMap<int, QJsonObject> PaddingPackMap;

enum VdpParamsMappingValueIndex {

    VdpParamsMappingValueMsgkeyHex = 0,
    VdpParamsMappingValueParameter = 1,
    VdpParamsMappingValuePDataType = 2,
    VdpParamsMappingValuePEndian = 3,
    VdpParamsMappingValueOrder = 4

};

//// item: <msgkeyhex, param, padding data type, padding endianness, order>
//typedef std::tuple<QByteArray, QString, aos::VdpMappingPaddingDataType, aos::VdpMappingPaddingEndiannessType, int> VdpParamsMappingValue;
//// list<mapping item>
//typedef QList<VdpParamsMappingValue> VdpParamsMappingValuePack;
//// varname --> list<mapping item>
//typedef QMap<QString, VdpParamsMappingValuePack> VdpParamsMapping;


DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vdp_params_mapping , "paramsMapping")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vdp_params_mapping_var , "pMapVar")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vdp_params_mapping_code , "pMapCode")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_params_mapping_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_params_mapping_pack , "mapping")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_vardefpack , "vdp")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_activation_condition , "condition")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_activation_bind_state , "actbindsta")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_conversion_code , "convcode")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_variable_kstate_mapping , "varKstaMapping")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_variable_kstate_mapping_var , "vkMapVar")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_csgr_variable_kstate_mapping_kss , "vkMapkss")

DECLARE_CONSTANT_QSTRING( kernel_calling_groups , "callingGroups")

DECLARE_CONSTANT_QSTRING( kernel_calling_plan_funclabel , "funcLabel")
DECLARE_CONSTANT_QSTRING( kernel_calling_plan_funcgroups , "funcGroups")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_type , "type")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_method , "transferMethod")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_sugars , "transferSugars")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_submodes , "submodes")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_sugar_param_name , "sugaredParamName")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_sugar_bitmask , "sugaredBitmask")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_sugar_state_name , "stateName")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_state_pack_alias , "statePackAlias")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_output_seek_msgkey_index , "outputSeek")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_output_seek_frame_index , "frameSeek")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_sugar_cvcode , "cvcode")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_sugar_cvtype , "cvtype")
DECLARE_CONSTANT_QSTRING( kernel_calling_dto_transfer_sugar_whole_frame_mapping , "wholeFrameMapping")

DECLARE_CONSTANT_QSTRING( kernel_general , "general")
DECLARE_CONSTANT_QSTRING( kernel_general_signature , "signature")
DECLARE_CONSTANT_QSTRING( kernel_general_version , "version")
DECLARE_CONSTANT_QSTRING( kernel_general_timestamp , "timestamp")
DECLARE_CONSTANT_QSTRING( kernel_general_name , "name")
DECLARE_CONSTANT_QSTRING( kernel_general_note , "note")

DECLARE_CONSTANT_QSTRING( kernel_general_avatar , "avatar")
DECLARE_CONSTANT_QSTRING( kernel_general_icon , "icon")
DECLARE_CONSTANT_QSTRING( kernel_general_thumbnail , "thumbnail")

DECLARE_CONSTANT_QSTRING( kernel_general_missionable , "missionable")
DECLARE_CONSTANT_QSTRING( kernel_general_soloable , "soloable")
DECLARE_CONSTANT_QSTRING( kernel_general_locatable , "locatable")
DECLARE_CONSTANT_QSTRING( kernel_general_manually_checkable , "manuallycheckable")

const int kernel_sensing_media_refresh_interval = 500;
DECLARE_CONSTANT_QSTRING( kernel_sensing_medias , "sensingMedias")
DECLARE_CONSTANT_QSTRING( kernel_sensing_media_name , "name")
DECLARE_CONSTANT_QSTRING( kernel_sensing_media_plugin , "plugin")
DECLARE_CONSTANT_QSTRING( kernel_sensing_media_signture , "signture")
DECLARE_CONSTANT_QSTRING( kernel_sensing_media_driving_state_separator , "#")
DECLARE_CONSTANT_QSTRING( kernel_sensing_media_driving_state_pack_separator , ".")
DECLARE_CONSTANT_QSTRING( kernel_sensing_media_driving_state_key_val , ":")

DECLARE_CONSTANT_QSTRING( kernel_modes , "kernelModes")
DECLARE_CONSTANT_QSTRING( kernel_mode_parent_path , "ppath")
DECLARE_CONSTANT_QSTRING( kernel_mode_name , "name")
DECLARE_CONSTANT_QSTRING( kernel_mode_order , "order")
DECLARE_CONSTANT_QSTRING( kernel_mode_major , "major")
DECLARE_CONSTANT_QSTRING( kernel_mode_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING( kernel_mode_icon , "icon")
DECLARE_CONSTANT_QSTRING( kernel_mode_funcgroup_abbrcodes , "abbrCodes")
DECLARE_CONSTANT_QSTRING( kernel_mode_statepack_name , "pn")
DECLARE_CONSTANT_QSTRING( kernel_mode_statepack_state , "sn")
DECLARE_CONSTANT_QSTRING( kernel_mode_activation_condition , "condition")
DECLARE_CONSTANT_QSTRING( kernel_mode_always_activated , "alwaysActivated")
DECLARE_CONSTANT_QSTRING( kernel_mode_events , "events")
DECLARE_CONSTANT_QSTRING( kernel_mode_event_sig , "evSig")
DECLARE_CONSTANT_QSTRING( kernel_mode_event_active_if_vars , "evActiveIfVars")
DECLARE_CONSTANT_QSTRING( kernel_mode_event_active_if_expr , "evActiveIfExpr")
DECLARE_CONSTANT_QSTRING( kernel_mode_event_info_filler_vars , "evInfoFillerVars")
DECLARE_CONSTANT_QSTRING( kernel_mode_event_info_en , "evInfoEn")
DECLARE_CONSTANT_QSTRING( kernel_mode_event_info_i18n , "evInfoI18n")
DECLARE_CONSTANT_QSTRING( kernel_mode_event_cpsgrsig , "evCpsgrsig")

DECLARE_CONSTANT_QSTRING( kernel_funcgroups , "funcGroups")
DECLARE_CONSTANT_QSTRING( kernel_funcgroup_abbrcode , "abbrCode")
DECLARE_CONSTANT_QSTRING( kernel_funcgroup_display_en , "displayEn")
DECLARE_CONSTANT_QSTRING( kernel_funcgroup_display_i18n , "displayI18n")
DECLARE_CONSTANT_QSTRING( kernel_funcgroup_note , "note")

DECLARE_CONSTANT_QSTRING( kernel_cards , "cards")
DECLARE_CONSTANT_QSTRING( kernel_card_groups , "cardGroups")
DECLARE_CONSTANT_QSTRING( kernel_card_content , "cardContent")
DECLARE_CONSTANT_QSTRING( kernel_card_content_hash , "cardContentHash")

DECLARE_CONSTANT_QSTRING( kernel_initial_states , "states0")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_initial_location , "location0")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_final_location , "locationn")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_fnwk_alias_instantiators , "fnwkAliasInstantiators")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_waypoint_filepath , "waypointFilepath")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_layout_json_text , "layoutJsonText")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_compatible_versions , "compatibleVersions")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_entity_signature , "entityModelCode")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_serial_number , "serialNumber")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_user_note , "userNote")
DECLARE_CONSTANT_QSTRING( kernel_initial_states_serial_number_ex , "serialNumberEx")

DECLARE_CONSTANT_QSTRING( kernel_missions , "missions")

DECLARE_CONSTANT_QSTRING( kernel_fnwk_aliases , "fnwkAliases")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_map , "fnwkAliasMap")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_alias , "alias")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_settingskey , "settingskey")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_note , "note")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_cyphering_by_default , "cypheringByDefault")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_enable_cyphering , "enableCypher")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_cyphering_script , "encScript")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_alias_is_dominant , "isDominant")

DECLARE_CONSTANT_QSTRING( kernel_link_filters , "linkFilters")
DECLARE_CONSTANT_QSTRING( kernel_link_decorators , "linkDecorators")

DECLARE_CONSTANT_QSTRING( kernel_fnwk_lua_code_bytes , "bytes")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_lua_code_cypher , "cypher")
DECLARE_CONSTANT_QSTRING( kernel_fnwk_lua_code_decypher , "decypher")




DECLARE_CONSTANT_QSTRING( kernel_instantiator_aoskernel , instantiator_kernel_name_aoskernel)
DECLARE_CONSTANT_QSTRING( kernel_instantiator_fmnwk_regex , instantiator_fmnwk_name_regex)
DECLARE_CONSTANT_QSTRING( kernel_instantiator_runner_regex , instantiator_runner_name_regex)
DECLARE_CONSTANT_QSTRING( instantiator_keyedurls , "keyedUrls")
DECLARE_CONSTANT_QSTRING( instantiator_guide , "guide")
DECLARE_CONSTANT_QSTRING( instantiator_policy , "policy")

DECLARE_CONSTANT_QSTRING( kernel_insinfo_tmpl , "insInfoTmpl")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_insctx , "instanceContext")

DECLARE_CONSTANT_QSTRING( kernel_insinfo_insname , "insName")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_insidsn , "idsn")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_insnote , "insNote")

DECLARE_CONSTANT_QSTRING( kernel_insinfo_refidseq0 , "refIdSeq0")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_refport0 , "refPort0")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_instantiators , "instantiators")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_instantiator_name , "name")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_initial_state , "states0")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_instantiator_instantiator , "instantiator")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_instantiator_keyedurls , "keyedUrls")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_instantiator_inssnippet , "insSnippet")
DECLARE_CONSTANT_QSTRING( kernel_insinfo_instantiator_port_policy , "portPolicy")

// only for match not for check, e.g.: udp://127.0.0.1:6000 will match
DECLARE_CONSTANT_QSTRING( url_regex_for_match , "[a-zA-Z]+:\\/\\/\\b(?:(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\.){3}(?:25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\\b:\\d*")

DECLARE_CONSTANT_QSTRING( kernel_runner_instantiated_by , "instantiatedBy")
DECLARE_CONSTANT_QSTRING( kernel_runner_instantiation_code , "instantiationCode")
DECLARE_CONSTANT_QSTRING( kernel_runner_instcode_name , "name")
DECLARE_CONSTANT_QSTRING( kernel_runner_instcode_keyedurls_codes , "keyedUrlsCode")
DECLARE_CONSTANT_QSTRING( kernel_runner_instantiator , "instantiator")
DECLARE_CONSTANT_QSTRING( kernel_runner_instantiator_ref , "instantiatorRef")

DECLARE_CONSTANT_QSTRING( aos_kernel_plugins_results , "results")
DECLARE_CONSTANT_QSTRING( aos_kernel_plugins_result_signature , "signature")
DECLARE_CONSTANT_QSTRING( aos_kernel_plugins_result_topic , "topic")
DECLARE_CONSTANT_QSTRING( aos_kernel_plugins_result_topic_i18n , "topicI18n")
DECLARE_CONSTANT_QSTRING( aos_kernel_plugins_result_suggest_tmpl , "suggest")
DECLARE_CONSTANT_QSTRING( aos_kernel_plugins_result_suggest_i18n_tmpl , "suggestI18n")
DECLARE_CONSTANT_QSTRING( aos_kernel_plugins_notes , "notes")

DECLARE_CONSTANT_QSTRING( instree_insname , "insname")
DECLARE_CONSTANT_QSTRING( instree_idsn , "idsn")
DECLARE_CONSTANT_QSTRING( instree_knlmd , "knlmd")
DECLARE_CONSTANT_QSTRING( instree_freq , "freq")
DECLARE_CONSTANT_QSTRING( instree_ks0 , "ks0")
DECLARE_CONSTANT_QSTRING( instree_pid , "pid")
DECLARE_CONSTANT_QSTRING( instree_urls , "urls")
DECLARE_CONSTANT_QSTRING( instree_status , "status")
DECLARE_CONSTANT_QSTRING( instree_poisoned , "poisoned")
DECLARE_CONSTANT_QSTRING( instree_client , "client")
// KERNEL_STATUS_TO_HEARTBEAT_STEP 16
DECLARE_CONSTANT_QSTRING( instree_firmnetwork_status , "fnwkStatus")
DECLARE_CONSTANT_QSTRING( instree_heartbeat_status , "hbStatus")
DECLARE_CONSTANT_QSTRING( instree_location , "location")

DECLARE_CONSTANT_QSTRING( instree_kkey , "kkey")
DECLARE_CONSTANT_QSTRING( instree_basename , "basename")
DECLARE_CONSTANT_QSTRING( instree_kpath , "kpath")
DECLARE_CONSTANT_QSTRING( instree_kinfo , "kinfo")
DECLARE_CONSTANT_QSTRING( instree_kcfgvds , "kcfgvds")
DECLARE_CONSTANT_QSTRING( instree_items , "items")
DECLARE_CONSTANT_QSTRING( instree_instances , "instances")
DECLARE_CONSTANT_QSTRING( instree_takenrate , "takenrate")

DECLARE_CONSTANT_QSTRING( insbook_cmd , "cmd")
DECLARE_CONSTANT_QSTRING( insaosk_aosks , "aosks")
DECLARE_CONSTANT_QSTRING( naosk , "naosk") // number of aosk server container
DECLARE_CONSTANT_QSTRING( synctimer_interval , "interval")
DECLARE_CONSTANT_QSTRING( sibling_detector_enabled , "siblingDetectorEnabled")
DECLARE_CONSTANT_QSTRING( insaosk_pclient , "pclient")

DECLARE_CONSTANT_QSTRING( self_loop_back_localhost , "localhost")
DECLARE_CONSTANT_QSTRING( self_loop_back_127_0_0_1 , "127.0.0.1")

DECLARE_CONSTANT_QSTRING( runners_guide , "guide")
DECLARE_CONSTANT_QSTRING( runners_runner_dir , "runnerDir")
DECLARE_CONSTANT_QSTRING( runners_runner_file , "runnerFile")

DECLARE_CONSTANT_QSTRING( component_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING( component_msgkeyname , "msgkeyname")
DECLARE_CONSTANT_QSTRING( component_phase_wildcard , "wildcard")

DECLARE_CONSTANT_QSTRING( run_guard_key_mantle , "OH0FmmaAWjWoBmiQ3Vu5")
//DECLARE_CONSTANT_QSTRING( run_guard_violation_info , QString("%1%2%3").arg("Another application with ").arg(aos::run_guard_key_mantle).arg("is running. Stop the app first and retry start."))
DECLARE_CONSTANT_QSTRING( run_guard_violation_info , "Another application with OH0FmmaAWjWoBmiQ3Vu5is running. Stop the app first and retry start.")

DECLARE_CONSTANT_QSTRING( link_filter_decorator_link_voucher , "linkVoucher")
DECLARE_CONSTANT_QSTRING( link_filter_decorator_msgkeys_accepted , "msgkeysAccepted")
DECLARE_CONSTANT_QSTRING( link_filter_decorator_frama_parameters , "framaParams")
DECLARE_CONSTANT_QSTRING( link_filter_decorator_knlstns , "kernelStateNames")
DECLARE_CONSTANT_QSTRING( link_filter_decorator_expression , "expression")
DECLARE_CONSTANT_QSTRING( link_filter_decorator_engine , "engine")


DECLARE_CONSTANT_QSTRING( sf_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING( sf_msgkey_start_index , "startIndex")
DECLARE_CONSTANT_QSTRING( sf_msgkey_width , "width")

DECLARE_CONSTANT_QSTRING( sf_length , "length")
DECLARE_CONSTANT_QSTRING( sf_length_bytes_start_index , "lengthBytesStartIndex")
DECLARE_CONSTANT_QSTRING( sf_length_bytes_width , "lengthBytesWidth")
DECLARE_CONSTANT_QSTRING( sf_max_frame_buffer_capacity , "maxFrameBufferCapacity")

DECLARE_CONSTANT_QSTRING( sf_payload2frame_length_correction , "lengthCorrection")
const int FRAME_PAYLOAD_TO_FRAME_LENGTH_CORRECTION_DEFAULT = 0;

DECLARE_CONSTANT_QSTRING( sf_framing_head , "framingHead")

DECLARE_CONSTANT_QSTRING( sf_checksum , "checksum")
DECLARE_CONSTANT_QSTRING( sf_enabled , "enabled")
DECLARE_CONSTANT_QSTRING( sf_checksum_plugin , "plugin")
DECLARE_CONSTANT_QSTRING( sf_start_index_to_check , "startIndexToCheck")
DECLARE_CONSTANT_QSTRING( sf_end_index_to_check , "endIndexToCheck")
DECLARE_CONSTANT_QSTRING( sf_checksum_start_index , "checksumStartIndex")
DECLARE_CONSTANT_QSTRING( sf_checksum_width , "checksumWidth")

DECLARE_CONSTANT_QSTRING( sf_is_little_endian , "isLittleEndian")

DECLARE_CONSTANT_QSTRING( actor_roles_info_name , "__RoleInfo__")

DECLARE_CONSTANT_QSTRING( knllppr_lippers , "lippers")
DECLARE_CONSTANT_QSTRING( knllppr_lipper_plugin_name , "lipperPlugin")
DECLARE_CONSTANT_QSTRING( knllppr_state_mappings , "lipperStateMappings")
DECLARE_CONSTANT_QSTRING( knllppr_state_mapping_lipper_state , "lipperState")
DECLARE_CONSTANT_QSTRING( knllppr_state_mapping_kernel_state , "kernelState")
const int knllppr_tlfp_undef_index = -1;

struct LinkChecksumSetting {

    void from_json(const QJsonObject& checksum_jo) {
        this->checksum_enabled = checksum_jo[sf_enabled].toBool();
        this->checksum_plugin = checksum_jo[sf_checksum_plugin].toString();
        this->start_index_to_checksum = checksum_jo[sf_start_index_to_check].toInt();
        this->end_index_to_checksum = checksum_jo[sf_end_index_to_check].toInt();
        this->checksum_start_index = checksum_jo[sf_checksum_start_index].toInt();
        this->checksum_width = checksum_jo[sf_checksum_width].toInt();
    }
    void to_json(QJsonObject& checksum_jo) {
        checksum_jo[sf_enabled] = this->checksum_enabled;
        checksum_jo[sf_checksum_plugin] = this->checksum_plugin ;
        checksum_jo[sf_start_index_to_check] = this->start_index_to_checksum;
        checksum_jo[sf_end_index_to_check] = this->end_index_to_checksum;
        checksum_jo[sf_checksum_start_index] = this->checksum_start_index;
        checksum_jo[sf_checksum_width] = this->checksum_width;
    }

    int start_index_to_checksum;
    int end_index_to_checksum;
    int checksum_start_index;
    int checksum_width;
    bool checksum_enabled;
    QString checksum_plugin;

};

struct SimpleFramingData {

    void from_json(QJsonObject jo){
        // user defined settings json initialization goes below:
        this->frame_head =  QByteArray::fromHex(jo[sf_framing_head].toString().toUtf8());
        this->is_little_endian = jo[sf_is_little_endian].toBool();
        this->frame_length = jo[sf_length].toInt();
        this->frame_or_payload_length_bytes_start_index = jo[sf_length_bytes_start_index].toInt();
        this->frame_or_payload_length_bytes_width = jo[sf_length_bytes_width].toInt();
        this->frame_payload_length_to_frame_length_correction =
            jo[sf_payload2frame_length_correction].toInt(aos::FRAME_PAYLOAD_TO_FRAME_LENGTH_CORRECTION_DEFAULT);

        QJsonObject msgkey_jo = jo[sf_msgkey].toObject();
        this->msgkey_start_index = msgkey_jo[sf_msgkey_start_index].toInt();
        this->msgkey_width = msgkey_jo[sf_msgkey_width].toInt();

        QJsonObject checksum_jo = jo[sf_checksum].toObject();
        css.from_json(checksum_jo);
    }

    void to_json(QJsonObject& jo) {
        jo[sf_framing_head] = QString(this->frame_head.toHex());
        jo[sf_is_little_endian] = this->is_little_endian;
        jo[sf_length] = this->frame_length;
        jo[sf_length_bytes_start_index] = this->frame_or_payload_length_bytes_start_index ;
        jo[sf_length_bytes_width] = this->frame_or_payload_length_bytes_width;
        jo[sf_payload2frame_length_correction] = this->frame_payload_length_to_frame_length_correction;

        QJsonObject msgkey_jo;
        msgkey_jo[sf_msgkey_start_index] = this->msgkey_start_index ;
        msgkey_jo[sf_msgkey_width] = this->msgkey_width;
        jo[sf_msgkey] = msgkey_jo;

        QJsonObject checksum_jo;
        css.to_json(checksum_jo);
        jo[sf_checksum] = checksum_jo;

    }

    QByteArray frame_head;
    int frame_length = aos::FRAME_LENGTH_FIXED_DISABLED;
    int frame_or_payload_length_bytes_start_index;
    int frame_or_payload_length_bytes_width;
    int frame_payload_length_to_frame_length_correction = aos::FRAME_PAYLOAD_TO_FRAME_LENGTH_CORRECTION_DEFAULT;


    LinkChecksumSetting css;

    int msgkey_start_index;
    int msgkey_width;

    bool is_little_endian;

};

struct LengthFramingSettings {

    void from_json(QJsonObject jo){
        // user defined settings json initialization goes below:
        this->is_little_endian = jo[sf_is_little_endian].toBool();
        this->frame_length = jo[sf_length].toInt();
        this->frame_length_bytes_start_index = jo[sf_length_bytes_start_index].toInt();
        this->frame_length_bytes_width = jo[sf_length_bytes_width].toInt();
        this->max_frame_buffer_capacity = jo[sf_max_frame_buffer_capacity].toInt();

        QJsonObject msgkey_jo = jo[sf_msgkey].toObject();
        this->msgkey_start_index = msgkey_jo[sf_msgkey_start_index].toInt();
        this->msgkey_width = msgkey_jo[sf_msgkey_width].toInt();

        //        QJsonObject checksum_jo = jo[sf_checksum].toObject();
        //        css.from_json(checksum_jo);
    }
    void to_json(QJsonObject& jo) {

        jo[sf_is_little_endian] = this->is_little_endian;
        jo[sf_length] = this->frame_length;
        jo[sf_length_bytes_start_index] = this->frame_length_bytes_start_index ;
        jo[sf_length_bytes_width] = this->frame_length_bytes_width;
        jo[sf_max_frame_buffer_capacity] = this->max_frame_buffer_capacity;

        QJsonObject msgkey_jo;
        msgkey_jo[sf_msgkey_start_index] = this->msgkey_start_index ;
        msgkey_jo[sf_msgkey_width] = this->msgkey_width;
        jo[sf_msgkey] = msgkey_jo;

        //        QJsonObject checksum_jo;
        //        css.to_json(checksum_jo);
        //        jo[sf_checksum] = checksum_jo;

    }

    int frame_length = aos::FRAME_LENGTH_FIXED_DISABLED;
    int frame_length_bytes_start_index;
    int frame_length_bytes_width;

    //    LinkChecksumSetting css;

    int msgkey_start_index;
    int msgkey_width;

    // max frame buffer capacity
    int max_frame_buffer_capacity = 65535;

    bool is_little_endian;

};

enum KernelInfoIssueType {

    KNL_INFO_ISSUE_INFO = 0,
    KNL_INFO_ISSUE_WARN = 1,
    KNL_INFO_ISSUE_ERRO = 2
};


struct KernelInfoIssueTypeHelper : public QMap<aos::KernelInfoIssueType, QString>
{
    KernelInfoIssueTypeHelper()
    {
        operator[](aos::KNL_INFO_ISSUE_INFO) = "[INFO]";
        operator[](aos::KNL_INFO_ISSUE_WARN) = "[WARN]";
        operator[](aos::KNL_INFO_ISSUE_ERRO) = "[ERRO]";
    }

    static QList<aos::KernelInfoIssueType> list()
    {
        return QList<aos::KernelInfoIssueType>()
               << KNL_INFO_ISSUE_INFO
               << KNL_INFO_ISSUE_WARN
               << KNL_INFO_ISSUE_ERRO
            ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelInfoIssueTypeHelper , kernel_info_issue_type_helper)

struct KernelInfoIssueNameHelper : public QMap<QString, aos::KernelInfoIssueType>
{
    KernelInfoIssueNameHelper()
    {
        operator[]("[INFO]") = KNL_INFO_ISSUE_INFO;
        operator[]("[WARN]") = aos::KNL_INFO_ISSUE_WARN;
        operator[]("[ERRO]") = aos::KNL_INFO_ISSUE_ERRO;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelInfoIssueNameHelper , kernel_info_issue_name_helper)

//                 kissue type,              kissue note, kissue note i18n
typedef std::tuple<aos::KernelInfoIssueType, QString, QString> KernelIssueTypeInfo;
//       kissue code
typedef QMap<QString, KernelIssueTypeInfo> KernelIssueTypeMap;

DECLARE_CONSTANT_QSTRING( kernel_issue_code_undefined , "KE000")

DECLARE_CONSTANT_QSTRING( kernel_issues , "kissues")
DECLARE_CONSTANT_QSTRING( kernel_issue_code , "code")
DECLARE_CONSTANT_QSTRING( kernel_issue_type , "type")
DECLARE_CONSTANT_QSTRING( kernel_issue_note , "note")
DECLARE_CONSTANT_QSTRING( kernel_issue_note_i18n , "noteI18n")

enum KernelPhysicalWorkingStatus {

    KernelPhysicalWorkingUndefined = -1,
    KernelPhysicalWorkingIdle      =  0,
    KernelPhysicalWorkingEngaging  =  1

};

enum TransferMethodOutputStatePackTupleIndex {
    TransferMethodOutputStatePackTupleParamNameEx = 0,
    TransferMethodOutputStatePackTupleStateNote,
    TransferMethodOutputStatePackTupleStateType,
    TransferMethodOutputStatePackTupleFrameSeekIndex,
    TransferMethodOutputStatePackTupleMsgkeySeekIndex,
    TransferMethodOutputStatePackTupleBitmask,
    TransferMethodOutputStatePackTupleConvTypeName
};

//           param name       state name, state note, kernel state typename, sugar index, bitmask conversion name
//typedef std::tuple<QString, QString, aos::KernelStateDataType, int, QByteArray,  QString> TransferMethodOutputStatePack;
//typedef QList<TransferMethodOutputStatePack> TransferMethodOutputStatePackList;
//typedef QMap<QString, TransferMethodOutputStatePackList> TransferMethodOutputStatePackMapping;

//           ATTENTION, state name/param name reversed
//           state name
typedef QMap<QString, std::tuple<QString, // param name,
                                 QString, // state note,
                                 aos::KernelStateDataType, // kernel state typename,
                                 int, // frame seek index
                                 int, // sugar index,
                                 QByteArray, // bitmask,
                                 QString // conversion name
                                 >> TransferMethodOutputStatePackMappingResult;

DECLARE_CONSTANT_QSTRING( tsfmtd_statepackmapping_dummy_state_to_update , "state_")
DECLARE_CONSTANT_QSTRING( tsfmtd_statepackmapping_dummy_param_to_update , "param_")
const double kernel_instance_info_freq_default = -1.0;
const qint64 kernel_instance_info_pid_default = -1;
const quint16 kernel_instance_info_refport_default = 0;

enum KERNEL_COMPONENT_TYPE {


    KERNEL_COMPONENT_NEUTRAL = 0,
    KERNEL_COMPONENT_AS_CALLING_PLAN_INPUT = 1,
    KERNEL_COMPONENT_AS_CALLING_PLAN_OUTPUT = 2,
    KERNEL_COMPONENT_HEARTBEAT_TRG = 10,
    KERNEL_COMPONENT_KERNELSTA_TRG = 20,
    KERNEL_COMPONENT_STA_TRGGR_CHN = 30,
    KERNEL_COMPONENT_STA_REACTOR_I = 40,
    KERNEL_COMPONENT_STA_REACTOR_O = 50,
    KERNEL_COMPONENT_STA_CALLING_GATE = 60,


};

struct KERNEL_COMPONENT_TYPE_HELPER : public QMap<aos::KERNEL_COMPONENT_TYPE, QString>
{
    KERNEL_COMPONENT_TYPE_HELPER()
    {
        operator[](aos::KERNEL_COMPONENT_NEUTRAL) = "neutral";
        operator[](aos::KERNEL_COMPONENT_AS_CALLING_PLAN_INPUT) = "as calling plan input";
        operator[](aos::KERNEL_COMPONENT_AS_CALLING_PLAN_OUTPUT) = "as calling plan output";
        operator[](aos::KERNEL_COMPONENT_HEARTBEAT_TRG) = "trigger by heartbeat";
        operator[](aos::KERNEL_COMPONENT_KERNELSTA_TRG) = "trigger by state pack";
        operator[](aos::KERNEL_COMPONENT_STA_TRGGR_CHN) = "in state pack trigger chain";
        operator[](aos::KERNEL_COMPONENT_STA_REACTOR_I) = "state pack as state reactor input";
        operator[](aos::KERNEL_COMPONENT_STA_REACTOR_O) = "state pack as state reactor output";
        operator[](aos::KERNEL_COMPONENT_STA_CALLING_GATE) = "state pack as calling gate";

    }

    static QList<aos::KERNEL_COMPONENT_TYPE> list()
    {
        return QList<aos::KERNEL_COMPONENT_TYPE>()
               << KERNEL_COMPONENT_NEUTRAL
               << KERNEL_COMPONENT_AS_CALLING_PLAN_INPUT
               << KERNEL_COMPONENT_AS_CALLING_PLAN_OUTPUT
               << KERNEL_COMPONENT_HEARTBEAT_TRG
               << KERNEL_COMPONENT_KERNELSTA_TRG
               << KERNEL_COMPONENT_STA_TRGGR_CHN
               << KERNEL_COMPONENT_STA_REACTOR_I
               << KERNEL_COMPONENT_STA_REACTOR_O
               << KERNEL_COMPONENT_STA_CALLING_GATE
            ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KERNEL_COMPONENT_TYPE_HELPER , kernel_component_type_helper)

DECLARE_CONSTANT_QSTRING( state_chaining_neutral_sign , "[*]")
DECLARE_CONSTANT_QSTRING( state_chaining_streaming_sign , ">>")
DECLARE_CONSTANT_QSTRING( state_chaining_from_reactor_output , "[Expr. -> Out]")
DECLARE_CONSTANT_QSTRING( state_chaining_to_reactor_input , "[In -> Expr.]")
DECLARE_CONSTANT_QSTRING( state_chaining_reactor , "[RX]")
DECLARE_CONSTANT_QSTRING( state_chaining_heartbeat , "[HB]")
DECLARE_CONSTANT_QSTRING( state_chaining_heartbeating_note , "HeartBeat Driven...")
DECLARE_CONSTANT_QSTRING( state_chaining_calling_plan , "[CP]")
DECLARE_CONSTANT_QSTRING( state_chaining_state_pack_alias , "[SPA]")



struct KernelComponentBlob {

    QString direction;
    QString keyedname;
    QString note;
    int level;
    KERNEL_COMPONENT_TYPE type;


    KernelComponentBlob()
        : direction()
        , keyedname()
        , note()
        , level()
        , type() {}

    KernelComponentBlob(const QString& direction,
                        const QString& keyedname,
                        const QString& note,
                        const int level,
                        const KERNEL_COMPONENT_TYPE type)
        : direction(direction)
        , keyedname(keyedname)
        , note(note)
        , level(level)
        , type(type) {}

    KernelComponentBlob(const KernelComponentBlob& t)
        : direction(t.direction)
        , keyedname(t.keyedname)
        , note(t.note)
        , level(t.level)
        , type(t.type) {}

    KernelComponentBlob& operator=(const KernelComponentBlob& t) {
        this->direction = t.direction;
        this->keyedname = t.keyedname;
        this->note = t.note;
        this->level = t.level;
        this->type = t.type;
        return *this;
    }

    static QString build_direction(const QString& src,
                                   const QString& dst) {
        return QString("%1%2%3").arg(src).arg(state_chaining_streaming_sign).arg(dst);
    }

    static QString build_direction(const QString& srcsign,
                                   const QString& src,
                                   const QString& dstsign,
                                   const QString& dst) {
        return QString("%1%2%3%4%5").arg(srcsign).arg(src).arg(state_chaining_streaming_sign).arg(dstsign).arg(dst);
    }


};

typedef QList<KernelComponentBlob> KernelComponentBlobList;


DECLARE_CONSTANT_QSTRING( login_user_regex , "u[0-9]{11}")

typedef int SensingMediaLabelType;
enum SensingMediaSpecial {

    SMS_SensingMedia_Undefined                  = -1,
    SMS_MSSN_GeneralMissionPoints               = 0,
    SMS_MSSN_GeneralReturn2HomePoints           = 1,
    SMS_MSSN_CmdDrivenReturn2HomePoints         = 2,
    SMS_MSSN_RuntimeReturn2HomePoints           = 3,
    SMS_DRN_DroneIdentityZone                   = 1000,
    SMS_PYLD_PodScreenProjection                = 2000,
    SMS_PYLD_CameraSnapshotLocationPoints       = 2100

};

enum SensingMediaPhysicalType {

    E_SMD_PHYS_TYPE_UNDEFINED                              = -1,
    E_SMD_PHYS_TYPE_COMMON_SOLID_GEOMETRY                  = 0,
    E_SMD_PHYS_TYPE_BUSINESS_VIRTUAL                       = 1,
    E_SMD_PHYS_TYPE_MECHANICAL_WAVE                        = 1000,

    E_SMD_PHYS_TYPE_EM_WAVE_GENERAL                        = 2000,
    E_SMD_PHYS_TYPE_EM_WAVE_SIMPLE_SENSOR                  = 2001,
    E_SMD_PHYS_TYPE_EM_WAVE_RECEIVER                       = 2002,
    E_SMD_PHYS_TYPE_EM_WAVE_TRANSMITTER                    = 2003,
    E_SMD_PHYS_TYPE_EM_WAVE_ANTENNA                        = 2004,
    E_SMD_PHYS_TYPE_EM_WAVE_RADAR                          = 2005,
    E_SMD_PHYS_TYPE_EM_WAVE_GENERAL_X                      = 2099,

    E_SMD_PHYS_TYPE_VISIBLE_LIGHT                          = 3003,
    E_SMD_PHYS_TYPE_LASER                                  = 3001

};

struct SensingMediaPhysicalTypeHelper : public QMap<aos::SensingMediaPhysicalType, QString>
{
    SensingMediaPhysicalTypeHelper()
    {
        operator[](aos::E_SMD_PHYS_TYPE_UNDEFINED)                              = "UNDEFINED";
        operator[](aos::E_SMD_PHYS_TYPE_COMMON_SOLID_GEOMETRY)                  = "COMMON_SOLID_GEOM";
        operator[](aos::E_SMD_PHYS_TYPE_BUSINESS_VIRTUAL)                       = "BUSINESS_VIRTUAL";
        operator[](aos::E_SMD_PHYS_TYPE_MECHANICAL_WAVE)                        = "MECHANICAL_WAVE";
        operator[](aos::E_SMD_PHYS_TYPE_EM_WAVE_SIMPLE_SENSOR)                  = "EM_WAVE_SIMPLE_SENSOR";
        operator[](aos::E_SMD_PHYS_TYPE_EM_WAVE_RECEIVER)                       = "EM_WAVE_RECEIVER";
        operator[](aos::E_SMD_PHYS_TYPE_EM_WAVE_TRANSMITTER)                    = "EM_WAVE_TRANSMITTER";
        operator[](aos::E_SMD_PHYS_TYPE_EM_WAVE_ANTENNA)                        = "EM_WAVE_ANTENNA";
        operator[](aos::E_SMD_PHYS_TYPE_EM_WAVE_RADAR)                          = "EM_WAVE_RADAR";
        operator[](aos::E_SMD_PHYS_TYPE_VISIBLE_LIGHT)                          = "VISIBLE_LIGHT";
        operator[](aos::E_SMD_PHYS_TYPE_LASER)                                  = "LASER";
    }

    static QList<aos::SensingMediaPhysicalType> list()
    {
        return QList<aos::SensingMediaPhysicalType>()
               << E_SMD_PHYS_TYPE_UNDEFINED
               << E_SMD_PHYS_TYPE_COMMON_SOLID_GEOMETRY
               << E_SMD_PHYS_TYPE_BUSINESS_VIRTUAL
               << E_SMD_PHYS_TYPE_MECHANICAL_WAVE
               << E_SMD_PHYS_TYPE_EM_WAVE_SIMPLE_SENSOR
               << E_SMD_PHYS_TYPE_EM_WAVE_RECEIVER
               << E_SMD_PHYS_TYPE_EM_WAVE_TRANSMITTER
               << E_SMD_PHYS_TYPE_EM_WAVE_ANTENNA
               << E_SMD_PHYS_TYPE_EM_WAVE_RADAR
               << E_SMD_PHYS_TYPE_VISIBLE_LIGHT
               << E_SMD_PHYS_TYPE_LASER
            ;
    }

    static bool is_em_wave(aos::SensingMediaPhysicalType t) {
        return E_SMD_PHYS_TYPE_EM_WAVE_GENERAL < t && t < E_SMD_PHYS_TYPE_EM_WAVE_GENERAL_X;
    }

};

DECLARE_CONSTANT_QSTRING( sensingmedia_labels , "smLabels")
DECLARE_CONSTANT_QSTRING( sensingmedia_label_name  , "name")
DECLARE_CONSTANT_QSTRING( sensingmedia_label_value  , "value")
DECLARE_CONSTANT_QSTRING( sensingmedia_label_display  , "display")
DECLARE_CONSTANT_QSTRING( sensingmedia_label_display_tr  , "displayTr")


}

#endif // AOS_KERNEL_GLOBAL_KERNEL_H
