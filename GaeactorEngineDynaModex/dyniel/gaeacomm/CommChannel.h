#ifndef COMMCHANNEL_H
#define COMMCHANNEL_H

#include <QObject>
#include "gaeactor_comm_interface.h"

class CommChannelBase
{
public:
    CommChannelBase(){};
    virtual ~CommChannelBase(){};
protected:
    COMM_CHANNEL_INFO m_channel;
};

template <typename T>
class CommChannelStructPublish : public CommChannelBase
{
public:
    CommChannelStructPublish(const char* topicname)
    {
        initialize(topicname, typeid(T).name());
    };

    ~CommChannelStructPublish()
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_channel);
    };

    void sendStructData(const T &data)
    {
        gaeactorcomm::GaeactorComm::getInstance().sendStructData(m_channel, data);
    };

private:
    void initialize(const char* topicname,const char* structTypeName)
    {
        m_channel = gaeactorcomm::GaeactorComm::getInstance().allocStructPublishTopicChannel<T>(topicname, structTypeName);
        std::cout<<" publish channel struct topicname "<<topicname<<" structTypeName "<<structTypeName<<"\n";
    }
};

template <typename T>
class CommChannelStructSubscribe : public CommChannelBase
{
public:
    typedef std::function<void (const COMM_CHANNEL_INFO &, const T*)> STRUCT_DATA_CALLBACK;
    CommChannelStructSubscribe(const char* topicname)
    {
        initialize(topicname, typeid(T).name());
    };
    ~CommChannelStructSubscribe()
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_channel);
    };


    void set_struct_data_callback(STRUCT_DATA_CALLBACK callback)
    {
        gaeactorcomm::GaeactorComm::getInstance().set_struct_data_callback<T>(m_channel,callback);
    }

private:
    void initialize(const char* topicname,const char* structTypeName)
    {
        m_channel = gaeactorcomm::GaeactorComm::getInstance().allocStructSubscribeTopicChannel<T>(topicname);
        std::cout<<" subscribe channel  struct topicname "<<topicname<<" structTypeName "<<structTypeName<<"\n";
    }
};



template <typename T>
class CommChannelProtoPublish : public CommChannelBase
{
public:
    CommChannelProtoPublish(const char* topicname)
    {
        initialize(topicname);
    };

    ~CommChannelProtoPublish()
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_channel);
    };

    void sendProtoData(const T &data)
    {
        gaeactorcomm::GaeactorComm::getInstance().sendProtobufData(m_channel, data);
    };

private:
    void initialize(const char* topicname)
    {
        m_channel = gaeactorcomm::GaeactorComm::getInstance().allocProtobufPublishTopicChannel<T>(topicname);
        std::cout<<" publish channel proto topicname "<<topicname<<"\n";
    }
};

template <typename T>
class CommChannelProtoSubscribe : public CommChannelBase
{
public:
    typedef std::function<void (const COMM_CHANNEL_INFO &, const T*)> PROTO_DATA_CALLBACK;
    CommChannelProtoSubscribe(const char* topicname)
    {
        initialize(topicname);
    };
    ~CommChannelProtoSubscribe()
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_channel);
    };


    void set_proto_data_callback(PROTO_DATA_CALLBACK callback)
    {
        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<T>(m_channel,callback);
    }

private:
    void initialize(const char* topicname)
    {
        m_channel = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<T>(topicname);
        std::cout<<" subscribe channel proto topicname "<<topicname<<"\n";
    }
};

#endif

