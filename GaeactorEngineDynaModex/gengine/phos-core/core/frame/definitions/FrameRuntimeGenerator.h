#ifndef FRAMERUNTIMEGENERATOR_H
#define FRAMERUNTIMEGENERATOR_H

#include "FrameEngineCore.h"

namespace aos {

class FrameRuntimeGenerator : public QObject
{
    Q_OBJECT
public:

    explicit FrameRuntimeGenerator(QObject *parent = nullptr);

    virtual void init(QByteArray srgmsgkey, QByteArray tgtmsgkey) = 0;
    virtual QByteArrayList generate(QJsonObject context) = 0;



private:

    aos::FrameEngineCore* engine_;
};

}


#endif // FRAMERUNTIMEGENERATOR_H
