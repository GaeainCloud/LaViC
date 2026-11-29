#ifndef AOS_KERNEL_MISSIONEX_PARAM_DATA_TYPE_MAPPING_GLOBAL_H
#define AOS_KERNEL_MISSIONEX_PARAM_DATA_TYPE_MAPPING_GLOBAL_H

#include "aos_kernel_missionex_global.h"
#include "aos_kernel_global.h"

namespace aos {

struct MissionExSourceMappingDataTypeToParamDataType : public QMap<MissionExSourceMappingDataType, aos::ParamDataType>{

    MissionExSourceMappingDataTypeToParamDataType() {
        operator[](MxSrcMappingDataUndef) = aos::ParamDataVariantSize;
        operator[](MxSrcMappingDataInt8) = aos::ParamDataINT8;
        operator[](MxSrcMappingDataUint8) = aos::ParamDataUINT8;
        operator[](MxSrcMappingDataInt16) = aos::ParamDataINT16;
        operator[](MxSrcMappingDataUint16) = aos::ParamDataUINT16;
        operator[](MxSrcMappingDataInt32) = aos::ParamDataLONG32;
        operator[](MxSrcMappingDataUint32) = aos::ParamDataULONG32;
        operator[](MxSrcMappingDataInt64) = aos::ParamDataLONGLONG64;
        operator[](MxSrcMappingDataUint64) = aos::ParamDataULONGLONG64;
        operator[](MxSrcMappingDataFloat) = aos::ParamDataFLOAT32;
        operator[](MxSrcMappingDataDouble) = aos::ParamDataDOUBLE64;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(MissionExSourceMappingDataTypeToParamDataType , mx_src_mapping_data_type_param_data_type)



}


#endif // AOS_KERNEL_MISSIONEX_PARAM_DATA_TYPE_MAPPING_GLOBAL_H
