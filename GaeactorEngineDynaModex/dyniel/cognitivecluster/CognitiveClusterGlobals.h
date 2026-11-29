#ifndef COGNITIVECLUSTERGLOBALS_H
#define COGNITIVECLUSTERGLOBALS_H

#include <QByteArray>
#include <tuple>
#include <QString>

namespace cgntv {

enum CognitiveIFFResultType {
    CognitiveIFF_NONTHREAT = -1,
    CognitiveIFF_UNKNOWN = 0,
    CognitiveIFF_THREAT = 1
};

}

#endif // COGNITIVECLUSTERGLOBALS_H
