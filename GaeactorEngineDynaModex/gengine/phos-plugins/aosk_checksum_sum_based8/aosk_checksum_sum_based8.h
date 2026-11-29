
#ifndef aosk_checksum_sum_based8_h
#define aosk_checksum_sum_based8_h

#include <QObject>
#include <QtPlugin>
#include "PluginBase.h"
#include "CheckSumBase.h"
#include "CheckSumInterface.h"

#include "aos_kernel_global_base.h"

DECLARE_CONSTANT_QSTRING(aosk_checksum_sum_based8_type_name , "aosk_checksum_sum_based8")
DECLARE_CONSTANT_QSTRING(aosk_checksum_sum_based8_id , "86512001-bd36-11e6-9001-94de80faa045")

namespace sumbased8 {
DECLARE_CONSTANT_QSTRING(sum_type , "sumType")
}

class aosk_checksum_sum_based8 :
        public aos::CheckSumBase,
        public aos::CheckSumInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "aosk_checksum_sum_based8.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(aos::CheckSumInterface)

public:
    aosk_checksum_sum_based8(QObject* parent = 0);
    virtual ~aosk_checksum_sum_based8() {
//        delete evaluator_;
    }

public:
    virtual CheckSumBase* create_plugin(QObject* parent) override;
    virtual void apply_settings(const QJsonObject settings) override;
    virtual void checksum(const int start_index,
                          const int end_index,
                          const QByteArray& frame,
                          QByteArray msgkey_optional,
                          QByteArray& crc_value) override;
    virtual void test() override;
private:
    virtual void _init_target_bytes() override;
private:

    int sum_type_;

};


#endif // aosk_checksum_sum_based8_h
