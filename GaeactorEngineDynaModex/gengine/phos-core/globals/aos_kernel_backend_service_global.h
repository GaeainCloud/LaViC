#ifndef AOS_KERNEL_BACKEND_SERVICE_GLOBAL_H
#define AOS_KERNEL_BACKEND_SERVICE_GLOBAL_H

#include <QString>

namespace aos {

DECLARE_CONSTANT_QSTRING(bkndsvc_general , "general")
DECLARE_CONSTANT_QSTRING(bkndsvc_general_signature , "signature")
DECLARE_CONSTANT_QSTRING(bkndsvc_general_name , "name")
DECLARE_CONSTANT_QSTRING(bkndsvc_general_note , "note")

DECLARE_CONSTANT_QSTRING(bkndsvc_heart , "heart")
DECLARE_CONSTANT_QSTRING(bkndsvc_heart_interval , "interval")

DECLARE_CONSTANT_QSTRING(bkndsvc_data_stream_portal , "dataStreamPortal")
DECLARE_CONSTANT_QSTRING(bkndsvc_data_stream_portal_fnwk , "firmnetwork")
DECLARE_CONSTANT_QSTRING(bkndsvc_data_stream_portal_fnwk_plugin , "plugin")
DECLARE_CONSTANT_QSTRING(bkndsvc_data_stream_portal_fnwk_settings , "settings")
DECLARE_CONSTANT_QSTRING(bkndsvc_data_stream_portal_link , "link")
DECLARE_CONSTANT_QSTRING(bkndsvc_data_stream_portal_link_plugin , "plugin")
DECLARE_CONSTANT_QSTRING(bkndsvc_data_stream_portal_link_settings , "settings")

DECLARE_CONSTANT_QSTRING(bkndsrv_endpoint_plugin , "plugin")
DECLARE_CONSTANT_QSTRING(bkndsrv_endpoint_type , "type")
DECLARE_CONSTANT_QSTRING(bkndsrv_endpoint_cycle , "cycle")
DECLARE_CONSTANT_QSTRING(bkndsrv_endpoint_major_msgkey , "majmsgkey")
DECLARE_CONSTANT_QSTRING(bkndsrc_endpoint_engine , "engine")
DECLARE_CONSTANT_QSTRING(bkndsrc_endpoint_settings , "settings")

DECLARE_CONSTANT_QSTRING(bkndsvc_callable_endpoints , "callableEndpoints")
DECLARE_CONSTANT_QSTRING(bkndsvc_playable_endpoints , "playableEndpoints")
DECLARE_CONSTANT_QSTRING(bkndsvc_endpoint_context , "endpointContext")
DECLARE_CONSTANT_QSTRING(bkndsvc_endpoint_context_plugin , "plugin")
DECLARE_CONSTANT_QSTRING(bkndsvc_endpoint_context_settings , "settings")

DECLARE_CONSTANT_QSTRING(ustream_pipeName , "pipeName")
DECLARE_CONSTANT_QSTRING(ustream_pipeNameVar , "pipeNameVar")
DECLARE_CONSTANT_QSTRING(ustream_cfgFile , "cfgFile")

DECLARE_CONSTANT_QSTRING(BACKEND_SERVICE_NAME_REGEX , "^BACKEND(\\_[a-z0-9_]+)+$")
DECLARE_CONSTANT_QSTRING(BACKEND_SERVICE_NAME_TYPE_PREFIX , "BACKEND_")
DECLARE_CONSTANT_QSTRING(BACKEND_SERVICE_NAME_SIGNATURE_PREFIX , "bknd_")

}


#endif // AOS_KERNEL_BACKEND_SERVICE_GLOBAL_H
