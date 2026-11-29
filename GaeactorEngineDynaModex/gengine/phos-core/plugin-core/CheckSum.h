#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <QObject>
#include "aos_kernel_global.h"
#include "aosk_core_export_global.h"

namespace aos {

class CheckSumBase;
class AOS_KERNEL_CORE_EXPORT CheckSum
{
public:
    static aos::CheckSumBase* get(const QString& plugin_name, QObject *parent = nullptr);
};

}

#endif // CHECKSUM_H
