#ifndef AOS_KERNEL_PATHANALYZER_GLOBAL_H
#define AOS_KERNEL_PATHANALYZER_GLOBAL_H

#include <QString>
#include "aos_kernel_global_base.h"

namespace aos {

enum PATH_ANALYZER_SUGGEST_ACTION {

    PATH_ANALYZER_SUGGEST_UNDEFINED        = 0,
    PATH_ANALYZER_SUGGEST_UPDATE_MPXDEF    = 100,
    PATH_ANALYZER_SUGGEST_UPDATE_LONLAT    = 200,
    PATH_ANALYZER_SUGGEST_UPDATE_HEIGHT    = 300,
    PATH_ANALYZER_SUGGEST_UPDATE_VARIABLE  = 400

};

DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_action , "parameter")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_parameter , "parameter")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_data      , "data")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param01   , "param01")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param02   , "param02")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param03   , "param03")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param04   , "param04")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param05   , "param05")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param06   , "param06")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param07   , "param07")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param08   , "param08")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param09   , "param09")
DECLARE_CONSTANT_QSTRING(pathanalyzer_suggest_param10   , "param10")

}

#endif // AOS_KERNEL_PATHANALYZER_GLOBAL_H
