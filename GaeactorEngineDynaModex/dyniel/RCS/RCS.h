#ifndef RCS_H
#define RCS_H

#include "RCSBase.h"
#include "RCS_export_globals.h"

namespace rcsmdl {

class RCS_EXPORT RCS
{
public:
    static RCSBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // RCS_H
