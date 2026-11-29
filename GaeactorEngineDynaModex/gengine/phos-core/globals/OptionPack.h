#ifndef OPTIONPACK_H
#define OPTIONPACK_H

#include <QString>
#include <QJsonObject>
#include "aos_kernel_global_base.h"

namespace aos {

DECLARE_CONSTANT_QSTRING(mpdef_opt_key , "key")
DECLARE_CONSTANT_QSTRING(mpdef_opt_display , "display")
DECLARE_CONSTANT_QSTRING(mpdef_opt_display_i18n , "displayI18n")
DECLARE_CONSTANT_QSTRING(mpdef_opt_icon , "icon")

struct OptionPack {

    QString key;
    QString display;
    QString display_i18n;
    QString icon;

    OptionPack() : key(""), display(""), display_i18n(""), icon("")
    {}

    void from_json(QJsonObject jo) {
        key = jo[aos::mpdef_opt_key].toString();
        display = jo[aos::mpdef_opt_display].toString();
        display_i18n = jo[aos::mpdef_opt_display_i18n].toString();
        icon = jo[aos::mpdef_opt_icon].toString();
    }

    void to_json(QJsonObject& jo) {
        jo[aos::mpdef_opt_key] = key;
        jo[aos::mpdef_opt_display] = display;
        jo[aos::mpdef_opt_display_i18n] = display_i18n;
        jo[aos::mpdef_opt_icon] = icon;
    }

    OptionPack(const OptionPack& opt)
        : key(opt.key)
        , display(opt.display)
        , display_i18n((opt.display_i18n))
        , icon(opt.icon)
    {}

    OptionPack& operator=(const OptionPack& opt) {
        this->key = opt.key;
        this->display = opt.display;
        this->display_i18n = opt.display_i18n;
        this->icon = opt.icon;
        return *this;
    }

};

}

#endif // OPTIONPACK_H
