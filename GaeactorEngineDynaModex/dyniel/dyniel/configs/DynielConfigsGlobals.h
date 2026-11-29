#ifndef DYNIELCONFIGSGLOBALS_H
#define DYNIELCONFIGSGLOBALS_H

#include <QString>

namespace dyn {

struct DynielConfigsGlobals {

    const QString k_modelName = "modelName";
    const QString k_fingerprint = "fingerprint";

    const QString k_fromModelMappings = "fromModelMappings";
    const QString k_toModelMappings = "toModelMappings";

    const QString k_mapSig = "mapSig";
    const QString k_mapTyp = "mapTyp";
    const QString k_mapIdx = "mapIdx";
};

}

#endif // DYNIELCONFIGSGLOBALS_H
