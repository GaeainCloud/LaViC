#ifndef AOS_KERNEL_LOCAL_INTELLIGENCE_BOARD_H
#define AOS_KERNEL_LOCAL_INTELLIGENCE_BOARD_H

#include <QString>

namespace aos {

class LocalIntelligenceBoardGlobal {

public:

    const char* k_idsn_             = "idsn";
    const char* k_signature_        = "signature";
    const char* k_timestamp_        = "timestamp";
    const char* k_geojson_          = "geojson";
    const char* k_attachments_      = "attachments";
    const char* k_source_           = "source";

public:

    const char* k_idsns_ = "idsns";
    const QString k_idsn_smdsig_cursor_key_separator = "~";
    const quint64 k_cursor0_ = 0;
};

}

#endif // AOS_KERNEL_LOCAL_INTELLIGENCE_BOARD_H
