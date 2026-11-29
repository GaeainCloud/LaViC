#pragma execution_character_set("utf-8")
#include "phosdatadriver.h"
#include "KlusterWebSocketClient.h"
#include "gaeactor_transmit_interface.h"
#include "LocationHelper.h"
#include "transformdata_define.h"
#include "../transmittool.h"
#include "settingsconfig.h"

PhosDataDriver::PhosDataDriver(uint64_t _id, const QString& idsn, TransTool *pTransTool, QObject *parent)
    :BaseDataDriver(E_DRIVER_TYPE_PHOS, _id,idsn,QJsonObject(), parent),
    m_pTransTool(pTransTool),
    m_pKlusterWebSocketClient(nullptr)
{
}

PhosDataDriver::~PhosDataDriver()
{

}

void PhosDataDriver::eventDataDealCallback(const EVENT_KEY_TYPE &eventtitle,
                                           const tagEventItem &tagEventItm)
{

}

void PhosDataDriver::init(tagKernelInfo &kernelInfo)
{
    m_tagKernelInfo = std::move(kernelInfo);
    QString cmdurl = m_tagKernelInfo.urls.at(2).toString();
    auto portstr = cmdurl.split(":");


    QString ipstr = SettingsConfig::getInstance().gaeactor_ip();
    QString urlstr = QString("ws://"+ipstr+":"+portstr.at(portstr.length()-1));
    std::cout<<"get instance data from "<<m_tagKernelInfo.idsn.toStdString()<<" url " <<urlstr.toStdString()<<std::endl;
    m_pKlusterWebSocketClient = new KlusterWebSocketClient(QUrl(urlstr), this);

    connect(m_pKlusterWebSocketClient,
            &KlusterWebSocketClient::textMessageReceived,
            this,
            &PhosDataDriver::slot_deal_aos_data);

    connect(m_pKlusterWebSocketClient,
            &KlusterWebSocketClient::closed,
            this,&PhosDataDriver::deal_close_aos_slot);

    connect(m_pKlusterWebSocketClient,
            &KlusterWebSocketClient::connected,
            this,&PhosDataDriver::deal_connected_aos_slot);

    m_pKlusterWebSocketClient->Connect();
}

void PhosDataDriver::slot_deal_aos_data(const QString &txtmsg)
{
    KlusterWebSocketClient*  pKlusterWebSocketClient = dynamic_cast<KlusterWebSocketClient* >(sender());
    if(pKlusterWebSocketClient && pKlusterWebSocketClient == m_pKlusterWebSocketClient)
    {
        auto jo = aos::AosKernelCommon::string_to_json_object(txtmsg);
        if(jo.contains("packAlias") && jo.value("packAlias").toString() == "Aircraft_Position_Attitude")
        {
            auto states = jo.value("states").toObject();
            double aircraft_alt = (double)(states.value("aircraft_alt").toInt())/1000.0f;
            double aircraft_lat = (double)(states.value("aircraft_lat").toInt())/LON_LAT_ACCURACY;
            double aircraft_lon = (double)(states.value("aircraft_lon").toInt())/LON_LAT_ACCURACY;
            double aircraft_pitch = states.value("aircraft_pitch").toDouble();
            double aircraft_roll = states.value("aircraft_roll").toDouble();
            double aircraft_yaw = states.value("aircraft_yaw").toDouble();

            auto channelinfo = m_pTransTool->applyforShareChannel();
            size_t isize = sizeof(transdata_posatt_hexidx);
            void * usrpayload = m_pTransTool->loanTransmitBuffer(channelinfo, isize);

            if(usrpayload)
            {
                E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POSATT;
                BYTE *pDstData = reinterpret_cast<BYTE*>(usrpayload);
                memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
                memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &isize, sizeof(UINT32));
                transdata_posatt_hexidx *pData = reinterpret_cast<transdata_posatt_hexidx *>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
                memset(pData,0,isize);

                pData->PARAM_protocol_head.PARAM_source_ulid = m_id;
                PROPERTY_SET_TYPE(pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_sensor_property, AGENT_ENTITY_PROPERTY_NORMAL);
                LocationHelper::getIndexInfo(pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pos_hexidx, aircraft_lat,aircraft_lon,INDEX_MAPPING_RESOLUTION_ENTITY_POS);
                pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_latitude = aircraft_lat*LON_LAT_ACCURACY;
                pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_longitude = aircraft_lon*LON_LAT_ACCURACY;
                pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_amsl = aircraft_alt*1000;
                pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_ref = 0;
                pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_roll = aircraft_roll;
                pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pitch = aircraft_pitch;
                pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_yaw = aircraft_yaw;


#ifndef USING_GAEACTOR_EXPORT_LIB
                m_pTransTool->publish(channelinfo);
#else
                m_pTransTool->transmitData(channelTransmitDataType, usrpayload, isize);
#endif
            }

        }
    }
}

void PhosDataDriver::deal_close_aos_slot()
{
    KlusterWebSocketClient*  pKlusterWebSocketClient = dynamic_cast<KlusterWebSocketClient* >(sender());
    if(pKlusterWebSocketClient && pKlusterWebSocketClient == m_pKlusterWebSocketClient)
    {
        pKlusterWebSocketClient->deleteLater();
        emit removeSig(m_driver_type);
    }
}

void PhosDataDriver::deal_connected_aos_slot()
{

}

KlusterWebSocketClient *PhosDataDriver::pKlusterWebSocketClient() const
{
    return m_pKlusterWebSocketClient;
}

QString PhosDataDriver::idsn() const
{
    return m_tagKernelInfo.idsn;
}
