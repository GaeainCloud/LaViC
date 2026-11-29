/*
 *
 *..................................................................................................
 *...............oooooo......oooooo..o.oooo....oooo..........................................oooo...
 *.............d8P'..`Y8b..d8P'....`Y8.`888....8P'...........................................`888...
 *.. .oooo....888......888.Y88bo........888..d8'......ooooo...oooo.d8b.ooo...oo......ooooo....888...
 *..`P..)88b..888......888..``Y8888o....88888I......d88'.`88b.`888''8P.`888P`Y88b..d88'.`88b..888...
 *....oP`888..888......888......``Y88b..888`88b.....888ooo888..888......888...888..888ooo888..888...
 *..d8(..888..`88b....d88'.oo......d8P..888..`88b...888.....o..888......888...888..888.....o..888...
 *..`Y888''8o..`Y8bood8P'..8''88888P'..o888o..o888o.`Y8bod8P'.d888b....o888o.o888o.`Y8bod8P'.o888o..
 *..................................................................................................
 *
 * This file is part of aOS-Kernel. aOS-Kernel is an pseudo OS kernel (Operating System kernel)
 * for Aossci(TM) Made Unmanned Systems.
 *
 * Copyright (C) Aossci, Inc - All Rights Reserved
 * Unauthorized copying of this file, via any medium is strictly prohibited
 * Proprietary and confidential
 * Written by Taylor in AOSSCI, Inc,. Jun 6, 2019
 *
 */

#ifndef AOS_KERNEL_GLOBAL_BASE_H
#define AOS_KERNEL_GLOBAL_BASE_H

//QByteArray
typedef  const char* const CONST_CHAR_PTR_QBYTEARRAY;
//typedef  const QByteArray CONST_CHAR_PTR_QSTRING;

//QString
typedef  const char* const CONST_CHAR_PTR_QSTRING;
//typedef  const QString CONST_CHAR_PTR_QSTRING;

//std::string
typedef  const char* const CONST_CHAR_PTR_STDSTRING;
//typedef  const std::string CONST_CHAR_PTR_STDSTRING;

#define DECLARE_CONSTANT(NAMESPACE,NAME) \
namespace NAMESPACE\
{\
    extern QString get##NAME();\
}

#define IMPLEMENT_CONSTANT(NAMESPACE,NAME,VALUE)\
namespace NAMESPACE\
{\
    QString get##NAME()\
    {\
        return VALUE;\
    }\
}

#define GET_DECLARE_CONSTANT(NAMESPACE,NAME)  (NAMESPACE:: get##NAME())

#define DECLARE_CONSTANT_FUNC(NAME,VALUE) \
    static QString get_func_##NAME()\
    {\
        return VALUE;\
    }\

#define GET_DECLARE_CONSTANT_FUNC(NAME)  (get_func_##NAME())


#define DECLARE_CONSTANT_QSTRING(CONSTANTNAME,CONSTANTVAL) \
    CONST_CHAR_PTR_QSTRING CONSTANTNAME = (CONSTANTVAL);

#define GET_QSTRING_FROM_CONST_CHAR_PTR(CONSTANTNAME)       QString(CONSTANTNAME)

//#define GET_QSTRING_FROM_CONST_CHAR_PTR_TO_CONST_PTR(CONSTANTNAME)       QString(CONSTANTNAME).toStdString().c_str()
#define GET_QSTRING_FROM_CONST_CHAR_PTR_TO_CONST_PTR(CONSTANTNAME)       (CONSTANTNAME)

#define DECLARE_CONSTANT_QBYTEARRAY(CONSTANTNAME,CONSTANTVAL) \
    CONST_CHAR_PTR_QBYTEARRAY CONSTANTNAME = (CONSTANTVAL);

#define GET_QBYTEARRAY_FROM_CONST_CHAR_PTR(CONSTANTNAME)       QByteArray(CONSTANTNAME)

#define DECLARE_CONSTANT_STDSTRING(CONSTANTNAME,CONSTANTVAL)\
    CONST_CHAR_PTR_STDSTRING CONSTANTNAME = (CONSTANTVAL);

#define GET_STDSTRING_FROM_CONST_CHAR_PTR(CONSTANTNAME)       std::string(CONSTANTNAME)


template <typename T>
T GET_CONSTANT_STRUCT()
{
    return T();
}

#define DECLARE_CONSTANT_STRUCT_TYPEDEF(STRUCT_NAME,TYPEDEF_NAME) \
typedef STRUCT_NAME TYPEDEF_NAME;

#define GET_STRUCT_INSTANCE(TYPEDEF_NAME)       GET_CONSTANT_STRUCT<TYPEDEF_NAME>()


#endif // AOS_KERNEL_GLOBAL_BASE_H
