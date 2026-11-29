#ifndef UDPCLIENT_H
#define UDPCLIENT_H

#include <QObject>
#include <QUdpSocket>

class UDPClient : public QObject
{
    Q_OBJECT
public:
    explicit UDPClient(QObject *parent = nullptr);
    void init(quint16 port);

signals:
    void timerMsg(const QString& msg);

private:
    QUdpSocket udpSocket;

private slots:
    void processPendingDatagrams();

};

#endif // UDPCLIENT_H
