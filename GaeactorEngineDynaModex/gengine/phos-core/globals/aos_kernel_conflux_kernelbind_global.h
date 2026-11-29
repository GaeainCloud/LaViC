#ifndef AOS_KERNEL_CONFLUX_KERNELBIND_GLOBAL_H
#define AOS_KERNEL_CONFLUX_KERNELBIND_GLOBAL_H

#include <QString>

namespace aos {

DECLARE_CONSTANT_QSTRING(cflx_kernelbinds_payloads , "kernelBindsPayloads")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_parent , "parent")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_child , "child")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_note , "note")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_kernelkey , "kernelkey")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_payloads , "payloads")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_payload , "payload")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_payload_init_cmds , "initCmds")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_option_init_cmd_note , "note")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_option_init_cmd_target , "target")
DECLARE_CONSTANT_QSTRING(cflx_kernelbind_option_init_cmd_userinputjo , "usrInputJo")


enum KernelBindEndType {

    KernelBindParent = 0,
    KernelBindChild = 1

};

}

#endif // AOS_KERNEL_CONFLUX_KERNELBIND_GLOBAL_H
