#ifndef InstFieldMediaGLOBALS_H
#define InstFieldMediaGLOBALS_H

#include "instagent_export_globals.h"
#include <QString>
#include <QJsonObject>
#include <QJsonArray>

namespace ifldmd {

typedef qint32 FieldMediaIndexType;
typedef QList<FieldMediaIndexType> FieldMediaIndexTypes;

typedef quint64 SensingMediaIdType;
typedef QList<quint64> SensingMediaIdTypes;

enum InstFieldMediaOrient {

    FMD_ORIENT______UP = -1,
    FMD_ORIENT_HORIZON = 0,
    FMD_ORIENT____DOWN = 1,
    FMD_ORIENT_ALONGWP = 2

};

enum InstFieldMediaSensingMediaWorkingMode {

    FMD_WKMD____SLEEP___ = -999,
    FMD_WKMD___SEARCH___ = 0,
    FMD_WKMD_COARSETRACK = 10,
    FMD_WKMD__FINETRACK_ = 11,
    FMD_WKMD___LOSTPRC__ = 20,
    FMD_WKMD_REFLECTION_  = 999

};



// Wave property, Electronic-Magnetic Wave Types
enum WAVE_PTY_EMW_TYPE {

    WAVE_PTY_EMW______NOT_EMW = 0x00,
    WAVE_PTY_EMW____GAMMA_RAY = 0x10,
    WAVE_PTY_EMW________X_RAY = 0x20,
    WAVE_PTY_EMW__ULTRVLT_RAY = 0x30,
    WAVE_PTY_EMW_VISIBLELIGHT = 0x40,
    WAVE_PTY_EMW_INFRARED_RAY = 0x60,
    WAVE_PTY_EMW____MICROWAVE = 0x70,
    WAVE_PTY_EMW_INDUSTRY_EMW = 0x80

};

// Wave property, Mechanical Wave Types
enum WAVE_PTY_MCHW_TYPE {

    WAVE_PTY_MCHW_________NOT_MCHW = 0x00,
    WAVE_PTY_MCHW_INFRASONIC_SOUND = 0x10,
    WAVE_PTY_MCHW____AUDIBLE_SOUND = 0x20,
    WAVE_PTY_MCHW_ULTRASONIC_SOUND = 0x30

};

// Wave property, Frequency Distribution
enum WAVE_PTY_FRQ_DIST_TYPE {

    WAVE_PTY_FRQ_DIST_UNIFORM = 0x00,
    WAVE_PTY_FRQ_DIST__NORMAL = 0x01

};


enum WAVE_PTY_FRQ_ORDER_TYPE {

    WAVE_PTY_FRQ_ORDER__HZ = 0x00,
    WAVE_PTY_FRQ_ORDER_KHZ = 0x01,
    WAVE_PTY_FRQ_ORDER_MHZ = 0x02,
    WAVE_PTY_FRQ_ORDER_GHZ = 0x03,
    WAVE_PTY_FRQ_ORDER_THZ = 0x04,
    WAVE_PTY_FRQ_ORDER_PHZ = 0x05

};

enum WAVE_PTY_USAGE_TYPE:uint8_t {

    WAVE_PTY_USAGE_UNDEFINED = 0x00,
    WAVE_PTY_USAGE_ECHOSENSE = 0x01,
    WAVE_PTY_USAGE_INTFERNCE = 0x02,
    WAVE_PTY_USAGE_SUPRESSOR = 0x03,
    WAVE_PTY_USAGE_LASERBURN = 0x04,
    WAVE_PTY_USAGE_VIBRATION = 0x05,
    WAVE_PTY_USAGE_MCRWVBURN = 0x06,
    WAVE_PTY_USAGE_SHOCKWAVE = 0x07,
    WAVE_PTY_USAGE_DETECTION = 0x08,
    WAVE_PTY_USAGE_EXPLOSION = 0x09,
    WAVE_PTY_USAGE_SPACEOVLP = 0xFD,
    WAVE_PTY_USAGE___COMM___ = 0xFE,
    WAVE_PTY_USAGE__INFRARED = 0xFF

};


enum WAVE_PTY_SEND_RECV_TYPE {

    WAVE_PTY_SND_RCV_UNDEFINED = 0x00,
    WAVE_PTY_SND_RCV_SEND_RECV = 0x01,
    WAVE_PTY_SND_RCV_SEND_ONLY = 0x02,
    WAVE_PTY_SND_RCV_RECV_ONLY = 0x03,
    WAVE_PTY_SND_RCV_ECHO_SCND = 0xFE,
    WAVE_PTY_SND_RCV_ECHO_FRST = 0xFF

};

struct INSTAGENT_EXPORT InstFieldMediaKeys {

    const QString key_smds       = "smds";
    const QString key_smd_modsig = "modsig";
    const QString key_fmd_passive = "passive";
    const QString key_fmd_key = "fldmdkey";
    const QString key_fmd_keyword = "fldmdkwd";

    const QString key_fmd_offsetx = "offsetx";
    const QString key_fmd_offsety = "offsety";
    const QString key_fmd_offsetz = "offsetz";
    const QString key_fmd_orient  = "orient";

    const QString key_smd_fldid  = "fldid";
    const QString key_smd_mode   = "mode";
    const QString key_smd_radius = "radius";
    const QString key_smd_dpitch = "dpch";
    const QString key_smd_dazmth = "dazm";
    const QString key_smd_pitch = "pitch";
    const QString key_smd_azmth = "azimuth";
    const QString key_smd_epslon = "epsln";

    // physics settings
    const QString key_smd_emgwpty = "emgwpty";
    const QString key_smd_sndwpty = "sndwpty";
    const QString key_smd_frqmean = "frqmean";
    const QString key_smd_frqvarn = "frqvarn";
    const QString key_smd_frqdist = "frqdist";
    const QString key_smd_wavescale = "wavescale";
    const QString key_smd_frqusage = "frqusage";
    const QString key_smd_wavesndrcv = "wavesndrcv";
    const QString key_smd_silencegap = "silencegap";
    const QString key_smd_gaingraph = "gaingraph";
    const QString key_smd_pwr_watts = "pwr_watts";
    const QString key_smd_ppgt_mdl = "ppgt_mdl";

    const QString key_smd_stopsnsin = "stopSensingIn";
    const QString key_smd_multiplier = "multiplier";

    const QString key_smd_sensorCorePlugin = "sensorCorePlugin";
    const QString key_smd_sensorCorePluginSettings = "sensorCorePluginSettings";
    const QString key_smd_wave_hgtdiff_model = "wave_hgtdiff_model";
    const QString key_smd_wave_hgtdiff_param1 = "wave_hgtdiff_param1";
    const QString key_smd_wave_hgtdiff_param2 = "wave_hgtdiff_param2";

    static QList<InstFieldMediaSensingMediaWorkingMode> smd_modes() {
        return QList<InstFieldMediaSensingMediaWorkingMode>()
               << FMD_WKMD____SLEEP___
               << FMD_WKMD___SEARCH___
               << FMD_WKMD_COARSETRACK
               << FMD_WKMD__FINETRACK_
               << FMD_WKMD___LOSTPRC__
               << FMD_WKMD_REFLECTION_
            ;
    }

    static QHash<InstFieldMediaSensingMediaWorkingMode, QString> enum2fmdwkmds() {
        QHash<InstFieldMediaSensingMediaWorkingMode, QString> map;
        map[FMD_WKMD____SLEEP___] = "FMD_WKMD____SLEEP___";
        map[FMD_WKMD___SEARCH___] = "FMD_WKMD___SEARCH___";
        map[FMD_WKMD_COARSETRACK] = "FMD_WKMD_COARSETRACK";
        map[FMD_WKMD__FINETRACK_] = "FMD_WKMD__FINETRACK_";
        map[FMD_WKMD___LOSTPRC__] = "FMD_WKMD___LOSTPRC__";
        map[FMD_WKMD____SLEEP___] = "FMD_WKMD_REFLECTION_";
        return map;
    }

    static QList<WAVE_PTY_USAGE_TYPE> usage_types() {
        return QList<WAVE_PTY_USAGE_TYPE>()
               << WAVE_PTY_USAGE_UNDEFINED
               << WAVE_PTY_USAGE_ECHOSENSE
               << WAVE_PTY_USAGE_INTFERNCE
               << WAVE_PTY_USAGE_SUPRESSOR
               << WAVE_PTY_USAGE_LASERBURN
               << WAVE_PTY_USAGE_VIBRATION
               << WAVE_PTY_USAGE_MCRWVBURN
               << WAVE_PTY_USAGE_SHOCKWAVE
               << WAVE_PTY_USAGE_DETECTION
               << WAVE_PTY_USAGE_EXPLOSION
               << WAVE_PTY_USAGE_SPACEOVLP
               << WAVE_PTY_USAGE___COMM___
               << WAVE_PTY_USAGE__INFRARED
            ;
    }

    static QHash<WAVE_PTY_USAGE_TYPE, QString> enum2usagetype() {
        QHash<WAVE_PTY_USAGE_TYPE, QString> map;
        map[WAVE_PTY_USAGE_UNDEFINED] = "WAVE_PTY_USAGE_UNDEFINED";
        map[WAVE_PTY_USAGE_ECHOSENSE] = "WAVE_PTY_USAGE_ECHOSENSE";
        map[WAVE_PTY_USAGE_INTFERNCE] = "WAVE_PTY_USAGE_INTFERNCE";
        map[WAVE_PTY_USAGE_SUPRESSOR] = "WAVE_PTY_USAGE_SUPRESSOR";
        map[WAVE_PTY_USAGE_LASERBURN] = "WAVE_PTY_USAGE_LASERBURN";
        map[WAVE_PTY_USAGE_VIBRATION] = "WAVE_PTY_USAGE_VIBRATION";
        map[WAVE_PTY_USAGE_MCRWVBURN] = "WAVE_PTY_USAGE_MCRWVBURN";
        map[WAVE_PTY_USAGE_SHOCKWAVE] = "WAVE_PTY_USAGE_SHOCKWAVE";
        map[WAVE_PTY_USAGE_DETECTION] = "WAVE_PTY_USAGE_DETECTION";
        map[WAVE_PTY_USAGE_EXPLOSION] = "WAVE_PTY_USAGE_EXPLOSION";
        map[WAVE_PTY_USAGE_SPACEOVLP] = "WAVE_PTY_USAGE_SPACEOVLP";
        map[WAVE_PTY_USAGE___COMM___] = "WAVE_PTY_USAGE___COMM___";
        map[WAVE_PTY_USAGE__INFRARED] = "WAVE_PTY_USAGE__INFRARED";
        return map;
    }

};

}

#endif // InstFieldMediaGLOBALS_H
