#ifndef AOS_KERNEL_GLOBAL_EXPREX_H
#define AOS_KERNEL_GLOBAL_EXPREX_H

#include <QMap>
#include <QString>
#include "aos_kernel_global_base.h"
namespace aos {

enum EXPREX_BYTE2VALUE_TYPE {

    EXPREX_BYTE2VALUE_UNDEFINE = 0,
    EXPREX_BYTE2VALUE_____INT8 = 1,
    EXPREX_BYTE2VALUE____UINT8 = 2,
    EXPREX_BYTE2VALUE____INT16 = 3,
    EXPREX_BYTE2VALUE___UINT16 = 4,
    EXPREX_BYTE2VALUE____INT32 = 5,
    EXPREX_BYTE2VALUE___UINT32 = 6,
    EXPREX_BYTE2VALUE____INT64 = 7,
    EXPREX_BYTE2VALUE___UINT64 = 8,
    EXPREX_BYTE2VALUE__FLOAT32 = 9,
    EXPREX_BYTE2VALUE_DOUBLE64 = 10,
    EXPREX_BYTE2VALUE__BOOLEAN = 11

};

struct EXPREX_BYTE2VALUE_NAME2TYPE : QMap<QString, EXPREX_BYTE2VALUE_TYPE> {

    EXPREX_BYTE2VALUE_NAME2TYPE() {
        operator[]("undef"     ) =    EXPREX_BYTE2VALUE_UNDEFINE;
        operator[]("int8"      ) =    EXPREX_BYTE2VALUE_____INT8;
        operator[]("uint8"     ) =    EXPREX_BYTE2VALUE____UINT8;
        operator[]("int16"     ) =    EXPREX_BYTE2VALUE____INT16;
        operator[]("uint16"    ) =    EXPREX_BYTE2VALUE___UINT16;
        operator[]("int32"     ) =    EXPREX_BYTE2VALUE____INT32;
        operator[]("uint32"    ) =    EXPREX_BYTE2VALUE___UINT32;
        operator[]("int64"     ) =    EXPREX_BYTE2VALUE____INT64;
        operator[]("uint64"    ) =    EXPREX_BYTE2VALUE___UINT64;
        operator[]("float32"   ) =    EXPREX_BYTE2VALUE__FLOAT32;
        operator[]("double64"  ) =    EXPREX_BYTE2VALUE_DOUBLE64;
        operator[]("boolean"   ) =    EXPREX_BYTE2VALUE__BOOLEAN;
    }

    bool has_type(QString t) {
        return this->contains(t);
    }

};

struct EXPREX_BYTE2VALUE_TYPE2WIDTH : QMap<EXPREX_BYTE2VALUE_TYPE, int> {

    EXPREX_BYTE2VALUE_TYPE2WIDTH() {
        operator[](EXPREX_BYTE2VALUE_UNDEFINE) =  -1;
        operator[](EXPREX_BYTE2VALUE_____INT8) =   1;
        operator[](EXPREX_BYTE2VALUE____UINT8) =   1;
        operator[](EXPREX_BYTE2VALUE____INT16) =   2;
        operator[](EXPREX_BYTE2VALUE___UINT16) =   2;
        operator[](EXPREX_BYTE2VALUE____INT32) =   4;
        operator[](EXPREX_BYTE2VALUE___UINT32) =   4;
        operator[](EXPREX_BYTE2VALUE____INT64) =   8;
        operator[](EXPREX_BYTE2VALUE___UINT64) =   8;
        operator[](EXPREX_BYTE2VALUE__FLOAT32) =   4;
        operator[](EXPREX_BYTE2VALUE_DOUBLE64) =   8;
        operator[](EXPREX_BYTE2VALUE__BOOLEAN) =   1;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(EXPREX_BYTE2VALUE_NAME2TYPE , bytes2value_name_to_type)
DECLARE_CONSTANT_STRUCT_TYPEDEF(EXPREX_BYTE2VALUE_TYPE2WIDTH , bytes2value_width_to_type)

enum EXPREX_BYTE2VALUE_ENDIANNESS {

    EXPREX_BYTE2VALUE_LITTLE_ENDIANNESS = 0,
    EXPREX_BYTE2VALUE_BIG____ENDIANNESS = 1

};

struct EXPREX_BYTE2VALUE_ENDIANNESS2TYPE : QMap<QString, EXPREX_BYTE2VALUE_ENDIANNESS> {

    EXPREX_BYTE2VALUE_ENDIANNESS2TYPE() {
        operator[]("LE") =    EXPREX_BYTE2VALUE_LITTLE_ENDIANNESS;
        operator[]("BE") =    EXPREX_BYTE2VALUE_BIG____ENDIANNESS;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(EXPREX_BYTE2VALUE_ENDIANNESS2TYPE , bytes2value_endianness_to_type)

}

#endif // AOS_KERNEL_GLOBAL_EXPREX_H
