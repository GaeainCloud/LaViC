#ifndef AOS_FRAMA_PREVIEW_GLOBAL_H
#define AOS_FRAMA_PREVIEW_GLOBAL_H

#include <QString>
#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

enum FramaPreviewStatus {

    FramaPreviewStructure = 0,
    FramaPreviewParameters,
    FramaPreviewEnums,
    FramaPreviewSugars,
    FramaPreviewChecksums

};

struct FramaPreviewStatusHelper : public QMap<FramaPreviewStatus, QString>
{
    FramaPreviewStatusHelper() {
        operator [](FramaPreviewStructure) = "Structure View";
        operator [](FramaPreviewParameters) = "Parameters View";
        operator [](FramaPreviewEnums) = "Enums View";
        operator [](FramaPreviewSugars) = "Parameter Sugars View";
        operator [](FramaPreviewChecksums) = "Checksums View";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(FramaPreviewStatusHelper , frama_preview_status_helper)

enum FramaItemElementType {

    FramaItemStructureHead          =      1,
    FramaItemStructureMsgkey        =      2,
    FramaItemStructurePayload       =      4,
    FramaItemStructureTail          =      8,
    FramaItemElementParam           =     16,
    FramaItemElementEnum            =     32,
    FramaItemElementSugar           =     64,
    FramaItemElementChecksum        =    128

};



DECLARE_CONSTANT_QSTRING(color_head , "#00FEFE")
DECLARE_CONSTANT_QSTRING(color_msgkey , "#FF0000")
DECLARE_CONSTANT_QSTRING(color_payload , "#FFFFFF")
DECLARE_CONSTANT_QSTRING(color_tail , "#BDD7EE")

DECLARE_CONSTANT_QSTRING(color_param , "#FFFF00")
DECLARE_CONSTANT_QSTRING(color_enum , "#A8D08D")
DECLARE_CONSTANT_QSTRING(color_sugar , "#EBAF4C")
DECLARE_CONSTANT_QSTRING(color_checksum , color_tail)

}

#endif // AOS_FRAMA_PREVIEW_GLOBAL_H
