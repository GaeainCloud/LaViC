#ifndef AOS_KERNEL_GLOBAL_FRAMA_H
#define AOS_KERNEL_GLOBAL_FRAMA_H

#include "aos_kernel_global_common.h"

namespace aos {


//#pragma pack(1)
//struct ParcelSegment
//{
//    char byte[1];
//};
//#pragma pack()

// param name --> param value
typedef QMap<QByteArray, QByteArray> ParameterValueMap;
typedef QMapIterator<QByteArray, QByteArray> ParameterValueMapIterator;

//template<typename S, typename T>
//using ListPairMap = QList<QPair<S, T>>;

enum DataStreamDirection
{
    DataStreamUndefined = 0,
    DataStreamFromDevice = 1,
    DataStreamToDevice = 2,
    DataStreamToAndFromDevice = 3
};




enum ParamMappingDataType
{
    ParamMappingFloat = 0,
    ParamMappingDouble = 1,
    ParamMappingInteger = 2,
    ParamMappingUnsignedInteger = 3
};

struct ParamMappingDataTypeHelper : public QMap<ParamMappingDataType, QString>
{
    ParamMappingDataTypeHelper()
    {
        operator[](ParamMappingFloat) = "(ModelParamType) FLOAT";
        operator[](ParamMappingDouble) = "(ModelParamType) DOUBLE";
        operator[](ParamMappingInteger) = "(ModelParamType) INT";
        operator[](ParamMappingUnsignedInteger) = "(ModelParamType) UINT";
    }

    static QList<ParamMappingDataType> list()
    {
        return QList<ParamMappingDataType>()
               << ParamMappingFloat
               << ParamMappingDouble
               << ParamMappingInteger
               << ParamMappingUnsignedInteger;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(ParamMappingDataTypeHelper , param_mapping_data_type_to_name)


enum ParamDataType
{
    ParamDataUINT8 = 0,
    ParamDataINT8 = 1,
    ParamDataVARIANT8 = 2,
    ParamDataUINT16 = 3,
    ParamDataINT16 = 4,
    ParamDataVARIANT16 = 5,
    ParamDataVARIANT24 = 6,
    ParamDataULONG32 = 7,
    ParamDataLONG32 = 8,
    ParamDataFLOAT32 = 9,
    ParamDataVARIANT32 = 10,
    ParamDataVARIANT40 = 11,
    ParamDataVARIANT48 = 12,
    ParamDataVARIANT56 = 13,
    ParamDataLONGLONG64 = 14,
    ParamDataULONGLONG64 = 15,
    ParamDataDOUBLE64 = 16,
    ParamDataVARIANT64 = 17,
    ParamDataVARIANT72 = 18,
    ParamDataVARIANT80 = 19,
    ParamDataVARIANT128 = 20,
    ParamDataVARIANT256 = 21,
    ParamDataVARIANT512 = 22,

    ParamDataReserve16Bytes = 23,  // 占位类型
    ParamDataReserve32Bytes = 24,  // 占位类型
    ParamDataReserve64Bytes = 25,  // 占位类型
    ParamDataReserve128Bytes = 26, // 占位类型
    ParamDataReserve256Bytes = 27, // 占位类型
    ParamDataReserve512Bytes = 28, // 占位类型

    ParamData010xBytes  = 100,
    ParamData020xBytes  = 200,
    ParamData030xBytes  = 300,
    ParamData040xBytes  = 400,
    ParamData050xBytes  = 500,
    ParamData060xBytes  = 600,
    ParamData070xBytes  = 700,
    ParamData080xBytes  = 800,
    ParamData090xBytes  = 900,
    ParamData100xBytes  = 1000,

    ParamDataConstantBytes = 9999998,   // 变长度字节
    ParamDataVariantSize = 9999999      // 变长度类型
};

struct ParamDataTypeHelper : public QMap<ParamDataType, QString>
{
    ParamDataTypeHelper()
    {
        operator[](ParamDataUINT8) = "UINT8";
        operator[](ParamDataINT8) = "INT8";
        operator[](ParamDataVARIANT8) = "VARIANT8";
        operator[](ParamDataUINT16) = "UINT16";
        operator[](ParamDataINT16) = "INT16";
        operator[](ParamDataVARIANT16) = "VARIANT16";
        operator[](ParamDataVARIANT24) = "VARIANT24";
        operator[](ParamDataULONG32) = "ULONG32";
        operator[](ParamDataLONG32) = "LONG32";
        operator[](ParamDataFLOAT32) = "FLOAT32";
        operator[](ParamDataVARIANT32) = "VARIANT32";
        operator[](ParamDataVARIANT40) = "VARIANT40";
        operator[](ParamDataVARIANT48) = "VARIANT48";
        operator[](ParamDataVARIANT56) = "VARIANT56";
        operator[](ParamDataLONGLONG64) = "LONGLONG64";
        operator[](ParamDataULONGLONG64) = "ULONGLONG64";
        operator[](ParamDataDOUBLE64) = "DOUBLE64";
        operator[](ParamDataVARIANT64) = "VARIANT64";
        operator[](ParamDataVARIANT72) = "VARIANT72";
        operator[](ParamDataVARIANT80) = "VARIANT80";
        operator[](ParamDataVARIANT128) = "VARIANT128";
        operator[](ParamDataVARIANT256) = "VARIANT256";
        operator[](ParamDataVARIANT512) = "VARIANT512";

        operator[](ParamDataReserve16Bytes) = "16BYTES*0x00";
        operator[](ParamDataReserve32Bytes) = "32BYTES*0x00";
        operator[](ParamDataReserve64Bytes) = "64BYTES*0x00";
        operator[](ParamDataReserve128Bytes) = "128BYTES*0x00";
        operator[](ParamDataReserve256Bytes) = "256BYTES*0x00";
        operator[](ParamDataReserve512Bytes) = "512BYTES*0x00";

        operator[](ParamData010xBytes)  = "010xBytes";
        operator[](ParamData020xBytes)  = "020xBytes";
        operator[](ParamData030xBytes)  = "030xBytes";
        operator[](ParamData040xBytes)  = "040xBytes";
        operator[](ParamData050xBytes)  = "050xBytes";
        operator[](ParamData060xBytes)  = "060xBytes";
        operator[](ParamData070xBytes)  = "070xBytes";
        operator[](ParamData080xBytes)  = "080xBytes";
        operator[](ParamData090xBytes)  = "090xBytes";
        operator[](ParamData100xBytes)  = "100xBytes";

        operator[](ParamDataConstantBytes)  = "ConstantBytes";
        operator[](ParamDataVariantSize) = "VARIANTSIZE";
    }

    static bool is_int_type(ParamDataType type)
    {
        switch (type)
        {
        case aos::ParamDataUINT8:
        case aos::ParamDataINT8:
        case aos::ParamDataUINT16:
        case aos::ParamDataINT16:
        case aos::ParamDataULONG32:
        case aos::ParamDataLONG32:
        case aos::ParamDataLONGLONG64:
        case aos::ParamDataULONGLONG64:
        {
            return true;
        }
        default:
        {
            return false;
        }
        }
    }

    static bool is_signed_int_type(ParamDataType type)
    {
        switch (type)
        {
        case aos::ParamDataINT8:
        case aos::ParamDataINT16:
        case aos::ParamDataLONG32:
        case aos::ParamDataLONGLONG64:
        {
            return true;
        }
        default:
        {
            return false;
        }
        }
    }

    static bool is_unsigned_int_type(ParamDataType type)
    {
        switch (type)
        {
        case aos::ParamDataUINT8:
        case aos::ParamDataUINT16:
        case aos::ParamDataULONG32:
        case aos::ParamDataULONGLONG64:
        {
            return true;
        }
        default:
        {
            return false;
        }
        }
    }

    static bool is_double_type(ParamDataType type)
    {
        return type == aos::ParamDataDOUBLE64;
    }

    static bool is_float_type(ParamDataType type)
    {
        return type == aos::ParamDataFLOAT32;
    }

    static bool is_numeric_type(ParamDataType type) {
        return is_int_type(type) || is_float_type(type) || is_double_type(type);
    }

    static bool is_variant_type(ParamDataType type)
    {
        switch (type)
        {
        case aos::ParamDataVARIANT8:
        case aos::ParamDataVARIANT16:
        case aos::ParamDataVARIANT24:
        case aos::ParamDataVARIANT32:
        case aos::ParamDataVARIANT40:
        case aos::ParamDataVARIANT48:
        case aos::ParamDataVARIANT56:
        case aos::ParamDataVARIANT64:
        case aos::ParamDataVARIANT72:
        case aos::ParamDataVARIANT80:
        case aos::ParamDataVARIANT128:
        case aos::ParamDataVARIANT256:
        case aos::ParamDataVARIANT512:

        case aos::ParamDataReserve16Bytes:
        case aos::ParamDataReserve32Bytes:
        case aos::ParamDataReserve64Bytes:
        case aos::ParamDataReserve128Bytes:
        case aos::ParamDataReserve256Bytes:
        case aos::ParamDataReserve512Bytes:

        case aos::ParamData010xBytes:
        case aos::ParamData020xBytes:
        case aos::ParamData030xBytes:
        case aos::ParamData040xBytes:
        case aos::ParamData050xBytes:
        case aos::ParamData060xBytes:
        case aos::ParamData070xBytes:
        case aos::ParamData080xBytes:
        case aos::ParamData090xBytes:
        case aos::ParamData100xBytes:

        case aos::ParamDataConstantBytes:

            {
                return true;
            }
        default:
        {
            return false;
        }
        }
    }

    static QStringList list()
    {
        return QStringList()
               << "UINT8"
               << "INT8"
               << "VARIANT8"
               << "UINT16"
               << "INT16"
               << "VARIANT16"
               << "VARIANT24"
               << "ULONG32"
               << "LONG32"
               << "FLOAT32"
               << "VARIANT32"
               << "VARIANT40"
               << "VARIANT48"
               << "VARIANT56"
               << "LONGLONG64"
               << "ULONGLONG64"
               << "DOUBLE64"
               << "VARIANT64"
               << "VARIANT72"
               << "VARIANT80"
               << "VARIANT128"
               << "VARIANT256"
               << "VARIANT512"

               << "16BYTES*0x00"
               << "32BYTES*0x00"
               << "64BYTES*0x00"
               << "128BYTES*0x00"
               << "256BYTES*0x00"
               << "512BYTES*0x00"

               << "010xBytes"
               << "020xBytes"
               << "030xBytes"
               << "040xBytes"
               << "050xBytes"
               << "060xBytes"
               << "070xBytes"
               << "080xBytes"
               << "090xBytes"
               << "100xBytes"

               << "ConstantBytes"

               << "VARIANTSIZE";
    }
};

struct ParamDataTypeInvertHelper : public QMap<QString, ParamDataType>
{
    ParamDataTypeInvertHelper()
    {
        operator[]("UINT8") = ParamDataUINT8;
        operator[]("INT8") = ParamDataINT8;
        operator[]("VARIANT8") = ParamDataVARIANT8;
        operator[]("UINT16") = ParamDataUINT16;
        operator[]("INT16") = ParamDataINT16;
        operator[]("VARIANT16") = ParamDataVARIANT16;
        operator[]("VARIANT24") = ParamDataVARIANT24;
        operator[]("ULONG32") = ParamDataULONG32;
        operator[]("LONG32") = ParamDataLONG32;
        operator[]("FLOAT32") = ParamDataFLOAT32;
        operator[]("VARIANT32") = ParamDataVARIANT32;
        operator[]("VARIANT40") = ParamDataVARIANT40;
        operator[]("VARIANT48") = ParamDataVARIANT48;
        operator[]("VARIANT56") = ParamDataVARIANT56;
        operator[]("LONGLONG64") = ParamDataLONGLONG64;
        operator[]("ULONGLONG64") = ParamDataULONGLONG64;
        operator[]("DOUBLE64") = ParamDataDOUBLE64;
        operator[]("VARIANT64") = ParamDataVARIANT64;
        operator[]("VARIANT72") = ParamDataVARIANT72;
        operator[]("VARIANT80") = ParamDataVARIANT80;
        operator[]("VARIANT128") = ParamDataVARIANT128;
        operator[]("VARIANT256") = ParamDataVARIANT256;
        operator[]("VARIANT512") = ParamDataVARIANT512;

        operator[]("16BYTES*0x00") = ParamDataReserve16Bytes;
        operator[]("32BYTES*0x00") = ParamDataReserve32Bytes;
        operator[]("64BYTES*0x00") = ParamDataReserve64Bytes;
        operator[]("128BYTES*0x00") = ParamDataReserve128Bytes;
        operator[]("256BYTES*0x00") = ParamDataReserve256Bytes;
        operator[]("512BYTES*0x00") = ParamDataReserve512Bytes;

        operator[]("010xBytes") = ParamData010xBytes;
        operator[]("020xBytes") = ParamData020xBytes;
        operator[]("030xBytes") = ParamData030xBytes;
        operator[]("040xBytes") = ParamData040xBytes;
        operator[]("050xBytes") = ParamData050xBytes;
        operator[]("060xBytes") = ParamData060xBytes;
        operator[]("070xBytes") = ParamData070xBytes;
        operator[]("080xBytes") = ParamData080xBytes;
        operator[]("090xBytes") = ParamData090xBytes;
        operator[]("100xBytes") = ParamData100xBytes;

        operator[]("ConstantBytes") = ParamDataConstantBytes;

        operator[]("VARIANTSIZE") = ParamDataVariantSize;
    }
};

struct ParamDataTypeWidthHelper : public QMap<ParamDataType, int>
{
    ParamDataTypeWidthHelper()
    {
        operator[](ParamDataUINT8) = 1;
        operator[](ParamDataINT8) = 1;
        operator[](ParamDataVARIANT8) = 1;
        operator[](ParamDataUINT16) = 2;
        operator[](ParamDataINT16) = 2;
        operator[](ParamDataVARIANT16) = 2;
        operator[](ParamDataVARIANT24) = 3;
        operator[](ParamDataULONG32) = 4;
        operator[](ParamDataLONG32) = 4;
        operator[](ParamDataFLOAT32) = 4;
        operator[](ParamDataVARIANT32) = 4;
        operator[](ParamDataVARIANT40) = 5;
        operator[](ParamDataVARIANT48) = 6;
        operator[](ParamDataVARIANT56) = 7;
        operator[](ParamDataLONGLONG64) = 8;
        operator[](ParamDataULONGLONG64) = 8;
        operator[](ParamDataDOUBLE64) = 8;
        operator[](ParamDataVARIANT64) = 8;
        operator[](ParamDataVARIANT72) = 9;
        operator[](ParamDataVARIANT80) = 10;
        operator[](ParamDataVARIANT128) = 16;
        operator[](ParamDataVARIANT256) = 32;
        operator[](ParamDataVARIANT512) = 64;

        operator[](ParamDataReserve16Bytes) = 16;
        operator[](ParamDataReserve32Bytes) = 32;
        operator[](ParamDataReserve64Bytes) = 64;
        operator[](ParamDataReserve128Bytes) = 128;
        operator[](ParamDataReserve256Bytes) = 256;
        operator[](ParamDataReserve512Bytes) = 512;

        operator[](ParamData010xBytes) =  10;
        operator[](ParamData020xBytes) =  20;
        operator[](ParamData030xBytes) =  30;
        operator[](ParamData040xBytes) =  40;
        operator[](ParamData050xBytes) =  50;
        operator[](ParamData060xBytes) =  60;
        operator[](ParamData070xBytes) =  70;
        operator[](ParamData080xBytes) =  80;
        operator[](ParamData090xBytes) =  90;
        operator[](ParamData100xBytes) = 100;

        operator[](ParamDataConstantBytes) = 12;  // 常数宽度，12字节默认宽度

        operator[](ParamDataVariantSize) = -9999;
    }
};

/**
 * @brief The ParamDataTypeWidthDefaultTypeHelper struct
 * 给定宽度下，默认映射到什么类型的参数
 */
struct ParamDataTypeWidthDefaultTypeHelper : public QMap<int, ParamDataType>
{
    ParamDataTypeWidthDefaultTypeHelper()
    {
        // 注意宽度的唯一性，给定宽度默认映射到一个唯一的类型
        operator[](1) = ParamDataVARIANT8;
        operator[](2) = ParamDataVARIANT16;
        operator[](3) = ParamDataVARIANT24;
        operator[](4) = ParamDataVARIANT32;
        operator[](5) = ParamDataVARIANT40;
        operator[](6) = ParamDataVARIANT48;
        operator[](7) = ParamDataVARIANT56;
        operator[](8) = ParamDataVARIANT64;
        operator[](9) = ParamDataVARIANT72;
        operator[](10) = ParamDataVARIANT80;

        // 注意宽度的唯一性，给定宽度默认映射到一个唯一的类型
        operator[](16) = ParamDataReserve16Bytes;
        operator[](32) = ParamDataReserve32Bytes;
        operator[](64) = ParamDataReserve64Bytes;
        operator[](128) = ParamDataReserve128Bytes;
        operator[](256) = ParamDataReserve256Bytes;
        operator[](512) = ParamDataReserve512Bytes;

        // 注意宽度的唯一性，给定宽度默认映射到一个唯一的类型
        operator[]( 20) = ParamData020xBytes;
        operator[]( 30) = ParamData030xBytes;
        operator[]( 40) = ParamData040xBytes;
        operator[]( 50) = ParamData050xBytes;
        operator[]( 60) = ParamData060xBytes;
        operator[]( 70) = ParamData070xBytes;
        operator[]( 80) = ParamData080xBytes;
        operator[]( 90) = ParamData090xBytes;
        operator[](100) = ParamData100xBytes;

        operator[](12) = ParamDataConstantBytes;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(ParamDataTypeHelper , param_data_type_to_string)
DECLARE_CONSTANT_STRUCT_TYPEDEF(ParamDataTypeInvertHelper , string_to_param_data_type)
DECLARE_CONSTANT_STRUCT_TYPEDEF(ParamDataTypeWidthHelper , param_data_type_to_width)
DECLARE_CONSTANT_STRUCT_TYPEDEF(ParamDataTypeWidthDefaultTypeHelper , width_to_default_param_data_type)


enum PayloadDirection
{
    PayloadDefToDevice = -1,
    PyaloadDefToAndFromDevice = 0,
    PayloadDefFromDevice = +1
};

struct PayloadDirectionHelper : public QMap<PayloadDirection, QString>
{
    PayloadDirectionHelper()
    {
        operator[](PayloadDefToDevice) = "ToDevice";
        operator[](PyaloadDefToAndFromDevice) = "To/FromDevice";
        operator[](PayloadDefFromDevice) = "FromDevice";
    }

    static QList<PayloadDirection> list()
    {
        QList<PayloadDirection> l;
        l << PayloadDefToDevice << PayloadDefFromDevice << PyaloadDefToAndFromDevice;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(PayloadDirectionHelper , payload_direction_to_string)

enum Endianness
{
    LittleEndian = 0,
    BigEndian = 1
};

struct EndiannessHelper : public QMap<Endianness, QString>
{
    EndiannessHelper()
    {
        operator[](LittleEndian) = "LittleEndian";
        operator[](BigEndian) = "BigEndian";
    }

    static QList<Endianness> list()
    {
        QList<Endianness> l;
        l << LittleEndian << BigEndian;
        return l;
    }
};

struct EndiannessInverseHelper : public QMap<QString, Endianness>
{
    EndiannessInverseHelper()
    {
        operator[]("LittleEndian") = LittleEndian;
        operator[]("BigEndian") = BigEndian;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(EndiannessHelper , endianness_to_string)
DECLARE_CONSTANT_STRUCT_TYPEDEF(EndiannessInverseHelper , string_to_endianness)

enum FrameDefSegmentType
{
    FrameDefSegmentHead = 0,
    FrameDefSegmentPayload,
    FrameDefSegmentTail
};

struct FrameDefSegmentTypeHelper : public QMap<FrameDefSegmentType, QString>
{
    FrameDefSegmentTypeHelper()
    {
        operator[](FrameDefSegmentHead) = "Head";
        operator[](FrameDefSegmentPayload) = "Payload";
        operator[](FrameDefSegmentTail) = "Tail";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FrameDefSegmentTypeHelper , frame_def_segment_type_to_string)

enum BackEndFunctorType
{
    BackEndFunctorByStateSeq = 0,
    BackEndFunctorByLink
};

struct BackEndFunctorTypeHelper : public QMap<BackEndFunctorType, QString>
{
    BackEndFunctorTypeHelper()
    {
        operator[](BackEndFunctorByStateSeq) = "ByStateSeq";
        operator[](BackEndFunctorByLink) = "ByLink";
        //        operator [](BackEndFunctorByLocalhostConnector) = "ByLocalHostConnector";
    }

    static QList<BackEndFunctorType> list()
    {
        QList<BackEndFunctorType> l;
        l << BackEndFunctorByStateSeq
          << BackEndFunctorByLink;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(BackEndFunctorTypeHelper , backend_seq_type_to_string)

enum MasterSlaveConnectionType
{
    MasterSlaveBidirectional = 0,
    SlaveToMaster,
    MasterSlaveNotConnected
};

struct MasterSlaveConnectionTypeHelper : public QMap<MasterSlaveConnectionType, QString>
{
    MasterSlaveConnectionTypeHelper()
    {
        operator[](MasterSlaveBidirectional) = "Bidirectional";
        operator[](SlaveToMaster) = "SlaveToMaster";
        operator[](MasterSlaveNotConnected) = "MasterSlaveNotConnected";
    }

    static QList<MasterSlaveConnectionType> list()
    {
        QList<MasterSlaveConnectionType> l;
        l << MasterSlaveBidirectional
          << SlaveToMaster
          << MasterSlaveNotConnected;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MasterSlaveConnectionTypeHelper , master_slave_connection_to_string)

enum StartModeType
{
    StartModeMasterStart = 0,
    StartModeSlaveStart
};

struct StartModeTypeHelper : public QMap<StartModeType, QString>
{
    StartModeTypeHelper()
    {
        operator[](StartModeMasterStart) = "MasterStart";
        operator[](StartModeSlaveStart) = "SlaveStart";
        //        operator [](BackEndFunctorByLocalhostConnector) = "ByLocalHostConnector";
    }

    static QList<StartModeType> list()
    {
        QList<StartModeType> l;
        l << StartModeMasterStart << StartModeSlaveStart;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(StartModeTypeHelper , start_mode_type_to_string)

enum FrameDefUserRoleOffset
{
    FrameDefUserRoleSegType = 1,
    FrameDefUserRoleParamOrder = 2,
    FrameDefUserRoleParamLocalOrder = 3,
    FrameDefUserRolePayloadSignature = 4,
    FrameDefUserRoleParamName = 5
};

enum SequenceMapperFetchType
{
    SequenceMapperLazyFetch = 0,
    SequenceMapperEagerFetch
};

enum SequenceMapperStashLoadingMode
{
    SequenceMapperPlayQueued = 0, // 顺序播放
    SequenceMapperPlayOne,        // 播放一条
    SequenceMapperPlayRandomOne,  // 随机播放
};

struct SequenceMapperStashLoadingModeHelper : public QMap<SequenceMapperStashLoadingMode, QString>
{
    SequenceMapperStashLoadingModeHelper()
    {
        operator[](SequenceMapperPlayQueued) = "Play in Queue";
        operator[](SequenceMapperPlayOne) = "Play One Each Time";
        operator[](SequenceMapperPlayRandomOne) = "Random Select One to Play";
    }

    static QList<SequenceMapperStashLoadingMode> list()
    {
        QList<SequenceMapperStashLoadingMode> l;
        l << SequenceMapperPlayQueued
          << SequenceMapperPlayOne
          << SequenceMapperPlayRandomOne;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(SequenceMapperStashLoadingModeHelper , stash_loading_mode_to_string)

enum StateTransitType
{
    StateTransitNone = 0,
    StateTransitSelf,
    //    , StateTransitNStateBack,
    //    StateTransitNStateForward,
    //    StateTransitConditioned
};

struct StateTransitTypeHelper : public QMap<StateTransitType, QString>
{
    StateTransitTypeHelper()
    {
        operator[](StateTransitNone) = "No Special Transit";
        operator[](StateTransitSelf) = "Self-Transit";
        //        operator [](StateTransitNStateBack) = "Transit N State Back";
        //        operator [](StateTransitNStateForward) = "Transit N State Forward";
        //        operator [](StateTransitConditioned) = "Transit Conditioned";
    }

    static QList<StateTransitType> list()
    {
        QList<StateTransitType> l;
        l << StateTransitNone
          << StateTransitSelf
            //          <<  StateTransitNStateBack
            //          << StateTransitNStateForward
            //          << StateTransitConditioned
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(StateTransitTypeHelper , state_transit_type_to_string)

/**
 * @brief The ParamSugarType enum
 *
 * 各种参数糖的描述参见下面的类型
 * 参数糖之间存在覆盖关系，ParamSugarUser > ParamSugarConst > ParamSugarSeq
 *
 */
enum ParamSugarType
{
    ParamSugarDummy =   0,  // 哑糖，对原始参数不做任何操作，保持原始参数的默认值
    ParamSugarSeq =     1,  // 序号糖，调用全局序号单件模式，获得全局循环递增序列号的参数糖
    ParamSugarConst =   2,  // 常数糖，一般用于选定了某个枚举值后强行赋值给参数的参数糖
    ParamSugarUser =    3   // 用户糖，需要用户输入的参数糖
};

struct ParamSugarTypeHelper : public QMap<ParamSugarType, QString>
{
    ParamSugarTypeHelper()
    {
        operator[](ParamSugarDummy) = "Dummy Sugar";
        operator[](ParamSugarSeq) = "Sequence Sugar";
        operator[](ParamSugarConst) = "Const Sugar";
        operator[](ParamSugarUser) = "User Assigned Sugar";
    }

    static QList<ParamSugarType> list()
    {
        QList<ParamSugarType> l;
        l << ParamSugarDummy
          << ParamSugarSeq
          << ParamSugarConst
          << ParamSugarUser
            ;
        return l;
    }
};

struct ParamSugarTypeAbbrHelper : public QMap<ParamSugarType, QString>
{
    ParamSugarTypeAbbrHelper()
    {
        operator[](ParamSugarDummy) = "[Dmy]";
        operator[](ParamSugarConst) = "[Cst]";
        operator[](ParamSugarSeq) = "[Seq]";
        operator[](ParamSugarUser) = "[Usr]";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(ParamSugarTypeHelper , param_sugar_type_to_string)
DECLARE_CONSTANT_STRUCT_TYPEDEF(ParamSugarTypeAbbrHelper , param_sugar_type_to_string_abbr)

enum SugarValueType
{
    SugarValueUndefined = 0,
    SugarValueString,
    SugarValueInteger,
    SugarValueNumber,
    SugarValueHexVar
};

struct SugarValueJsonTypeHelper : public QMap<QString, SugarValueType>
{
    SugarValueJsonTypeHelper()
    {
        operator[]("Undefined") = SugarValueUndefined;
        operator[]("String") = SugarValueString;
        operator[]("Integer") = SugarValueInteger;
        operator[]("Number") = SugarValueNumber;
        operator[]("HexVar") = SugarValueHexVar;
    }
};

struct SugarValueTypeHelper : public QMap<SugarValueType, QString>
{
    SugarValueTypeHelper()
    {
        operator[](SugarValueUndefined) = "Undefined";
        operator[](SugarValueString) = "String";
        operator[](SugarValueInteger) = "Integer";
        operator[](SugarValueNumber) = "Number";
        operator[](SugarValueHexVar) = "HexVar";
    }

    static QList<SugarValueType> list()
    {
        QList<SugarValueType> l;
        l << SugarValueUndefined
          << SugarValueString
          << SugarValueInteger
          << SugarValueNumber
          << SugarValueHexVar;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(SugarValueJsonTypeHelper , json_type_string_to_sugar_value_type)
DECLARE_CONSTANT_STRUCT_TYPEDEF(SugarValueTypeHelper , sugar_value_type_to_string)

enum FrameEngineReturnType
{
    FrameEngineUnknownError = -1,
    FrameEngineOk = 0,
    FrameEngineBadInputViolateSchema = 1,
    FrameEngineMsgkeyOrSubmodesNotFound = 2,
    FrameEngineUserInputSizeMismatchUserSugarSize = 3,
    FrameEngineSubModeFullSugarSizeMismacthTemplateSize = 4,
    FrameEngineUnknownMsgkey = 5,
    FrameEngineFrameIsTooShortToExtractMsgkey = 6,
    FrameEngineFrameGenerationInputJSONhasDuplicateMsgkeys = 7,
    FrameEngineFrameGenerationInputJSONEmpty = 8
};

struct FrameEngineReturnTypeHelper : public QMap<FrameEngineReturnType, QString>
{
    FrameEngineReturnTypeHelper()
    {
        operator[](FrameEngineUnknownError) = "Unknown Error";
        operator[](FrameEngineOk) = "OK";
        operator[](FrameEngineBadInputViolateSchema) = "Bad Input Violates Schema";
        operator[](FrameEngineMsgkeyOrSubmodesNotFound) = "Msgkey/Submodes Not Found";
        operator[](FrameEngineUserInputSizeMismatchUserSugarSize) = "[InternalErr] Need to Call init_and_depict_user_interfaces First. User Input Size Mismatches User Sugar Size.";
        operator[](FrameEngineSubModeFullSugarSizeMismacthTemplateSize) = "Submode Full Sugar Size Mismatch Template Size";
        operator[](FrameEngineUnknownMsgkey) = "Unknown Msgkey";
        operator[](FrameEngineFrameIsTooShortToExtractMsgkey) = "Frame Is Too Short To Extract Msgkey";
        operator[](FrameEngineFrameGenerationInputJSONhasDuplicateMsgkeys) = "Frame Generation Input JSON has Duplicate Msgkeys";
        operator[](FrameEngineFrameGenerationInputJSONEmpty) = "Frame Generation Input JSON is empty";
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FrameEngineReturnTypeHelper , return_type_explain)

enum FunctionStartCheck
{

    FunctionStartUnknownError = -1,
    FunctionStartOk = 0,
    FunctionStartSlavePlayOnDemandMasterPlayOff = 1

};



//enum SubmodeSelectionIssueType
//{
//    SubmodeSelectionGood = 0,
//    SubmodeSelectionMsgKeyPartDimAndSubmodeSelectedDimMisMatch = 1,
//    SubmodeSelectionMsgkeyOrMsgkeyPartNotFound = 2,
//    SubmodeSelectionMsgkeyedSubmodePartsEmpty = 3,
//    SubmodeSelectionDoesNotContainsTestingSubmode = 4
//};

//struct SubmodeSelectionIssueTypeHelper : public QMap<SubmodeSelectionIssueType, QString>
//{
//    // map command string to command enum option
//    SubmodeSelectionIssueTypeHelper()
//    {
//        operator[](SubmodeSelectionGood) = "Submode Selection Good.";
//        operator[](SubmodeSelectionMsgKeyPartDimAndSubmodeSelectedDimMisMatch) = "Msgkey part and submode selected dimension mismatch.";
//        operator[](SubmodeSelectionMsgkeyOrMsgkeyPartNotFound) = "msgkey/msgkey part not found.";
//        operator[](SubmodeSelectionMsgkeyedSubmodePartsEmpty) = "msgkeyed submode parts are empty.";
//        operator[](SubmodeSelectionDoesNotContainsTestingSubmode) = "msgkeyed submodes not containing testing submode.";
//    }
//};

//DECLARE_CONSTANT_STRUCT_TYPEDEF(SubmodeSelectionIssueTypeHelper , submode_selection_issue_to_string)

enum LinkFramingResultType
{
    LinkFramingProcessUndefined = 0,
    LinkFramingProcessWellDone = 1, // framing process well done with good crc
    LinkFramingProcessNotReady = 2, // framing process not ready, in progress
    LinkFramingBadCRC = 3,          // framing encountered bad crc issue, need to drop current framing data
    LinkFramingBadLengthSet = 4
};

enum FillerType
{
    FillerRepeater = 0,       // 指定一定的重复循环节不断重复一组参数
    FillerInferrerGeneral = 1 // 一直总长度和已占用长度，推断剩下参数的长度
};

struct FillerTypeHelper : public QMap<FillerType, QString>
{
    // map command string to command enum option
    FillerTypeHelper()
    {
        operator[](FillerRepeater) = "Repeater Filler";
        operator[](FillerInferrerGeneral) = "General Inferrence Filler";
    }

    static QList<FillerType> list()
    {
        QList<FillerType> l;
        l << FillerRepeater
          << FillerInferrerGeneral;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FillerTypeHelper , filler_type_to_filler_name)


enum FunctionRespCode
{
    FunctionRespOk = 200,
    FunctionRespProgress = 201,
    FunctionRespBadInputViolateSchema = 202,
    FunctionRespCallingSugarComboReturn = 203,
    FunctionRespCallingSugarPrecheckFailed = 204,
    FunctionRespFuncIsActivatedAndBusy = 210,
    FunctionRespCommonFailure = 500,
    FunctionRespInputFrameBuildFailed = 501,
    FunctionRespCallingTimeOut = 502,
    FunctionRespCallingTimeOutWait = 503
};

struct FunctionRespCodeHelper : public QMap<FunctionRespCode, QString>
{
    FunctionRespCodeHelper()
    {
        operator[](FunctionRespOk) = "Ok";
        operator[](FunctionRespProgress) = "Progressing";
        operator[](FunctionRespBadInputViolateSchema) = "Bad Input Violate Schema";
        operator[](FunctionRespCallingSugarComboReturn) = "Calling Sugar needs combo triggers.";
        operator[](FunctionRespCallingSugarPrecheckFailed) = "Calling Sugar Precheck Failed.";
        operator[](FunctionRespFuncIsActivatedAndBusy) = "Function is busy(activated).";
        operator[](FunctionRespCommonFailure) = "Common Failure";
        operator[](FunctionRespInputFrameBuildFailed) = "Input Frame Build Failed";
        operator[](FunctionRespCallingTimeOut) =
            "Calling Time Out, calling procedure because: ("
            "[1] Firmnetwork/Link blocked; "
            "[2] Slave Function (Either StateSeq or Link set) is in player mode; "
            ")";
        operator[](FunctionRespCallingTimeOutWait) =
            "Calling Time Out Wait, a timeout encountered, please wait a period of time(timeout interval).";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FunctionRespCodeHelper , func_resp_code_to_string)



enum FillInStashedOfWhichState {

    FillInStashedOfCurrentState = 0,
    FillInStashedOfNextState = 1

};

struct FillInStashedOfWhichStateHelper : public QMap<FillInStashedOfWhichState, QString>
{
    FillInStashedOfWhichStateHelper()
    {
        operator[](FillInStashedOfCurrentState) = "Current State";
        operator[](FillInStashedOfNextState) = "Next State";
    }

    static QList<FillInStashedOfWhichState> list()
    {
        QList<FillInStashedOfWhichState> l;
        l << FillInStashedOfCurrentState
          << FillInStashedOfNextState
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FillInStashedOfWhichStateHelper , fill_in_stashed_of_which_state_to_name)

enum FillerHintParamType {

    FillerHintFramaParam = 0, // hint parameter is PARAM_XXX in frame def/engine
    FillerHintConstCycle = 1  // hint parameter is constant cycle integer

};

struct FillerHintParamTypeToName : public QMap<FillerHintParamType, QString>
{
    // map command string to command enum option
    FillerHintParamTypeToName()
    {
        operator[](FillerHintFramaParam) = "Frama Param (parameter name)";
        operator[](FillerHintConstCycle) = "Const Cycle (assigned integer)";
    }

    static QList<FillerHintParamType> list()
    {
        QList<FillerHintParamType> l;
        l
            << FillerHintFramaParam
            << FillerHintConstCycle
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FillerHintParamTypeToName , filler_hint_param_type_to_name)

DECLARE_CONSTANT_QBYTEARRAY(FRAME_DEF_DUMMY_PAYLOAD_SIGNATURE , "FF")

DECLARE_CONSTANT_QBYTEARRAY(msgkey_wildcard , "***")

// 哑报文，此报文为了完成Mock的响应功能，让PingPong模型的Zipper交互能够一来一往完全合上
// 哑报文不上Link，其实真是的数据链，发送哑报文也不会影响工作，只是会占用带宽
DECLARE_CONSTANT_QBYTEARRAY(KERNEL_DUMMY_FRAME ,"###DUMMY_FRAME###")


DECLARE_CONSTANT_QSTRING(msgkey_param_separator , "##")


DECLARE_CONSTANT_QSTRING(LINK_RECORD_PREFIX , "linkrecord_")

DECLARE_CONSTANT_QSTRING(EMPTY_CONDITION , "Null.Cond.")
DECLARE_CONSTANT_QSTRING(EMPTY_STR , "")

DECLARE_CONSTANT_QSTRING(HAS_DETAILS , "[...]")
DECLARE_CONSTANT_QSTRING(indices_seperator , ",")
DECLARE_CONSTANT_QBYTEARRAY(msgkey_separator , ",")
const int HEX_BASE = 16;
DECLARE_CONSTANT_QSTRING(BYTE_SIGN , " B ")
DECLARE_CONSTANT_QSTRING(HEX_SIGN , " H ")
DECLARE_CONSTANT_QSTRING(DEC_SIGN , " D ")
DECLARE_CONSTANT_QSTRING(DEFAULT_STATE_NAME_PREFIX , "state-")

DECLARE_CONSTANT_QSTRING(UNUSEDBYPAYLOAD , "--!UnusedByPayload!--")

DECLARE_CONSTANT_QSTRING(WARNING_PINK , "#f9ccca")
DECLARE_CONSTANT_QSTRING(CATEGORY_BLUE , "#bdd7ee")
DECLARE_CONSTANT_QSTRING(CONSENSUS_GREEN , "#a8d08d")
DECLARE_CONSTANT_QSTRING(INFORMATION_HONEY , "#ebaf4c")

DECLARE_CONSTANT_QSTRING(STYLESHEET_BACKGROUND_COLOR_WARNING_PINK  , "background-color: rgb(249, 204, 202);")
DECLARE_CONSTANT_QSTRING(STYLESHEET_BACKGROUND_COLOR_CATEGORY_BLUE , "background-color: rgb(249, 204, 202);")
DECLARE_CONSTANT_QSTRING(STYLESHEET_BACKGROUND_COLOR_NORMAL_WHITE  , "background-color: rgb(255, 255, 255);")
DECLARE_CONSTANT_QSTRING(STYLESHEET_BACKGROUND_COLOR_NORMAL_GREY   , "background-color: rgb(239, 240, 241);")


DECLARE_CONSTANT_QSTRING(PYLD_NAME , "name")
DECLARE_CONSTANT_QSTRING(PYLD_NOTE , "note")
DECLARE_CONSTANT_QSTRING(PYLD_TYPENAME , "type")
DECLARE_CONSTANT_QSTRING(PYLD_UNIT , "unit")
DECLARE_CONSTANT_QSTRING(PYLD_ORDER , "order")
DECLARE_CONSTANT_QSTRING(PYLD_SCALE , "scale")
DECLARE_CONSTANT_QSTRING(PYLD_DEFAULT , "default")
DECLARE_CONSTANT_QSTRING(PYLD_ENDIANNESS , "endianness")

DECLARE_CONSTANT_QSTRING(PTY_FUNC_SIG , "signature")

DECLARE_CONSTANT_QSTRING(CONTAINER_SIG_PTY_NAME , "containerSig")

const int SIGNATURE_WIDTH = 10;
const int FINGERPRINT_WIDTH = 6;

// 参数变宽度类型
const int PARAMETER_VARIANT_WIDTH = -1;
const int PARAMETER_DEFAULT_WIDTH = 1;
const int PARAMETER_DEFAULT_DIM = 1;
const double PARAMETER_DEFAULT_SCALE = 1.0;
const int PARAMETER_DEFAULT_ORDER = -1;
const int PARAMETER_DEFAULT_INDEX = -1;

DECLARE_CONSTANT_QSTRING(FRAMA_PROGRESS_KEY , "FramaProgressKey")

DECLARE_CONSTANT_QSTRING(PAYLOAD_NAME_REGEX , "^PAYLOAD(\\_[a-z0-9_]+)+$")
DECLARE_CONSTANT_QSTRING(PAYLOAD_NAME_TYPE_PREFIX , "PAYLOAD_")

DECLARE_CONSTANT_QSTRING(filler_name_regex , "filler(\\_[a-z0-9_]+)+$")

DECLARE_CONSTANT_QSTRING(PARAM_NAME_REGEX , "^PARAM(\\_[a-z0-9_]+)+$")
DECLARE_CONSTANT_QSTRING(PARAM_NAME_TYPE_PREFIX , "PARAM_")

DECLARE_CONSTANT_QSTRING(ENUM_NAME_REGEX , "^ENUM(\\_[a-z0-9_]+)+$")
DECLARE_CONSTANT_QSTRING(ENUM_NAME_TYPE_PREFIX , "ENUM_")

DECLARE_CONSTANT_QSTRING(FUNC_GROUP_ALIAS , "^[A-Z][A-Z0-9_]+$")
DECLARE_CONSTANT_QSTRING(FUNC_ALIAS_REGEX , "^[a-zA-Z0-9_]+$")
DECLARE_CONSTANT_QSTRING(SGRPL_NAME_REGEX , "^[a-zA-Z0-9_]+$")


const int FRAME_SEGMENT_WIDTH_NOT_FIXED = -1;
const int FRAME_SEGMENT_PAYLOAD_WIDTH_HINT_INDEX_EMPTY = -1;
DECLARE_CONSTANT_QBYTEARRAY(FRAME_CONTEXT_MSGKEY_DEFAULT , "FF");

DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL , "general")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_SIGNATURE , "signature")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_ENDIANNESS , "endianness")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FRAME_LENGTH_FIXED , "frameLengthFixed")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_PAYLOAD_LENGTH_INDICES , "payloadLengthIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FRAME_LENGTH_INDICES , "frameLengthIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_STABLE_PARAM_START_BYTE_INDICES , "stableParamStartByteIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_PAYLOAD_RANGE_INDICES , "payloadRangeIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECK_SUMS , "checksums")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_START_INDEX , "startIndex")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_END_INDEX , "endIndex")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_PRIORITY , "priority")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_MATCHING_MSGKEY , "matchingMsgkey")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_PARAM_NAME , "param")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_PLUGIN , "plugin")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_ENDIANNESS , "endianness")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_CHECKSUM_SETTINGS , "settings")

DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLERS , "fillers")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLER_NAME , "fillerName")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLER_TYPE , "fillerType")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLER_HINT_PARAM_TYPE , "fillerHintParamType")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLER_HINT_PARAM , "fillerHintParam")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLER_TARGET_PARAM , "fillerTargetParam")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLER_AUX_PARAMS , "fillerAuxParams")
DECLARE_CONSTANT_QSTRING(FRAMA_GENERAL_FILLER_CONST_CYCLES , "fillerConstCycles")

DECLARE_CONSTANT_QSTRING(FRAMA_WHITELIST , "whitelist")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME , "frame")
DECLARE_CONSTANT_QSTRING(FRAMA_PARAMS , "params")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_HEAD , "head")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_TAIL , "tail")

DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD , "payload")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_DIRECTION , "direction")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_HOTPARAMNAME , "hotParamName")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_CONDITIONS , "conditions")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_CONDITION_PARAM_NAME , "paramName")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_CONDITION_TRIGGER_ENUM , "triggerEnum")

DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_ENDIANNESS , "endianness")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS , "parameters")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_NAME_EXPORT , "nameexport")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_WIDTH , "width")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_TYPE , "type")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_UNIT , "unit")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_SCHEMA , "schema")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_DYNSIGNIFICANT , "dynamicSignificant")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_DFLTVAL , "defval")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_SCALE , "scale")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_ORDER , "order")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_ENDIANNESS , "endianness")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS , "byteEnums")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS_NAME , "name")

DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_PILES , "sugarpiles")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_PILE_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_PILE_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR , "sugar")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_VALUE_EXTRA , "valueExtra")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_TYPE , "type")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_GLOBAL_SEQ , "gseq")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_VALUE_TYPE , "valueType")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_MULTIPLIER , "multiplier")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_PARAM_NAME , "paramName")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_SCHEMA , "schema")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_ENUM_SET , "enumSet")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_SUGAR_PARAM_INDEX , "paramIndex")
DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_PAYLOAD_FILLERS , "fillers")

DECLARE_CONSTANT_QSTRING(FRAMA_FRAME_SUGAR_DEFAULT_NOTE , "EmptyNote")

DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS , "enums")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_WIDTH , "width")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BY_BITS , "byBits")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS , "bits")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BYTES , "bytes")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_DEFAULT , "default")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BY_DEFAULT , "byDefault")

DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BYTES_CATEGORY , "category")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BYTES_BYTES , "bytes")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BYTES_NOTE , "note")

const int FRAMA_ENUM_BIT_SPAN_MAX = 4;
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_CATEGORY , "category")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_BITMASK , "bitmask")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_DEFAULT_MATCH , "defaultMatch")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_USE_ANYMATCH , "useAnyMatch")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_ANYMATCH , "anyMatch")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_ANYMATCH_NOTE , "anyMatchNote")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_ANYMATCH_MAP , "anyMatchMap")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_MASK_MAP , "mask_map")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_MASK_MAP_MATCH , "match")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_MASK_MAP_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_ANY_MATCH_MAP_MATCH , "match")
DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_ANY_MATCH_MAP_NOTE , "note")

enum EnumBitsMatchType {

    EnumBitsAnyMatch = 0,
    EnumBitsEachMatch = 1

};

struct EnumBitsMatchTypeHelper : QMap<bool, QString> {

    EnumBitsMatchTypeHelper()
    {
        operator[](true) = "[AnyMatch]";
        operator[](false) = "[EachMatch]";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(EnumBitsMatchTypeHelper , enum_bits_match_type_name)

DECLARE_CONSTANT_QSTRING(FRAMA_ENUMS_BITS_ANYMATCH_DISPLAY_SYMBOL , "*")

DECLARE_CONSTANT_QSTRING(FRAMA_SEQUENCES_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_SEQUENCES_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_SEQUENCES_BACKEND_TYPE , "backEndType")
DECLARE_CONSTANT_QSTRING(FRAMA_SEQUENCES , "sequences")
DECLARE_CONSTANT_QSTRING(FRAMA_SEQUENCES_MASTER , "master")
DECLARE_CONSTANT_QSTRING(FRAMA_SEQUENCES_SLAVES , "slaves")

DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_TIMEOUT , "timeoutms")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_AVOID_TIMEOUT_WAIT , "avoidTimeOutWait")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_MIN_THROTTLE_RATIO , "minThrottleRatio")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_MULTIPLIER , "multiplier")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_TRANSIENT_FRAME_SIZE , "cacheSize")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_USE_PRGRSS_INDICATOR , "usePrgrssIndicator")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_START_MODE , "startMode")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_MASTER , "master")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTORS , "functors")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_CONNECTIONS , "connections")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_CONNECT_FROM , "from")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_CONNECT_TO , "to")

DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_DEFAULT , "aosk_firmnetwork_foo")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_DEFAULT , "aosk_link_foo")

DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_TYPE , "backendType")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_AS_PLAYER , "asPlayer")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_LINK_RESP_DUMMY_FRAME , "linkRespDummy")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_FIRMNETWORK_LOGGING , "isFnwkLogging")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_FIRMNETWORK_LOGGING_DECORATOR , "loggingDecorator")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_RECORD_LINK , "recordLink")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_IS_RECORD_LINK , "isRecordLink")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_RECORD_LINK_INCOMING_MSGKEYS , "incomingMsgkeys")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_RECORD_LINK_OUTCOMING_MSGKEYS , "outcomingMsgkeys")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_FIRMNETWORK_CYPHERING , "isCyphering")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_FIRMNETWORK_CYPHERING_SCRIPT , "cypheringScript")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_CONNECTOR , "connector")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_CONNECTOR_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_CONNECTOR_SETTINGS , "settings")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK , "backendLink")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_LINK , "link")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_LINK_SETTINGS , "settings")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK , "firmnetwork")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_ALTS , "firmnetworkAlts")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_BACKEND_FIRMNETWORK_SETTINGS , "settings")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_SELECTED_SUBMODES , "selectedSubmodes")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_SUBMODES , "submodes")
DECLARE_CONSTANT_QSTRING(FRAMA_FUNCTION_FUNCTOR_MSGKEY , "msgkey")

DECLARE_CONSTANT_QSTRING(firmnetwork_status , "status")

DECLARE_CONSTANT_QBYTEARRAY(FRAMA_PARAM_PARCEL_NODE_NAME , "nnm")
DECLARE_CONSTANT_QBYTEARRAY(FRAMA_PARAM_PARCEL_DEF_NAME , "dnm")
DECLARE_CONSTANT_QBYTEARRAY(FRAMA_PARAM_PARCEL_MSG_KEY , "mgk")
DECLARE_CONSTANT_QBYTEARRAY(FRAMA_PARAM_PARCEL_EPOCH , "epc")

DECLARE_CONSTANT_QSTRING(FRAMA_PDEFEX_BYTE_START_INDEX , "byteStartIndex")
DECLARE_CONSTANT_QSTRING(FRAMA_PDEFEX_PARAM_INDEX , "paramIndex")

DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_KEYEDNAME , "keyedName")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_NOTE , "note")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TIMESTAMP , "timeStamp")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_PARAMS , "params")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_ENUMS , "enums")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_MSGKEY_BYTE_INDICES , "msgkeyByteIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_MSGKEY_BYTE_START_INDICES , "msgkeyByteStartIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_PAYLOAD_RANGE_INDICES , "payloadRangeIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_PAYLOAD_LENGTH_INDICES , "payloadLengthIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_FRAME_LENGTH_FIXED , "frameLength")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_FRAME_LENGTH_INDICES , "frameLengthIndices")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPLS , "frameTemplates")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY , "msgkey")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_PARAM_SEQ , "paramseq")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_PARAM_SEQ_NAME , "name")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_PARAM_SEQ_BYTE_INDEX , "byteIdx")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_PARAM_SEQ_PARAM_INDEX , "paramIdx")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY_NOTE , "msgkeyNote")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY_FILLERS , "msgkeyFillers")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY_PARTS , "msgkeyParts")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY_PARTS_DETAILED , "msgkeyPartsDetailed")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY_PART , "msgkeyPart")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY_HOT_PARAM , "hotParam")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_TMPL_MSGKEY_SGRPLS , "sgrpls")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_CHECKSUMS , "checksums")
DECLARE_CONSTANT_QSTRING(FRAMA_ENGINE_FILLERS , "fillers")

DECLARE_CONSTANT_QSTRING(FUNCTION_KEY , "key")
DECLARE_CONSTANT_QSTRING(FUNCTION_SUGARBOX , "sugarbox")
DECLARE_CONSTANT_QSTRING(FUNCTION_SUGARBOX_SUGARPILE , "sugarpile")

DECLARE_CONSTANT_QSTRING(FUNCTION_SUBMODE_DEFAULT , "dft")

const int FRAMA_ENGINE_TMPL_PARAM_DEFEX_NAME_INDEX = 0;
const int FRAMA_ENGINE_TMPL_PARAM_DEFEX_BYTE_START_INDEX_INDEX = 1;
const int FRAMA_ENGINE_TMPL_PARAM_DEFEX_PARAM_INDEX_INDEX = 2;

const char HEX_SEPARATOR = ':';
DECLARE_CONSTANT_QSTRING(long_zero_hex , "00:00:...:00:00")
const int long_zero_width = 28;

const qint64 function_timeout_wait_default = -1;
const int function_timeout_default = 3000;
const int function_transient_frame_size_default = 100000;
const int state_sending_delay_default = 0;

const int function_multiplier_default = 1;

// keywords in model save/load json file

DECLARE_CONSTANT_QSTRING(sequence_pair , "pair")
DECLARE_CONSTANT_QSTRING(sequence_ping , "pingModel")
DECLARE_CONSTANT_QSTRING(sequence_pong , "pongModel")
DECLARE_CONSTANT_QSTRING(sequence_name , "name")
DECLARE_CONSTANT_QSTRING(sequence_state0 , "state0")
DECLARE_CONSTANT_QSTRING(sequence_states , "states")
DECLARE_CONSTANT_QSTRING(sequence_state_req_keys , "reqKeys")
DECLARE_CONSTANT_QSTRING(sequence_state_resp_key , "respKey")
DECLARE_CONSTANT_QSTRING(sequence_state_name , "name")
DECLARE_CONSTANT_QSTRING(sequence_state_engine , "engine")

DECLARE_CONSTANT_QSTRING(sequence_state_use_req_fltr_cnds , "usereqfcs")
DECLARE_CONSTANT_QSTRING(sequence_state_req_fltr_cnds , "reqfcs")
DECLARE_CONSTANT_QSTRING(sequence_state_req_fltr_cnd_respparams , "respParams")
DECLARE_CONSTANT_QSTRING(sequence_state_req_fltr_cnd_reqkey , "reqkey")
DECLARE_CONSTANT_QSTRING(sequence_state_req_fltr_cnd_reqparams , "params")
DECLARE_CONSTANT_QSTRING(sequence_state_req_fltr_cnd_reqexpr , "expr")

DECLARE_CONSTANT_QSTRING(sequence_state_use_post_fltr_cnds , "usepostfcs")
DECLARE_CONSTANT_QSTRING(sequence_state_post_fltr_cnds , "postfcs")
DECLARE_CONSTANT_QSTRING(sequence_state_post_fltr_cnd_respparams , "respParams")
DECLARE_CONSTANT_QSTRING(sequence_state_post_fltr_cnd_reqkey , "reqkey")
DECLARE_CONSTANT_QSTRING(sequence_state_post_fltr_cnd_reqparams , "params")
DECLARE_CONSTANT_QSTRING(sequence_state_post_fltr_cnd_reqexpr , "expr")

DECLARE_CONSTANT_QSTRING(sequence_state_enable_timeout , "enableTimeout")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_mgr , "tmgr")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_using_conditional_turning_off , "conditionalTurningOff")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_retrying_interval , "retryingInterval")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_matching_packs , "matchingPacks")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_ref_msgkey , "refMsgkey")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_ref_param , "refParam")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_matching_msgkey , "matchingMsgkey")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_matching_param , "matchingParam")
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_matching_value , "matchingValue")

const int retrying_interval_default = 1500;
const int retrying_max_times_default = 5;
DECLARE_CONSTANT_QSTRING(sequence_state_timeout_retrying_max_times , "retryingMaxTimes")
DECLARE_CONSTANT_QSTRING(sequence_state_only_accpet_dummy_req , "onlyAcceptDummyReq")
DECLARE_CONSTANT_QSTRING(sequence_state_default_params , "defaultParams")
DECLARE_CONSTANT_QSTRING(sequence_state_default_param_name , "defaultParamName")
DECLARE_CONSTANT_QSTRING(sequence_state_default_param_value , "defaultParamValue")
DECLARE_CONSTANT_QSTRING(sequence_state_transit , "transit")
DECLARE_CONSTANT_QSTRING(sequence_state_transit_self_wait , "transitSelfWait")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper , "mapper")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_mode , "mode")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_sending_delay , "delay")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_play , "play")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_classifiers , "clssfs")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_req_regex , "reqRegex")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rsp_clssf , "respClassifier")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_play_on , "on")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_play_fetch , "fetch")

DECLARE_CONSTANT_QSTRING(sequence_state_enable_rt_frames_gen , "enableRuntimeFramesGen")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg , "rtfg")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_fill_which_state , "fillWhichState")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_forloopn , "rtfgForLoopN")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_forloopn_recompute , "rtfgForLoopNRecompute")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_forloopn_recomputer_expr , "rtfgForLoopNRecomputerExpr")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_only_fill_dummy_frames , "rtfgOnlyFillDummyFrames")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_srcmsgkey , "rtfgSrcMsgkey")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_srcparams , "rtfgSrcParams")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_tgtmsgkey , "rtfgTgtMsgkey")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_tgtparams , "rtfgTgtParams")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_param , "param")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtfg_expr , "expr")

DECLARE_CONSTANT_QSTRING(sequence_state_enable_rt_frames_picker , "enableRuntimeFramesPicker")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtpicker , "rtpicker")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtpicker_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtpicker_pick_all , "pickall")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtpicker_index_param , "indexparam")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtpicker_index_filler , "indexfiller")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_rtpicker_index_param_in_filler , "indexparaminfiller")

DECLARE_CONSTANT_QSTRING(sequence_state_enable_stopper , "enableStopper")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stopper , "stopper")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stopper_stopping_conditions , "conditions")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stopper_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stopper_matches , "matches")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stopper_matching_params , "params")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stopper_matching_code , "code")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stopper_matching_stopping_reason_param , "reason")

DECLARE_CONSTANT_QSTRING(sequence_state_mapper_paly_freq_hz , "freqHz")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_play_data_src , "dataSrc")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_resps , "resps")
DECLARE_CONSTANT_QSTRING(sequence_state_mapper_stash , "stash")
DECLARE_CONSTANT_QSTRING(sequence_paths , "paths")

DECLARE_CONSTANT_QBYTEARRAY(cparcel_engine , "e")
DECLARE_CONSTANT_QBYTEARRAY(cparcel_frames , "f")
DECLARE_CONSTANT_QBYTEARRAY(cparcel_timestamp , "t")


DECLARE_CONSTANT_QSTRING(frama_interf_item_param_name , "paramName")
DECLARE_CONSTANT_QSTRING(frama_interf_item_depth , "depth")
DECLARE_CONSTANT_QSTRING(frama_interf_item_index , "index")


}

#endif // AOS_KERNEL_GLOBAL_FRAMA_H
