#ifndef AOS_KERNEL_ACTOR_GLOBAL_H
#define AOS_KERNEL_ACTOR_GLOBAL_H

#include <QMap>
#include <QStringList>
#include "aos_kernel_global_base.h"
namespace aos {

enum ActorLogIgnorabilityType {

    ACTLOG_IGNORABLE = 0,
    ACTLOG_NOT_IGNORABLE = 1

};

enum ActorLogPassingType {

    ACTLOG_UNPASSED = 0,
    ACTLOG_PASSED = 1

};

enum ActorConfigJsonDataType {

};

DECLARE_CONSTANT_QSTRING(actor_cfg_configs , "configs")
DECLARE_CONSTANT_QSTRING(actor_cfg_name , "name")
DECLARE_CONSTANT_QSTRING(actor_cfg_type , "type")

DECLARE_CONSTANT_QSTRING(actor_logkey_names , "names")
DECLARE_CONSTANT_QSTRING(actor_logkey_logkey , "logkey")
DECLARE_CONSTANT_QSTRING(actor_logkey_name , "name")
DECLARE_CONSTANT_QSTRING(actor_logkey_name_i18n , "nameI18n")


}
#endif // AOS_KERNEL_ACTOR_GLOBAL_H
