#include "GaeaComm.h"
#include <QSettings>

#ifdef USE_FASTRTPS_DDS
#include <fastdds/dds/domain/DomainParticipant.hpp>
#endif
#include "AgentContacts.h"
#include "../commcluster/CommStackGlobals.h"

#include "easy/profiler.h"

#include "./proto/protoc/CommStackFrameElement.pb.h"
#include "settingsconfig.h"
#include <QCoreApplication>
//#include "comm_cluster_service_manager_interface.h"
namespace gaeacomm
{
GaeaComm &GaeaComm::getInstance()
{
    // use Myers singleton pattern
    static GaeaComm instance;

    return instance;
}

bool GaeaComm::isCommRoutingViable(const QString &agentId1, const QString &agentId2)
{
    auto& agntcs = AgentContacts::getInstance();
    auto isInContact = agntcs.inContact(agentId1, agentId2);

    if (this->use_ideal_routing_) {
        return isInContact;
    } else if (this->use_comm_cluster_switch_) {
        return true;
    } else {
        // use the elaborated comm sensing media update status
        return false;
    }
}

#ifdef USE_FASTRTPS_DDS

void GaeaComm::initializeDDS()
{
    participant = DomainParticipantFactory::get_instance()->create_participant(0, PARTICIPANT_QOS_DEFAULT);
    publisher = participant->create_publisher(PUBLISHER_QOS_DEFAULT, nullptr);
    subscriber = participant->create_subscriber(SUBSCRIBER_QOS_DEFAULT, nullptr);
    commString.register_type(participant);
    commDouble.register_type(participant);
    commStringTopic = participant->create_topic("CommStringTopic", commString.get_type_name(), TOPIC_QOS_DEFAULT);
    commDoubleTopic = participant->create_topic("CommDoubleTopic", commDouble.get_type_name(), TOPIC_QOS_DEFAULT);
    commStringWriter = publisher->create_datawriter(commStringTopic, DATAWRITER_QOS_DEFAULT, nullptr);
    commDoubleWriter = publisher->create_datawriter(commDoubleTopic, DATAWRITER_QOS_DEFAULT, nullptr);
    commStringReader = subscriber->create_datareader(commStringTopic, DATAREADER_QOS_DEFAULT, &listener);
    commDoubleReader = subscriber->create_datareader(commDoubleTopic, DATAREADER_QOS_DEFAULT, &listener);
}

void GaeaComm::endDDS()
{
    participant->delete_contained_entities();
    DomainParticipantFactory::get_instance()->delete_participant(participant);
}

void GaeaComm::publish(CommType::CommString& commString)
{
    commStringWriter->write(&commString);
}

void GaeaComm::publish(CommType::CommDouble& commDouble)
{
    commDoubleWriter->write(&commDouble);
}

#endif


void GaeaComm::set_comm_sent_string_params_callback(COMM_SENT_STRING_PARAMS_CALLBACK _comm_sent_string_params_callback)
{
    m_comm_sent_string_params_callback = std::move(_comm_sent_string_params_callback);
}

void GaeaComm::set_comm_sent_double_params_callback(COMM_SENT_DOUBLE_PARAMS_CALLBACK _comm_sent_double_params_callback)
{
    m_comm_sent_double_params_callback = std::move(_comm_sent_double_params_callback);

}

void GaeaComm::set_comm_sent_position_params_callback(COMM_SENT_POSITION_PARAMS_CALLBACK _comm_sent_position_params_callback)
{
    m_comm_sent_position_params_callback = std::move(_comm_sent_position_params_callback);

}

void GaeaComm::set_comm_sent_location_params_callback(COMM_SENT_LOCATION_PARAMS_CALLBACK _comm_sent_location_params_callback)
{
    m_comm_sent_location_params_callback = std::move(_comm_sent_location_params_callback);

}

void GaeaComm::set_comm_stack_sent_frame_params_callback(COMM_STACK_SENT_FRAME_PARAMS_CALLBACK _comm_stack_sent_frame_params_callback)
{
    m_comm_stack_sent_frame_params_callback = std::move(_comm_stack_sent_frame_params_callback);
}

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
void GaeaComm::set_comm_stack_sent_frame_callback(COMM_STACK_SENT_FRAME_CALLBACK _comm_stack_frame_callbak)
{
    m_comm_stack_frame_callbak = std::move(_comm_stack_frame_callbak);
}
#endif

ConnectionGraph &GaeaComm::conn_graph()
{
    return conn_graph_;
}

ConnectionChannels &GaeaComm::conn_channel()
{
    return conn_channel_;
}


void GaeaComm::commSend(const QString& agentIdSnd,
                        const QString& agentIdRcv,
                        const QString& topic,
                        const QString& subtopic,
                        const QString& params)
{
#ifdef USE_FASTRTPS_DDS
    // send message to agent using dds
    CommType::CommString data;
    data.agentIdSnd(agentIdSnd.toStdString());
    data.agentIdRcv(agentIdRcv.toStdString());
    data.topic(topic.toStdString());
    data.subtopic(subtopic.toStdString());
    data.message(params.toStdString());
    publish(data);
#else
    if(m_comm_sent_string_params_callback)
    {
        m_comm_sent_string_params_callback(agentIdSnd,
                                           agentIdRcv,
                                           topic,
                                           subtopic,
                                           params);
    }
#endif
}

void GaeaComm::commSend(const QString& agentIdSnd,
                        const QString& agentIdRcv,
                        const QString& topic,
                        const QString& subtopic,
                        const double params)
{
#ifdef USE_FASTRTPS_DDS
    // send message to agent using dds
    CommType::CommDouble data;
    data.agentIdSnd(agentIdSnd.toStdString());
    data.agentIdRcv(agentIdRcv.toStdString());
    data.topic(topic.toStdString());
    data.subtopic(subtopic.toStdString());
    data.message(params);
    publish(data);
#else

    if(m_comm_sent_double_params_callback)
    {
        m_comm_sent_double_params_callback(agentIdSnd,
                                           agentIdRcv,
                                           topic,
                                           subtopic,
                                           params);
    }
#endif
}

void GaeaComm::commSendPosition(const QString &agentIdSnd,
                                const QString &agentIdRcv,
                                const QString &topic,
                                const QString &subtopic,
                                const double x,
                                const double y,
                                const double z,
                                const double &sim_timestamp)
{
#ifdef USE_FASTRTPS_DDS



#else
    if(m_comm_sent_position_params_callback)
    {
        m_comm_sent_position_params_callback(agentIdSnd,
                                             agentIdRcv,
                                             topic,
                                             subtopic,
                                             x,
                                             y,
                                             z,
                                             sim_timestamp);
    }
#endif
}

void GaeaComm::commSendLocation(const QString &agentIdSnd,
                                const QString &agentIdRcv,
                                const QString &topic,
                                const QString &subtopic,
                                const double& lon,
                                const double& lat,
                                const double& hgt,
                                const int& ref,
                                const double& sim_timestamp)
{
#ifdef USE_FASTRTPS_DDS



#else
    if(m_comm_sent_location_params_callback)
    {
        m_comm_sent_location_params_callback(agentIdSnd,
                                             agentIdRcv,
                                             topic,
                                             subtopic,
                                             lon,
                                             lat,
                                             hgt,
                                             ref,
                                             sim_timestamp);
    }
#endif
}


void GaeaComm::bytearray2intbits(const QByteArray &ba, std::vector<int> &intbits)
{
    // 1 byte = 8 bits
    // each bit use an integer to represent

    intbits.resize(ba.size() * 8);
    for (int i = 0; i < ba.size(); i++)
    {
        for (int j = 0; j < 8; j++)
        {
            intbits[i * 8 + j] = (ba[i] >> j) & 0x01;
        }
    }

}

void GaeaComm::intbits2bytearray(const std::vector<int> &intbits, QByteArray &ba)
{
    // recover the byte array from the integer bits
    // 1 byte = 8 bits
    // each bit use an integer to represent

    ba.resize(intbits.size() / 8);
    for (int i = 0; i < ba.size(); i++)
    {
        ba[i] = 0;
        for (int j = 0; j < 8; j++)
        {
            ba[i] = ba[i] | (intbits[i * 8 + j] << j);
        }
    }
}

void GaeaComm::commStackSend(const QString &agentIdSnd,
                             const QString &agentIdRcv,
                             const QString &cmmstkUsage,
                             const QString &engineKeyedName,
                             const QString &frameHexTxt)
{

    EASY_FUNCTION(profiler::colors::SkyBlue)
//    std::cout<<"+++ send "<<frameHexTxt.toStdString()<<std::endl;
    //to do 20240415 ???
    ::msg::CommStackFrameElement::msg_CommStackFrameElement *pnewmsg = nullptr;
    try {
        pnewmsg = new ::msg::CommStackFrameElement::msg_CommStackFrameElement();
    } catch (...) {
        if(pnewmsg)
        {
            delete pnewmsg;
        }
        return;
    }
    if(nullptr == pnewmsg)
    {
        return;
    }

    pnewmsg->set_engine_keyed_name(engineKeyedName.toStdString());
    pnewmsg->set_fromagentid(agentIdSnd.toULongLong());
    pnewmsg->set_fromusage(cmmstkUsage.toStdString());
    pnewmsg->set_framehextxt(frameHexTxt.toStdString());

    pnewmsg->set_ber(0.0);
    pnewmsg->set_fer(0.0);
    pnewmsg->set_snr(0.0);
    pnewmsg->set_sinr(0.0);
    pnewmsg->set_frame_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
//    pnewmsg->set_frame_pack_index(m_frame_index++);

    QByteArray hexEncoded = frameHexTxt.toLocal8Bit();

    QByteArray by = QByteArray::fromHex(hexEncoded);

    for (int i = 0; i < by.size(); i++)
    {
        for (int j = 0; j < 8; j++)
        {
            pnewmsg->add_ref_bits((by[i] >> j) & 0x01);
        }
    }

    ::msg::CommStackFrameElement::msg_toAgentId_toUsages targetinfo;
    targetinfo.set_toagentid(agentIdRcv.toULongLong());
    targetinfo.set_tousages(cmmstkUsage.toStdString());
    std::list<::msg::CommStackFrameElement::msg_toAgentId_toUsages> toagentid_tousages;
    toagentid_tousages.push_back(targetinfo);
    for (const ::msg::CommStackFrameElement::msg_toAgentId_toUsages& custom_struct : toagentid_tousages) {
        *(pnewmsg->add_toagentid_tousages()) = custom_struct;
    }

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array  msg;
    *msg.add_commstackframeelements() = *pnewmsg;
    delete pnewmsg;
    if(msg.commstackframeelements_size() > 0)
    {
        if(m_comm_stack_frame_callbak)
        {
            m_comm_stack_frame_callbak(&msg);
        }
    }
#else

#if 1
    {
        COMM_STACK_FRAME_KEY _COMM_STACK_FRAME_KEY{agentIdSnd.toULongLong(),agentIdRcv.toULongLong(), cmmstkUsage, engineKeyedName};
#ifdef USING_COMM_STACK_QUEUE
        m_msg_CommStackFrameElement_array.push_back(std::move(msg));
#else
        QWriteLocker locker(&m_msg_CommStackFrameElement_array_mutex);
        auto itor = m_msg_CommStackFrameElement_array.find(_COMM_STACK_FRAME_KEY);
        if(itor != m_msg_CommStackFrameElement_array.end())
        {
            ::msg::CommStackFrameElement::msg_CommStackFrameElement *poldmsg = std::get<0>(itor->second);
            if(poldmsg)
            {
                delete poldmsg;
                std::get<0>(itor->second) = nullptr;
            }
            std::get<0>(itor->second) = std::move(pnewmsg);
            std::get<1>(itor->second) = true;
        }
        else
        {
            m_msg_CommStackFrameElement_array.insert(std::make_pair(std::move(_COMM_STACK_FRAME_KEY), std::make_tuple(std::move(pnewmsg), true)));
        }
#endif
    }

#else
    ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array  msg;
    *msg.add_commstackframeelements() = *pnewmsg;
    delete pnewmsg;
    if(msg.commstackframeelements_size() > 0)
    {
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_comm_stack_send_to_commclusterservice, msg);
    }
#endif
#endif
}

void GaeaComm::commStackSendSnr(const QString &agentIdSnd,
                                const QString &agentIdRcv,
                                const QString &cmmstkUsage,
                                const QString &engineKeyedName,
                                const QString &frameHexTxt,
                                const float &snr,
                                const float &sinr)
{    
    EASY_FUNCTION(profiler::colors::SkyBlue)
//    std::cout<<"+++  snr "<<snr<<" sinr "<<sinr<<" send "<<frameHexTxt.toStdString()<<std::endl;
    ::msg::CommStackFrameElement::msg_CommStackFrameElement *pnewmsg = nullptr;
    try {
        pnewmsg = new ::msg::CommStackFrameElement::msg_CommStackFrameElement();
    } catch (...) {
        if(pnewmsg)
        {
            delete pnewmsg;
        }
        return;
    }
    if(nullptr == pnewmsg)
    {
        return;
    }

    pnewmsg->set_engine_keyed_name(engineKeyedName.toStdString());
    pnewmsg->set_fromagentid(agentIdSnd.toULongLong());
    pnewmsg->set_fromusage(cmmstkUsage.toStdString());

    pnewmsg->set_snr(snr);
    pnewmsg->set_sinr(sinr);

    pnewmsg->set_ber(0.0);
    pnewmsg->set_fer(0.0);
    pnewmsg->set_frame_timestamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
    pnewmsg->set_frame_pack_index(m_frame_index++);
    QByteArray hexEncoded = frameHexTxt.toLocal8Bit();

    QByteArray by = QByteArray::fromHex(hexEncoded);

    for (int i = 0; i < by.size(); i++)
    {
        for (int j = 0; j < 8; j++)
        {
            pnewmsg->add_ref_bits((by[i] >> j) & 0x01);
            pnewmsg->add_ref_symbols(0.0);
        }
    }

    ::msg::CommStackFrameElement::msg_toAgentId_toUsages targetinfo;
    targetinfo.set_toagentid(agentIdRcv.toULongLong());
    targetinfo.set_tousages(cmmstkUsage.toStdString());
    std::list<::msg::CommStackFrameElement::msg_toAgentId_toUsages> toagentid_tousages;
    toagentid_tousages.push_back(targetinfo);
    for (const ::msg::CommStackFrameElement::msg_toAgentId_toUsages& custom_struct : toagentid_tousages) {
        *(pnewmsg->add_toagentid_tousages()) = custom_struct;
    }

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array  msg;
    *msg.add_commstackframeelements() = *pnewmsg;
    delete pnewmsg;
    if(msg.commstackframeelements_size() > 0)
    {
        if(m_comm_stack_frame_callbak)
        {
            m_comm_stack_frame_callbak(&msg);
        }
    }
#else
#if 1
    {
        COMM_STACK_FRAME_KEY _COMM_STACK_FRAME_KEY{agentIdSnd.toULongLong(),agentIdRcv.toULongLong(), cmmstkUsage, engineKeyedName};
#ifdef USING_COMM_STACK_QUEUE
        m_msg_CommStackFrameElement_array.push_back(std::move(msg));
#else
        QWriteLocker locker(&m_msg_CommStackFrameElement_array_mutex);
        auto itor = m_msg_CommStackFrameElement_array.find(_COMM_STACK_FRAME_KEY);
        if(itor != m_msg_CommStackFrameElement_array.end())
        {
            ::msg::CommStackFrameElement::msg_CommStackFrameElement *poldmsg = std::get<0>(itor->second);
            if(poldmsg)
            {
                delete poldmsg;
                std::get<0>(itor->second) = nullptr;
            }

            std::get<0>(itor->second) = std::move(pnewmsg);
            std::get<1>(itor->second) = true;
        }
        else
        {
            m_msg_CommStackFrameElement_array.insert(std::make_pair(std::move(_COMM_STACK_FRAME_KEY), std::make_tuple(std::move(pnewmsg), true)));
        }
#endif
    }
#else
    ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array  msg;
    *msg.add_commstackframeelements() = *pnewmsg;
    delete pnewmsg;
    if(msg.commstackframeelements_size() > 0)
    {
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_comm_stack_send_to_commclusterservice, msg);
    }
#endif
#endif
}

void GaeaComm::commStackRecive(const QString &agentIdSnd,
                               const QString &agentIdRcv,
                               const QString &cmmstkUsage,
                               const QString &engineKeyedName,
                               const QString &frameHexTxt,
                               const float &ber,
                               const float &fer,
                               const uint64_t& i_frame_timestamp)
{
#ifdef USE_FASTRTPS_DDS



#else
    if(m_comm_stack_sent_frame_params_callback)
    {
        m_comm_stack_sent_frame_params_callback(agentIdSnd,
                                                agentIdRcv,
                                                cmmstkUsage,
                                                engineKeyedName,
                                                frameHexTxt,
                                                i_frame_timestamp,
                                                ber,
                                                fer);
    }
#endif
}

void GaeaComm::deal_receive_protobuf_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata)
{
    //to do 20240415 ???
    ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pmsg_CommStackFrameElement_Array = const_cast<msg::CommStackFrameElement::msg_CommStackFrameElement_Array *>(pdata);
    if(pmsg_CommStackFrameElement_Array)
    {
        for(int j = 0; j < pmsg_CommStackFrameElement_Array->commstackframeelements_size(); j++)
        {
            ::msg::CommStackFrameElement::msg_CommStackFrameElement *pmsg_CommStackFrameElement = pmsg_CommStackFrameElement_Array->mutable_commstackframeelements(j);
            deal_receive_protobuf_data_ex_callback(channelinfo, pmsg_CommStackFrameElement);
        }
    }
}

void GaeaComm::deal_receive_protobuf_data_ex_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement *pdata)
{
    ::msg::CommStackFrameElement::msg_CommStackFrameElement *pmsg_CommStackFrameElement = const_cast<msg::CommStackFrameElement::msg_CommStackFrameElement *>(pdata);
    if(pmsg_CommStackFrameElement)
    {

        //            std::cout<<"recv comm stack recv "<<pmsg_CommStackFrameElement->fromagentid() <<" "<< pmsg_CommStackFrameElement->fromusage()<<" "<<pmsg_CommStackFrameElement->engine_keyed_name()<<std::endl;

        for(int i = 0; i < pmsg_CommStackFrameElement->toagentid_tousages_size(); i++)
        {
            //std::cout<<"+++"<<pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->toagentid() <<" "<< pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages()<<std::endl;

            ///////////////////////////////////////////////////////////////////////////////////////
            QByteArray ba;
            ba.resize(pmsg_CommStackFrameElement->ref_bits_size() / 8);
            for (int i = 0; i < ba.size(); i++)
            {
                ba[i] = 0;
                for (int j = 0; j < 8; j++)
                {
                    ba[i] = ba[i] | (pmsg_CommStackFrameElement->ref_bits().Get(i * 8 + j) << j);
                }
            }
            QString cmmstkUsage = QString::fromStdString(pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages());
            QString engineKeyedName = QString::fromStdString(pmsg_CommStackFrameElement->engine_keyed_name());

            QString frameHexTxt = ba.toHex();
            //                if(ba.isEmpty())
            {
                if(cmmstkUsage == "Iff_request" || cmmstkUsage == "Iff_response")
                {
                    frameHexTxt = QString::fromStdString(pmsg_CommStackFrameElement->framehextxt());
                }
            }
            ///////////////////////////////////////////////////////////////////////////////////////

            uint64_t i_frame_timestamp = pmsg_CommStackFrameElement->frame_timestamp();
//            std::cout<<pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages()<<" commstackframe cost ------------- "<< pmsg_CommStackFrameElement->frame_pack_index() <<" ---------------"<<(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - i_frame_timestamp)<<" ms\n";
            float ber = pmsg_CommStackFrameElement->ber();
            float fer = pmsg_CommStackFrameElement->fer();
            commStackRecive(QString::number(pmsg_CommStackFrameElement->fromagentid()),
                            QString::number(pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->toagentid()),
                            QString::fromStdString(pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages()),
                            QString::fromStdString(pmsg_CommStackFrameElement->engine_keyed_name()),
                            frameHexTxt,
                            ber,
                            fer,
                            i_frame_timestamp);
        }
    }
}

GaeaComm::GaeaComm()
    :m_comm_sent_string_params_callback(nullptr),
     m_comm_sent_double_params_callback(nullptr),
     m_comm_sent_position_params_callback(nullptr),
     m_comm_sent_location_params_callback(nullptr),
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
     m_comm_stack_frame_callbak(nullptr),
#endif
     m_frame_index(0)
{

    QString appname = QCoreApplication::applicationName();
    if(appname == "gaeactor-hub")
    {
        m_bEnable_ecal_trans = true;
    }
    else
    {
        m_bEnable_ecal_trans = false;
    }

    if(m_bEnable_ecal_trans)
    {
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
        m_publish_channel_comm_stack_send_to_commclusterservice = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array> (SettingsConfig::getInstance().getTopicChannelFormat(GAEACTOR_HUB_TO_COMMCLUSTERSVICE_TOPIC).c_str());
        m_subscribe_channel_comm_stack_recv_from_commclusterservice = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(SettingsConfig::getInstance().getTopicChannelFormat(COMMCLUSTERSVICE_TO_GAEACTOR_HUB_TOPIC).c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(m_subscribe_channel_comm_stack_recv_from_commclusterservice,std::bind(&GaeaComm::deal_receive_protobuf_data_callback,this,std::placeholders::_1,std::placeholders::_2));
#endif
    }

    // get settings from lavic.ini file
    QSettings settings("lavic.ini", QSettings::IniFormat);

    // get the status of reading the source of routing table
    this->use_ideal_routing_ = settings.value("use_ideal_routing", true).toBool();

    // get the status of reading the source of comm cluster switch
    this->use_comm_cluster_switch_ = settings.value("use_comm_cluster_switch", true).toBool();

    // initialize the singleton with atomic operation
    this->initialized_ = true;
}

void GaeaComm::publish_data()
{
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    if(m_bEnable_ecal_trans)
    {
        ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array  msg;
        {
            QWriteLocker locker(&m_msg_CommStackFrameElement_array_mutex);
            auto itor = m_msg_CommStackFrameElement_array.begin();
            while(itor != m_msg_CommStackFrameElement_array.end())
            {
#ifdef USING_COMM_STACK_QUEUE
                *msg.add_commstackframeelements() = *itor;
#else
                if(std::get<1>(itor->second))
                {
                    ::msg::CommStackFrameElement::msg_CommStackFrameElement *pmsg = std::get<0>(itor->second);
                    if(pmsg)
                    {
                        *msg.add_commstackframeelements() = *pmsg;
                        delete pmsg;
                        std::get<0>(itor->second) = nullptr;
                    }
                    std::get<1>(itor->second) = false;
                }
#endif
                itor++;
            }
#ifdef USING_COMM_STACK_QUEUE
            m_msg_CommStackFrameElement_array.clear();
#endif
        }
        if(msg.commstackframeelements_size() > 0)
        {
            gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_publish_channel_comm_stack_send_to_commclusterservice, msg);
        }
    }
#endif
}

GaeaComm::~GaeaComm()
{
    if(m_bEnable_ecal_trans)
    {
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_comm_stack_send_to_commclusterservice);
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_comm_stack_recv_from_commclusterservice);
#endif
    }
}



}
