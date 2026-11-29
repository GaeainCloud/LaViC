
#include "DynielCore.h"

#include "DynielModelSandbox.h"
#include <iostream>
#include <QTimer>
#include <QJsonDocument>
#include <QMutexLocker>

#include "DTOs/DynielCoreDTOBase.h"
#include "DTOs/DynielCoreDTOGlobals.h"
#include "DTOs/DynielCoreHeartbeat.h"
#include "DTOs/DynielCoreInitDTO.h"
#include "DTOs/DynielCoreStartDTO.h"
#include "DTOs/DynielCoreStopDTO.h"
#include "DTOs/DynielCorePosAtt.h"
#include "DTOs/DynielCoreVarSetDTO.h"
#include "DTOs/DynielCorePositionPickDTO.h"
#include "DTOs/DynielCoreMonitorVarsDTO.h"
#include "DynielCoreGlobals.h"

DynielModelSandbox::DynielModelSandbox(QObject *parent)
    : QObject{parent}
    , server_{nullptr}
    , heartbeat_timer_{new QTimer(this)}
    , pos_att_playing_timer_(new QTimer(this))
    , dync_initialized_(false)
{
    server_ = new QWebSocketServer("Dyniel Model Sandbox", QWebSocketServer::NonSecureMode, this);

    if (!server_->listen(QHostAddress::Any, 7377))
    {
        qWarning() << "Failed to open web socket server";
        return;
    }

    connect(heartbeat_timer_, &QTimer::timeout, this, &DynielModelSandbox::slot_send_heartbeat);
    heartbeat_timer_->start(1000);

    connect(pos_att_playing_timer_, &QTimer::timeout, this, &DynielModelSandbox::slot_send_pos_att_update);
    connect(pos_att_playing_timer_, &QTimer::timeout, this, &DynielModelSandbox::slot_send_monitor_vars);
}

void DynielModelSandbox::initialize()
{
    connect(server_, &QWebSocketServer::newConnection, this, &DynielModelSandbox::onNewConnection);
    connect(server_, &QWebSocketServer::closed, this, &DynielModelSandbox::closed);

}

void DynielModelSandbox::process_new_target_position(double lon, double lat, double hgt,
                                                     QJsonArray mvja)
{
    QMap<dyne::LocalVarEnum, dyne::ModelVariable> picked_position_var_mappings;

    for (auto ij = 0, nj = mvja.size(); ij < nj; ++ij) {
        QJsonObject localpack = mvja.at(ij).toObject();
        auto localopt = static_cast<dyne::LocalVarEnum>(localpack["localopt"].toInt());
        QJsonObject localmv = localpack["localmv"].toObject();
        dyne::ModelVariable mv;
        mv.from_json(localmv);

        // update line edits
        auto key = build_variable_key(mv.dcidxtype,
                                      mv.bitype,
                                      mv.index,
                                      mv.name,
                                      mv.path);

        picked_position_var_mappings.insert(localopt, mv);

    }

    // get the dyniel core
    if (!this->dync_initialized_) {
        return;
    }

    // update the target position
    for (auto key : picked_position_var_mappings.keys()) {
        auto mv = picked_position_var_mappings.value(key);
        auto dcitype = mv.dcidxtype;

        switch(dcitype) {
        case dyne::RootInput: {
            const auto ptrInput = this->dync_->getRootInputSignalPointer(mv.index);
            const auto ptrType = this->dync_->getRootInputSignalDataType(mv.index);
            if (static_cast<BuiltInDTypeId>(ptrType) != SS_DOUBLE) {
                break;
            }
            switch(key) {
            case dyne::LocalVarLon: {
                *static_cast<double*>(ptrInput) = lon;
                break;
            }
            case dyne::LocalVarLat: {
                *static_cast<double*>(ptrInput) = lat;
                break;
            }
            case dyne::LocalVarHgt: {
                *static_cast<double*>(ptrInput) = hgt;
                break;
            }
            }
            break;
        }
        }
    }

}

void DynielModelSandbox::process_monitor_vars(QJsonArray mvja)
{

    // update current monitor variable list
    QMutexLocker locker(&monitor_var_mtx_);

    for (auto ij = 0, nj = mvja.size(); ij < nj; ++ij) {
        QJsonObject localpack = mvja.at(ij).toObject();
        dyne::ModelVariable mv;
        mv.from_json(localpack);

        // update line edits
        auto key = build_variable_key(mv.dcidxtype,
                                      mv.bitype,
                                      mv.index,
                                      mv.name,
                                      mv.path);

        monitor_var_mappings.insert(key, mv);

    }

}

void DynielModelSandbox::process_set_vars(QJsonArray mvja)
{
    // update current monitor variable list
    for (auto ij = 0, nj = mvja.size(); ij < nj; ++ij) {
        QJsonObject localpack = mvja.at(ij).toObject();
        dyne::ModelVariable mv;
        mv.from_json(localpack);

        // update value in dyniel core
        switch(mv.dcidxtype) {
        case dyne::RootInput: {
            const auto ptrInput = this->dync_->getRootInputSignalPointer(mv.index);
            const auto ptrType = this->dync_->getRootInputSignalDataType(mv.index);
            switch(ptrType) {
            case SS_DOUBLE: {
                *static_cast<double*>(ptrInput) = mv.value.toDouble();
                break;
            }
            case SS_SINGLE: {
                *static_cast<float*>(ptrInput) = mv.value.toDouble();
                break;
            }
            case SS_INT8: {
                *static_cast<int8_t*>(ptrInput) = mv.value.toInt();
                break;
            }
            case SS_UINT8: {
                *static_cast<uint8_t*>(ptrInput) = mv.value.toInt();
                break;
            }
            case SS_INT16: {
                *static_cast<int16_t*>(ptrInput) = mv.value.toInt();
                break;
            }
            case SS_UINT16: {
                *static_cast<uint16_t*>(ptrInput) = mv.value.toInt();
                break;
            }
            case SS_BOOLEAN: {
                *static_cast<bool*>(ptrInput) = mv.value.toBool();
                break;
            }
            }
            break;
        }
        case dyne::RootOutput: {
            const auto ptrOutput = this->dync_->getRootOutputSignalPointer(mv.index);
            const auto ptrType = this->dync_->getRootOutputSignalDataType(mv.index);
            switch(ptrType) {
            case SS_DOUBLE: {
                *static_cast<double*>(ptrOutput) = mv.value.toDouble();
                break;
            }
            case SS_INT32: {
                *static_cast<int32_t*>(ptrOutput) = mv.value.toInt();
                break;
            }
            }
            break;
        }
        }
    }
}

QString DynielModelSandbox::build_variable_key(dyne::DynCoreIndexType dcidxtype, BuiltInDTypeId bitype, int index, QString name, QString path)
{
    return QString("%1:%2:%3:%4:%5")
        .arg(static_cast<int>(dcidxtype))
        .arg(static_cast<int>(bitype))
        .arg(index)
        .arg(name)
        .arg(path);
}

void DynielModelSandbox::processTextMessage(QString message)
{
    // process the input message
    // convert the message to json object
    // message to json
    QJsonDocument jd = QJsonDocument::fromJson(message.toUtf8());
    QJsonObject jo = jd.object();
    auto cmdtype = static_cast<DynielCoreDTOCommandType>(jo["cmdtype"].toInt());
    switch (cmdtype) {
    case DYNCORE_DTO_CMD_INIT:
    {
        // process the init message
        DynielCoreInitDTO dto;
        dto.from_json(jo);

        {
            // keys
            this->pos_att_mappings_.clear();
            for (auto imj = 0, nmj = dto.mvja.size(); imj < nmj; ++imj) {
                auto mjo = dto.mvja.at(imj).toObject();
                auto localopt = static_cast<dyne::LocalVarEnum>(mjo["localopt"].toInt());
                auto localmv  = mjo["localmv"].toObject();
                dyne::ModelVariable mv;
                mv.from_json(localmv);
                this->pos_att_mappings_.insert(localopt, mv);
            }

        }
        // load the model
        if (dync_) {
            dync_initialized_ = false;
            delete dync_;
        }
        dync_ = new dync::DynielCore(dto.dyn_core_path.toStdString(),  dync::INIT_BY_MODEL_PATH);
        dync_->initialize();
        this->dync_initialized_ = true;
        std::cout << "Model loaded: " << dto.dyn_core_path.toStdString() << std::endl;
        break;
    }
    case DYNCORE_DTO_CMD_START: {
        this->pos_att_playing_timer_->start(100);
        break;
    }
    case DYNCORE_DTO_CMD_STOP: {
        this->pos_att_playing_timer_->stop();
        break;
    }
    case DYNCORE_DTO_CMD_PICKPOS: {
        DynielCorePositionPickDTO dto;
        dto.from_json(jo);
        this->process_new_target_position(dto.tgtlon, dto.tgtlat, dto.tgthgt, dto.mvja);
        break;
    }
    case DYNCORE_DTO_CMD_VARPLAY: {
        DynielCoreMonitorVarsDTO dto;
        dto.from_json(jo);
        this->process_monitor_vars(dto.mvja);
        break;
    }
    case DYNCORE_DTO_CMD_VARSET: {
        DynielCoreVarSetDTO dto;
        dto.from_json(jo);
        this->process_set_vars(dto.mvja);
        break;
    }
    default:
        break;
    }


}

void DynielModelSandbox::processBinaryMessage(QByteArray message)
{
}

void DynielModelSandbox::socketDisconnected()
{
    QMutexLocker locker (&clients_op_mtx_);

    QWebSocket *pClient = qobject_cast<QWebSocket *>(sender());
    std::cout << "BusinessTierServer socket disconnected:" << pClient << std::endl;
    if (pClient) {
        auto pclient_pointer_string = Utilities::pointer_to_string(pClient);
        if (this->clients_.contains(pclient_pointer_string)) {
            pClient->deleteLater();
            clients_.remove(pclient_pointer_string);
        }
    }
}

void DynielModelSandbox::onNewConnection()
{

    QWebSocket *pSocket = server_->nextPendingConnection();
    std::cout << "BusinessTierServer socket connected @" << pSocket << std::endl;
    connect(pSocket, &QWebSocket::textMessageReceived,
            this, &DynielModelSandbox::processTextMessage);
    connect(pSocket, &QWebSocket::disconnected,
            this, &DynielModelSandbox::socketDisconnected);
    auto client_address_string = Utilities::pointer_to_string(pSocket);
    if (!this->clients_.contains(client_address_string)) {
        this->clients_.insert(client_address_string, pSocket);
    }

}

void DynielModelSandbox::closed()
{
}

void DynielModelSandbox::slot_send_heartbeat()
{

    QMutexLocker locker (&clients_op_mtx_);
    for (auto it = clients_.begin(); it != clients_.end(); ++it) {
        auto pClient = it.value();
        if (pClient) {
            pClient->sendTextMessage("heartbeat");
        }
    }
}

void DynielModelSandbox::slot_send_pos_att_update()
{
    if (!this->dync_initialized_) {
        return;
    }

    this->dync_->step();
    {
        static DynielCorePosAtt pos_att;

        // update pos/att
        for (auto key : this->pos_att_mappings_.keys()) {
            auto mv = this->pos_att_mappings_.value(key);
            auto dcitype = mv.dcidxtype;

            switch(dcitype) {
            case dyne::RootOutput: {
                const auto ptrOutput = this->dync_->getRootOutputSignalPointer(mv.index);
                const auto ptrType = this->dync_->getRootOutputSignalDataType(mv.index);
                if (static_cast<BuiltInDTypeId>(ptrType) != SS_DOUBLE) {
                    break;
                }
                switch(key) {
                case dyne::LocalVarLon: {
                    pos_att.longitude = *static_cast<double*>(ptrOutput);
                    break;
                }
                case dyne::LocalVarLat: {
                    pos_att.latitude = *static_cast<double*>(ptrOutput);
                    break;
                }
                case dyne::LocalVarHgt: {
                    pos_att.height = *static_cast<double*>(ptrOutput);
                    break;
                }
                case dyne::LocalVarRll: {
                    pos_att.roll = *static_cast<double*>(ptrOutput);
                    break;
                }
                case dyne::LocalVarPch: {
                    pos_att.pitch = *static_cast<double*>(ptrOutput);
                    break;
                }
                case dyne::LocalVarAzm: {
                    pos_att.azimuth = *static_cast<double*>(ptrOutput);
                    break;
                }
                }
                break;
            }
            }
        }

        auto jo = pos_att.to_json();
        QJsonDocument jd(jo);
        auto message = jd.toJson(QJsonDocument::Compact);

        QMutexLocker locker (&clients_pos_att_mtx_);
        for (auto it = clients_.begin(); it != clients_.end(); ++it) {
            auto pClient = it.value();
            if (pClient) {
                pClient->sendTextMessage(message);
            }
        }
    }


}

void DynielModelSandbox::slot_send_monitor_vars()
{
    static DynielCoreMonitorVarsPlayDTO mplays;

    // reassamble the monitor vars
    QMutexLocker locker(&monitor_var_mtx_);

    for (auto key : this->monitor_var_mappings.keys()) {
        auto mv = this->monitor_var_mappings.value(key);
        auto dcitype = mv.dcidxtype;

        switch(dcitype) {
        case dyne::RootOutput: {
            const auto name = mv.name;
            const auto ptrOutput = this->dync_->getRootOutputSignalPointer(mv.index);
            const auto ptrType = this->dync_->getRootOutputSignalDataType(mv.index);
            switch(ptrType) {
            case SS_DOUBLE: {
                mplays.mplayvalues[name] = *static_cast<double*>(ptrOutput);
                break;
            }
            case SS_INT32: {
                mplays.mplayvalues[name] = *static_cast<int32_t*>(ptrOutput);
                break;
            }
            }
            break;
        }
        case dyne::RootInput: {
            const auto name = mv.name;
            const auto ptrInput = this->dync_->getRootInputSignalPointer(mv.index);
            const auto ptrType = this->dync_->getRootInputSignalDataType(mv.index);
            switch(ptrType) {
            case SS_DOUBLE: {
                mplays.mplayvalues[name] = *static_cast<double*>(ptrInput);
                break;
            }
            case SS_SINGLE: {
                mplays.mplayvalues[name] = *static_cast<float*>(ptrInput);
                break;
            }
            case SS_INT8: {
                mplays.mplayvalues[name] = *static_cast<int8_t*>(ptrInput);
                break;
            }
            case SS_UINT8: {
                mplays.mplayvalues[name] = *static_cast<uint8_t*>(ptrInput);
                break;
            }
            case SS_INT16: {
                mplays.mplayvalues[name] = *static_cast<int16_t*>(ptrInput);
                break;
            }
            case SS_UINT16: {
                mplays.mplayvalues[name] = *static_cast<uint16_t*>(ptrInput);
                break;
            }
            case SS_BOOLEAN: {
                mplays.mplayvalues[name] = *static_cast<bool*>(ptrInput);
                break;
            }
            }
            break;
        }
        }
    }

    auto jo = mplays.to_json();
    QJsonDocument jd(jo);
    auto message = jd.toJson(QJsonDocument::Compact);

    for (auto it = clients_.begin(); it != clients_.end(); ++it) {
        auto pClient = it.value();
        if (pClient) {
            pClient->sendTextMessage(message);
        }
    }
}
