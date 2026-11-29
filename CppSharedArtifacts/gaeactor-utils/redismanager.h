#ifndef REDISMANAGER_H
#define REDISMANAGER_H

#include "gaeactor_utils_global.h"
#include <QObject>
#include <QMutex>
#include <unordered_set>

#define USING_REDIS_DB_MAX_INDEX (16)

namespace stdutils
{
class OriThread;
};

struct redis_connect;

class GAEACTOR_UTILS_EXPORT RedisManager : public QObject
{
    Q_OBJECT
public:
    enum ENUM_DATA_OPREATE
    {
        ENUM_DATA_OPREATE_GET,
        ENUM_DATA_OPREATE_SET,
        ENUM_DATA_OPREATE_DEL
    };
    typedef  std::function<void(const char*, const char*)> REDIS_CALL_BACK_FUNC;
    ~RedisManager();
    static RedisManager& getInstance();
    void setConnectIp(const char * ip = "127.0.0.1", unsigned short port = 6379);
    void loadConnectCfgToInit();
    void init(const std::string &_user, const std::string &_psswd, const std::string &_ipaddress, const unsigned short &m_port);

    bool flushall(bool bExcAync = false);
    bool get(const std::string& key, std::string& value);
    bool set(const std::string& key, const std::string& value, bool bAdd = true, bool bExcAync = true);
    bool get_hash(const std::string &key, const std::string &field, std::string & value);
    bool get_hash_map(const std::string& key,std::unordered_map<QString,std::string>& _hashmap_val);
    bool publish(const std::string& channel, const std::string &value, bool bExcAync = false);
    bool subscribe(const std::vector<std::string>& channels,bool bAdd = true);
    bool psubscribe(const std::string& pattern, bool bAdd = true);
    bool unsubscribe();
    bool unpsubscribe();

    bool set_hash(const std::string& key, const std::string& field, const std::string& value, bool bAdd = true, bool bExcAync = true);
    ////////////////////////////////////////////////////////////

    bool set_key_binary(const std::string& key, unsigned char* value, size_t ilen, bool bExcAync = true);

    bool set_hashkey_binary(const std::string& key, const std::string& field, unsigned char* value, size_t ilen, bool bAdd = true, bool bExcAync = true);

    bool del(bool bExcAync, const std::string& patternkey);


    std::vector<std::string> get_all_match_key(const std::string& patternkey);
    bool exec_cmd(const int32_t &dbidx, bool bExcAync, const char *format, ...);

    std::unordered_map<QString,std::string> get_scan_match_key(const std::string& patternkey);

    std::unordered_map<QString,std::string> get_hscan_match_key(const std::string& key,const std::string& patternfield);

    void append_notify_subscribe_handler(REDIS_CALL_BACK_FUNC&& fn);

    std::string get_key_hostgroupname(const std::string& key);
private:
    explicit RedisManager(QObject *parent = nullptr);
    RedisManager(RedisManager const&) = delete;
    void operator=(RedisManager const&) = delete;

private:
    void clear();
    void notify_subscribe_data(const std::string &channel, const std::string &msg);

    redis_connect* get_redis_connect(const std::string& hask_key_pattern);
    redis_connect* get_redis_connect(const int32_t& dbidx);

    bool isPing(redis_connect* _redis_connect);

    void subscribe_msg_callback(std::string channel, std::string msg);
    void psubscribe_pattern_msg_callback(std::string pattern,std::string channel,std::string msg);

    void thread_callback_Loop(void* param);
private:
    std::atomic_bool m_bexit;
    stdutils::OriThread *m_subscribe_thread;
    std::string m_ipaddress;
    unsigned short m_port;
    redis_connect* m_redis_connect[USING_REDIS_DB_MAX_INDEX];
    std::list<REDIS_CALL_BACK_FUNC> m_notify_message_handler;

    QMutex m_subchannel_mutex;
    std::unordered_set<std::string> m_subscribechannels;
    std::unordered_set<std::string> m_psubscribepatterns;

    std::list<std::tuple<std::string,bool, bool>> m_operate_channelpatterns;
};

#endif // REDISDATA_H
