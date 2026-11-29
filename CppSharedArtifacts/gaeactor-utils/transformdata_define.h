#ifndef TRANSFORMDATA_DEFINE_H
#define TRANSFORMDATA_DEFINE_H
#include "base_define.h"
//#include "h3api.h"


#define TRANS_INDEX_TIMESTAMP
#pragma pack(1)

struct protocol_head
{
    INT8    PARAM_head[3];
    UINT16  PARAM_length;
    UINT16  PARAM_msgkey;
    TYPE_ULID    PARAM_source_ulid;
};
///////////////////////////////////////////////////////////////////////////////////
#define AGENT_ENTITY_PROPERTY_NORMAL  (0x00)
#define AGENT_ENTITY_PROPERTY_SENSINGMEDIA_ENITY  (0x01)
#define AGENT_ENTITY_PROPERTY_SPACE_ENITY  (0x02)
#define AGENT_ENTITY_PROPERTY_SENSOR  (0x03)
#define AGENT_ENTITY_PROPERTY_SENSOR_SPACE  (0x04)
#define AGENT_ENTITY_PROPERTY_SENSOR_RES  (0x05)

#define AGENT_ENTITY_PROPERTY_RESERVED_NULL  (0x00)
#define AGENT_ENTITY_PROPERTY_RESERVED_TYPE1  (0x01)
#define AGENT_ENTITY_PROPERTY_RESERVED_TYPE2  (0x02)
#define AGENT_ENTITY_PROPERTY_RESERVED_TYPE3  (0x03)
#define AGENT_ENTITY_PROPERTY_RESERVED_TYPE4  (0x04)
#define AGENT_ENTITY_PROPERTY_RESERVED_CRASHED  (0x05)

//16bit  0-11 放置类型
#define PROPERTY_TYPE_OFFSET 0

#define PROPERTY_TYPE_MASK (UINT16_C(2047) << PROPERTY_TYPE_OFFSET)

#define PROPERTY_TYPE_MASK_NEGATIVE (~PROPERTY_TYPE_MASK)

#define PROPERTY_GET_TYPE(property) ((UINT16)((((property)&PROPERTY_TYPE_MASK) >> PROPERTY_TYPE_OFFSET)))

#define PROPERTY_SET_TYPE(property, type) \
(property) = (((property)&PROPERTY_TYPE_MASK_NEGATIVE) | (((UINT16)(type)) << PROPERTY_TYPE_OFFSET))

//12-15 放置保留
#define PROPERTY_RESERVED_OFFSET 12

#define PROPERTY_RESERVED_MASK (UINT16_C(7) << PROPERTY_RESERVED_OFFSET)

#define PROPERTY_RESERVED_MASK_NEGATIVE (~PROPERTY_RESERVED_MASK)

#define PROPERTY_GET_RESERVED(property) ((UINT16)((((property)&PROPERTY_RESERVED_MASK) >> PROPERTY_RESERVED_OFFSET)))

#define PROPERTY_SET_RESERVED(property, reserved) \
    (property) = (((property)&PROPERTY_RESERVED_MASK_NEGATIVE) | (((UINT16)(reserved)) << PROPERTY_RESERVED_OFFSET))


    typedef UINT16 E_ENTITY_PROPERTY;

/////////////////////////////////////////////////////////////////////////////////////////////
struct transdata_payload_pos_hexidx
{
#ifdef TRANS_INDEX_TIMESTAMP
    UINT64 PARAM_pos_pack_index;
    TIMESTAMP_TYPE PARAM_timestamp;
    TIMESTAMP_TYPE PARAM_sim_timestamp;
#endif
    E_ENTITY_PROPERTY PARAM_sensor_property;
    H3INDEX   PARAM_pos_hexidx;
    LON_LAT_TYPE   PARAM_longitude;
    LON_LAT_TYPE   PARAM_latitude;
    FLOAT64   PARAM_amsl;
    INT32   PARAM_ref;
    UINT8   PARAM_surface_coherent;
};
//位置传输结构
struct transdata_pos_hexidx
{
    protocol_head PARAM_protocol_head;
    UINT8 PARAM_checksum[2];
    transdata_payload_pos_hexidx PARAM_payload_pos_hexidx;
};


struct transdata_sensor_path
{
    TYPE_ULID srcid;
    TYPE_ULID dstid;
};

#define PARAM_RESERVED_SIZE (6)

struct transdata_entityposinfo
{
#ifdef TRANS_INDEX_TIMESTAMP
    UINT64 PARAM_pos_pack_index;
    TIMESTAMP_TYPE PARAM_timestamp;
    TIMESTAMP_TYPE PARAM_sim_timestamp;
#endif
    E_ENTITY_PROPERTY PARAM_sensor_property;
    H3INDEX   PARAM_pos_hexidx;
    LON_LAT_TYPE   PARAM_longitude;
    LON_LAT_TYPE   PARAM_latitude;
    FLOAT64   PARAM_amsl;
    INT32   PARAM_ref;
    FLOAT32 PARAM_roll;
    FLOAT32 PARAM_pitch;
    FLOAT32 PARAM_yaw;
    INT32   PARAM_speed;
    bool    PARAM_attached;
    UINT64 PARAM_attached_parent_agentid;
    INT32   PARAM_reserved[PARAM_RESERVED_SIZE];
};

struct transdata_payload_posatt_hexidx
{
    transdata_entityposinfo m_entityposinfo;
    UINT8   PARAM_surface_coherent;
};

//位置姿态传输结构
struct transdata_posatt_hexidx
{
    protocol_head PARAM_protocol_head;
    UINT8 PARAM_checksum[2];
    transdata_payload_posatt_hexidx PARAM_payload_pos_hexidx;
};
///////////////////////////////////////////////////////////////////////////////////

//场动态列表
struct transdata_param_seq_hexidx_hgt
{
    FLOAT64   PARAM_seq_hexidx_hgt;
    FLOAT64   PARAM_seq_hexidx_hgt0;
    FLOAT64   PARAM_seq_hexidx_hgtn;
    INT32   PARAM_wave_info_entropy;
};

struct transdata_param_seq_hexidx
{
    H3INDEX  PARAM_seq_hexidx_element;
    transdata_param_seq_hexidx_hgt   PARAM_seq_hexidx_hgt;
};

typedef std::vector<transdata_param_seq_hexidx> HEXIDX_HGT_ARRAY;

struct transdata_payload_hexidx
{
    UINT16  PARAM_qty_hexidx;
    transdata_param_seq_hexidx PARAM_seq_hexidx[];
};
///////////////////////////////////////////////////////////////////////////////////
//场多边形动态列表
struct TYPE_POLYGON_PT
{
    LON_LAT_TYPE   PARAM_longitude;
    LON_LAT_TYPE   PARAM_latitude;
    FLOAT64   PARAM_amsl;
    INT32   PARAM_ref;
};

typedef TYPE_POLYGON_PT transdata_param_seq_polygon;

typedef std::vector<TYPE_POLYGON_PT> POLYGON_LIST;

struct transdata_payload_polygon
{
    UINT16  PARAM_qty_polygon;
    transdata_param_seq_polygon PARAM_seq_polygon[];
};
///////////////////////////////////////////////////////////////////////////////////

struct TYPE_SENSORINFO
{
#ifdef TRANS_INDEX_TIMESTAMP
    UINT64 PARAM_sensor_pack_index;
    TIMESTAMP_TYPE PARAM_timestamp;
    TIMESTAMP_TYPE PARAM_sim_timestamp;
#endif
    TYPE_ULID    PARAM_source_sensingmediaid;
    UINT8   PARAM_elecmag_wave_properties;
    UINT8   PARAM_sound_wave_properties;
    INT32   PARAM_wave_freq_mean_sgnfcnt;
    INT32   PARAM_wave_freq_std_dvtn_sgnfcnt;
    UINT8   PARAM_wave_freq_distbtn;
    UINT8   PARAM_wave_frequency_scale;
    UINT8   PARAM_wave_usage;
    UINT8   PARAM_wave_snd_rcv;
    UINT32   PARAM_wave_silent_time_gap;
    UINT16    PARAM_wave_field_media_id;
    TYPE_ULID    PARAM_wave_modsig_id;

    // 20240323 newly added members
    double  PARAM_wave_power_in_watts;
    uint16_t PARAM_wave_propagation_model;

    double PARAM_wave_direction_pitch;
    double PARAM_wave_direction_azimuth;
    UINT8  PARAM_wave_gaingraph;
    double PARAM_wave_direction_radius;
};

typedef TYPE_SENSORINFO transdata_sensorposinfo;


typedef std::tuple<HEXIDX_ARRAY, POLYGON_LIST, TYPE_SENSORINFO> SENSOR_INFO_TYPE;


struct transdata_payload_buffer
{
    UINT32  PARAM_buffer_count;
    BYTE PARAM_seq_buffer[];
};

struct transdata_payload_wave_smd_hexidx
{
    transdata_sensorposinfo m_sensorinfo;
    transdata_payload_buffer PARAM_payload_buffer;
};

//场感知域传输结构
struct transdata_wave_smd_hexidx
{
    protocol_head PARAM_protocol_head;
    UINT8 PARAM_checksum[2];
    transdata_payload_wave_smd_hexidx PARAM_payload_wave_smd_hexidx;
};

#define GET_HEXIDX_STRUCT_PTR(P_BYET_BUF)  (transdata_payload_hexidx*)(P_BYET_BUF)
#define GET_HEXIDX_NUM(P_BYET_BUF)  (*(UINT16*)(P_BYET_BUF))
#define GET_HEXIDX_PTR(P_BYET_BUF)  (transdata_param_seq_hexidx*)(P_BYET_BUF + sizeof(UINT16))
#define GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF)  (sizeof(UINT16) + sizeof(transdata_param_seq_hexidx) * GET_HEXIDX_NUM(P_BYET_BUF))

#define GET_POLYGON_STRUCT_PTR(P_BYET_BUF)  (transdata_payload_polygon*)(P_BYET_BUF + GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF))
#define GET_POLYGON_NUM(P_BYET_BUF)  (*(UINT16*)(P_BYET_BUF + GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF)))
#define GET_POLYGON_PTR(P_BYET_BUF)  (transdata_param_seq_polygon*)(P_BYET_BUF + GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF) + sizeof(UINT16))
#define GET_POLYGON_BUFFER_SIZE(P_BYET_BUF)  (sizeof(UINT16) +  sizeof(transdata_param_seq_polygon) * GET_POLYGON_NUM(P_BYET_BUF))
///////////////////////////////////////////////////////////////////////////////////////////////////


struct tagEdgeVertexIndex
{
    uint64_t m_index;
    uint64_t m_id;
    LAT_LNG m_pos;
};

#define USING_WIGHT_FLOAT

#ifdef USING_WIGHT_FLOAT
typedef float WIGHT_TYPE;
#else
typedef int WIGHT_TYPE;
#endif


struct tagEdge
{
    tagEdgeVertexIndex m_startVertex;
    tagEdgeVertexIndex m_endVertex;
    WIGHT_TYPE weight;
};

struct tagPathInfo
{
    bool m_bValid;
    int value;
    tagEdgeVertexIndex end;
    std::vector<tagEdgeVertexIndex> m_path;
    tagPathInfo()
    {
        m_bValid = false;
        value = -1;
    }
};

struct transdata_path_info
{
    TYPE_ULID src;
    TYPE_ULID dst;
    bool m_bValid;
    int value;
    tagEdgeVertexIndex end;
    UINT32  path_buffer_count;
    tagEdgeVertexIndex path_seq_buffer[];
};

#pragma pack()


#endif // TRANSFORMDATA_DEFINE_H
