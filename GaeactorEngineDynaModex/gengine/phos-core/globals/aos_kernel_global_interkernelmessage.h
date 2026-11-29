#ifndef AOS_KERNEL_GLOBAL_INTERKERNELMESSAGE_H
#define AOS_KERNEL_GLOBAL_INTERKERNELMESSAGE_H

#include <QString>

namespace aos {

enum INTER_KERNEL_MESSAGE_TYPE {

    INTR_KRNL_MSG_TIME_EVENT = 0, // time event
    INTR_KRNL_MSG_DIST_EVENT = 1  // distancing event

};

enum INTER_KERNEL_MESSAGE_COUNTERPART_TYPE {

    INTR_KRNL_MSG_CNTRPRT_OTHER_KERNEL = 0,  // interact with other kernel
    INTR_KRNL_MSG_CNTRPRT_NO_FLY_ZONE  = 1,  // interact with no fly zone
    INTR_KRNL_MSG_CNTRPRT_ELECTRIC_FENCE = 2  // interact with electric fence
};

}

#endif // AOS_KERNEL_GLOBAL_INTERKERNELMESSAGE_H
