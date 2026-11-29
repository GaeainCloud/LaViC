#ifndef CognitiveClusterFACTORY_H
#define CognitiveClusterFACTORY_H

#include <QObject>
#include "CognitiveClusterPlugins.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class CognitiveIFFBase;
class COGNITIVECLUSTER_EXPORT CognitiveClusterFactory : public QObject
{
    Q_OBJECT
public:
    explicit CognitiveClusterFactory(QObject *parent = nullptr);
    
    static CognitiveIFFBase* build_cognitive_iff_or_null(const QString& plugin_full_name);
    static CognitiveEMSigFeatureBase* build_cognitive_emsigf_or_null(const QString& plugin_full_name);

};

}



#endif // CognitiveClusterFACTORY_H
