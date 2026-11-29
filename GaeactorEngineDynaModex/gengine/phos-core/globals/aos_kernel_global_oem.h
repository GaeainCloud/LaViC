#ifndef AOS_KERNEL_GLOBAL_OEM_H
#define AOS_KERNEL_GLOBAL_OEM_H

#include <QString>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(oem_vendor_default_tenant_id , "defaultTenantId")
DECLARE_CONSTANT_QSTRING(oem_vendor_signature , "signature")
DECLARE_CONSTANT_QSTRING(oem_vendor_name , "name")
DECLARE_CONSTANT_QSTRING(oem_vendor_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING(oem_vendor_boot_splash , "bootSplash")
DECLARE_CONSTANT_QSTRING(oem_vendor_boot_splash_file , "file")
DECLARE_CONSTANT_QSTRING(oem_vendor_boot_splash_hold_time_sec , "holdTimeSec")
DECLARE_CONSTANT_QSTRING(oem_vendor_login_icon , "loginIcon")
DECLARE_CONSTANT_QSTRING(oem_vendor_home_icon , "homeIcon")
DECLARE_CONSTANT_QSTRING(oem_vendor_shortcut_icon , "shortcutIcon")
DECLARE_CONSTANT_QSTRING(oem_vendor_tenant_id , "tenantId")
DECLARE_CONSTANT_QSTRING(oem_vendor_preload_settings , "preloadSettings")
DECLARE_CONSTANT_QSTRING(oem_vendor_preload_settings_preload , "preload")
DECLARE_CONSTANT_QSTRING(oem_vendor_preload_version_mapping , "versionMapping")

}

#endif // AOS_KERNEL_GLOBAL_OEM_H
