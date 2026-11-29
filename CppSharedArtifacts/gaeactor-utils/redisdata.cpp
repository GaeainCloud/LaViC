#include "redisdata.h"
#include <hiredis/hiredis.h>
#include <hiredis/async.h>
#include <event.h>
#include <QCoreApplication>
#include "settingsconfig.h"

#include "./src/OriginalThread.h"

static const char* default_redis_ip = "127.0.0.1";
static const int default_redis_port = 6379;

struct tagPrivateData
{
    RedisData* m_callobj;
    std::string m_cmdstr;

    RedisData::ENUM_DATA_OPREATE type;
};



#include <QJsonDocument>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>

QJsonDocument read_json_file(QIODevice *file)
{
    QByteArray qba = file->readAll();
    QJsonParseError error;
    QJsonDocument document = QJsonDocument::fromJson(qba, &error);
    if (error.error != QJsonParseError::NoError)
    {
        int char_offset = error.offset;
        QByteArray qba_left = qba.left(char_offset);
    }
    return document;
}

QJsonDocument read_json_file(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).exists()) {
    }
    if (!file.open(QIODevice::ReadOnly))
    {
    }
    QJsonDocument doc = read_json_file(&file);
    file.close();
    return doc;
}

QJsonObject read_json_file_object(const QString &path)
{
    QJsonDocument doc = read_json_file(path);
    if (!doc.isObject())
    {
    }
    return doc.object();
}


RedisData::RedisData(QObject *parent)
    : QObject(parent)
    ,m_bWSAStartup(false)
    ,m_subscribe_Connector(nullptr)
    ,m_publish_Connector(nullptr)
    ,m_ipaddress(default_redis_ip)
    ,m_port(default_redis_port)
{
    setConnectIp(SettingsConfig::getInstance().redis_cfg().redis_ip_str.toStdString().c_str(),SettingsConfig::getInstance().redis_cfg().redis_port);

    WSAInit();
    init();
}


RedisData::~RedisData()
{
    clear();
    disconnect();
}

void RedisData::clear()
{
#ifdef _MSC_VER
    if (m_bWSAStartup)
    {
        m_bWSAStartup = false;
        ::WSACleanup();
    }
#endif
}

bool RedisData::WSAInit()
{
#ifdef _MSC_VER
    BYTE btVerLowByte = 2;
    BYTE btVerHighByte = 2;
    WORD wVersionRequested = MAKEWORD(btVerLowByte, btVerHighByte);
    WSADATA sWSAData = WSADATA();

    if (::WSAStartup(wVersionRequested, &sWSAData) != 0)
    {
        return false;
    }

    if (LOBYTE(sWSAData.wVersion)!=btVerLowByte \
            || HIBYTE(sWSAData.wVersion)!=btVerHighByte)
    {
        ::WSACleanup();

        return false;
    }
    m_bWSAStartup = true;
#endif
    return true;
}

bool RedisData::WSADeinit()
{
#ifdef _MSC_VER
    ::WSACleanup();
    m_bWSAStartup = false;
#endif
    return  true;
}

RedisData &RedisData::getInstance()
{
    static RedisData instance;
    return instance;
}

void RedisData::setConnectIp(const char *ip, unsigned short port)
{
    m_ipaddress = ip;
    m_port = port;
    if(m_get_Connector)
    {
        m_get_Connector->setConnectIp(m_ipaddress.c_str(),m_port);
    }
    if(m_set_Connector)
    {
        m_set_Connector->setConnectIp(m_ipaddress.c_str(),m_port);
    }
//    if(m_subscribe_Connector)
//    {
//        m_subscribe_Connector->setConnectIp(m_ipaddress.c_str(),m_port);
//    }
//    if(m_publish_Connector)
//    {
//        m_publish_Connector->setConnectIp(m_ipaddress.c_str(),m_port);
//    }
}

void RedisData::init()
{
    m_get_Connector = new RedisConnector(RedisConnector::ENUM_OPREATE_TYPE_SYNC,m_ipaddress.c_str(),m_port,this);
    m_get_Connector->set_deal_replydata_callback_func(std::bind(&RedisData::dealReplyData,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));

    m_set_Connector = new RedisConnector(RedisConnector::ENUM_OPREATE_TYPE_ASYNC,m_ipaddress.c_str(),m_port,this);
    m_set_Connector->set_deal_replydata_callback_func(std::bind(&RedisData::dealReplyData,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));

//    m_subscribe_Connector = new RedisConnector(RedisConnector::ENUM_OPREATE_TYPE_ASYNC,m_ipaddress.c_str(),m_port,this);
//    m_subscribe_Connector->set_deal_replydata_callback_func(std::bind(&RedisData::dealReplyData,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));

//    m_publish_Connector = new RedisConnector(RedisConnector::ENUM_OPREATE_TYPE_SYNC,m_ipaddress.c_str(),m_port,this);
//    m_publish_Connector->set_deal_replydata_callback_func(std::bind(&RedisData::dealReplyData,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3));
}




bool RedisData::set_key_binary(const std::string& key, unsigned char* value, size_t ilen)
{
    std::string format_str ="SET "+key+" %b";
//    return this->exec_cmd(true,format_str.c_str(), value,ilen);
    return this->exec_cmd(true,format_str.c_str(), value,strlen((char*)value));
}

bool RedisData::set_hashkey_binary(const std::string& key,const std::string& filedkey, unsigned char* value, size_t ilen)
{
    std::string format_str ="HSET "+key+" "+filedkey+" %b";
//    return this->exec_cmd(true,format_str.c_str(), value,ilen);
    return this->exec_cmd(true,format_str.c_str(), value,strlen((char*)value));
}

bool RedisData::exec_cmd(bool bExcAync,const char *format, ...)
{
    bool bret = false;

    va_list args;
    va_start(args, format);
    if(bExcAync)
    {
        if(m_set_Connector && m_set_Connector->isconnected())
        {
            bret = m_set_Connector->exec_cmd(format, args);
        }
    }
    else
    {
        if(m_get_Connector && m_get_Connector->isconnected())
        {
            bret = m_get_Connector->exec_cmd(format, args);
        }
    }
    va_end(args);

    return bret;
}

bool RedisData::del(bool bExcAync, const char *prefix)
{
    bool bret = false;

    if(bExcAync)
    {
        if(m_set_Connector && m_set_Connector->isconnected())
        {
            bret = m_set_Connector->del(prefix);
        }
    }
    else
    {
        if(m_get_Connector && m_get_Connector->isconnected())
        {
            bret = m_get_Connector->del(prefix);
        }
    }
    return bret;
}

std::list<std::string> RedisData::get_all_match_key(const char *prefix)
{
    if(m_get_Connector && m_get_Connector->isconnected())
    {
        return m_get_Connector->get_all_match_key(prefix);
    }
    return std::list<std::string>();
}

bool RedisData::subscribe(const std::string &channel)
{
    bool bret = false;
//    if(std::find(m_subscribechannels.begin(), m_subscribechannels.end(), channel) == m_subscribechannels.end())
//    {
//        m_subscribechannels.push_back(channel);
//        if(m_subscribe_Connector && m_subscribe_Connector->isconnected())
//        {
//            m_subscribe_Connector->subscribe(channel);
//        }
//    }
    return bret;
}

bool RedisData::unsubscribe(const std::string &channel)
{
    bool bret = false;
//    if(std::find(m_subscribechannels.begin(), m_subscribechannels.end(), channel) != m_subscribechannels.end())
//    {
//        m_subscribechannels.remove(channel);
//        if(m_subscribe_Connector && m_subscribe_Connector->isconnected())
//        {
//            m_subscribe_Connector->unsubscribe(channel);
//        }
//    }
    return bret;
}

void RedisData::unsubscribe()
{
//    std::list <std::string>::const_iterator citor = m_subscribechannels.cbegin();
//    while (citor != m_psubscribepatterns.cend())
//    {
//        const std::string &channel = *citor;
//        if(m_subscribe_Connector && m_subscribe_Connector->isconnected())
//        {
//            m_subscribe_Connector->unsubscribe(channel);
//        }
//        citor++;
//    }
//    m_subscribechannels.clear();
    return;
}

void RedisData::psubscribe(const std::string &patterns)
{
//    if(std::find(m_psubscribepatterns.begin(), m_psubscribepatterns.end(), patterns) == m_psubscribepatterns.end())
//    {
//        m_psubscribepatterns.push_back(patterns);
//        if(m_subscribe_Connector && m_subscribe_Connector->isconnected())
//        {
//            m_subscribe_Connector->psubscribe(patterns);
//        }
//    }
}

void RedisData::unpsubscribe(const std::string &patterns)
{
//    if(std::find(m_psubscribepatterns.begin(), m_psubscribepatterns.end(), patterns) != m_psubscribepatterns.end())
//    {
//        m_psubscribepatterns.remove(patterns);
//        if(m_subscribe_Connector && m_subscribe_Connector->isconnected())
//        {
//            m_subscribe_Connector->unpsubscribe(patterns);
//        }
//        return;
//    }
}

void RedisData::unpsubscribe()
{
//    std::list <std::string>::const_iterator citor = m_psubscribepatterns.cbegin();
//    while (citor != m_psubscribepatterns.cend())
//    {
//        const std::string &channel = *citor;
//        if(m_subscribe_Connector && m_subscribe_Connector->isconnected())
//        {
//            m_subscribe_Connector->unpsubscribe(channel);
//        }
//        citor++;
//    }
//    m_psubscribepatterns.clear();
    return;
}

void RedisData::append_notify_handler(REDIS_CALL_BACK_FUNC fn)
{
    auto itor = std::find_if(m_notify_message_handler.begin(),
                             m_notify_message_handler.end(),
                             [&](const REDIS_CALL_BACK_FUNC& func)
    {
        return *(fn.target<void(*)(std::string, std::string)>()) == *(func.target<void(*)(std::string, std::string)>()) ? true : false;
    });
    if(itor == m_notify_message_handler.end())
    {
        std::cout << ">>>>>>>>>>>>> message handler append <<<<<<<<<<<<<" << std::endl;
        m_notify_message_handler.push_back(fn);
    }
}


void RedisData::dealReplyData(const redisReply *reply,RedisConnector::ENUM_DATA_OPREATE type,const std::string & cmdstr)
{
    if (reply == nullptr)
    {
        return;
    }
    // 订阅收到的消息是一个带三元素的数组

    switch (reply->type)
    {
    case REDIS_REPLY_STRING:
    {
    }break;
    case REDIS_REPLY_ARRAY:
    {
        if(reply->elements == 3 && reply->element[2] != nullptr && reply->element[2]->str != nullptr)
        {
            for(auto _notify_message_handler:m_notify_message_handler)
            {
                _notify_message_handler(reply->element[1]->str , reply->element[2]->str,type,cmdstr);
            }
        }
    }
        break;
    case REDIS_REPLY_DOUBLE:
    {
    }break;
    case REDIS_REPLY_INTEGER:
    {
        for(auto _notify_message_handler:m_notify_message_handler)
        {
            _notify_message_handler(nullptr , nullptr,type,cmdstr);
        }
    }break;
    case REDIS_REPLY_NIL:
    case REDIS_REPLY_BOOL:
    case REDIS_REPLY_MAP:
    case REDIS_REPLY_SET:
    case REDIS_REPLY_ATTR:
    case REDIS_REPLY_PUSH:
    case REDIS_REPLY_BIGNUM:
    case REDIS_REPLY_VERB:
    {

    }
        break;
    }
}






