
#ifndef aosk_checksum_tcpip_mac_fcs_h
#define aosk_checksum_tcpip_mac_fcs_h

#include <QObject>
#include <QtPlugin>
#include "PluginBase.h"
#include "CheckSumBase.h"
#include "CheckSumInterface.h"

#include "aos_kernel_global_base.h"

DECLARE_CONSTANT_QSTRING(aosk_checksum_tcpip_mac_fcs_type_name , "aosk_checksum_tcpip_mac_fcs")
DECLARE_CONSTANT_QSTRING(aosk_checksum_tcpip_mac_fcs_id , "86512001-bd36-11e6-9001-94de80faa045")

class aosk_checksum_tcpip_mac_fcs :
        public aos::CheckSumBase,
        public aos::CheckSumInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "aosk_checksum_tcpip_mac_fcs.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(aos::CheckSumInterface)

public:
    aosk_checksum_tcpip_mac_fcs(QObject* parent = 0);
    virtual ~aosk_checksum_tcpip_mac_fcs(){}

public:
    virtual CheckSumBase* create_plugin(QObject* parent);

    virtual void checksum(const int start_index,
                          const int end_index,
                          const QByteArray& frame,
                          QByteArray _optional,
                          QByteArray& crc_value);
    virtual void test();
private:
    virtual void _init_target_bytes() override;
private:

    unsigned int FCS_Reflect(unsigned int ref, unsigned char ch);
    void FCS_gen_normal_table(unsigned int *table);
    unsigned int CalcFCS(unsigned char *data, int len);

private:

    unsigned int Table2[256];
};


#endif // aosk_checksum_tcpip_mac_fcs_h
