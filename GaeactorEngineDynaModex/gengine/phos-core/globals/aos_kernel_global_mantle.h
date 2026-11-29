#ifndef AOS_KERNEL_GLOBAL_MANTLE_H
#define AOS_KERNEL_GLOBAL_MANTLE_H

#include <QString>
#include "aos_kernel_locations_orientations.h"
#include "aos_kernel_global_common.h"

namespace aos {

DECLARE_CONSTANT_QSTRING(MODEL_INST_DIR_NAME_REGEX , "^[a-zA-Z0-9]+\\[{n}\\]$")
DECLARE_CONSTANT_QSTRING(MODEL_INI_FILE_NAME , "model.ini")
DECLARE_CONSTANT_QSTRING(MODEL_INST_ZIP_REGEX , "^[a-zA-Z0-9]+\\.zip$")



DECLARE_CONSTANT_QSTRING(mantle_temp_general , "general")
DECLARE_CONSTANT_QSTRING(mantle_temp_note , "description")
DECLARE_CONSTANT_QSTRING(mantle_temp_context , "context")
DECLARE_CONSTANT_QSTRING(mantle_temp_model_context_instdir , "modelInstDir")


DECLARE_CONSTANT_QSTRING(mantle_instantiator_keyedurls , "keyedUrls")

}
#endif // AOS_KERNEL_GLOBAL_MANTLE_H
