#ifndef CognitiveIFF_H
#define CognitiveIFF_H

#include "CognitiveIFFBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveIFF
{
public:
    static CognitiveIFFBase* get(const QString& plugin_name,
                                           QObject* parent = nullptr);


};

}




#endif // CognitiveIFF_H
