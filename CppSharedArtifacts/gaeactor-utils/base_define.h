#ifndef BASE_DEFINE_H
#define BASE_DEFINE_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include <list>

typedef int8_t          INT8;
typedef int16_t         INT16;
typedef int32_t         INT32;
typedef int64_t         INT64;
typedef uint8_t         UINT8;
typedef uint16_t        UINT16;
typedef uint32_t        UINT32;
typedef uint64_t        UINT64;
typedef UINT64          H3INDEX;

typedef float           FLOAT32;
typedef double          FLOAT64;

typedef UINT8           BYTE;

//typedef INT8 TYPE_ULID_CHAR[16];


typedef struct {
    double lat;  ///< latitude in radians
    double lng;  ///< longitude in radians
} LAT_LNG;


typedef struct {
    double x;  ///< longitude in radians
    double y;  ///< latitude in radians
} Mercator;

typedef UINT64 TYPE_ULID;

typedef std::vector<H3INDEX> HEXIDX_ARRAY;
typedef std::list<H3INDEX> HEXIDX_LIST;

// ANSI C
#include <assert.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <errno.h>
#include <time.h>
#include <math.h>
#include <signal.h>
#include <functional>


typedef  UINT64 TIMESTAMP_TYPE;

#define DATA_MAXLEN_ONTIME (327680)		// 一次传输最大数据长度(400K)


#define FILE_SUFFIX (".gdt")

#if 1
typedef  INT32 LON_LAT_TYPE;
#define LON_LAT_ACCURACY (std::pow(10, 7))
#else
typedef  INT64 LON_LAT_TYPE;
#define LON_LAT_ACCURACY (std::pow(10, 14))
#endif

#define MIN_TIMER_FREQ (10.0f)
#define MAX_TIMER_FREQ (60.0f)

#define MIN_SPEED_FREQ (1.0f)
#define MAX_SPEED_FREQ (100.0f)


#endif // BASE_DEFINE_H
