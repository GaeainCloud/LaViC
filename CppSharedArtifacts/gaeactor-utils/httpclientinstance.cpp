#include "httpclientinstance.h"

#include <curl/curl.h>
#include <iostream>
#include <QCoreApplication>

#include <stdio.h>
#include "settingsconfig.h"
#include "base_define.h"
#include <QMutex>

HttpClientInstance &HttpClientInstance::getInstance()
{
    // use Myers singleton pattern
    static HttpClientInstance instance;

    return instance;
}

HttpClientInstance::HttpClientInstance()
    :m_pCurl_mutex(new QMutex())
{
    initEnvironment();
}


HttpClientInstance::~HttpClientInstance()
{
	destroyEnvironment();
    if(m_pCurl_mutex)
    {
        delete m_pCurl_mutex;
    }
}

void HttpClientInstance::initEnvironment()
{
	// 初始化 cURL
	curl_global_init(CURL_GLOBAL_ALL);
	//    // 创建 cURL 句柄
    //    m_pCurl = curl_easy_init();
}

void HttpClientInstance::destroyEnvironment()
{
	//    // 清除 cURL 句柄
    //    curl_easy_cleanup(pCurl);
		// 清除全局 cURL 资源
	curl_global_cleanup();
}

bool HttpClientInstance::execute_agentruntime_data(const QJsonObject &jsobj)
{
	std::string response;
    auto jsonstr = SettingsConfig::getInstance().json_object_to_string(jsobj).toStdString();
    QString url = QString("%1/%2").arg(SettingsConfig::getInstance().gaeactor_hub_http_url())
                      .arg(SettingsConfig::getInstance().gaeactor_cfg().m_executeagentpatternurlstr);
    return httpPost(url.toStdString(), jsonstr, response, 3);
}

bool HttpClientInstance::execute_agent_data(const QJsonObject &jsobj)
{
	std::string response;
    auto jsonstr = SettingsConfig::getInstance().json_object_to_string(jsobj).toStdString();
    QString url = QString("%1/%2").arg(SettingsConfig::getInstance().gaeactor_hub_http_url())
                      .arg(SettingsConfig::getInstance().gaeactor_cfg().m_executeagentdataurlstr);
    return httpPost(url.toStdString(), jsonstr, response, 3);
}

bool HttpClientInstance::execute_running_speed(const QJsonObject &tmp)
{
	QJsonObject jsobj = tmp;
	//jsobj.insert("speed", 1.0);
	std::string response;
    auto jsonstr = SettingsConfig::getInstance().json_object_to_string(jsobj).toStdString();
    QString url = QString("%1/%2").arg(SettingsConfig::getInstance().gaeactor_hub_http_url())
                      .arg(SettingsConfig::getInstance().gaeactor_cfg().m_executerunningspeedurlstr);
    return httpPost(url.toStdString(), jsonstr, response, 3);
}

bool HttpClientInstance::execute_poicmd(const QJsonObject &jsobj)
{
	std::string response;
    auto jsonstr = SettingsConfig::getInstance().json_object_to_string(jsobj).toStdString();
    QString url = QString("%1/%2").arg(SettingsConfig::getInstance().gaeactor_hub_http_url())
                      .arg(SettingsConfig::getInstance().gaeactor_cfg().m_executepoicmdurlstr);
    return httpPost(url.toStdString(), jsonstr, response, 3);
}


size_t HttpClientInstance::receive_data(void *ptr, size_t size, size_t nmemb, void *stream)
{

	std::string* str = dynamic_cast<std::string*>((std::string *)stream);
	if (NULL == str || NULL == ptr)
	{
		return -1;
	}
	char* pData = (char*)ptr;
    str->append(pData, size * nmemb);
    return size * nmemb;
}

size_t HttpClientInstance::write_file_data(void *ptr, size_t size, size_t nmemb, void *stream)
{
    size_t written = fwrite(ptr, size, nmemb, (FILE*)stream);
    return written;
}

bool HttpClientInstance::httpGet(const std::string &url, std::string &response, int timeout)
{
//    QMutexLocker loker(m_pCurl_mutex);
	// 创建 cURL 句柄
    CURL  *pCurl = curl_easy_init();
    //设置请求的URL地址
    curl_easy_setopt(pCurl, CURLOPT_URL, url.c_str());

    //设置ssl验证
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, false);
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, false);

    //CURLOPT_VERBOSE的值为1时，会显示详细的调试信息
    curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 0);

    curl_easy_setopt(pCurl, CURLOPT_FAILONERROR, 1L);

    curl_easy_setopt(pCurl, CURLOPT_READFUNCTION, NULL);


	// 设置接收响应数据的回调函数
    curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, HttpClientInstance::receive_data);
    curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &response);

    curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1);

    //设置超时时间
    curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, timeout); // set transport and time out time
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, timeout);


    // 发送请求并接收响应
    CURLcode res = curl_easy_perform(pCurl);

	if (res != CURLE_OK) {
        std::cout << "Failed to send httpGet request: " << curl_easy_strerror(res) << std::endl;
	}
	else {
		// 处理响应数据
		//        std::cout << "response: " << response << std::endl;
	}
	// 清除 cURL 句柄
    curl_easy_cleanup(pCurl);
    return res == CURLE_OK ?true:false;
}



// 回调函数用于处理返回的数据
size_t write_callback(char* ptr, size_t size, size_t nmemb, void* userdata) {
	// 将返回的数据保存到内存中
	std::vector<char>* mem = static_cast<std::vector<char>*>(userdata);
	size_t realsize = size * nmemb;
	mem->insert(mem->end(), ptr, ptr + realsize);
	return realsize;
}


size_t headerCallback(void* contents, size_t size, size_t nmemb, std::string* header) {
	size_t totalSize = size * nmemb;
	header->append((char*)contents, totalSize);
	return totalSize;
}

void HttpClientInstance::httpAsyncGet(const std::string &url)
{
	CURL* easy_handle;
	CURLM* multi_handle;


	// 创建 easy handle
	easy_handle = curl_easy_init();

	// 设置请求的 URL
	curl_easy_setopt(easy_handle, CURLOPT_URL, url.c_str());

	std::vector<char> buffer;

	// 设置请求完成后的回调函数
	curl_easy_setopt(easy_handle, CURLOPT_WRITEFUNCTION, write_callback);
	curl_easy_setopt(easy_handle, CURLOPT_WRITEDATA, &buffer);

	// 创建 multi handle
	multi_handle = curl_multi_init();

	// 添加 easy handle 到 multi handle
	curl_multi_add_handle(multi_handle, easy_handle);

	int running_handles;
	// 执行请求
	while (curl_multi_perform(multi_handle, &running_handles) == CURLM_CALL_MULTI_PERFORM);

	// 循环直到所有请求完成
	while (running_handles) {
		fd_set fdread;
		fd_set fdwrite;
		fd_set fdexcep;
		int maxfd;

		FD_ZERO(&fdread);
		FD_ZERO(&fdwrite);
		FD_ZERO(&fdexcep);

		curl_multi_fdset(multi_handle, &fdread, &fdwrite, &fdexcep, &maxfd);

		// 等待事件发生
		int rc = select(maxfd + 1, &fdread, &fdwrite, &fdexcep, NULL);

		if (rc == -1) {
			// 错误处理
			break;
		}

		// 处理 libcurl 的事件
		while (curl_multi_perform(multi_handle, &running_handles) == CURLM_CALL_MULTI_PERFORM);
	}

	// 清理
	curl_multi_remove_handle(multi_handle, easy_handle);
	curl_easy_cleanup(easy_handle);
	curl_multi_cleanup(multi_handle);

}

bool HttpClientInstance::httpPost(const std::string &url, const std::string postdata, std::string &response, int timeout)
{
    //    QMutexLocker loker(m_pCurl_mutex);
    // 创建 cURL 句柄
    CURL  *pCurl = curl_easy_init();
    //设置请求的URL地址
    curl_easy_setopt(pCurl, CURLOPT_URL, url.c_str());

	// 设置请求头
	struct curl_slist* headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json;charset=UTF-8");
    curl_easy_setopt(pCurl, CURLOPT_HTTPHEADER, headers);

    // 设置 POST 请求体
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, postdata.c_str());

    //CURLOPT_VERBOSE的值为1时，会显示详细的调试信息
    curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 0);

    curl_easy_setopt(pCurl, CURLOPT_FAILONERROR, 1L);


    curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, HttpClientInstance::receive_data);
    curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &response);

    //设置超时时间
    curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, timeout); // set transport and time out time
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, timeout);


    // 发送请求并接收响应
    CURLcode res = curl_easy_perform(pCurl);

	if (res != CURLE_OK) {
        std::cout << "Failed to send httpPost request: " << curl_easy_strerror(res) << std::endl;
	}
	else {
		// 处理响应数据
		//std::cout << "OTAPP response: " << response << std::endl;
	}

	// 释放请求头资源
	curl_slist_free_all(headers);

	// 清除 cURL 句柄
    curl_easy_cleanup(pCurl);
    return res == CURLE_OK ?true:false;
}



bool HttpClientInstance::httpGetFile(const std::string &url, const std::string &filname, int timeout)
{
    CURLcode res = CURLE_OK;
#if 1
	//// 创建 cURL 句柄
	//m_pCurl = curl_easy_init();

 //   /* set URL to get */
 //   curl_easy_setopt(m_pCurl, CURLOPT_URL, url.c_str());

 //   /* no progress meter please */
 //   curl_easy_setopt(m_pCurl, CURLOPT_NOPROGRESS, 0L);

 //   /* send all data to this function  */
 //   curl_easy_setopt(m_pCurl, CURLOPT_WRITEFUNCTION, HttpClientInstance::write_file_data);

 //   /* open the files */
	//FILE* bodyfile = NULL;
	//errno_t rt = fopen_s(&bodyfile, filname.c_str(), "wb");
	//if (rt != 0 || bodyfile == NULL)
	//{
    //	curl_easy_cleanup(pCurl);
	//	return res;
	//}

 //   /* we want the body be written to this file handle instead of stdout */
 //   curl_easy_setopt(m_pCurl,   CURLOPT_WRITEDATA, bodyfile);


	//// 发送请求并接收响应
    //res = curl_easy_perform(pCurl);

	//if (res != CURLE_OK) {
    //	std::cout << "Failed to send httpGetFile request: " << curl_easy_strerror(res) << std::endl;
	//}
	//else {
	//	// 处理响应数据
	//	//        std::cout << "response: " << response << std::endl;
	//}
 //   /* close the body file */
 //   fclose(bodyfile);

 //   return res;

//    QMutexLocker loker(m_pCurl_mutex);
    //初始化curl，这个是必须的
    CURL  *pCurl = curl_easy_init();
    curl_easy_setopt(pCurl, CURLOPT_URL, url.c_str());
    //设置接收数据的回调
    curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, HttpClientInstance::write_file_data);
	//curl_easy_setopt(curl, CURLOPT_INFILESIZE, lFileSize);  
	//curl_easy_setopt(curl, CURLOPT_HEADER, 1);  
	//curl_easy_setopt(curl, CURLOPT_NOBODY, 1);  
	//curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1);  
	// 设置重定向的最大次数  
	//curl_easy_setopt(m_pCurl, CURLOPT_MAXREDIRS, 5);
	//// 设置301、302跳转跟随location  
	//curl_easy_setopt(m_pCurl, CURLOPT_FOLLOWLOCATION, 1);
	//curl_easy_setopt(m_pCurl, CURLOPT_NOPROGRESS, 0);
	//设置进度回调函数  
	//curl_easy_setopt(curl, CURLOPT_PROGRESSFUNCTION, ProgressCallback);
	//curl_easy_getinfo(curl,  CURLINFO_CONTENT_LENGTH_DOWNLOAD, &lFileSize);  
	//curl_easy_setopt(curl, CURLOPT_PROGRESSDATA, g_hDlgWnd);  
	// 
	//     /* open the files */
	FILE* bodyfile = NULL;
#ifdef _MSC_VER
	errno_t rt = fopen_s(&bodyfile, filname.c_str(), "wb");
	if (rt != 0 || bodyfile == NULL)
    {
        curl_easy_cleanup(pCurl);
		return res;
	}
#else
    bodyfile = fopen(filname.c_str(), "wb");
    if (bodyfile == NULL)
    {
        curl_easy_cleanup(pCurl);
        return res;
    }
#endif

    /* we want the body be written to this file handle instead of stdout */
    curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, bodyfile);

    //开始执行请求
    res = curl_easy_perform(pCurl);
	//查看是否有出错信息  
	const char* pError = curl_easy_strerror(res);




//	// 发送请求并接收响应
//	res = curl_easy_perform(pCurl);
//
	if (res != CURLE_OK) {
        std::cout << "Failed to send httpGetFile request: " << curl_easy_strerror(res) << std::endl;
	}
	else {
		// 处理响应数据
		//        std::cout << "response: " << response << std::endl;
}
	/* close the body file */
	fclose(bodyfile);
    //清理curl，和前面的初始化匹配
    curl_easy_cleanup(pCurl);
#else
    //    QMutexLocker loker(m_pCurl_mutex);
    //初始化curl，这个是必须的
    CURL  *pCurl = curl_easy_init();
    //设置请求的URL地址
    curl_easy_setopt(pCurl, CURLOPT_URL, url.c_str());

    //设置ssl验证
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYPEER, false);
    curl_easy_setopt(pCurl, CURLOPT_SSL_VERIFYHOST, false);

    //CURLOPT_VERBOSE的值为1时，会显示详细的调试信息
    curl_easy_setopt(pCurl, CURLOPT_VERBOSE, 0);

    curl_easy_setopt(pCurl, CURLOPT_FAILONERROR, 1L);

    curl_easy_setopt(pCurl, CURLOPT_READFUNCTION, NULL);

    /* open the files */
    FILE* bodyfile = NULL;
    errno_t rt = fopen_s(&bodyfile,filname.c_str(), "wb");
    if (rt != 0 || bodyfile == NULL)
    {
        curl_easy_cleanup(pCurl);
        return res;
    }
    // 设置接收响应数据的回调函数
    curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, HttpClientInstance::write_file_data);
    curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, bodyfile);

    curl_easy_setopt(pCurl, CURLOPT_NOSIGNAL, 1);

    //设置超时时间
    curl_easy_setopt(pCurl, CURLOPT_CONNECTTIMEOUT, timeout); // set transport and time out time
    curl_easy_setopt(pCurl, CURLOPT_TIMEOUT, timeout);


    // 发送请求并接收响应
    res = curl_easy_perform(pCurl);

    if (res != CURLE_OK) {
        std::cout << "Failed to send httpGetFile request: " << curl_easy_strerror(res) << std::endl;
    }
    else {
        // 处理响应数据
        //        std::cout << "response: " << response << std::endl;
    }
    // 清除 cURL 句柄
    curl_easy_cleanup(pCurl);
	/* close the body file */
	fclose(bodyfile);

#endif
    return res == CURLE_OK ?true:false;
}


