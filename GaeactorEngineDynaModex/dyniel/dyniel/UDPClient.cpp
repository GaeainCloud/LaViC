#include "UDPClient.h"

UDPClient::UDPClient(QObject *parent)
    : QObject{parent},
        udpSocket{this}
{
    
}

void UDPClient::init(quint16 port)
{
    connect(&udpSocket, &QUdpSocket::readyRead, this, &UDPClient::processPendingDatagrams);
    udpSocket.bind(QHostAddress::AnyIPv4, port);
}

void UDPClient::processPendingDatagrams()
{
    while (udpSocket.hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(udpSocket.pendingDatagramSize());
        QHostAddress sender;
        quint16 senderPort;
        udpSocket.readDatagram(datagram.data(), datagram.size(), &sender, &senderPort);
        emit timerMsg(QString(datagram));
    }
}
