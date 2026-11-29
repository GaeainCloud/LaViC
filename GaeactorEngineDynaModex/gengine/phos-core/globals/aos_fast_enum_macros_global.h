#ifndef AOS_FAST_ENUM_MACROS_GLOBAL_H
#define AOS_FAST_ENUM_MACROS_GLOBAL_H

#include <QByteArrayList>
#include <QStringList>

namespace aos {

class FastEnumUtils {
public:

    static QByteArrayList strl2bal(QStringList strl) {
        QByteArrayList result;
        for (auto str : strl) {
            result.append(str.toUtf8());
        }
        return result;
    }
    static QStringList bal2strl(QByteArrayList bal) {
        QStringList result;
        for (auto ba : bal) {
            result.append(QString(ba));
        }
        return result;
    }
};

}

#define ENUM_MACRO2(name, v1, v2)\
    enum name { v1, v2};\
    const QStringList name##_varnames = { #v1, #v2};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO3(name, v1, v2, v3)\
    enum name { v1, v2, v3};\
    const QStringList name##_varnames = { #v1, #v2, #v3};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO4(name, v1, v2, v3, v4)\
    enum name { v1, v2, v3, v4};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO5(name, v1, v2, v3, v4, v5)\
    enum name { v1, v2, v3, v4, v5};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO6(name, v1, v2, v3, v4, v5, v6)\
    enum name { v1, v2, v3, v4, v5, v6};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6};\
    const QString name##_varname(name value) { return name##_varnames[value]; }


#define ENUM_MACRO7(name, v1, v2, v3, v4, v5, v6, v7)\
    enum name { v1, v2, v3, v4, v5, v6, v7};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO8(name, v1, v2, v3, v4, v5, v6, v7, v8)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO9(name, v1, v2, v3, v4, v5, v6, v7, v8, v9)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO10(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO11(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO12(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO13(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO14(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13, #v14};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO15(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13, #v14, #v15};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO16(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13, #v14, #v15, #v16};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO17(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13, #v14, #v15, #v16, #v17};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO18(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17, v18)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17, v18};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13, #v14, #v15, #v16, #v17, #v18};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO19(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17, v18, v19)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17, v18, v19};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13, #v14, #v15, #v16, #v17, #v18, #v19};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#define ENUM_MACRO20(name, v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17, v18, v19, v20)\
    enum name { v1, v2, v3, v4, v5, v6, v7, v8, v9, v10, v11, v12, v13, v14, v15, v16, v17, v18, v19, v20};\
    const QStringList name##_varnames = { #v1, #v2, #v3, #v4, #v5, #v6, #v7, #v8, #v9, #v10, #v11, #v12, #v13, #v14, #v15, #v16, #v17, #v18, #v19, #v20};\
    const QString name##_varname(name value) { return name##_varnames[value]; }

#endif // AOS_FAST_ENUM_MACROS_GLOBAL_H
