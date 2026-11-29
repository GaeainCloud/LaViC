#ifndef COMMCLUSTERFACTORY_H
#define COMMCLUSTERFACTORY_H

#include <QObject>
#include "CommClusterPlugins.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommClusterFactory : public QObject
{
    Q_OBJECT
public:
    explicit CommClusterFactory(QObject *parent = nullptr);
    
    static CommStack1DataLinkBase*      build_cmmstk1dlk_or_null(const QString& plugin_full_name);
    static CommStack2NetworkBase*       build_cmmstk2nwk_or_null(const QString& plugin_full_name);
    static CommStack3TransferBase*      build_cmmstk3tsf_or_null(const QString& plugin_full_name);
    static CommStack4ApplicationBase*   build_cmmstk4app_or_null(const QString& plugin_full_name);

};

}



#endif // COMMCLUSTERFACTORY_H
