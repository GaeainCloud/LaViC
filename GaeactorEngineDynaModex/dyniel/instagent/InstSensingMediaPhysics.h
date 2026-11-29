#ifndef INSTSENSINGMEDIAPHYSICS_H
#define INSTSENSINGMEDIAPHYSICS_H

#include <QObject>
#include "InstFieldMediaGlobals.h"
#include "instagent_export_globals.h"

namespace ifldmd {


class INSTAGENT_EXPORT InstSensingMediaPhysics : public QObject
{
    Q_OBJECT
public:
    InstSensingMediaPhysics(QObject *parent = nullptr);
    InstSensingMediaPhysics(const InstSensingMediaPhysics& other);
    InstSensingMediaPhysics& operator =(const InstSensingMediaPhysics& other);
    bool operator ==(const InstSensingMediaPhysics & other);
    bool operator !=(const InstSensingMediaPhysics & other);
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    WAVE_PTY_USAGE_TYPE usage_type() const;
    void set_usage_type(WAVE_PTY_USAGE_TYPE newUsage_type);



    double   PARAM_wave_freq_mean_sgnfcnt;
    double   PARAM_wave_freq_std_dvtn_sgnfcnt;
    qint32   PARAM_wave_freq_distbtn;
    qint32   PARAM_wave_frequency_scale;
    double   PARAM_pwr_watts;
    qint32   PARAM_ppgt_mdl;
    quint8   PARAM_wave_gaingraph;

    WAVE_PTY_EMW_TYPE  emw_type_ = WAVE_PTY_EMW______NOT_EMW;
    WAVE_PTY_MCHW_TYPE mchw_type_ = WAVE_PTY_MCHW_________NOT_MCHW;
    WAVE_PTY_FRQ_DIST_TYPE  freq_dist_type_ = WAVE_PTY_FRQ_DIST_UNIFORM;
    WAVE_PTY_FRQ_ORDER_TYPE freq_order_type_ = WAVE_PTY_FRQ_ORDER_KHZ;
    WAVE_PTY_USAGE_TYPE usage_type_ = WAVE_PTY_USAGE_UNDEFINED;
    WAVE_PTY_SEND_RECV_TYPE snd_rcv_type_ = WAVE_PTY_SND_RCV_UNDEFINED;


};

}

#endif // INSTSENSINGMEDIAPHYSICS_H
