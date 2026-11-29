#ifndef AOS_KERNEL_I18N_GLOBAL_H
#define AOS_KERNEL_I18N_GLOBAL_H

#include <QLocale>
#include "aos_kernel_global_base.h"
namespace aos {

namespace i18n {

enum I18N_COUNTRIES_AND_REGIONS {

    CHN = QLocale::China,
    USA = QLocale::UnitedStates

};

enum I18N_LANGUAGE {

    zh_CN = QLocale::Chinese,
    en_US = QLocale::English

};

struct I18N_LANGUAGE_HELPER_ENUM2NAME : public QMap<I18N_LANGUAGE, QString>
{
    I18N_LANGUAGE_HELPER_ENUM2NAME()
    {
        operator[](zh_CN) = "zh_CN";
        operator[](en_US) = "en_US";
    }

    static QList<I18N_LANGUAGE> list()
    {
        return QList<I18N_LANGUAGE>()
               << zh_CN
               << en_US
            ;
    }
};

struct I18N_LANGUAGE_HELPER_NAME2ENUM : public QMap<QString, I18N_LANGUAGE>
{
    I18N_LANGUAGE_HELPER_NAME2ENUM()
    {
        operator[]("zh_CN") = zh_CN;
        operator[]("en_US") = en_US;
    }

    static QStringList list()
    {
        return QStringList()
               << "zh_CN"
               << "en_US"
            ;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(I18N_LANGUAGE_HELPER_ENUM2NAME , i18n_language_enum2name)
DECLARE_CONSTANT_STRUCT_TYPEDEF(I18N_LANGUAGE_HELPER_NAME2ENUM , i18n_language_name2enum)


// the i18nkey, which is the anchor string for identify name conversions, is used globally in all config files
DECLARE_CONSTANT_QSTRING(i18nkey , "i18n")

DECLARE_CONSTANT_QSTRING(i18n_settings_current , "current")

// the i18n dictionary JSON key
DECLARE_CONSTANT_QSTRING(i18ndic , "i18nDictionary")
DECLARE_CONSTANT_QSTRING(i18n_dic_languages , "languages")
DECLARE_CONSTANT_QSTRING(i18n_dic_entries , "entries")
DECLARE_CONSTANT_QSTRING(i18n_dic_entry_key , "i18nkey")
DECLARE_CONSTANT_QSTRING(i18n_dic_entry_transwords , "transwords")

DECLARE_CONSTANT_QSTRING(table_transword_index , "index")
const int table_transword_start_index = 2;

}



}

#endif // AOS_KERNEL_I18N_GLOBAL_H
