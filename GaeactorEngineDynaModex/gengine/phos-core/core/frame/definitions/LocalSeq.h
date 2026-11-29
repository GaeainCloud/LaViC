#ifndef LOCALSEQ_H
#define LOCALSEQ_H

#include <QObject>

namespace aos {

class LocalSeq : public QObject
{
    Q_OBJECT
public:

    explicit LocalSeq(QObject *parent = nullptr);

    QByteArray increment(int width);

private:

    void reset();

private:

    quint8  index8_;
    quint16 index16_;
    quint32 index32_;
    quint64 index64_;
};

}



#endif // LOCALSEQ_H
