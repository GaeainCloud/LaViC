#ifndef CognitiveEMSigFeature_H
#define CognitiveEMSigFeature_H

#include "CognitiveEMSigFeatureBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveEMSigFeature
{
public:
    static CognitiveEMSigFeatureBase* get(const QString& plugin_name,
                                           QObject* parent = nullptr);


};

}




#endif // CognitiveEMSigFeature_H
