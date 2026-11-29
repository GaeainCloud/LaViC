#ifndef VARIABLEOPERATIONUDP_H
#define VARIABLEOPERATIONUDP_H

#include <QObject>
#include <QUdpSocket>
#include "VariableOperationPubSubTypes.h"

class VariableOperationUdp : public QObject
{
    Q_OBJECT
public:
    explicit VariableOperationUdp(QObject *parent = nullptr);

signals:
    void operationReceived(VariableOperation::Operation& operation);

private slots:
    void processPendingDatagrams();

private:
    QUdpSocket udpSocket;

    bool deserializeOperation(QByteArray& data, VariableOperation::Operation& operation);
};

#endif // VARIABLEOPERATIONUDP_H
