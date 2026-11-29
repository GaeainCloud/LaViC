#ifndef DYNIELCONFIGSCONSTANTS_H
#define DYNIELCONFIGSCONSTANTS_H

#include <QHash>
#include <QString>

namespace dyncfgs {

struct KeysBaics {
    const QString cnst_general_settings = "generalSettings";
    const QString cnst_server_settings = "serverSettings";
    const QString cnst_connectors = "connectors";
    const QString cnst_states = "states";
    const QString cnst_missions = "missions";
    const QString cnst_functions = "functions";
    const QString cnst_modes = "modes";
};

struct KeysGeneralSettings {
    const QString cnst_engine = "engine";
    const QString cnst_name = "name";
    const QString cnst_signature = "signature";
};

struct KeysServerSettings {
    const QString cnst_server_port = "serverPort";
    const QString cnst_tick_min_interval = "tickMinInterval";
    const QString cnst_dynamic_model_path = "dynamicModelPath";
};

struct KeysConnectors {
    const QString cnst_keyedname = "keyedname";
    const QString cnst_slx_index_type = "slxIndexType";
    const QString cnst_slx_index = "slxIndex";
    const QString cnst_slx_alias = "slxAlias";
};

enum StateTypes {

    StateTypeUINT8 = 0,
    StateTypeINT8 = 10,
    StateTypeUINT16 = 20,
    StateTypeINT16 = 30,
    StateTypeUINT32 = 40,
    StateTypeINT32 = 50,
    StateTypeUINT64 = 60,
    StateTypeINT64 = 70,
    StateTypeFLOAT = 80,
    StateTypeDOUBLE = 90

};

struct StateTypeName2Type : public QHash<QString, StateTypes> {
    StateTypeName2Type() {
        operator[]("uint8") = StateTypeUINT8;
        operator[]("int8") = StateTypeINT8;
        operator[]("uint16") = StateTypeUINT16;
        operator[]("int16") = StateTypeINT16;
        operator[]("uint32") = StateTypeUINT32;
        operator[]("int32") = StateTypeINT32;
        operator[]("uint64") = StateTypeUINT64;
        operator[]("int64") = StateTypeINT64;
        operator[]("float") = StateTypeFLOAT;
        operator[]("double") = StateTypeDOUBLE;
    }
};

static StateTypeName2Type state_typename2type = StateTypeName2Type();

struct StateTypeType2Name : public QHash<StateTypes, QString> {
    StateTypeType2Name() {
        operator[](StateTypeUINT8) = "uint8";
        operator[](StateTypeINT8) = "int8";
        operator[](StateTypeUINT16) = "uint16";
        operator[](StateTypeINT16) = "int16";
        operator[](StateTypeUINT32) = "uint32";
        operator[](StateTypeINT32) = "int32";
        operator[](StateTypeUINT64) = "uint64";
        operator[](StateTypeINT64) = "int64";
        operator[](StateTypeFLOAT) = "float";
        operator[](StateTypeDOUBLE) = "double";
    }
};

union StateUnion {

    quint8 u8;
    qint8  i8;

    quint16 u16;
    qint16 i16;

    quint32 u32;
    qint32  i32;

    quint64 u64;
    qint64 i64;

    float f32;
    double d64;

};

struct OneState {

    StateUnion su;
    QString name;
    StateTypes type;

};

static StateTypeType2Name state_typetype2name = StateTypeType2Name();

struct KeysStates {
    const QString            cnst_name = "name";
    const QString            cnst_type = "type";
    const StateTypeName2Type name2type;
    const StateTypeType2Name type2name;
};

struct KeysModes {
    const QString cnst_modename = "modeName";
    const QString cnst_modeid = "modeId";
    const QString cnst_bind_functions = "bindFunctions";
};

struct KeysFunctions {
    const QString cnst_keyedname = "keyedname";
    const QString cnst_type = "type";
    const QString cnst_msgkeys = "msgkeys";
    const QString cnst_caches = "caches";
    const QString cnst_tempvars = "tempvars";
    const QString cnst_frameprox = "frameprox";
    const QString cnst_frameprox_state = "state";
    const QString cnst_frameprox_msgkey = "msgkey";
    const QString cnst_frameprox_ping = "ping";
    const QString cnst_frameprox_pong = "pong";
};

struct KeysMpxdefs {
    const QString cnst_name = "name";
    const QString cnst_signature = "signature";
    const QString cnst_mpxdefs = "mpxdefs";
    const QString cnst_mpdn = "mpdn";
    const QString cnst_vars = "vars";
    const QString cnst_type = "type";
};

struct KeysMissions {
    const QString cnst_settings = "settings";
    const QString cnst_mpxdef = "mpxdef";
    const QString cnst_mpxaxns = "mpxaxns";
    const QString cnst_actions = "actions";
    const QString cnst_type = "type";

    const QString cnst_max_courses = "maxCourses";
    const QString cnst_mode_id0 = "modeId0";
    const QString cnst_major_course_index = "majorCourseIndex";
};

struct VarPredefs {
    const QString inframe = "inframe";
    const QString outframe = "outframe";

    const QString workmode = "workmode";

    const QString var_cur_lon = "clon";
    const QString var_cur_lat = "clat";
    const QString var_cur_alt = "calt";
    const QString var_cur_crs_id = "ccrsid";
    const QString var_cur_mpx_id = "cmpxid";

    const QString var_cur_nxt_crs_id = "nxtcrsid";
    const QString var_cur_nxt_mpx_id = "nxtmpxid";
};

}   // namespace dyncfgs

#endif   // DYNIELCONFIGSCONSTANTS_H
