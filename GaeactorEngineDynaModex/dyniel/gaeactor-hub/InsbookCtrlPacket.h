#ifndef INSTANCEPACKET_H
#define INSTANCEPACKET_H

#include "AosKernelCommon.h"
//#include <QObject>
//#include "aos_kernel_global_instancebook.h"
//#include "aos_kernel_global_kernel.h"
namespace aos {

class InsbookCtrlPacket : public QObject
{
    Q_OBJECT
public:
    explicit InsbookCtrlPacket(QObject *parent = nullptr);

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    void reset();

    QString kernel_key() const;

    QJsonObject payload() const;

    QString kernel_path() const;

    QString msg() const;

    aos::InstanceStage2InsBookCmd cmd() const;

    aos::KernelInstanceSerialNumber idsn() const;

    bool is_empty();

    aos::InstanceRespStatus resp_status() const;

    quint16 kernel_mode() const;

    double freq() const;

    void set_payload(const QJsonObject &payload);

    void set_resp_status(const aos::InstanceRespStatus &resp_status);

    void set_msg(const QString &msg);

    void set_kernel_key(const QString &kernel_key);

    void set_kernel_path(const QString &kernel_path);

    void set_cmd(const aos::InstanceStage2InsBookCmd &cmd);

    void set_idsn(const aos::KernelInstanceSerialNumber &idsn);

    void set_kernel_mode(const quint16 &kernel_mode);

    void set_freq(double freq);

//    QJsonObject ks0jo() const;
//    void set_ks0jo(const QJsonObject &ks0jo);

private:

    QString kernel_key_;
    aos::KernelInstanceSerialNumber idsn_;
//    QJsonObject ks0jo_; // kernel initial states
    quint16 kernel_mode_ = KernelStatusModeEmpty;
    double freq_ = 1.0;
    QJsonObject payload_;
    QString kernel_path_; // save the kernel canonical filepath
    QString msg_;
    aos::InstanceStage2InsBookCmd cmd_;
    aos::InstanceRespStatus resp_status_;

};

}


#endif // INSTANCEPACKET_H
