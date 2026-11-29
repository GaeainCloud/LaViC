#ifndef AOS_KERNEL_PERIPHERAL_HUB_GLOBAL_H
#define AOS_KERNEL_PERIPHERAL_HUB_GLOBAL_H

#include <QString>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(peripheral_hub_server_name , "PeripheralHubServer_RKMoO3A6hp")

DECLARE_CONSTANT_QSTRING(peripheral_info , "periepheralInfo")
DECLARE_CONSTANT_QSTRING(peripheral_info_name  , "name")
DECLARE_CONSTANT_QSTRING(peripheral_info_name_i18n , "nameI18n")

DECLARE_CONSTANT_QSTRING(peripheral_params , "params")
DECLARE_CONSTANT_QSTRING(peripheral_end_name , "name")
DECLARE_CONSTANT_QSTRING(peripheral_end_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING(peripheral_end_param , "periphEndParam")
DECLARE_CONSTANT_QSTRING(peripheral_end_param_type , "periphEndParamType")

DECLARE_CONSTANT_QSTRING(peripheralhub_mappings , "mappings")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_spemsgkey , "speMsgkey")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_currentActive , "currentActive")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping , "mapping")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_mappingsStashed , "mappingsStashed")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_mappingActive , "mappingActive")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_signature , "signature")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping_periphsig , "periphSig")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping_periphparam_name , "periphParamName")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping_periphparam_alias , "periphParamAlias")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping_tsfcdvar_prefix , "prph")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping_speparam , "speParamName")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping_transfer_code , "transferCode")
DECLARE_CONSTANT_QSTRING(peripheralhub_mappings_item_mapping_queue_size , "queueSize")

DECLARE_CONSTANT_QSTRING(server_peripherals , "peripherals")
DECLARE_CONSTANT_QSTRING(server_peripheral_plugin , "plugin")
DECLARE_CONSTANT_QSTRING(server_peripheral_plugin_activation , "active")

DECLARE_CONSTANT_QSTRING(spe_engine , "spe")
DECLARE_CONSTANT_QSTRING(spe_engine_name , "name")
DECLARE_CONSTANT_QSTRING(spe_engine_link , "link")
DECLARE_CONSTANT_QSTRING(spe_engine_link_settings , "linkSettings")
DECLARE_CONSTANT_QSTRING(spe_engine_canonical_name , "engine")
DECLARE_CONSTANT_QSTRING(spe_engine_note , "note")
DECLARE_CONSTANT_QSTRING(spe_engine_signature , "signature")


DECLARE_CONSTANT_QSTRING(peripheral_instance_signature , "instanceSignature")
DECLARE_CONSTANT_QSTRING(peripheral_instance_pipename , "instancePipename")
DECLARE_CONSTANT_QSTRING(peripheral_instance_settings , "instanceSettings")

}

#endif // AOS_KERNEL_PERIPHERAL_HUB_GLOBAL_H
