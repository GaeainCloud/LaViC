#ifndef CHECKSUM_INTERFACE_H
#define CHECKSUM_INTERFACE_H

#include "CheckSumBase.h"
#include "aosk_core_export_global.h"

namespace aos {

class AOS_KERNEL_CORE_EXPORT CheckSumInterface {
public:
    virtual aos::CheckSumBase* create_plugin(QObject* parent) = 0;
    virtual ~CheckSumInterface(){}
};
}

Q_DECLARE_INTERFACE(aos::CheckSumInterface, "aos.checksum.interface")

#endif // CHECKSUM_INTERFACE_H
