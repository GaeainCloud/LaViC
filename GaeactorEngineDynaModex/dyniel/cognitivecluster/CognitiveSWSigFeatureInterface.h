#ifndef CognitiveSWSigFeatureINTERFACE_H
#define CognitiveSWSigFeatureINTERFACE_H

#include "CognitiveSWSigFeatureBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveSWSigFeatureInterface {

public:
    
    virtual cgntv::CognitiveSWSigFeatureBase* create_plugin(QObject* parent) = 0;
    virtual ~CognitiveSWSigFeatureInterface() {}

};

}

Q_DECLARE_INTERFACE(cgntv::CognitiveSWSigFeatureInterface, "cgntv.cognitiveswsigfeature.interface")

#endif // CognitiveSWSigFeatureINTERFACE_H
