#ifndef CognitiveIFFINTERFACE_H
#define CognitiveIFFINTERFACE_H

#include "CognitiveIFFBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveIFFInterface {

public:
    
    virtual cgntv::CognitiveIFFBase* create_plugin(QObject* parent) = 0;
    virtual ~CognitiveIFFInterface() {}

};

}

Q_DECLARE_INTERFACE(cgntv::CognitiveIFFInterface, "cgntv.cognitiveiff.interface")

#endif // CognitiveIFFINTERFACE_H
