#ifndef DYNIELCONFIGS_H
#define DYNIELCONFIGS_H

#include <QJsonObject>

#include "DynielConfigsConstants.h"
#include "DynielMssnCommon.h"
#include "dynielmssn_global.h"

namespace dyncfgs {

/**
 * @brief The DynCfgGeneralSettings class
 * Class Serialization for DynCfgGeneralSettings
 */
class DYNIELMSSN_EXPORT DynCfgGeneralSettings {

   public:
    explicit DynCfgGeneralSettings();

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    QString engine_;
    QString name_;
    QString signature_;
};

/**
 * @brief The DynCfgServerSettings class
 * Class Serialization for DynCfgServerSettings
 */
class DYNIELMSSN_EXPORT DynCfgServerSettings {

   public:
    explicit DynCfgServerSettings();

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    qint32 server_port_;
    qint32 tick_min_interval_;
    QString dynamic_model_path_;
};

class DYNIELMSSN_EXPORT DynCfgState {

   public:
    explicit DynCfgState();

    void    from_json(const QJsonObject &j);
    void    to_json(QJsonObject &j);
    QString name_;
    StateTypes etype_;
private:
    QString type_;
};

class DYNIELMSSN_EXPORT DynCfgConnector {

   public:
    explicit DynCfgConnector();

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    QString keyedname_;
    int     slx_index_type_;
    int     slx_index_;
    QString slx_alias_;
};

/**
 * @brief The DynielConfigsBasic class
 * this is the settings for Simulink model (DynielY)
 */
class DYNIELMSSN_EXPORT DynielConfigsBasic {

   public:
    explicit DynielConfigsBasic();

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    DynCfgGeneralSettings                         general_settings;
    DynCfgServerSettings                          server_settings;
    dynmssn::OrderedMap<QString, DynCfgState>     states;
    dynmssn::OrderedMap<QString, DynCfgConnector> connectors;
};

class DYNIELMSSN_EXPORT DynCfgMissionAction {

   public:
    explicit DynCfgMissionAction();
//    explicit DynCfgMissionAction(const DynCfgMissionAction &c);
//    DynCfgMissionAction &operator=(const DynCfgMissionAction &c);

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    QString     wptype_;
    QStringList actions_;
};

class DYNIELMSSN_EXPORT DynCfgMissions {

   public:
    explicit DynCfgMissions();

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    QString                                           mpxdef_;
    int32_t                                           mode_id_0_;
    int32_t                                           max_courses_;
    int32_t                                           major_course_index_;
    dynmssn::OrderedMap<QString, DynCfgMissionAction> mpxaxns;
};

class DYNIELMSSN_EXPORT DynCfgFunctionFrameProc {

   public:
    explicit DynCfgFunctionFrameProc();

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    QString     state_;
    QString     msgkey_;
    QStringList ping_;
    QStringList pong_;
};

class DYNIELMSSN_EXPORT DynCfgFunction {

   public:
    explicit DynCfgFunction();
    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    QString                                               keyedname_;
    QString                                               type_;
    QStringList                                           msgkeys_;
    QStringList                                           caches_;
    dynmssn::OrderedMap<QString, DynCfgState>             tmpvars_;
    dynmssn::OrderedMap<QString, DynCfgFunctionFrameProc> frameprox_;
};

class DYNIELMSSN_EXPORT DynCfgMode {

   public:
    explicit DynCfgMode();
    explicit DynCfgMode(const DynCfgMode &c);
    DynCfgMode &operator=(const DynCfgMode &c);
    void        from_json(const QJsonObject &j);
    void        to_json(QJsonObject &j);
    QString     mode_name_;
    qint32      mode_id_;
    QStringList bind_functions_;
};

class DYNIELMSSN_EXPORT DynielConfigs : public DynielConfigsBasic {

   public:
    explicit DynielConfigs();

    void from_json(const QJsonObject &j);
    void to_json(QJsonObject &j);

    DynCfgMissions                               missions_;
    dynmssn::OrderedMap<QString, DynCfgFunction> functions_;
    dynmssn::OrderedMap<QString, DynCfgMode>     modes_;
};

}   // namespace dyncfgs

#endif   // DYNIELCONFIGS_H
