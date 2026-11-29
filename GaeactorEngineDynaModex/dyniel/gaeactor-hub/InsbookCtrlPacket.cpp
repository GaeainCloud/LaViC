#include "InsbookCtrlPacket.h"

aos::InsbookCtrlPacket::InsbookCtrlPacket(QObject *parent)
    : QObject(parent)
    , kernel_mode_(KernelStatusModeEmpty)
{

}

void aos::InsbookCtrlPacket::from_json(const QJsonObject& jo)
{
    this->cmd_ = static_cast<aos::InstanceStage2InsBookCmd>(jo[aos::IB_PCKT_CMD].toInt());
    this->idsn_ = jo[aos::IB_PCKT_IDSN].toString();
//    this->ks0jo_ = jo[aos::IB_PCKT_KS0].toObject();
    this->kernel_mode_ = static_cast<quint16>(jo[aos::IB_PCKT_KRNLMD].toInt());
    this->freq_ = jo[aos::IB_PCKT_FREQ].toDouble();
    this->kernel_key_ = jo[aos::IB_PCKT_KNL_KEY].toString();
    this->payload_ = jo[aos::IB_PCKT_PAYLOAD].toObject();
    this->msg_ = jo[aos::IB_PCKT_MSG].toString();
    this->kernel_path_ = jo[aos::IB_PCKT_PATH].toString();
    this->resp_status_ = static_cast<aos::InstanceRespStatus>(jo[aos::IB_PCKT_RESPCODE].toInt());
}

void aos::InsbookCtrlPacket::to_json(QJsonObject &jo)
{
    jo[aos::IB_PCKT_CMD] = this->cmd();
    jo[aos::IB_PCKT_IDSN] = this->idsn();
//    jo[aos::IB_PCKT_KS0] = this->ks0jo();
    jo[aos::IB_PCKT_KRNLMD] = static_cast<int>(this->kernel_mode());
    jo[aos::IB_PCKT_FREQ] = this->freq();
    jo[aos::IB_PCKT_KNL_KEY] = this->kernel_key();
    jo[aos::IB_PCKT_PAYLOAD] = this->payload();
    jo[aos::IB_PCKT_MSG] = this->msg();
    jo[aos::IB_PCKT_PATH] = this->kernel_path();
    jo[aos::IB_PCKT_RESPCODE] = this->resp_status();
}

void aos::InsbookCtrlPacket::reset()
{
    this->cmd_ = aos::ISTG2IB_CMD_UNDEFINED;
    this->idsn_ = "";
    this->kernel_mode_ = KernelStatusModeEmpty;
    this->kernel_key_.clear();
    this->payload_ = QJsonObject();
    this->msg_.clear();
    this->kernel_path_.clear();
    this->resp_status_ = aos::INS_RESP_UNDEFINED;
}

aos::InstanceStage2InsBookCmd aos::InsbookCtrlPacket::cmd() const
{
    return cmd_;
}

bool aos::InsbookCtrlPacket::is_empty()
{
    return this->kernel_key().trimmed().isEmpty();
}

aos::InstanceRespStatus aos::InsbookCtrlPacket::resp_status() const
{
    return this->resp_status_;
}

void aos::InsbookCtrlPacket::set_payload(const QJsonObject &payload)
{
    payload_ = payload;
}

void aos::InsbookCtrlPacket::set_resp_status(const aos::InstanceRespStatus &resp_status)
{
    resp_status_ = resp_status;
}

QString aos::InsbookCtrlPacket::msg() const
{
    return msg_;
}

void aos::InsbookCtrlPacket::set_msg(const QString &msg)
{
    msg_ = msg;
}

QString aos::InsbookCtrlPacket::kernel_path() const
{
    return kernel_path_;
}

void aos::InsbookCtrlPacket::set_kernel_path(const QString &canonical_name)
{
    kernel_path_ = canonical_name;
}


void aos::InsbookCtrlPacket::set_cmd(const aos::InstanceStage2InsBookCmd &cmd)
{
    cmd_ = cmd;
}

aos::KernelInstanceSerialNumber aos::InsbookCtrlPacket::idsn() const
{
    return idsn_;
}

void aos::InsbookCtrlPacket::set_idsn(const aos::KernelInstanceSerialNumber &idsn)
{
    idsn_ = idsn;
}

quint16 aos::InsbookCtrlPacket::kernel_mode() const
{
    return kernel_mode_;
}

void aos::InsbookCtrlPacket::set_kernel_mode(const quint16 &kernel_mode)
{
    kernel_mode_ = kernel_mode;
}

double aos::InsbookCtrlPacket::freq() const
{
    return freq_;
}

void aos::InsbookCtrlPacket::set_freq(double freq)
{
    freq_ = freq;
}

//QJsonObject aos::InsbookCtrlPacket::ks0jo() const
//{
//    return ks0jo_;
//}

//void aos::InsbookCtrlPacket::set_ks0jo(const QJsonObject &ks0jo)
//{
//    ks0jo_ = ks0jo;
//}

void aos::InsbookCtrlPacket::set_kernel_key(const QString &kernel_key)
{
    kernel_key_ = kernel_key;
}

QJsonObject aos::InsbookCtrlPacket::payload() const
{
    return payload_;
}

QString aos::InsbookCtrlPacket::kernel_key() const
{
    return kernel_key_;
}
