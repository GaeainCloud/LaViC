#ifndef HttpClientInstanceINSTANCE_H
#define HttpClientInstanceINSTANCE_H

#include "gaeactor_utils_global.h"
#include <memory>

#include <QJsonObject>
#include <string>
class QMutex;
class GAEACTOR_UTILS_EXPORT HttpClientInstance
{
public:
    static HttpClientInstance& getInstance();
    ~HttpClientInstance();

    void initEnvironment();
    void destroyEnvironment();

    bool httpGet(const std::string & url,std::string & response, int timeout);
    bool httpPost(const std::string & url,const std::string postdata,std::string & response, int timeout);
    bool execute_agentruntime_data(const QJsonObject &jsobj);
    bool execute_agent_data(const QJsonObject &jsobj);
	bool execute_running_speed(const QJsonObject &jsobj);
	bool execute_poicmd(const QJsonObject &jsobj);
private:    
    HttpClientInstance();
    static size_t receive_data(void *contents, size_t size, size_t nmemb, void *stream);

    static size_t write_file_data(void *ptr, size_t size, size_t nmemb, void *stream);
    void httpAsyncGet(const std::string & url);


    bool httpGetFile(const std::string & url, const std::string &filname, int timeout);

private:
    QMutex* m_pCurl_mutex;
//    void * pCurl;
};
#endif // HttpServer
