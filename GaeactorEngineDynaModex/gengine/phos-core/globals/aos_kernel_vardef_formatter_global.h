#pragma execution_character_set("utf-8")
#ifndef AOS_KERNEL_VARDEF_FORMATTER_GLOBAL_H
#define AOS_KERNEL_VARDEF_FORMATTER_GLOBAL_H

#include <QString>
#include <QDateTime>
#include <QTime>
#include <cmath>
#include"aos_kernel_global_base.h"
namespace aos {

enum VarDefFormatterPluginType {
    VarDefFormatterNone = 0,
    VarDefFormatterEpochSecDateTime = 1,
    VarDefFormatterEpochMSecDateTime = 2,
    VarDefFormatterFormatSeconds = 3,
    VarDefFormatterFormatMinutes = 4,
    VarDefFormatterFormatSecondsContainDay = 5,
    VarDefFormatterLongitudeDouble = 10,
    VarDefFormatterLatitudeDouble = 11,
    VarDefFormatterLongitudeInteger = 12,
    VarDefFormatterLatitudeInteger = 13,
    VarDefFormatterHeightInteger = 20
};


DECLARE_CONSTANT_QSTRING(vardef_formatter_plugin_prefix , "format://")

struct VarDefFormatterPluginURLHelper : public QMap<VarDefFormatterPluginType, QString>
{
    VarDefFormatterPluginURLHelper()
    {
#if defined (Q_OS_WIN)
        operator[](VarDefFormatterNone) = QString(vardef_formatter_plugin_prefix) + "None";
        operator[](VarDefFormatterEpochSecDateTime) = QString(vardef_formatter_plugin_prefix) + "EpochSecDateTime";
        operator[](VarDefFormatterEpochMSecDateTime) = QString(vardef_formatter_plugin_prefix) + "EpochMSecDateTime";
        operator[](VarDefFormatterFormatSeconds) = QString(vardef_formatter_plugin_prefix) + "FormatSeconds?p=hh:mm:ss";
        operator[](VarDefFormatterFormatMinutes) = QString(vardef_formatter_plugin_prefix) + "FormatMinutes?p=hh:mm:ss";
        operator[](VarDefFormatterFormatSecondsContainDay) = QString(vardef_formatter_plugin_prefix) + "FormatSecondsContainDay?p=hh:mm:ss";
        operator[](VarDefFormatterLongitudeDouble)  = QString(vardef_formatter_plugin_prefix) + "LongitudeDouble?type=float,significant=7";
        operator[](VarDefFormatterLatitudeDouble) = QString(vardef_formatter_plugin_prefix) + "LatitudeDouble?type=float,significant=7";
        operator[](VarDefFormatterLongitudeInteger)  = QString(vardef_formatter_plugin_prefix) + "LongitudeInteger?type=float,significant=7";
        operator[](VarDefFormatterLatitudeInteger) = QString(vardef_formatter_plugin_prefix) + "LatitudeInteger?type=float,significant=7";
        operator[](VarDefFormatterHeightInteger) = QString(vardef_formatter_plugin_prefix) + "HeightInteger?type=float,significant=3";
#elif defined (Q_OS_LINUX)
        operator[](VarDefFormatterNone) = "format://None";
        operator[](VarDefFormatterEpochSecDateTime) = "format://EpochSecDateTime";
        operator[](VarDefFormatterEpochMSecDateTime) = "format://EpochMSecDateTime";
        operator[](VarDefFormatterFormatSeconds) = "format://FormatSeconds?p=hh:mm:ss";
        operator[](VarDefFormatterFormatMinutes) = "format://FormatMinutes?p=hh:mm:ss";
        operator[](VarDefFormatterFormatSecondsContainDay) = "format://FormatSecondsContainDay?p=hh:mm:ss";
        operator[](VarDefFormatterLongitudeDouble)  = "format://LongitudeDouble?type=float,significant=7";
        operator[](VarDefFormatterLatitudeDouble) = "format://LatitudeDouble?type=float,significant=7";
        operator[](VarDefFormatterLongitudeInteger)  = "format://LongitudeInteger?type=float,significant=7";
        operator[](VarDefFormatterLatitudeInteger) = "format://LatitudeInteger?type=float,significant=7";
        operator[](VarDefFormatterHeightInteger) = "format://HeightInteger?type=float,significant=3";
#else
#error "Current aos-kernel only runnable on Win/Mac/Linux systems."
#endif
    }

};
DECLARE_CONSTANT_STRUCT_TYPEDEF(VarDefFormatterPluginURLHelper , vardef_formatter_plugin_url_type)

DECLARE_CONSTANT_QSTRING(vardef_options_uri_mssnrt , "opturi://mssnrt")
DECLARE_CONSTANT_QSTRING(vardef_options_uri_mssnrt_param_type , "type")
DECLARE_CONSTANT_QSTRING(vardef_options_uri_mssnrt_undefined         , "opturi://mssnrt?type,undefined") // by default
DECLARE_CONSTANT_QSTRING(vardef_options_uri_mssnrt_realglobal2global , "opturi://mssnrt?type,realglobal2global") // by default
DECLARE_CONSTANT_QSTRING(vardef_options_uri_mssnrt_realglobal2real   , "opturi://mssnrt?type,realglobal2real")
enum OPTURI_MSSNRT_TYPES {

    OPTURI_MSSNRT_UNDEFINED = -1,         // undefined
    OPTURI_MSSNRT_REALGLOBAL2GLOBAL = 0,  // mavlink1 protocol
    OPTURI_MSSNRT_REALGLOBAL2REAL   = 1   // aoa protocol

};

struct OptUriMssnRtTypesHelper : public  QMap<QString, OPTURI_MSSNRT_TYPES> {

    OptUriMssnRtTypesHelper()
    {
        operator[]("undefined")             = OPTURI_MSSNRT_REALGLOBAL2GLOBAL;
        operator[]("realglobal2global")     = OPTURI_MSSNRT_REALGLOBAL2GLOBAL;
        operator[]("realglobal2real")       = OPTURI_MSSNRT_REALGLOBAL2REAL;
    }

    static QStringList option_uri_list() {
        return QStringList() << vardef_options_uri_mssnrt
                             << vardef_options_uri_mssnrt_undefined
                             << vardef_options_uri_mssnrt_realglobal2global
                             << vardef_options_uri_mssnrt_realglobal2real;
    }

    static OPTURI_MSSNRT_TYPES parse_option_uri(const QString& opturi) {
        if (opturi.trimmed().isEmpty()) {
            return OPTURI_MSSNRT_UNDEFINED;
        } else if (opturi == aos::vardef_options_uri_mssnrt) {
            return OPTURI_MSSNRT_REALGLOBAL2GLOBAL;
        } else {
            auto parts = opturi.split("?", QString::SkipEmptyParts);
            switch (parts.size()) {
            case 0: {
                if (opturi == aos::vardef_options_uri_mssnrt) {
                    return OPTURI_MSSNRT_REALGLOBAL2GLOBAL;
                } else {
                    return OPTURI_MSSNRT_UNDEFINED;
                }
            }
            case 1: {
                // e.g. "opturi://mssnrt"
                return OPTURI_MSSNRT_REALGLOBAL2GLOBAL;
            }
            case 2: {
                // e.g. type=realglobal2global
                auto part2 = parts.at(1);
                auto part2parts = part2.split("=", QString::SkipEmptyParts);
                if (part2parts.size() != 2) {
                    return OPTURI_MSSNRT_REALGLOBAL2GLOBAL;
                } else {
                    // e.g. realglobal2global
                    auto part2part2 = part2parts.at(1);
                    return OptUriMssnRtTypesHelper()[part2part2];
                }
            }
            }
        }
    }
};

//DECLARE_CONSTANT_STRUCT_TYPEDEF(OptUriMssnRtTypesHelper , opturi_mssnrt_typename2type)



struct VarDefFormatterPluginNameTypeHelper : public  QMap<QString, VarDefFormatterPluginType> {

    VarDefFormatterPluginNameTypeHelper()
    {
        operator[]("None") = VarDefFormatterNone;
        operator[]("EpochSecDateTime") = VarDefFormatterEpochSecDateTime;
        operator[]("EpochMSecDateTime") = VarDefFormatterEpochMSecDateTime;
        operator[]("FormatSeconds") = VarDefFormatterFormatSeconds;
        operator[]("FormatMinutes") = VarDefFormatterFormatMinutes;
        operator[]("FormatSecondsContainDay") = VarDefFormatterFormatSecondsContainDay;
        operator[]("LongitudeDouble") = VarDefFormatterLongitudeDouble;
        operator[]("LatitudeDouble") = VarDefFormatterLatitudeDouble;
        operator[]("LongitudeInteger") = VarDefFormatterLongitudeInteger;
        operator[]("LatitudeInteger") = VarDefFormatterLatitudeInteger;
        operator[]("HeightInteger") = VarDefFormatterHeightInteger;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VarDefFormatterPluginNameTypeHelper , vardef_formatter_plugin_name_type)

struct VarDefFormatterPluginTypeHelper : public QMap<VarDefFormatterPluginType, QString>
{
    VarDefFormatterPluginTypeHelper()
    {
        operator[](VarDefFormatterNone) = "None";
        operator[](VarDefFormatterEpochSecDateTime) = "EpochSecDateTime";
        operator[](VarDefFormatterEpochMSecDateTime) = "EpochMSecDateTime";
        operator[](VarDefFormatterFormatSeconds) = "FormatSeconds";
        operator[](VarDefFormatterFormatMinutes) = "FormatMinutes";
        operator[](VarDefFormatterFormatSecondsContainDay) = "FormatSecondsContainDay";
        operator[](VarDefFormatterLongitudeDouble)  = "LongitudeDouble";
        operator[](VarDefFormatterLatitudeDouble) = "LatitudeDouble";
        operator[](VarDefFormatterLongitudeInteger)  = "LongitudeInteger";
        operator[](VarDefFormatterLatitudeInteger) = "LatitudeInteger";
        operator[](VarDefFormatterHeightInteger) = "HeightInteger";
    }

    static QList<VarDefFormatterPluginType> list()
    {
        QList<VarDefFormatterPluginType> l;
        l << VarDefFormatterNone
          << VarDefFormatterEpochSecDateTime
          << VarDefFormatterEpochMSecDateTime
          << VarDefFormatterFormatSeconds
          << VarDefFormatterFormatMinutes
          << VarDefFormatterFormatSecondsContainDay
          << VarDefFormatterLongitudeDouble
          << VarDefFormatterLatitudeDouble
          << VarDefFormatterLongitudeInteger
          << VarDefFormatterLatitudeInteger
          << VarDefFormatterHeightInteger
            ;
        return l;
    }

    static QJsonValue parse_format(const QJsonValue input, const QString& format) {

        QJsonValue result;

        auto parts = format.split("://", QString::SkipEmptyParts);
        if (parts.size() != 2) return result;
        auto addr_params = parts.at(1);
        auto urlparts = addr_params.split("?", QString::SkipEmptyParts);
        if (parts.size() != 2) return result;
        auto urladdr = urlparts.at(0);
        auto addrtype = GET_STRUCT_INSTANCE(aos::vardef_formatter_plugin_name_type)[urladdr];
        auto urlparams = urlparts.at(1);

        // get parameters in list
        auto urlparamlist = urlparams.split(",", QString::SkipEmptyParts);
        switch (addrtype) {
        case aos::VarDefFormatterNone: {
            return result;
        }
        case aos::VarDefFormatterEpochSecDateTime: {
            if (!input.isDouble()) return result;
            QDateTime dt;
            dt.setSecsSinceEpoch(input.toDouble());
            return dt.toString("yyyy-MM-dd hh:mm:ss");
            return result;
        }
        case aos::VarDefFormatterEpochMSecDateTime: {
            if (!input.isDouble()) return result;
            QDateTime dt;
            dt.setMSecsSinceEpoch(input.toDouble());
            return dt.toString("yyyy-MM-dd hh:mm:ss.zzz");
            return result;
        }
        case aos::VarDefFormatterFormatSeconds: {
            if(urlparamlist.isEmpty()) return result;
            if (!input.isDouble()) return result;

            // e.g.: p=hh:mm:ss
            auto ps = urlparamlist[0].split("=", QString::SkipEmptyParts);
            if (ps.size() != 2) {
                return result;
            }

            auto key = ps[0];
            QJsonValue value = ps[1];

            // format seconds to formatted
//            return QTime().addSecs(input.toInt(0)).toString(value.toString());
            return QTime(0, 0, 0).addSecs(static_cast<int>(input.toDouble(0))).toString(value.toString());
        }
        case aos::VarDefFormatterFormatMinutes: {
            if(urlparamlist.isEmpty()) return result;
            if (!input.isDouble()) return result;

            // e.g.: p=hhHmm
            auto ps = urlparamlist[0].split("=", QString::SkipEmptyParts);
            if (ps.size() != 2) {
                return result;
            }

            auto key = ps[0];
            QJsonValue value = ps[1];

            auto seconds = static_cast<int>(input.toDouble(0) * 60);

            // format seconds to formatted
            //            return QTime().addSecs(input.toInt(0)).toString(value.toString());
            return QTime(0, 0, 0).addSecs(seconds).toString(value.toString());
        }
        case aos::VarDefFormatterFormatSecondsContainDay: {
            if(urlparamlist.isEmpty()) return result;
            if (!input.isDouble()) return result;

            // e.g.: p=hhHmm
            auto ps = urlparamlist[0].split("=", QString::SkipEmptyParts);
            if (ps.size() != 2) {
                return result;
            }

            auto key = ps[0];
            QJsonValue value = ps[1];

            auto seconds = static_cast<int>(input.toDouble(0));

            // format seconds to formatted
            //            return QTime().addSecs(input.toInt(0)).toString(value.toString());
            return QString("%1:%2").arg(QString::number(seconds / (60 * 60 * 24))).arg(QTime(0, 0, 0).addSecs(seconds).toString(value.toString()));
        }
        case aos::VarDefFormatterLongitudeDouble:
        case aos::VarDefFormatterLatitudeDouble:
        case aos::VarDefFormatterLongitudeInteger:
        case aos::VarDefFormatterLatitudeInteger:
        case aos::VarDefFormatterHeightInteger: {
            // e.g.: type=float,significant=7
            if(urlparamlist.isEmpty()) return result;
            if (!input.isDouble()) return result;

            // parameters:
            // type
            // significant
            QString typeopt;
            int significant = 0;
            for (auto urlparam : urlparamlist) {
                auto ps = urlparam.split("=", QString::SkipEmptyParts);
                if (ps.size() != 2) return result;
                auto key = ps[0];
                QJsonValue value = ps[1];
                if (key == "type") {
                    typeopt = value.toString();
                } else if (key == "significant") {
                    significant = value.toString().toInt();
                }
            }
            auto inputvalue = input.toDouble();
            if (aos::VarDefFormatterLongitudeInteger == addrtype
                ||
                aos::VarDefFormatterLatitudeInteger  == addrtype
                ||
                aos::VarDefFormatterHeightInteger    == addrtype) {
                // integer lon/lat converted to float data
                inputvalue = inputvalue / pow(10, significant);
            }
            if (typeopt == "float") {
                // display in float type
                return QString::number(inputvalue, 'f', significant);
            } else if (typeopt == "dms") {
                // display in degrees, minutes, seconds
                auto dgr = static_cast<int>(fabs(inputvalue));
                auto resm = fabs(inputvalue) - dgr;
                auto mnt = static_cast<int>(resm * 60);
                auto ress = fabs(resm * 60) - mnt;
                auto snd = static_cast<int>(ress * 60);

                auto dir_char = "X";
                switch (addrtype) {
                case aos::VarDefFormatterLongitudeDouble:
                case aos::VarDefFormatterLongitudeInteger: {
                    if (inputvalue >= 0.0) {
                        dir_char = "E";
                    } else {
                        dir_char = "W";
                    }
                    break;
                }
                case aos::VarDefFormatterLatitudeDouble:
                case aos::VarDefFormatterLatitudeInteger: {
                    if (inputvalue >= 0.0) {
                        dir_char = "N";
                    } else {
                        dir_char = "S";
                    }
                    break;
                }
                default: {
                    break;
                }
                }
//                auto dgrunit = QString::fromUtf8("\u00B0");
//                const QChar degreeChar(0260); // octal value
                auto display = QString("%1 %2° %3' %4\"").arg(dir_char).arg(dgr).arg(mnt).arg(snd);
                return QJsonValue(display);
            } else {
                return input;
            }

        }
        default: {
            return input;
        }
        }
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VarDefFormatterPluginTypeHelper , vardef_formatter_plugin_type)



}

#endif // AOS_KERNEL_VARDEF_FORMATTER_GLOBAL_H
