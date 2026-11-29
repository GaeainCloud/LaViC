#ifndef INTERNAL_TRANSFORMDATA_DEFINE_H
#define INTERNAL_TRANSFORMDATA_DEFINE_H
#include "base_define.h"
#include "transformdata_define.h"

#pragma pack(1)

enum E_EVENT_MODE: INT32
{
    E_EVENT_MODE_NULL,
    E_EVENT_MODE_ADD,
    E_EVENT_MODE_REMOVE,
    E_EVENT_MODE_UPDATE,
};

enum E_DISPLAY_MODE: INT32
{
    E_DISPLAY_MODE_ENTITY,
    E_DISPLAY_MODE_WAVE,
    E_DISPLAY_MODE_INTERSECTION,
    E_DISPLAY_MODE_ECHO,
};

struct transdata_eventInfo
{
    TYPE_ULID m_sensorid;
    TYPE_ULID m_entityid;
    TYPE_ULID m_sensingmediaid;
    transdata_entityposinfo m_sensorposinfo;
    transdata_entityposinfo m_entityposinfo;
    transdata_sensorposinfo m_sensorproprety;
    bool m_entityisSensorProprety;
    transdata_sensorposinfo m_entityproprety;
    double m_distance;
    TIMESTAMP_TYPE m_timestamp;

    transdata_param_seq_hexidx_hgt m_sensor_hgt_range;
    FLOAT64 m_entity_hgt;
};

struct transeventdata
{
    E_EVENT_MODE eventType;
    transdata_eventInfo eventifo;
};

struct transeventlistdata
{
    E_EVENT_MODE eventType;
    UINT32 eventcount;
    transeventdata eventlist[];
};

struct transeventlistdatasimple
{
    E_EVENT_MODE eventType;
    transeventdata event;
};

struct transechowavedata
{
    struct geolatlng
    {
        double mLat;
        double mLon;
    };

    TYPE_ULID uildval;
    TYPE_ULID sensoruildsrc;
    TYPE_ULID entityuilddst;
    TYPE_ULID sensingmediaildsrc;
    H3INDEX sensorhexidx;
    H3INDEX entityhexidx;
    bool bEchoWave;
    UINT32 hexidxlistcount;
    UINT32 geolistcount;
    UINT32 flexarrycount;
    BYTE flexarray[];
};

struct transechowavedatasimple
{
    struct geolatlng
    {
        double mLat;
        double mLon;
    };

    TYPE_ULID uildval;
    TYPE_ULID sensoruildsrc;
    TYPE_ULID entityuilddst;
    TYPE_ULID sensingmediaildsrc;
    H3INDEX sensorhexidx;
    H3INDEX entityhexidx;
    bool bEchoWave;
    UINT32 hexidxlistcount;
    UINT32 geolistcount;
    TYPE_ULID hexidxlist[2];
    geolatlng geolist[2];
};

struct transintersectiondata
{
    TYPE_ULID uildsrc;
    TYPE_ULID uilddst;
    E_DISPLAY_MODE eDdisplayMode;
    UINT32 flexarrycount;
    struct hexlist
    {
        TYPE_ULID sensoruildsrc;
        TYPE_ULID entityuilddst;
        H3INDEX hexidx;
    } hexidxList[];
};


struct transentityhexidxlistdata
{
    UINT16 flexarrycount;
    transdata_param_seq_hexidx hexidxlist[];
};

struct transentitypolygonlistdata
{
    UINT16 flexarrycount;
    TYPE_POLYGON_PT polygonlist[];
};


struct transentityhexidxdata
{
    TYPE_ULID uildsrc;
    TYPE_ULID uilddst;
    E_DISPLAY_MODE eDdisplayMode;
    TYPE_SENSORINFO sensorinfo;
    UINT32 buffersize;
    BYTE buffer[];
};

struct transsensingmediaupdate
{
    struct transsensingmediainfo
    {
        UINT64 sensingmediaid;
        UINT32 sensingmediafieldid;
        UINT64 sensingmediamodsig;
    };

    TYPE_ULID agentid;
    UINT32 buffersize;
    transsensingmediainfo buffer[];
};

#define TRANSMIT_GET_HEXIDX_STRUCT_PTR(P_BYET_BUF)  (transentityhexidxlistdata*)(P_BYET_BUF)
#define TRANSMIT_GET_HEXIDX_NUM(P_BYET_BUF)  (*(UINT16*)(P_BYET_BUF))
#define TRANSMIT_GET_HEXIDX_PTR(P_BYET_BUF)  (H3INDEX*)(P_BYET_BUF + sizeof(UINT16))
#define TRANSMIT_GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF)  (sizeof(UINT16) + sizeof(H3INDEX) * TRANSMIT_GET_HEXIDX_NUM(P_BYET_BUF))

#define TRANSMIT_GET_POLYGON_STRUCT_PTR(P_BYET_BUF)  (transentitypolygonlistdata*)(P_BYET_BUF + TRANSMIT_GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF))
#define TRANSMIT_GET_POLYGON_NUM(P_BYET_BUF)  (*(UINT16*)(P_BYET_BUF + TRANSMIT_GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF)))
#define TRANSMIT_GET_POLYGON_PTR(P_BYET_BUF)  (TYPE_POLYGON_PT*)(P_BYET_BUF + TRANSMIT_GET_HEXIDX_BUFFER_SIZE(P_BYET_BUF) + sizeof(UINT16))
#define TRANSMIT_GET_POLYGON_BUFFER_SIZE(P_BYET_BUF)  (sizeof(UINT16) +  sizeof(TYPE_POLYGON_PT) * TRANSMIT_GET_POLYGON_NUM(P_BYET_BUF))


struct transentityhexidxpostdata
{
    TYPE_ULID uildsrc;
    TYPE_ULID uilddst;
    E_DISPLAY_MODE eDdisplayMode;
    transdata_entityposinfo entityinfo;
};


struct trans_sensor_update_info
{
    TYPE_ULID src;
    E_EVENT_MODE mode;
};

///////////////////////////////////////////////////////////////////////////////////////////////////
#pragma pack()
#endif // TRANSFORMDATA_DEFINE_H
