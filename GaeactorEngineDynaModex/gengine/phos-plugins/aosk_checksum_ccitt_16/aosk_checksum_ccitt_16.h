
#ifndef aosk_checksum_ccitt_16_h
#define aosk_checksum_ccitt_16_h

#include <QObject>
#include <QtPlugin>

#include "PluginBase.h"
#include "CheckSumBase.h"
#include "CheckSumInterface.h"

#include "aos_kernel_global_base.h"


DECLARE_CONSTANT_QSTRING(aosk_checksum_ccitt_16_type_name , "aosk_checksum_ccitt_16")
DECLARE_CONSTANT_QSTRING(aosk_checksum_ccitt_16_id , "86512001-bd36-11e6-9001-94de80faa045")

namespace ccitt16 {

DECLARE_CONSTANT_QSTRING(crcOption , "crcOption")
DECLARE_CONSTANT_QSTRING(crcOptions , "crcOptions")

enum CCITT16_ALGORITHM_TYPE {

    CCITT16_KERMIT = 0,
    CCITT16_XMODEM = 1

};

}

class aosk_checksum_ccitt_16 :
        public aos::CheckSumBase,
        public aos::CheckSumInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "aosk_checksum_ccitt_16.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(aos::CheckSumInterface)

public:
    aosk_checksum_ccitt_16(QObject* parent = 0);
    virtual ~aosk_checksum_ccitt_16(){}

    virtual void apply_settings(const QJsonObject settings) override;

public:
    virtual aos::CheckSumBase* create_plugin(QObject* parent);
    virtual void checksum(const int start_index,
                          const int end_index,
                          const QByteArray& frame,
                          QByteArray msgkey_optional,
                          QByteArray& crc_value);
    virtual void test();
    virtual void _init_target_bytes() override;

private:

    int crc_option_ = 0;

};


#endif // aosk_checksum_ccitt_16_h
