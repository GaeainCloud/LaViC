#ifndef AOS_KERNEL_PROFILOR_GLOBAL_H
#define AOS_KERNEL_PROFILOR_GLOBAL_H

#include <QString>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(profilor_local_server_socket_name , "ProfilorServer")
DECLARE_CONSTANT_QSTRING(profilor_filechecks , "fileChecks")
DECLARE_CONSTANT_QSTRING(profilor_folderchecks , "folderChecks")
DECLARE_CONSTANT_QSTRING(profilor_check_ok , "OK")
DECLARE_CONSTANT_QSTRING(profilor_check_error , "ERR")

enum ProfilorErrorType {

    ProfilorNoError = 0,
    ProfilorFileCheckError = 1,
    ProfilorFolderCheckError = 2

};

}

#endif // AOS_KERNEL_PROFILOR_GLOBAL_H
