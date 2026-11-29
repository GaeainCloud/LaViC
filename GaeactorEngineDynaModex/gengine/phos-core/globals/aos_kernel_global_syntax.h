#ifndef AOS_KERNEL_GLOBAL_SYNTAX_H
#define AOS_KERNEL_GLOBAL_SYNTAX_H

#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

enum E_AOSKERNEL_SYNTAX_LEVEL {

    E_AOSKERNEL_SYNTAX_PASS = 0,
    E_AOSKERNEL_SYNTAX_WARN = 1,
    E_AOSKERNEL_SYNTAX_ERRO = 2

};

enum E_AOSKERNEL_SYNTAX_CODE {

    E_AOSKERNEL_SYNTAX_1000 = 1000,
    E_AOSKERNEL_SYNTAX_1001 = 1001,
    E_AOSKERNEL_SYNTAX_1002 = 1002,
    E_AOSKERNEL_SYNTAX_1003 = 1003,
    E_AOSKERNEL_SYNTAX_1004 = 1004,
    E_AOSKERNEL_SYNTAX_1100 = 1100,
    E_AOSKERNEL_SYNTAX_3000 = 3000

};

struct SyntaxCodeMapping : QMap<E_AOSKERNEL_SYNTAX_CODE, QString> {

    SyntaxCodeMapping() {
        operator[](E_AOSKERNEL_SYNTAX_1000) = "state pack %1 not found.";
        operator[](E_AOSKERNEL_SYNTAX_1001) = "cycle number > 0 requires heartbeat > 0.";
        operator[](E_AOSKERNEL_SYNTAX_1002) = "state pack requires driving sources.";
        operator[](E_AOSKERNEL_SYNTAX_1003) = "state %1 bind consensus %2 not found.";
        operator[](E_AOSKERNEL_SYNTAX_1004) = "state %1 set as output but not found output in state reactor, its value will always default.";
        operator[](E_AOSKERNEL_SYNTAX_1100) = "state %1 not found.";
        operator[](E_AOSKERNEL_SYNTAX_3000) = "calling plan requires non zero heartbeat time interval.";
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(SyntaxCodeMapping , syntax_code_mapping)

struct SyntaxLevelMapping : QMap<E_AOSKERNEL_SYNTAX_CODE, E_AOSKERNEL_SYNTAX_LEVEL> {

    SyntaxLevelMapping() {
        operator[](E_AOSKERNEL_SYNTAX_1000) = E_AOSKERNEL_SYNTAX_ERRO;
        operator[](E_AOSKERNEL_SYNTAX_1001) = E_AOSKERNEL_SYNTAX_WARN;
        operator[](E_AOSKERNEL_SYNTAX_1002) = E_AOSKERNEL_SYNTAX_WARN;
        operator[](E_AOSKERNEL_SYNTAX_1003) = E_AOSKERNEL_SYNTAX_WARN;
        operator[](E_AOSKERNEL_SYNTAX_1004) = E_AOSKERNEL_SYNTAX_WARN;
        operator[](E_AOSKERNEL_SYNTAX_1100) = E_AOSKERNEL_SYNTAX_ERRO;
        operator[](E_AOSKERNEL_SYNTAX_3000) = E_AOSKERNEL_SYNTAX_ERRO;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(SyntaxLevelMapping , syntax_level_mapping)

}

#endif // AOS_KERNEL_GLOBAL_SYNTAX_H
