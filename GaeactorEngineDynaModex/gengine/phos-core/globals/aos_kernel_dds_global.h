#ifndef AOS_KERNEL_DDS_GLOBAL_H
#define AOS_KERNEL_DDS_GLOBAL_H

#include <QObject>
#include <QMutex>
#include <QMap>
#include <QTimer>

#include <QBitArray>

#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

#ifdef Q_OS_WIN
#include <fastrtps/types/TypesBase.h>
#include <fastrtps/types/DynamicTypeBuilderPtr.h>
#endif
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(dds_cfg_members , "members")
DECLARE_CONSTANT_QSTRING(dds_cfg_member_name , "name")
DECLARE_CONSTANT_QSTRING(dds_cfg_member_type , "type")
DECLARE_CONSTANT_QSTRING(dds_cfg_member_subtype , "subtype")
DECLARE_CONSTANT_QSTRING(dds_cfg_member_subbound , "bound")

DECLARE_CONSTANT_QSTRING(dds_cfg_domain_id , "domainId")
DECLARE_CONSTANT_QSTRING(dds_cfg_inst_name , "instName")
DECLARE_CONSTANT_QSTRING(dds_cfg_topic_name , "topicName")
DECLARE_CONSTANT_QSTRING(dds_cfg_topic_type , "topicType")

DECLARE_CONSTANT_QSTRING(dds_synctimer , "synctimer")
DECLARE_CONSTANT_QSTRING(dds_synctimer_synctopic , "synctopic")
DECLARE_CONSTANT_QSTRING(dds_synctimer_enabled , "enabled")
DECLARE_CONSTANT_QSTRING(dds_synctimer_url , "url")
DECLARE_CONSTANT_QSTRING(dds_synctimer_urlf , "urlf")

DECLARE_CONSTANT_QSTRING(dds_sync_timer_json_cfgfile , "synctimer.cfg.json")
DECLARE_CONSTANT_QSTRING(dds_sync_feedback_json_cfgfile , "syncfeedback.cfg.json")
DECLARE_CONSTANT_QSTRING(dds_interaction_json_cfgfile , "syncfeedback.cfg.json")

DECLARE_CONSTANT_QSTRING(dds_interaction_category_name , "interation")

DECLARE_CONSTANT_QSTRING(dds_keyword_separator , "/")
const QByteArray dds_default_payload_head = QByteArray::fromHex("a055c1");

const int idsn_width = 6;
const int keyword_capacity = 63;
const int payload_capacity = 255;







#pragma pack(1)
struct SyncFeedbackPayload {
    qint64 timestamp;
    char idsn[idsn_width];
    char keyword[keyword_capacity];
    char payload[payload_capacity];
};

struct InteractionCommand {

};
#pragma pack()








enum DDSType {

    // STRING
    DDS_TYPE_STRING     = 0,

    // 8-BIT
    DDS_TYPE_BOOL       = 10,
    DDS_TYPE_CHAR8      = 20,
    DDS_TYPE_BYTE       = 30,
    DDS_TYPE_INT8       = 40,
    DDS_TYPE_UINT8       = 50,

    // 16-BIT
    DDS_TYPE_CHAR16     = 60,
    DDS_TYPE_INT16      = 70,
    DDS_TYPE_UINT16     = 80,

    DDS_TYPE_INT32      = 90,
    DDS_TYPE_UINT32     = 100,
    DDS_TYPE_FLOAT32    = 110,

    DDS_TYPE_INT64      = 120,
    DDS_TYPE_UINT64     = 130,
    DDS_TYPE_FLOAT64    = 140,

    DDS_TYPE_FLOAT128   = 150,

    DDS_TYPE_ARRAY      = 1000,
    DDS_TYPE_MAP        = 1001,

    DDS_TYPE_UNDEFINED = 99999

};

struct DDSTypeWidth : public QMap<aos::DDSType, uint32_t>
{
    DDSTypeWidth()
    {
        operator[](aos::DDS_TYPE_STRING) =
#ifdef Q_OS_WIN
                eprosima::fastrtps::types::MAX_STRING_LENGTH;
#else
                8192;
#endif

        operator[](aos::DDS_TYPE_BOOL) = 1;
        operator[](aos::DDS_TYPE_CHAR8) = 1;
        operator[](aos::DDS_TYPE_BYTE) = 1;
        operator[](aos::DDS_TYPE_INT8) = 1;
        operator[](aos::DDS_TYPE_UINT8) = 1;

        operator[](aos::DDS_TYPE_CHAR16) = 2;
        operator[](aos::DDS_TYPE_INT16) = 2;
        operator[](aos::DDS_TYPE_UINT16) = 2;

        operator[](aos::DDS_TYPE_INT32) = 4;
        operator[](aos::DDS_TYPE_UINT32) = 4;
        operator[](aos::DDS_TYPE_FLOAT32) = 4;

        operator[](aos::DDS_TYPE_INT64) = 8;
        operator[](aos::DDS_TYPE_UINT64) = 8;
        operator[](aos::DDS_TYPE_FLOAT64) = 8;

        operator[](aos::DDS_TYPE_FLOAT128) = 16;

    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(DDSTypeWidth , dds_type_width)

}

#endif // AOS_KERNEL_DDS_GLOBAL_H
