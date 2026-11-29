#ifndef GENGINEDEFINES_H
#define GENGINEDEFINES_H

#include <QByteArray>
#include <QString>

#define def_extract_integer \
\
auto extract_integer = [&parameters](int index){ \
    int intrvl;\
    generic_type& gt = parameters[index];\
    if (gt.type == generic_type::e_scalar) {\
        scalar_t x(gt);\
        auto ok = x.to_int(intrvl);\
        if (!ok) {\
            return 0;\
        } else {\
            return intrvl;\
        }\
    }\
    return 0;\
};\
 \



#define def_extract_qstring \
auto extract_qstring = [&parameters](int index){ \
    generic_type& gt = parameters[index];\
    if (gt.type == generic_type::e_string) {\
        std::string statename;\
        string_t string(gt);\
        for (std::size_t i = 0; i < string.size(); ++i)\
        {\
            statename += string[i];\
        }\
        return QString(statename.c_str());\
    }\
    return QString();\
};\
 \

#define def_extract_qba \
auto extract_qba = [&parameters](int index){ \
        generic_type& gt = parameters[index];\
        if (gt.type == generic_type::e_string) {\
            std::string statename;\
            string_t string(gt);\
            for (std::size_t i = 0; i < string.size(); ++i)\
        {\
                statename += string[i];\
        }\
            return QByteArray(statename.c_str());\
    }\
        return QByteArray();\
};\
 \


#endif // GENGINEDEFINES_H
