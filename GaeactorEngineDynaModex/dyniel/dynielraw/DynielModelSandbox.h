#ifndef DYNIELMODELSANDBOX_H
#define DYNIELMODELSANDBOX_H


#include <QObject>
#include <QWebSocketServer>
#include <QWebSocket>
#include <QMutex>
#include <QTimer>
#include "Utilities.h"
#include "DynielCoreGlobals.h"
#include <QMutex>

// DynielModelSandbox is a class that is used to host the model service
// it is a websocket server that listens for incoming connections

namespace dync {
class DynielCore;
}

class DynielModelSandbox : public QObject
{
    Q_OBJECT
public:
    explicit DynielModelSandbox(QObject *parent = nullptr);

    void initialize();

private:

    void process_new_target_position(double lon,
                                     double lat,
                                     double hgt,
                                     QJsonArray mvja);

    void process_monitor_vars(QJsonArray mvja);
    void process_set_vars(QJsonArray mvja);

    // use this function to build a key for the variable
    // combine the values to a string and separate them with a delimiter :
    QString build_variable_key(dyne::DynCoreIndexType dcidxtype,
                               BuiltInDTypeId bitype,
                               int index,
                               QString name,
                               QString path);

private slots:

    void onNewConnection();

    void processTextMessage(QString message);

    void processBinaryMessage(QByteArray message);

    void socketDisconnected();

    void closed();

    void slot_send_heartbeat();
    void slot_send_pos_att_update();
    void slot_send_monitor_vars();

private:

    QWebSocketServer *server_;
    QMutex clients_pos_att_mtx_;
    QMutex clients_op_mtx_;
    // client poiont address string
    QMap<QString, QWebSocket*> clients_;

    // use a timer feedback the heartbeat
    QTimer *heartbeat_timer_;
    QTimer *pos_att_playing_timer_;

    dync::DynielCore* dync_ = nullptr;
    std::atomic_bool dync_initialized_ = false;

    QMap<dyne::LocalVarEnum, dyne::ModelVariable> pos_att_mappings_;

private:

    QMutex monitor_var_mtx_;
    QMap<QString, dyne::ModelVariable> monitor_var_mappings;



};

#endif // DYNIELMODELSANDBOX_H
