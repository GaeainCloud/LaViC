#ifndef AOS_KERNEL_GLOBAL_ENTITLEMENT_H
#define AOS_KERNEL_GLOBAL_ENTITLEMENT_H

#include <QMap>
#include <QList>
#include <QString>
#include "aos_kernel_global_base.h"
namespace aos {

//enum CALLING_SUGAR_ENTITLEMENT_TYPE {

//    CSET_CALLINGSUGAR_UNDEFINE = 000,
//    CSET_CALLINGSUGAR_CALLABLE = 100,
//    CSET_CALLINGSUGAR_PLAYABLE = 200

//};

enum ENTITLEMENT_RSC_TYPE {

    E_ERT_KERNEL = 98,
    E_ERT_KERNEL_ENTITY = 99,
    E_ERT_KERNEL_ENTITY_IDSN = 100,
    E_ERT_KERNEL_COMMND = 200,
    E_ERT_KERNEL_CLLSGR = 300,
    E_ERT_KERNEL_CRDITM = 400

};

struct EntRscTypeHelper : public QMap<ENTITLEMENT_RSC_TYPE, QString> {

public:

    EntRscTypeHelper() {
        operator[](E_ERT_KERNEL) = "kernel";
        operator[](E_ERT_KERNEL_ENTITY) = "kernelentity";
        operator[](E_ERT_KERNEL_ENTITY_IDSN) = "kernelentityidsn";
        operator[](E_ERT_KERNEL_COMMND) = "kernelcommand";
        operator[](E_ERT_KERNEL_CLLSGR) = "kernelcallsgr";
        operator[](E_ERT_KERNEL_CRDITM) = "kernelcarditm";
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(EntRscTypeHelper , ent_rsc_type_helper)

enum ENTITLEMENT_RSC_ACTION_TYPE {

    E_ERAT_UNDEFINED    = 000,
    E_ERAT_RESOURCE_GET = 001,  // only GET resource
    E_ERAT_RESOURCE_POST = 100,  // POST resource

};

struct EntRscActionHelper : public QMap<ENTITLEMENT_RSC_ACTION_TYPE, QString> {

public:

    EntRscActionHelper() {
        operator[](E_ERAT_UNDEFINED) = "UNDEF";
        operator[](E_ERAT_RESOURCE_GET) = "GET";
        operator[](E_ERAT_RESOURCE_POST) = "POST";
    }

};

typedef QList<aos::ENTITLEMENT_RSC_ACTION_TYPE> ResourceActions;
DECLARE_CONSTANT_STRUCT_TYPEDEF(EntRscActionHelper , ent_rsc_action_helper)

DECLARE_CONSTANT_QSTRING(kernel_entitlements , "entitlements")
DECLARE_CONSTANT_QSTRING(kernel_using_entitlements , "activated")
DECLARE_CONSTANT_QSTRING(kernel_entitlement_model_config , "modelConfig")
DECLARE_CONSTANT_QSTRING(kernel_entitlement_model_config_default , "rbac_model.conf")

DECLARE_CONSTANT_QSTRING(epp_mmkv_entitlement_service_enabled , "enabled")
DECLARE_CONSTANT_QSTRING(epp_mmkv_model_config  , "model_config")
DECLARE_CONSTANT_QSTRING(epp_mmkv_policy_config , "policy_config")
DECLARE_CONSTANT_QSTRING(epp_mmkv_users , "users")
DECLARE_CONSTANT_QSTRING(epp_remote_policy_data , "EntitlementRemotePolicyData")

}

#endif // AOS_KERNEL_GLOBAL_ENTITLEMENT_H
