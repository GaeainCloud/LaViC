#include "VariableOperationUDP.h"
#include <QDataStream>

Q_DECLARE_METATYPE(VariableOperation::Operation)

VariableOperationUdp::VariableOperationUdp(QObject *parent)
    : QObject{parent}
{
    qRegisterMetaType<VariableOperation::Operation>();
    connect(&udpSocket, &QUdpSocket::readyRead, this, &VariableOperationUdp::processPendingDatagrams);
    udpSocket.bind(QHostAddress::AnyIPv4, 5001);
}

void VariableOperationUdp::processPendingDatagrams()
{
    while (udpSocket.hasPendingDatagrams()) {
            QByteArray datagram;
            datagram.resize(static_cast<int>(udpSocket.pendingDatagramSize()));
            udpSocket.readDatagram(datagram.data(), datagram.size());

            VariableOperation::Operation operation;
            if (deserializeOperation(datagram, operation)) {
                // Process the received Operation
                emit operationReceived(operation);
            } else {
                qDebug() << "Failed to deserialize Operation";
            }
        }
}

bool VariableOperationUdp::deserializeOperation(QByteArray& data, VariableOperation::Operation& operation) {
    QDataStream in(&data, QIODevice::ReadOnly);
    in.setVersion(QDataStream::Qt_5_12);

    // Deserialize Operation fields
    QString op;
    QString varPath;
    qint16 discriminator;
    qint32 int_value;
    float float_value;

    in >> op >> varPath >> discriminator;

    if (in.status() != QDataStream::Ok) {
        return false;
    }

    operation.op(op.toStdString());
    operation.varPath(varPath.toStdString());
    operation.value()._d(discriminator);

    // Deserialize active union member based on the discriminator
    switch (operation.value()._d()) {
        case 1:
            in >> int_value;
            operation.value().int_value(int_value);
            break;
        case 2:
            in >> float_value;
            operation.value().float_value(float_value);
            break;
        default:
            return false;
    }

    return in.status() == QDataStream::Ok;
}
