#ifndef AOS_KERNEL_CALLINGSUGAR_GLOBAL_H
#define AOS_KERNEL_CALLINGSUGAR_GLOBAL_H

#include <QString>
#include <QJsonObject>
#include <QMap>
#include "aos_kernel_global_base.h"

namespace aos {

enum CallingSugarStateStyleType {

    CSGR_STA_STYLE_DOT = 100,
    CSGR_STA_STYLE_FILL = 200

};

struct CallingSugarStateStyleTypeHelper : public QMap<CallingSugarStateStyleType, QString>
{
    CallingSugarStateStyleTypeHelper()
    {
        operator[](CSGR_STA_STYLE_DOT)  = "dot";
        operator[](CSGR_STA_STYLE_FILL) = "fill";
    }

    static QList<CallingSugarStateStyleType> list()
    {
        QList<CallingSugarStateStyleType> l;
        l << CSGR_STA_STYLE_DOT
          << CSGR_STA_STYLE_FILL
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CallingSugarStateStyleTypeHelper , csgr_sta_style_type2name)

struct CallingSugarStateStyleJsonHelper : public QMap<CallingSugarStateStyleType, QString>
{
    CallingSugarStateStyleJsonHelper()
    {
        operator[](CSGR_STA_STYLE_DOT)  = R"({"type":"dot",  "rgb":"#FF0000", "anim":"flash", "stylesheet":{}, "position":"topright"})";
        operator[](CSGR_STA_STYLE_FILL) = R"({"type":"fill", "rgb":"#FF0000", "anim":"flash", "stylesheet":{}})";
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CallingSugarStateStyleJsonHelper , csgr_sta_style_type2examplejson)

}

#endif // AOS_KERNEL_CALLINGSUGAR_GLOBAL_H
