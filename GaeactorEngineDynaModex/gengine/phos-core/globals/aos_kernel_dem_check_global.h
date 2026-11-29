#ifndef AOS_KERNEL_DEM_CHECK_GLOBAL_H
#define AOS_KERNEL_DEM_CHECK_GLOBAL_H

#include <QObject>

namespace aos {
DECLARE_CONSTANT_QSTRING(waypoint_list , "waypointList")
DECLARE_CONSTANT_QSTRING(all_waypoint_list , "allWaypointList")
DECLARE_CONSTANT_QSTRING(home_point , "homePoint")
DECLARE_CONSTANT_QSTRING(danger_waypoint_list , "dangerWaypointList")
DECLARE_CONSTANT_QSTRING(height_margin , "heightMargin")
DECLARE_CONSTANT_QSTRING(rise_and_fall_list , "riseAndFallList")

DECLARE_CONSTANT_QSTRING(pre_longitude , "preLongitude")
DECLARE_CONSTANT_QSTRING(pre_latitude , "preLatitude")
DECLARE_CONSTANT_QSTRING(pre_serial_number , "preSerialNumber")
DECLARE_CONSTANT_QSTRING(pre_field_height , "preFieldHeight")
DECLARE_CONSTANT_QSTRING(next_longitude , "nextLongitude")
DECLARE_CONSTANT_QSTRING(next_latitude , "nextLatitude")
DECLARE_CONSTANT_QSTRING(next_serial_number , "nextSerialNumber")
DECLARE_CONSTANT_QSTRING(next_field_height , "nextFieldHeight")
DECLARE_CONSTANT_QSTRING(suggest_shift , "suggestShift")
DECLARE_CONSTANT_QSTRING(type , "type")
DECLARE_CONSTANT_QSTRING(suggest , "suggest")
DECLARE_CONSTANT_QSTRING(suggest_height , "suggestHeight")
DECLARE_CONSTANT_QSTRING(horizontal_distance , "horizontalDistance")
DECLARE_CONSTANT_QSTRING(use_height_margin , "useHeightMargin")

DECLARE_CONSTANT_QSTRING(lng , "lng")
DECLARE_CONSTANT_QSTRING(lat , "lat")
DECLARE_CONSTANT_QSTRING(amsl , "amsl")
DECLARE_CONSTANT_QSTRING(mpdn , "mpdn")
DECLARE_CONSTANT_QSTRING(abs_height , "absHeight")

DECLARE_CONSTANT_QSTRING(field_height , "feildHeight")
DECLARE_CONSTANT_QSTRING(flying_distance , "flyingDistance")
DECLARE_CONSTANT_QSTRING(serial_number , "serialNumber")

DECLARE_CONSTANT_QSTRING(mptypelabel , "mptypelabel")

};

#endif // AOS_KERNEL_DEM_CHECK_GLOBAL_H
