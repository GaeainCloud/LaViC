#ifndef DYNIELGLOBALS_H
#define DYNIELGLOBALS_H

#include <QHash>

namespace dyn {

enum IndexType {
    Unknown,
    Block,
    Model,
    Signal,
    State,
    RootInput,
    RootOutput
};

const QString EmptyStr = QString();
const qint32 varIndexDefault = -1;

const quint16 shortSignatureSize = 7;
const quint16 longSignatureSize = 12;


struct IndexTypeHelper {

    const QHash<QString, IndexType> name2Enum = {
        {"unknown"   , IndexType::Unknown   },
        {"block"     , IndexType::Block     },
        {"model"     , IndexType::Model     },
        {"signal"    , IndexType::Signal    },
        {"state"     , IndexType::State     },
        {"rootinput" , IndexType::RootInput },
        {"rootoutput", IndexType::RootOutput}
    };

    const QHash<IndexType, QString> enum2Name = {
        {IndexType::Unknown   , "unknown"    },
        {IndexType::Block     , "block"      },
        {IndexType::Model     , "model"      },
        {IndexType::Signal    , "signal"     },
        {IndexType::State     , "state"      },
        {IndexType::RootInput , "rootinput"  },
        {IndexType::RootOutput, "rootoutput" }
    };

    QList<IndexType> fromModelTypes() {
        return QList<IndexType>() << IndexType::Block
                                  << IndexType::Model
                                  << IndexType::Signal
                                  << IndexType::State
                                  << IndexType::RootOutput;
    }

    QList<IndexType> toModelTypes() {
        return QList<IndexType>() << IndexType::Block
                                  << IndexType::Model
                                  << IndexType::Signal
                                  << IndexType::State
                                  << IndexType::RootInput;
    }

};


}

#endif // DYNIELGLOBALS_H
