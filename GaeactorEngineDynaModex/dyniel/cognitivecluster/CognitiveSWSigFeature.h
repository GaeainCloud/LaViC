#ifndef CognitiveSWSigFeature_H
#define CognitiveSWSigFeature_H

#include "CognitiveSWSigFeatureBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveSWSigFeature
{
public:
    static CognitiveSWSigFeatureBase* get(const QString& plugin_name,
                                           QObject* parent = nullptr);


};

}




#endif // CognitiveSWSigFeature_H
