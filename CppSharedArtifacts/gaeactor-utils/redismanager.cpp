#include "redismanager.h"
#include <QCoreApplication>

#include <functional>
#include <iostream>
#include <map>
#include "settingsconfig.h"
#include "./src/OriginalThread.h"
#include "./src/OriginalDateTime.h"
#include "easy/profiler.h"

#include <sw/redis++/redis++.h>
#include <sw/redis++/sentinel.h>
#include <sw/redis++/connection.h>
#include <sw/redis++/connection_pool.h>
#include <sw/redis++/async_redis++.h>
#include <sw/redis++/subscriber.h>
#include <sw/redis++/async_subscriber.h>


static const char* default_redis_ip = "127.0.0.1";
static const int default_redis_port = 6379;

#include <QJsonDocument>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>


enum ENUM_REDIS_DB_INDEX:int32_t
{
    ENUM_REDIS_DB_INDEX_0 = 0,
    ENUM_REDIS_DB_INDEX_1,
    ENUM_REDIS_DB_INDEX_2,
    ENUM_REDIS_DB_INDEX_3,
    ENUM_REDIS_DB_INDEX_4,
    ENUM_REDIS_DB_INDEX_5,
    ENUM_REDIS_DB_INDEX_6,
    ENUM_REDIS_DB_INDEX_7,
    ENUM_REDIS_DB_INDEX_8,
    ENUM_REDIS_DB_INDEX_9,
    ENUM_REDIS_DB_INDEX_10,
    ENUM_REDIS_DB_INDEX_11,
    ENUM_REDIS_DB_INDEX_12,
    ENUM_REDIS_DB_INDEX_13,
    ENUM_REDIS_DB_INDEX_14,
    ENUM_REDIS_DB_INDEX_15
};


QJsonDocument _read_json_file(QIODevice *file)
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

QJsonDocument _read_json_file(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).exists()) {
    }
    if (!file.open(QIODevice::ReadOnly))
    {
    }
    QJsonDocument doc = _read_json_file(&file);
    file.close();
    return doc;
}

QJsonObject _read_json_file_object(const QString &path)
{
    QJsonDocument doc = _read_json_file(path);
    if (!doc.isObject())
    {
    }
    return doc.object();
}


struct redis_connect{
    std::string m_user;
    std::string m_psswd;
    std::string m_ipaddress;
    unsigned short m_port;
    int m_db_index = 0;
    sw::redis::Redis * m_sync_redis;
    sw::redis::AsyncRedis * m_async_redis;
    redis_connect()
        :m_sync_redis(nullptr),
        m_async_redis(nullptr)
    {

    };

    ~redis_connect()
    {
        if(m_sync_redis)
        {
            delete m_sync_redis;
        }

        if(m_async_redis)
        {
            delete m_async_redis;
        }
    }


    void init(const int& db_index,const std::string& _user,const std::string& _psswd, const std::string& _ipaddress,const unsigned short& m_port)
    {
        sw::redis::ConnectionOptions connection_options;
        connection_options.host = _ipaddress;  // Required.
        connection_options.port = m_port; // Optional. The default port is 6379.
        //    connection_options.user = "gaeactor";
        connection_options.password =_psswd;   // Optional. No password by default.
        connection_options.db = db_index;  // Optional. Use the 0th database by default.

        sw::redis::ConnectionPoolOptions pool_options;
        pool_options.size = 16*2;  // Pool size, i.e. max number of connections.
        pool_options.wait_timeout = std::chrono::milliseconds(100);

        m_sync_redis = new sw::redis::Redis(connection_options, pool_options);
        m_sync_redis->auth(_psswd);

        //    sw::redis::Pipeline pipeline = m_sync_redis->pipeline(true);
        //    sw::redis::Transaction Transaction = m_sync_redis->transaction(true,true);

        m_async_redis = new sw::redis::AsyncRedis(connection_options, pool_options);
    }
};

RedisManager::RedisManager(QObject *parent)
    : QObject(parent)
    ,m_bexit(false)
    ,m_subscribe_thread(nullptr)
    ,m_ipaddress(default_redis_ip)
    ,m_port(default_redis_port)
{
    for(int i = 0 ;i < USING_REDIS_DB_MAX_INDEX; i++)
    {
        m_redis_connect[i] = nullptr;
    }

//    setConnectIp(SettingsConfig::getInstance().redis_cfg().redis_ip_str.toStdString().c_str(),
//                 SettingsConfig::getInstance().redis_cfg().redis_port);

}


RedisManager::~RedisManager()
{
    m_bexit = true;
    if (m_subscribe_thread)
    {
        delete m_subscribe_thread;
        m_subscribe_thread = nullptr;
    }
    clear();
}

void RedisManager::clear()
{
    for(int i = 0 ;i < USING_REDIS_DB_MAX_INDEX; i++)
    {
        if(m_redis_connect[i])
        {
            delete m_redis_connect[i];
            m_redis_connect[i] = nullptr;
        }
    }
}

RedisManager &RedisManager::getInstance()
{
    static RedisManager instance;
    return instance;
}

void RedisManager::setConnectIp(const char *ip, unsigned short port)
{
    m_ipaddress = ip;
    m_port = port;

    clear();    
    init(SettingsConfig::getInstance().redis_cfg().m_user_str.toStdString(), SettingsConfig::getInstance().redis_cfg().m_psswd_str.toStdString(), m_ipaddress, m_port);
    m_subscribe_thread = new stdutils::OriThread(std::bind(&RedisManager::thread_callback_Loop, this, std::placeholders::_1), this);
    m_subscribe_thread->start();
}

void RedisManager::loadConnectCfgToInit()
{
    setConnectIp(SettingsConfig::getInstance().redis_cfg().redis_ip_str.toStdString().c_str(), SettingsConfig::getInstance().redis_cfg().redis_port);
}

void RedisManager::init(const std::string& _user,const std::string& _psswd, const std::string& _ipaddress,const unsigned short& m_port)
{
    std::cout<<" init redis connect "<<_ipaddress<<" port "<<m_port<<std::endl;
    for(int i =0 ;i < USING_REDIS_DB_MAX_INDEX; i++)
    {
        m_redis_connect[i] = new redis_connect();
        m_redis_connect[i]->init(i, _user,_psswd, _ipaddress, m_port);
    }
}

bool RedisManager::flushall(bool bExcAync)
{
    for(int i =0 ;i < USING_REDIS_DB_MAX_INDEX; i++)
    {
        if(m_redis_connect[i])
        {
            if(isPing(m_redis_connect[i]))
            {
                m_redis_connect[i]->m_sync_redis->flushall(bExcAync);
            }
        }
    }
    return true;
}

bool RedisManager::get(const std::string &key, std::string &value)
{
    redis_connect* _redis_connect = get_redis_connect(key);

    if(!_redis_connect)
    {
        return false;
    }
    std::string key_hostgroupname = get_key_hostgroupname(key);
    if(isPing(_redis_connect))
    {
        auto val = _redis_connect->m_sync_redis->get(key_hostgroupname);

        if (val.has_value())
        {
            value = val.value();
            return true;
        }
        else
        {
            std::cout <<" get "<<key_hostgroupname<<" not exist" << std::endl;
            return false;
        }
    }
    return false;
}

bool RedisManager::set(const std::string &key, const std::string &value, bool bAdd, bool bExcAync)
{
    redis_connect* _redis_connect = get_redis_connect(key);

    if(!_redis_connect)
    {
        return false;
    }

    std::string key_hostgroupname = get_key_hostgroupname(key);
    if(!bExcAync)
    {
        if(isPing(_redis_connect))
        {
            if(bAdd)
            {
                auto hset_ret = _redis_connect->m_sync_redis->set(key_hostgroupname,value);
                if(hset_ret == 1)
                {
                    //std::cout<<" hset given field didn't exist, and a new field has been added "<<std::endl;
                }
                else
                {
                    //std::cout<<" hset given field already exists, and its value has been overwritten "<<std::endl;
                }
            }
            else
            {
                auto hdel_ret = _redis_connect->m_sync_redis->del(key_hostgroupname);
                if(hdel_ret == 1)
                {
                    //std::cout<<" hdel key exists, and has been removed "<<std::endl;
                }
                else
                {
                    //std::cout<<" hdel does not exist "<<std::endl;
                }
            }
            return true;
        }
        return false;
    }
    else
    {
        if(_redis_connect->m_async_redis)
        {
            if(bAdd)
            {
                _redis_connect->m_async_redis->set(key_hostgroupname,value,
                                   [&](sw::redis::Future<bool> &&fut) {
                                       try {
                                           auto set_res = fut.get();
                                           if(set_res)
                                           {
                                               //std::cout<<" set "<<std::endl;
                                           }
                                           else
                                           {
                                               //std::cout<<" set does not exist "<<std::endl;
                                           }
                                       } catch (const sw::redis::Error &err) {
                                           // handle error
                                       }
                                   });
            }
            else
            {
                _redis_connect->m_async_redis->del(key_hostgroupname,
                                   [&](sw::redis::Future<long long> &&fut) {
                                       try {
                                           auto del_res = fut.get();
                                           if(del_res == 1)
                                           {
                                               //std::cout<<" del key exists, and has been removed "<<std::endl;
                                           }
                                           else
                                           {
                                               //std::cout<<" del does not exist "<<std::endl;
                                           }
                                       } catch (const sw::redis::Error &err) {
                                           // handle error
                                       }
                                   });
            }

            return true;
        }
        return false;

    }
}

bool RedisManager::get_hash(const std::string &key, const std::string &field, std::string &value)
{    
    EASY_FUNCTION(profiler::colors::Yellow)
    redis_connect* _redis_connect = get_redis_connect(key);

    if(!_redis_connect)
    {
        return false;
    }

    std::string key_hostgroupname = get_key_hostgroupname(key);
    if(isPing(_redis_connect))
    {
        auto val = _redis_connect->m_sync_redis->hget(key_hostgroupname,field);
        if (val.has_value())
        {
            value = val.value();
            return true;
        }
        else
        {
            //std::cout <<"get hash"<< key <<" field "<< field << "not exist" << std::endl;
            return false;
        }
    }
    return false;
}

bool RedisManager::get_hash_map(const std::string &key, std::unordered_map<QString, std::string> &_hashmap_val)
{    
    EASY_FUNCTION(profiler::colors::Yellow)
    redis_connect* _redis_connect = get_redis_connect(key);

    if(!_redis_connect)
    {
        return false;
    }

    std::string key_hostgroupname = get_key_hostgroupname(key);
    if(isPing(_redis_connect))
    {
        std::unordered_map<std::string, std::string> var_result;
        _redis_connect->m_sync_redis->hgetall(key_hostgroupname,std::inserter(var_result, var_result.end()));
        if (!var_result.empty())
        {
            auto itor = var_result.begin();
            while(itor != var_result.end())
            {
                _hashmap_val.insert(std::make_pair(QString::fromStdString(itor->first), itor->second));
                itor++;
            }
            return true;
        }
        else
        {
            //std::cout <<"get hash"<< key << "not exist" << std::endl;
            return false;
        }
    }
    return false;
}

bool RedisManager::publish(const std::string &channel, const std::string &value,bool bExcAync)
{
    ENUM_REDIS_DB_INDEX dbidx = ENUM_REDIS_DB_INDEX_0;
    redis_connect* _redis_connect = m_redis_connect[dbidx];

    if(!_redis_connect)
    {
        return false;
    }


    if(!bExcAync)
    {
        if(isPing(_redis_connect))
        {
            auto publish_ret = _redis_connect->m_sync_redis->publish(channel, value);
            if(publish_ret > 0)
            {
                //std::cout<<" hset given field didn't exist, and a new field has been added "<<std::endl;
                return true;
            }
            else
            {
                //std::cout<<" hset given field already exists, and its value has been overwritten "<<std::endl;
                return false;
            }
        }
    }
    else
    {
        if(_redis_connect->m_async_redis)
        {
            _redis_connect->m_async_redis->publish(channel,value,
                                               [&](sw::redis::Future<long long> &&fut) {
                                                   try {
                                                       auto set_res = fut.get();
                                                       if(set_res)
                                                       {
                                                           //std::cout<<" set "<<std::endl;
                                                       }
                                                       else
                                                       {
                                                           //std::cout<<" set does not exist "<<std::endl;
                                                       }
                                                   } catch (const sw::redis::Error &err) {
                                                       // handle error
                                                   }
                                               });
        }
    }
    return true;
}

bool RedisManager::subscribe(const std::vector<std::string> &channels, bool bAdd)
{
    QMutexLocker locker(& m_subchannel_mutex);

    for(auto channel:channels)
    {
        std::tuple<std::string,bool, bool> _channel = std::make_tuple(channel,false,bAdd);
        if(std::find(m_operate_channelpatterns.begin(), m_operate_channelpatterns.end(), _channel) == m_operate_channelpatterns.end())
        {
            m_operate_channelpatterns.push_back(std::move(_channel));
        }
    }
    return true;
}

bool RedisManager::psubscribe(const std::string &pattern, bool bAdd)
{    
    QMutexLocker locker(& m_subchannel_mutex);

    std::tuple<std::string, bool, bool> _pattern = std::make_tuple(pattern,true,bAdd);
    if(std::find(m_operate_channelpatterns.begin(), m_operate_channelpatterns.end(), _pattern) == m_operate_channelpatterns.end())
    {
        m_operate_channelpatterns.push_back(std::move(_pattern));
    }
    return true;
}

bool RedisManager::unsubscribe()
{
    QMutexLocker locker(& m_subchannel_mutex);

    auto citor = m_subscribechannels.cbegin();
    while (citor != m_subscribechannels.cend())
    {
        const std::string &channel = *citor;
        std::tuple<std::string,bool, bool> _channel = std::make_tuple(channel,false,false);
        if(std::find(m_operate_channelpatterns.begin(), m_operate_channelpatterns.end(), _channel) == m_operate_channelpatterns.end())
        {
            m_operate_channelpatterns.push_back(std::move(_channel));
        }
        citor++;
    }
    return true;
}

bool RedisManager::unpsubscribe()
{
    QMutexLocker locker(& m_subchannel_mutex);
    auto citor = m_psubscribepatterns.cbegin();
    while (citor != m_psubscribepatterns.cend())
    {
        const std::string &pattern = *citor;
        std::tuple<std::string, bool, bool> _pattern = std::make_tuple(pattern,true,false);
        if(std::find(m_operate_channelpatterns.begin(), m_operate_channelpatterns.end(), _pattern) == m_operate_channelpatterns.end())
        {
            m_operate_channelpatterns.push_back(std::move(_pattern));
        }
        citor++;
    }
    return true;
}

bool RedisManager::set_hash(const std::string &key, const std::string &field, const std::string &value, bool bAdd, bool bExcAync)
{
    redis_connect* _redis_connect = get_redis_connect(key);
    if(!_redis_connect)
    {
        return false;
    }

    std::string key_hostgroupname = get_key_hostgroupname(key);
    if(!bExcAync)
    {
        if(isPing(_redis_connect))
        {
            if(bAdd)
            {
                auto hset_ret = _redis_connect->m_sync_redis->hset(key_hostgroupname,field,value);
                if(hset_ret == 1)
                {
                    //std::cout<<" hset given field didn't exist, and a new field has been added "<<std::endl;
                }
                else
                {
                    //std::cout<<" hset given field already exists, and its value has been overwritten "<<std::endl;
                }
            }
            else
            {
                auto hset_ret = _redis_connect->m_sync_redis->hdel(key_hostgroupname,field);
                if(hset_ret == 1)
                {
                    //std::cout<<" hdel key exists, and has been removed "<<std::endl;
                }
                else
                {
                    //std::cout<<" hdel does not exist "<<std::endl;
                }
            }
            return true;
        }
        return false;
    }
    else
    {
        if(_redis_connect->m_async_redis)
        {
            if(bAdd)
            {
                _redis_connect->m_async_redis->hset(key_hostgroupname,field,value,
                                    [](sw::redis::Future<long long> &&fut) {
                                        try {
                                            auto hset_res = fut.get();
                                            if(hset_res == 1)
                                            {
                                                //std::cout<<" hset given field didn't exist, and a new field has been added "<<std::endl;
                                            }
                                            else
                                            {
                                                //std::cout<<" hset given field already exists, and its value has been overwritten "<<std::endl;
                                            }
                                        } catch (const sw::redis::Error &err) {
                                            // handle error
                                        }
                                    });
            }
            else
            {
                _redis_connect->m_async_redis->hdel(key_hostgroupname,field,
                                    [](sw::redis::Future<long long> &&fut) {
                                        try {
                                            auto hdel_res = fut.get();
                                            if(hdel_res == 1)
                                            {
                                                //std::cout<<" hdel key exists, and has been removed "<<std::endl;
                                            }
                                            else
                                            {
                                                //std::cout<<" hdel does not exist "<<std::endl;
                                            }
                                        } catch (const sw::redis::Error &err) {
                                            // handle error
                                        }
                                    });
            }

            return true;
        }
        return false;
    }
}




bool RedisManager::set_key_binary(const std::string& key, unsigned char* value, size_t ilen, bool bExcAync)
{
    redis_connect* _redis_connect = get_redis_connect(key);

    if(!_redis_connect)
    {
        return false;
    }


    std::string key_hostgroupname = get_key_hostgroupname(key);
    std::string data((const char*)value, ilen);
    if(!bExcAync)
    {
        if(isPing(_redis_connect))
        {
            auto set_res = _redis_connect->m_sync_redis->set(key_hostgroupname, data);
            if(set_res)
            {
                //std::cout<<" set "<<std::endl;
            }
            else
            {
                //std::cout<<" set does not exist "<<std::endl;
            }
            return true;
        }
        return false;
    }
    else
    {
        if(_redis_connect->m_async_redis)
        {
            _redis_connect->m_async_redis->set(key_hostgroupname,data,
                               [](sw::redis::Future<bool> &&fut) {
                                   try {
                                       auto set_res = fut.get();
                                       if(set_res)
                                       {
                                           //std::cout<<" hset given field didn't exist, and a new field has been added "<<std::endl;
                                       }
                                       else
                                       {
                                           //std::cout<<" hset given field already exists, and its value has been overwritten "<<std::endl;
                                       }
                                   } catch (const sw::redis::Error &err) {
                                       // handle error
                                   }
                               });
            return true;
        }
        return false;

    }
    return set(key, data);
}

bool RedisManager::set_hashkey_binary(const std::string& key, const std::string& field, unsigned char* value, size_t ilen, bool bAdd, bool bExcAync)
{
    redis_connect* _redis_connect = get_redis_connect(key);

    if(!_redis_connect)
    {
        return false;
    }


    std::string key_hostgroupname = get_key_hostgroupname(key);
    std::string data((const char*)value, ilen);
    if(!bExcAync)
    {
        if(isPing(_redis_connect))
        {
            if(bAdd)
            {
                auto hset_ret = _redis_connect->m_sync_redis->hset(key_hostgroupname,field,data);
                if(hset_ret == 1)
                {
                    //std::cout<<" hset given field didn't exist, and a new field has been added "<<std::endl;
                }
                else
                {
                    //std::cout<<" hset given field already exists, and its value has been overwritten "<<std::endl;
                }
            }
            else
            {
                auto hdel_ret = _redis_connect->m_sync_redis->hdel(key_hostgroupname,field);
                if(hdel_ret == 1)
                {
                    //std::cout<<" hdel key exists, and has been removed "<<std::endl;
                }
                else
                {
                    //std::cout<<" hdel does not exist "<<std::endl;
                }
            }
            return true;
        }
        return false;
    }
    return set_hash(key,field, data,bAdd);
}


bool RedisManager::del(bool bExcAync, const std::string &patternkey)
{
    redis_connect* _redis_connect = get_redis_connect(patternkey);

    if(!_redis_connect)
    {
        return false;
    }


    std::string hostgroupname = SettingsConfig::getInstance().getHostGroupName();
    bool bret = false;

    if(bExcAync)
    {
        if(isPing(_redis_connect))
        {
            std::string pattern(patternkey);
            pattern+="*";
            pattern+=hostgroupname;
            std::vector<std::string> keys;
            _redis_connect->m_sync_redis->keys(pattern, std::back_inserter(keys));

            if(!keys.empty())
            {
                for(auto itor = keys.begin(); itor != keys.end(); itor++)
                {
                    auto del_ret = _redis_connect->m_sync_redis->del(*itor);
                    if(del_ret == 1)
                    {
                        //std::cout<<" del key exists, and has been removed "<<std::endl;
                    }
                    else
                    {
                        //std::cout<<" del does not exist "<<std::endl;
                    }
                }
                bret = true;
            }
        }
    }
    else
    {
        if(_redis_connect->m_async_redis && isPing(_redis_connect))
        {
            std::string pattern(patternkey);
            pattern+="*";
            pattern+=hostgroupname;
            std::vector<std::string> keys;
            _redis_connect->m_sync_redis->keys(pattern, std::back_inserter(keys));

            if(!keys.empty())
            {
                for(auto itor = keys.begin(); itor != keys.end(); itor++)
                {
                    std::string & key = *itor;
                    _redis_connect->m_async_redis->del(*itor,
                               [&](sw::redis::Future<long long> &&fut) {
                                   try {
                                       auto del_res = fut.get();
                                       if(del_res == 1)
                                       {
                                           //std::cout<<" del key exists, and has been removed "<<std::endl;
                                       }
                                       else
                                       {
                                           //std::cout<<" del does not exist "<<std::endl;
                                       }
                                   } catch (const sw::redis::Error &err) {
                                       // handle error
                                   }
                               });
                }
            }
        }
        bret = true;
    }
    return bret;
}

std::vector<std::string> RedisManager::get_all_match_key(const std::string &patternkey)
{
    EASY_FUNCTION(profiler::colors::Yellow)
    redis_connect* _redis_connect = get_redis_connect(patternkey);

    if(!_redis_connect)
    {
        return std::vector<std::string>();
    }


    std::string hostgroupname = SettingsConfig::getInstance().getHostGroupName();
    std::vector<std::string> keys;
    if(isPing(_redis_connect))
    {
        std::string pattern(patternkey);
        pattern+="*";
        pattern+=hostgroupname;
        _redis_connect->m_sync_redis->keys(pattern, std::back_inserter(keys));
    }
    return keys;
}

bool RedisManager::exec_cmd(const int32_t &dbidx, bool bExcAync, const char *format, ...)
{
    redis_connect* _redis_connect = get_redis_connect(dbidx);
    if(!_redis_connect)
    {
        return false;
    }


    if(isPing(_redis_connect))
    {
        auto set_ret = _redis_connect->m_sync_redis->command(format);

        return true;
    }
    return false;
}

std::unordered_map<QString,std::string> RedisManager::get_scan_match_key(const std::string &patternkey)
{
    redis_connect* _redis_connect = get_redis_connect(patternkey);

    if(!_redis_connect)
    {
        return std::unordered_map<QString,std::string>();
    }


    std::string hostgroupname = SettingsConfig::getInstance().getHostGroupName();
    std::unordered_map<QString,std::string> vals;
    if(isPing(_redis_connect))
    {
        std::string pattern(patternkey);
        pattern+="*";
        pattern+=hostgroupname;
        long long cursor = 0;
        long long count = 1000;
        do
        {
            std::vector<std::string> tmp_vals;
            _redis_connect->m_sync_redis->scan(cursor, pattern,count, std::back_inserter(tmp_vals));
            if(!tmp_vals.empty())
            {
                for(auto index = 0; index < tmp_vals.size()-1; index+=2)
                {
                    auto key = tmp_vals[index];
                    auto val = tmp_vals[index+1];
                    vals.insert(std::make_pair(QString::fromStdString(key), val));
                }
            }
        } while (cursor != 0); // 当游标为 0 时表示迭代结束
    }
    return vals;
}

std::unordered_map<QString,std::string> RedisManager::get_hscan_match_key(const std::string &key, const std::string &patternfield)
{
    redis_connect* _redis_connect = get_redis_connect(key);

    if(!_redis_connect)
    {
        return std::unordered_map<QString,std::string>();
    }


    std::string hostgroupname = SettingsConfig::getInstance().getHostGroupName();
    std::unordered_map<QString,std::string> vals;
    if(isPing(_redis_connect))
    {
        std::string pattern(patternfield);
        pattern+="*";
        pattern+=hostgroupname;
        long long cursor = 0;
        long long count = 1000;
        do
        {
            std::vector<std::string> tmp_vals;
            _redis_connect->m_sync_redis->hscan(key,cursor, pattern,count, std::back_inserter(tmp_vals));
            if(!tmp_vals.empty())
            {
                for(auto index = 0; index < tmp_vals.size()-1; index+=2)
                {
                    auto key = tmp_vals[index];
                    auto val = tmp_vals[index+1];
                    vals.insert(std::make_pair(QString::fromStdString(key), val));
                }
            }
        } while (cursor != 0); // 当游标为 0 时表示迭代结束
    }
    return vals;
}


void RedisManager::append_notify_subscribe_handler(REDIS_CALL_BACK_FUNC&& fn)
{
    auto itor = std::find_if(m_notify_message_handler.begin(),
                             m_notify_message_handler.end(),
                             [&](const REDIS_CALL_BACK_FUNC& func)
    {
        return *(fn.target<void(*)(const char*, const char*)>()) == *(func.target<void(*)(const char*, const char*)>()) ? true : false;
    });
    if(itor == m_notify_message_handler.end())
    {
        std::cout << ">>>>>>>>>>>>> message handler append <<<<<<<<<<<<<" << std::endl;
        m_notify_message_handler.push_back(std::move(fn));
    }
}


void RedisManager::notify_subscribe_data(const std::string & channel, const std::string & msg)
{
    for(auto _notify_message_handler:m_notify_message_handler)
    {
        _notify_message_handler(channel.c_str(), msg.c_str());
    }
}

redis_connect *RedisManager::get_redis_connect(const std::string &hask_key_pattern)
{
    QString pattern= QString::fromStdString(hask_key_pattern);
    ENUM_REDIS_DB_INDEX dbidx = ENUM_REDIS_DB_INDEX_0;
    if(pattern.startsWith("base_log_dir") ||
        pattern.startsWith("commclusterservice_sets") ||
        pattern.startsWith("commphysicallayerservice_sets") ||
        pattern.startsWith("sensorclusterservice_sets") ||
        pattern.startsWith("cognitiveclusterservice_sets") ||
        pattern.startsWith("gaeactorhub_sets") ||
        pattern.startsWith("doctrineclusterservice_sets") ||
        pattern.startsWith("gaeactorhub_") ||
        pattern.startsWith("iffcode_") ||
        pattern.startsWith("iffcode_sensor_fusion_unit_id"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_1;
    }
    else if(pattern.startsWith("agent_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_2;
    }
    else if(pattern.startsWith("parent_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_3;
    }
    else if(pattern.startsWith("sns_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_4;
    }
    else if(pattern.startsWith("trt_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_5;
    }
    else if(pattern.startsWith("iff_agent_id_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_6;
    }
    else if(pattern.startsWith("tgtfsn_id_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_7;
    }
    else if(pattern.startsWith("edge_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_8;
    }
    else if(pattern.startsWith("ooda_"))
    {
        dbidx = ENUM_REDIS_DB_INDEX_9;
    }
    return m_redis_connect[dbidx];
}

redis_connect *RedisManager::get_redis_connect(const int32_t &dbidx)
{
    if(dbidx >= 0 && dbidx < USING_REDIS_DB_MAX_INDEX)
    {
        return m_redis_connect[dbidx];
    }
    return m_redis_connect[ENUM_REDIS_DB_INDEX_0];
}

bool RedisManager::isPing(redis_connect* _redis_connect)
{
    return (_redis_connect->m_sync_redis && (_redis_connect->m_sync_redis->ping() == std::string("PONG"))) ? true:false;
}

void RedisManager::subscribe_msg_callback(std::string channel, std::string msg)
{
    std::cout << "recv msg on channel: " << channel << " msg: " << msg << std::endl;
    notify_subscribe_data(channel, msg);
}

void RedisManager::psubscribe_pattern_msg_callback(std::string pattern, std::string channel, std::string msg)
{
    std::cout << "recv msg on pattern: "<<pattern<<" channel: " << channel << " msg: " << msg << std::endl;
    notify_subscribe_data(channel, msg);
}

void RedisManager::thread_callback_Loop(void *param)
{
    ENUM_REDIS_DB_INDEX dbidx = ENUM_REDIS_DB_INDEX_0;
    redis_connect* _redis_connect = m_redis_connect[dbidx];

    if(_redis_connect)
    {
        if(_redis_connect->m_sync_redis)
        {
            sw::redis::Subscriber _sync_subscriber = _redis_connect->m_sync_redis->subscriber();

            // Set callback functions.
            _sync_subscriber.on_message(std::bind(&RedisManager::subscribe_msg_callback,this,std::placeholders::_1, std::placeholders::_2));
            _sync_subscriber.on_pmessage(std::bind(&RedisManager::psubscribe_pattern_msg_callback,this,std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

            while (!m_bexit)
            {

                bool bconsume = false;
                {
                    QMutexLocker locker(& m_subchannel_mutex);
                    if(!m_operate_channelpatterns.empty())
                    {
                        auto citor = m_operate_channelpatterns.cbegin();
                        while (citor != m_operate_channelpatterns.cend())
                        {
                            const std::tuple<std::string,bool, bool> &val = *citor;
                            const std::string &channelorpattern = std::get<0>(val);
                            const bool &ispattern = std::get<1>(val);
                            const bool &isadd = std::get<2>(val);
                            if(isadd)
                            {
                                if(ispattern)
                                {
                                    m_psubscribepatterns.insert(channelorpattern);
                                    _sync_subscriber.psubscribe(channelorpattern);
                                    std::cout<<"psubscribe pattern "<<channelorpattern<<"\n";
                                }
                                else
                                {
                                    m_subscribechannels.insert(channelorpattern);
                                    _sync_subscriber.subscribe(channelorpattern);
                                    std::cout<<"subscribe channel "<<channelorpattern<<"\n";
                                }
                            }
                            else
                            {
                                if(ispattern)
                                {
                                    auto _psubscribepatterns_itor = m_psubscribepatterns.find(channelorpattern);
                                    if(_psubscribepatterns_itor != m_psubscribepatterns.end())
                                    {
                                        m_psubscribepatterns.erase(_psubscribepatterns_itor);
                                    }

                                    _sync_subscriber.punsubscribe(channelorpattern);
                                    std::cout<<"punsubscribe pattern "<<channelorpattern<<"\n";
                                }
                                else
                                {
                                    auto _subscribechannels_itor = m_subscribechannels.find(channelorpattern);
                                    if(_subscribechannels_itor != m_subscribechannels.end())
                                    {
                                        m_subscribechannels.erase(_subscribechannels_itor);
                                    }

                                    _sync_subscriber.unsubscribe(channelorpattern);
                                    std::cout<<"unsubscribe pattern "<<channelorpattern<<"\n";
                                }
                            }
                            citor++;
                        }
                        m_operate_channelpatterns.clear();
                    }

                    if(!m_subscribechannels.empty() || !m_subscribechannels.empty())
                    {
                        bconsume = true;
                    }
                }

                if(bconsume)
                {
                    try
                    {
                        _sync_subscriber.consume();
                        stdutils::OriDateTime::sleep(1);
                    } catch (const sw::redis::TimeoutError &e)
                    {
                        // Try again.
                        continue;
                    } catch (const sw::redis::Error &err)
                    {
                        // Handle other exceptions.
                    }
                }
                else
                {
                    stdutils::OriDateTime::sleep(10);
                }
            }
        }
    }
}

std::string RedisManager::get_key_hostgroupname(const std::string &key)
{
    QString key_hostgroupname = QString("[%1]_%2").arg(QString::fromStdString(key)).arg(QString::fromStdString(SettingsConfig::getInstance().getHostGroupName()));
    return key_hostgroupname.toStdString();
}









