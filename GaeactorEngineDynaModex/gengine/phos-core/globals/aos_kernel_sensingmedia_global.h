#ifndef AOS_KERNEL_SENSINGMEDIA_GLOBAL_H
#define AOS_KERNEL_SENSINGMEDIA_GLOBAL_H

#include <QString>
#include <QMap>
#include "aos_kernel_global_base.h"

namespace aos {

DECLARE_CONSTANT_QSTRING(sm_dto , "sm")
DECLARE_CONSTANT_QSTRING(sm_actor_sig , "smActSig")
DECLARE_CONSTANT_QSTRING(sm_actor_sig1 , "smActSig1")
DECLARE_CONSTANT_QSTRING(sm_actor_sm1_idx , "smActSm1Idx")
DECLARE_CONSTANT_QSTRING(sm_actor_sig2 , "smActSig2")
DECLARE_CONSTANT_QSTRING(sm_actor_sm2_idx , "smActSm2Idx")
DECLARE_CONSTANT_QSTRING(sm_cd_distance , "cdDist")

DECLARE_CONSTANT_QSTRING(sm_driving_states , "drivingStates")
DECLARE_CONSTANT_QSTRING(sm_refresh_pattern , "refreshPattern")
DECLARE_CONSTANT_QSTRING(sm_driving_state_pack_alias , "drivingStatePackAlias")
DECLARE_CONSTANT_QSTRING(sm_map_icon_name , "mapIcon")
DECLARE_CONSTANT_QSTRING(sm_is_active , "isActive")
DECLARE_CONSTANT_QSTRING(sm_can_hide , "canHide")
DECLARE_CONSTANT_QSTRING(sm_style_settings , "styleSettings")
DECLARE_CONSTANT_QSTRING(sm_label_type , "labelType")
DECLARE_CONSTANT_QSTRING(sm_mark_note , "markNote")
DECLARE_CONSTANT_QSTRING(sm_refresh_cycles , "refreshCycles")
DECLARE_CONSTANT_QSTRING(sm_cache_time_msec , "cacheTimeMSec")
const int sm_cache_time_msec_default = 5000;
DECLARE_CONSTANT_QSTRING(sm_flash_mpx_index , "flashImpx")
DECLARE_CONSTANT_QSTRING(sm_style_color , "color")
DECLARE_CONSTANT_QSTRING(sm_style_weight , "weight")
DECLARE_CONSTANT_QSTRING(sm_style_flashfreq , "flashfreq")
DECLARE_CONSTANT_QSTRING(sm_style_map_valid_indices , "mapValidIndices")

DECLARE_CONSTANT_QSTRING(sm_idsn , "idsn")
DECLARE_CONSTANT_QSTRING(sm_sig , "sig")

DECLARE_CONSTANT_QSTRING(sm_phys_type , "physType")

DECLARE_CONSTANT_QSTRING(sm_render_context   , "renderContext")
DECLARE_CONSTANT_QSTRING(sm_need_render      , "needRender")

const QString sm_as_intelli_blob_item = "asIntelliBlobItem";


enum SensingMediaRefreshPattern {

    SENSING_MEDIA_REFRESH_PATTERN_NONE = 0,
    SENSING_MEDIA_REFRESH_PATTERN_KEEP_PREVIOUS = 1,
    SENSING_MEDIA_REFRESH_PATTERN_DROP_PREVIOUS = 2,
    SENSING_MEDIA_REFRESH_PATTERN_CACHE_PREVIOUS = 3

};

struct SensingMediaRefreshPatternHelper : QMap<SensingMediaRefreshPattern, QString> {


    SensingMediaRefreshPatternHelper() {

        operator[](SENSING_MEDIA_REFRESH_PATTERN_NONE)            = "None";
        operator[](SENSING_MEDIA_REFRESH_PATTERN_KEEP_PREVIOUS)   = "Keep Previous";
        operator[](SENSING_MEDIA_REFRESH_PATTERN_DROP_PREVIOUS)   = "Drop Previous";
        operator[](SENSING_MEDIA_REFRESH_PATTERN_CACHE_PREVIOUS)  = "Cache Previous";

    }

    static QList<SensingMediaRefreshPattern> list() {
        return QList<SensingMediaRefreshPattern>()
               << SENSING_MEDIA_REFRESH_PATTERN_NONE
               << SENSING_MEDIA_REFRESH_PATTERN_KEEP_PREVIOUS
               << SENSING_MEDIA_REFRESH_PATTERN_DROP_PREVIOUS
               << SENSING_MEDIA_REFRESH_PATTERN_CACHE_PREVIOUS
            ;
    }

    static int get_index(SensingMediaRefreshPattern rp) {
        auto l = list();
        return l.indexOf(rp);
    }

    static SensingMediaRefreshPattern get_option(int rfrsh_pttn_idx) {
        auto rfrsh_pttn_lst = aos::SensingMediaRefreshPatternHelper::list();
        auto rfrsh_pttn = aos::SENSING_MEDIA_REFRESH_PATTERN_NONE;
        if (rfrsh_pttn_idx >= 0 && rfrsh_pttn_idx < rfrsh_pttn_lst.size()) {
            rfrsh_pttn = rfrsh_pttn_lst.at(rfrsh_pttn_idx);
        }
        return rfrsh_pttn;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(SensingMediaRefreshPatternHelper , sensing_media_update_pattern)

}


#endif // AOS_KERNEL_SENSINGMEDIA_GLOBAL_H
