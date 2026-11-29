#ifndef CognitiveEMSigFeatureINTERFACE_H
#define CognitiveEMSigFeatureINTERFACE_H

#include "CognitiveEMSigFeatureBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveEMSigFeatureInterface {

public:
    
    virtual cgntv::CognitiveEMSigFeatureBase* create_plugin(QObject* parent) = 0;
    virtual ~CognitiveEMSigFeatureInterface() {}

};

}

Q_DECLARE_INTERFACE(cgntv::CognitiveEMSigFeatureInterface, "cgntv.cognitiveemsigfeature.interface")

#endif // CognitiveEMSigFeatureINTERFACE_H
