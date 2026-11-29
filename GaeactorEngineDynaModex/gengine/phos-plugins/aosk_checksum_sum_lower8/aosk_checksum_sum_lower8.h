
#ifndef aosk_checksum_sum_lower8_h
#define aosk_checksum_sum_lower8_h

#include <QObject>
#include <QtPlugin>
#include "PluginBase.h"
#include "CheckSumBase.h"
#include "CheckSumInterface.h"

#include "aos_kernel_global_base.h"

DECLARE_CONSTANT_QSTRING(aosk_checksum_and_lower8_type_name , "aosk_checksum_sum_lower8")
DECLARE_CONSTANT_QSTRING(aosk_checksum_and_lower8_id , "86512001-bd36-11e6-9001-94de80faa045")

class aosk_checksum_sum_lower8 :
        public aos::CheckSumBase,
        public aos::CheckSumInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "aosk_checksum_sum_lower8.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(aos::CheckSumInterface)

public:
    aosk_checksum_sum_lower8(QObject* parent = 0);
    virtual ~aosk_checksum_sum_lower8(){}

public:
    virtual CheckSumBase* create_plugin(QObject* parent);

    virtual void checksum(const int start_index,
                          const int end_index,
                          const QByteArray& frame,
                          QByteArray msgkey_optional,
                          QByteArray& crc_value) override;
    virtual void test() override;
private:
    virtual void _init_target_bytes() override;
};


#endif // aosk_checksum_sum_lower8_h
