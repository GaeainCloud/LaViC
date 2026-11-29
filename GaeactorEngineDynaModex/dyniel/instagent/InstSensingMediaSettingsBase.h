#ifndef INSTSENSINGMEDIASETTINGSBASE_H
#define INSTSENSINGMEDIASETTINGSBASE_H


#include "instagent_export_globals.h"
#include "InstFieldMediaGlobals.h"
#include "InstagentGlobals.h"
#include "base_define.h"
#include <armadillo>

namespace ifldmd {

class InstSensingMediaPhysics;
class SphericalAngle;
class InstSensingMediaTmpl;
class INSTAGENT_EXPORT InstSensingMediaSettingsBase  : public QObject
{
    Q_OBJECT
public:

    InstSensingMediaSettingsBase(InstSensingMediaTmpl* smd, QObject* parent);

    virtual ~InstSensingMediaSettingsBase();


    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    InstSensingMediaTmpl *sensing_media_tmpl() const;

    InstSensingMediaPhysics *physics() const;

    double pch() const;
    void set_pch(const double& _pch);

    double azm() const;
    void set_azm(const double& _azm);

    double dpch() const;
    void set_dpch(const double& _dpch);

    double dazm() const;
    void set_dazm(const double& _dazm);

    double radius() const;
    void set_radius(const double& _radius);

    int epls() const;

    QString getSensorCorePlugin() const;

    QString getSensorCorePluginSettings() const;

    INT32 getWave_hgtdiff_model() const;

    INT32 getWave_hgtdiff_param1() const;

    INT32 getWave_hgtdiff_param2() const;

    double get_wave_freq_mean_sgnfcnt() const;
    double get_wave_freq_std_dvtn_sgnfcnt() const;
    INT32 get_wave_freq_distbtn() const;
    INT32 get_wave_frequency_scale() const;

    double get_pwr_watts() const;
    double get_ppgt_mdl() const;
    UINT8 get_wave_gaingraph() const;

    WAVE_PTY_EMW_TYPE get_emgwpty() const;
    WAVE_PTY_MCHW_TYPE get_sndwpty() const;
    WAVE_PTY_SEND_RECV_TYPE get_sndrcv() const;

private:

    InstSensingMediaTmpl* sensing_mdeia_tmpl_ = nullptr;
    double radius_;
    double dpch_;
    double dazm_;

    double pch_;
    double azm_;

    int    epls_;

    QString sensorCorePlugin;
    QString sensorCorePluginSettings;
    INT32 wave_hgtdiff_model;
    INT32 wave_hgtdiff_param1;
    INT32 wave_hgtdiff_param2;

private:

    InstSensingMediaPhysics* physics_;

};



}

#endif // INSTSENSINGMEDIASETTINGSBASE_H
