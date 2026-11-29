#ifndef AOS_KERNEL_GLOBAL_TRANSFER_SUGAR_H
#define AOS_KERNEL_GLOBAL_TRANSFER_SUGAR_H

#include <QMap>

namespace aos {

DECLARE_CONSTANT_QSTRING(transfer_sugar_user_output_param_name_separator , "#")
const     int transfer_sugar_user_output_param_default_index = -1;

enum TransferSugarUserOutputDataIndex {

    TSFSGR_UOD_INDEX_PARAM = 0,
    TSFSGR_UOD_INDEX_SUBPARAM = 1,
    TSFSGR_UOD_INDEX_BITMASK = 2,
    TSFSGR_UOD_INDEX_PARAMSGR = 3

};

};

#endif // AOS_KERNEL_GLOBAL_TRANSFER_SUGAR_H
