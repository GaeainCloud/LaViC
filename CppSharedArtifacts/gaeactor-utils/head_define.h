#ifndef HEAD_DEFINE_H
#define HEAD_DEFINE_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <iostream>
#include <algorithm>
#include <utility>
#include <list>
#include <type_traits>

#include "internal_transformdata_define.h"

#include <QPair>
#include <QHashFunctions>
#pragma pack(1)


namespace std {
template<> struct hash<QPair<TYPE_ULID,TYPE_ULID>> {
    size_t operator()(const QPair<TYPE_ULID,TYPE_ULID>& p)const {
        return hash<TYPE_ULID>()(p.first)^ \
               hash<TYPE_ULID>()(p.second);
    }
};
template <>
struct equal_to<QPair<TYPE_ULID,TYPE_ULID>>{
    bool operator()(const QPair<TYPE_ULID,TYPE_ULID>& left, const QPair<TYPE_ULID,TYPE_ULID>& right) const {
        return std::tie(left.first, left.second) == std::tie(right.first, right.second);
    }
};
};



typedef std::vector<std::tuple<QPair<TYPE_ULID,TYPE_ULID>,TYPE_ULID,H3INDEX>> INTERSECTION_HEXIDX_LIST;


//typedef std::tuple<TYPE_ULID,TYPE_ULID,E_WAVE_SENSOR_SOURCE_TYPE,H3INDEX,H3INDEX,transdata_entityposinfo,transdata_entityposinfo,transdata_sensorposinfo> EVENT_INFO;
typedef transdata_eventInfo EVENT_INFO;
//typedef std::tuple<TYPE_ULID,TYPE_ULID,TYPE_ULID> EVENT_KEY_TYPE;

typedef struct event_key_type
{
    TYPE_ULID sensorid;
    TYPE_ULID entityid;
    TYPE_ULID sensingmediaid;
}EVENT_KEY_TYPE;


namespace std {
template <>
struct hash<event_key_type> {
    size_t operator()(const event_key_type& p)const {
        return std::hash<TYPE_ULID>()(p.sensorid)
               ^ (std::hash<TYPE_ULID>()(p.entityid))
               ^ (std::hash<TYPE_ULID>()(p.sensingmediaid));
    }
};

template <>
struct equal_to<event_key_type> {
    bool operator()(const event_key_type& left, const event_key_type& right) const {
        return std::tie(left.sensorid, left.entityid, left.sensingmediaid) == std::tie(right.sensorid, right.entityid, right.sensingmediaid);
    }
};
};

typedef std::unordered_map<EVENT_KEY_TYPE, EVENT_INFO> EVENTS_HASHMAP;

typedef std::tuple<EVENTS_HASHMAP,EVENTS_HASHMAP,EVENTS_HASHMAP> IDENTIFI_EVENT_INFO;


typedef std::tuple<INTERSECTION_HEXIDX_LIST, QList<QPair<TYPE_ULID,TYPE_ULID>>> CLEAR_RELATION_INFO_LIST;


typedef std::tuple<TYPE_ULID, TYPE_ULID, TYPE_ULID, H3INDEX, H3INDEX> EVENT_TUPLE;


typedef std::function<void (const TYPE_ULID &, const TYPE_ULID &, const HEXIDX_HGT_ARRAY&, const POLYGON_LIST&, const TYPE_SENSORINFO& sensorinfo, E_DISPLAY_MODE)> display_hexidx_update_callback;

typedef std::function<void (const TYPE_ULID &, const TYPE_ULID &, const transdata_entityposinfo&, E_DISPLAY_MODE)> display_pos_update_callback;

typedef std::function<void (const TYPE_ULID &, const TYPE_ULID &, const std::vector<std::tuple<TYPE_ULID,TYPE_ULID,H3INDEX>>&, E_DISPLAY_MODE)> intersection_display_hexidx_update_callback;

typedef std::function<void (const TYPE_ULID& , const EVENT_TUPLE&, const HEXIDX_HGT_ARRAY&,const QVector<LAT_LNG> &, bool)> echowave_display_hexidx_update_callback;

typedef std::function<void (const std::list<std::tuple<TYPE_ULID, EVENT_TUPLE, HEXIDX_HGT_ARRAY, QVector<LAT_LNG>,bool>>&)> echowave_list_display_hexidx_update_callback;

typedef std::function<void (IDENTIFI_EVENT_INFO&)> event_update_callback;

typedef std::function<void (const TYPE_ULID& , E_EVENT_MODE)> sensor_update_callback;




#pragma pack()

#ifdef _DEBUG
#define CORES_THREAD_NUM (80)
#define SENSORS_THREAD_NUM (80)
#define AUDITIONS_THREAD_NUM (1)
#define EVENTS_THREAD_NUM (1)
#define INTERACTIONS_THREAD_NUM (2)
#define THREADPOOL_THREAD_NUM (80)

#else
#ifdef _MSC_VER
//#define CORES_THREAD_NUM (100)
//#define SENSORS_THREAD_NUM (100)
//#define AUDITIONS_THREAD_NUM (1)

//#define THREADPOOL_THREAD_NUM (80)
//#define EVENTS_THREAD_NUM (20)
//#define INTERACTIONS_THREAD_NUM (8)

#define CORES_THREAD_NUM (10)
#define SENSORS_THREAD_NUM (10)
#define AUDITIONS_THREAD_NUM (1)

#define THREADPOOL_THREAD_NUM (5)
#define EVENTS_THREAD_NUM (1)
#define INTERACTIONS_THREAD_NUM (1)
#else
#define CORES_THREAD_NUM (1)
#define SENSORS_THREAD_NUM (1)
#define AUDITIONS_THREAD_NUM (1)

#define THREADPOOL_THREAD_NUM (2)
#define EVENTS_THREAD_NUM (1)
#define INTERACTIONS_THREAD_NUM (1)
#endif



#endif

#define SNOWFLAKE_TRANSMIT_HOST_ID (0x11)
#define SNOWFLAKE_TRANSMIT_WORK_ID (0x22)

#define SNOWFLAKE_TEST_HOST_ID (0x33)
#define SNOWFLAKE_TEST_WORK_ID (0x44)

#define SNOWFLAKE_VIEWER_HOST_ID (0x55)
#define SNOWFLAKE_VIEWER_WORK_ID (0x66)

/////////////////////////////////////////////////
//以下是定义
/////////////////////////////////////////////////
//  4,357,449.416078381 km2
//  4,357,449,416,078.392   m2
//  1281.256011 km
#define INDEX_MAPPING_RESOLUTION_0 (0)

/////////////////////////////////////////////////
//  609,788.441794133   km2
//  609,788,441,794.134 m2
//  483.0568391 km
#define INDEX_MAPPING_RESOLUTION_1 (1)

/////////////////////////////////////////////////
//  86,801.780398997    km2
//  86,801,780,398.997  m2
//  182.5129565 km
#define INDEX_MAPPING_RESOLUTION_2 (2)

/////////////////////////////////////////////////
//  12,393.434655088    km2
//  12,393,434,655.088  m2
//  68.97922179 km
#define INDEX_MAPPING_RESOLUTION_3 (3)

/////////////////////////////////////////////////
//  1,770.347654491 km2
//  1,770,347,654.491
//  26.07175968 km
#define INDEX_MAPPING_RESOLUTION_4 (4)

/////////////////////////////////////////////////
//  252.903858182   km2
//  252,903,858.182 m2
//  9.854090990 km
#define INDEX_MAPPING_RESOLUTION_5 (5)

/////////////////////////////////////////////////
//  36.129062164    km2
//  36,129,062.164  m2
//  3.724532667 km
#define INDEX_MAPPING_RESOLUTION_6 (6)

/////////////////////////////////////////////////
//  5.161293360 km2
//  5,161,293.360   m2
//  1.406475763 km
#define INDEX_MAPPING_RESOLUTION_7 (7)

/////////////////////////////////////////////////
//  0.737327598 km2
//  737,327.598 m2
//  0.531414010 km
#define INDEX_MAPPING_RESOLUTION_8 (8)

/////////////////////////////////////////////////
//  0.105332513 km2
//  105,332.513 m2
//  0.200786148 km
#define INDEX_MAPPING_RESOLUTION_9 (9)

/////////////////////////////////////////////////
//  0.015047502 km2
//  15,047.502  m2
//  0.075863783 km
#define INDEX_MAPPING_RESOLUTION_10 (10)

/////////////////////////////////////////////////
//  0.002149643 km2
//  2,149.643   m2
//  0.028663897 km
#define INDEX_MAPPING_RESOLUTION_11 (11)

/////////////////////////////////////////////////
//  0.000307092 km2
//  307.092 m2
//  0.010830188 km
#define INDEX_MAPPING_RESOLUTION_12 (12)

/////////////////////////////////////////////////
//  0.000043870 km2
//  43.870  m2
//  0.004092010 km
#define INDEX_MAPPING_RESOLUTION_13 (13)

/////////////////////////////////////////////////
//  0.000006267 km2
//  6.267   m2
//  0.001546100 km
#define INDEX_MAPPING_RESOLUTION_14 (14)

/////////////////////////////////////////////////
//  0.000000895 km2
//  0.895   m2
//  0.000584169 km
#define INDEX_MAPPING_RESOLUTION_15 (15)

/////////////////////////////////////////////////

#define INDEX_MAPPING_RESOLUTION_MAX (INDEX_MAPPING_RESOLUTION_15)
#define INDEX_MAPPING_RESOLUTION_MIN (INDEX_MAPPING_RESOLUTION_0)
/////////////////////////////////////////////////
/// 以下为各种数据生成的分辨率

//POI,实体投影生成分辨率
#define INDEX_MAPPING_RESOLUTION_AREA_POS INDEX_MAPPING_RESOLUTION_12
//实体位置生成分辨率

#define INDEX_MAPPING_RESOLUTION_ENTITY_POS INDEX_MAPPING_RESOLUTION_MAX
//感知域生成分辨率
#define INDEX_MAPPING_RESOLUTION_POINT_POS INDEX_MAPPING_RESOLUTION_MAX


#define INDEX_MAPPING_RESOLUTION_ENTITY_SPACE_POS INDEX_MAPPING_RESOLUTION_13


//#define USING_TARGET_RESOLUTION

#ifdef USING_TARGET_RESOLUTION
//感知域生成分辨率
#define INDEX_MAPPING_RESOLUTION_SENSINGMEDIA  INDEX_MAPPING_RESOLUTION_12
#endif

#define INDEX_MAX_SIZE (500*8)




#define EPSILON_7   (1E-7)
#define EPSILON_12  (1E-12)
#define EPSILON_20  (1E-20)

#endif // HEAD_DEFINE_H
