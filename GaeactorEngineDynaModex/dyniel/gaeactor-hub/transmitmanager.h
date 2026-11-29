#ifndef TRANSMITMANAGER_H
#define TRANSMITMANAGER_H

#include <QObject>
#include <QWebSocketServer>
#include <QThread>
#include <QWaitCondition>
#include <QMutex>
#include <unordered_set>
#include <optional>

#include "gaeactor_transmit_define.h"

#include "gaeactor_comm_interface.h"
#include "proto/protoc/SimParamsInfo.pb.h"
//
//#define USING_QT_WEBSOCKET
//#define USING_QT_WEBSOCKET_QTHREAD

namespace iox {
namespace popo {
class UntypedPublisher;
class Listener;
class UntypedSubscriber;
}
namespace runtime {
class PoshRuntime;
}
}

namespace threadpoolutils
{
template<typename T>
class ThreadPoolProcessor;
}

namespace stdutils
{
class OriThread;
}

namespace gaeacomm
{
class EdgeInformation;
}

typedef std::function<void (const BYTE*, const UINT32&)> receive_data_callback;
class QWebSocketServer;
class KlusterWebSocketServer;
class QWebSocket;

#ifdef USING_GAEACTOR_EXPORT_LIB
class GaeactorTransmitManager;
#else
namespace gaeactortransmit {
class GaeactorTransmit;
}
#endif




class TransThread:public QThread
{
    Q_OBJECT
public:
    TransThread();
    ~TransThread();
public slots:

    void sendBinaryDataSlot(const QByteArray &by);
protected:
//    virtual void run();
private slots:
    void init();
    void on_new_req_resp_connection();
    void process_cmdsrv_error(QWebSocketProtocol::CloseCode closeCode);

    void process_req_text_message(const QString& message);
    void socket_req_disconnected();

    void req_closed();
private:
    void dealData();
private:
    QWebSocketServer * m_binary_websocket_server;
    QList<QWebSocket *> m_binary_websocket_clients_;
};

struct tagEventFrameItem
{
    E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType;
    QByteArray by;
};

struct tagExportTransmitItem
{
    E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType;
    QByteArray frame;
};

class TransmitManager : public QObject
{
    Q_OBJECT
public:
    TransmitManager(const QString &transmit_channel_str ,QObject *parent = nullptr);
    ~TransmitManager();
    bool transmitData(const E_CHANNEL_TRANSMITDATA_TYPE &channelTransmitDataType, void *pSrcData, UINT32 iLen);
    void deal_step_refresh_event();
    void sweep_stale_events();

    CHANNEL_INFO *applyforShareChannel();
    void* loanTransmitBuffer(const CHANNEL_INFO* channelinfo,UINT32 iLen);
    void publish(const CHANNEL_INFO* channelinfo);

    void setDataCallback(receive_data_callback func);
    void start(quint16 port);
    void stop();

    void appendActorTypes(uint64_t idsnnum, const QString& nametype);

    bool bTransBinary() const;

    void transHearbeat();
    void transCommSnr();
    void transSimParams();

    void syncBinaryData();
    void refreshEdge();
    void refreshCommsnr(const gaeacomm::EdgeInformation * edgeInfo);
    void sendBinaryData(const BYTE *pOrignaldata, const UINT32 &iOrignallen);
    void clearRuntimeBuffers();
    QJsonObject get_edge_infos();
    std::unordered_set<QString>  get_edge_node_neighbors(const UINT64 &node_agent,const INT32& e_node_type);
    std::vector<QString> get_edge_node_reachable(const UINT64 &node_agent);
    std::optional<std::tuple<bool, std::string, double, std::vector<std::string>>> get_edge_node_path(const UINT64 &node_agent_a, const UINT64 &node_agent_b);
#ifdef USING_GAEACTOR_EXPORT_LIB
#else
    gaeactortransmit::GaeactorTransmit *pGaeactorTransmit() const;
#endif

#if 0
signals:
    void sendBinaryDataSignal(const QByteArray &by);
public slots:
#endif
    void sendBinaryDataSlot(msg::SimParamsInfo::msg_BinaryData &&_binarydata);

    static uint32_t __crc32(unsigned char *bytes, int bytesLen, uint state);
    static uint32_t crc(unsigned char *fileBuffer,int fileSize,int padlen);

    void packdata_calc_crc(char* pdataptr, const BYTE *pOrignaldata, const UINT32 &iOrignallen);

    void cache_sendBinaryDataSlot(msg::SimParamsInfo::msg_BinaryData &&_binarydata);
private:
    void receive_callback(const E_CHANNEL_TRANSMITDATA_TYPE &channelTransmitDataType, const BYTE*pdata, const UINT32& ilen, const BYTE *pOrignaldata, const UINT32 &iOrignallen);
    void websocket_receive_callback(const BYTE*pOriginData, const UINT32& ilen);
    void deal_data_frame_event_callback(msg::SimParamsInfo::msg_BinaryData &&by);
    bool shouldDropBinaryFrameWithoutConsumer() const;

    void deal_event_frame_event_callback(const tagEventFrameItem & item);
#ifdef USING_GAEACTOR_EXPORT_LIB
    void deal_export_transmit_event_callback(tagExportTransmitItem &&item);
    bool enqueue_export_posatt_display_frame(const BYTE *pdata,
                                             UINT32 ilen,
                                             bool is_array);
#endif

#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
private slots:
    void on_new_req_resp_connection();
    void process_cmdsrv_error(QWebSocketProtocol::CloseCode closeCode);

    void process_req_text_message(const QString& message);
    void socket_req_disconnected();

    void req_closed();
#endif
#endif

private:
//    iox::runtime::PoshRuntime* m_pRuntime;

    receive_data_callback m_receive_data_callback;

    bool m_bTransBinary;

#ifdef USING_QT_WEBSOCKET
#ifndef USING_QT_WEBSOCKET_QTHREAD
    QWebSocketServer * m_binary_websocket_server;
    QList<QWebSocket *> m_binary_websocket_clients_;
#else
    TransThread * m_TransThread;
#endif
#else
    KlusterWebSocketServer* m_binary_websocket_server_ex;

    COMM_CHANNEL_INFO m_binary_channel;


    QReadWriteLock m_binanrydata_array_mutex;
    UINT64 m_binanrydata_packindex;
    ::msg::SimParamsInfo::msg_BinaryData_Array* m_binanrydata_array;

#endif
    std::unordered_map<uint64_t,QString> m_actorsType;

#ifndef USING_GAEACTOR_EXPORT_LIB
    gaeactortransmit::GaeactorTransmit *m_pGaeactorTransmit;
#endif
    KlusterWebSocketServer* m_HeartbeatWbs;

    threadpoolutils::ThreadPoolProcessor<::msg::SimParamsInfo::msg_BinaryData>* m_data_frame_processor;


    threadpoolutils::ThreadPoolProcessor<tagEventFrameItem>* m_data_eventframe_processor;

#ifdef USING_GAEACTOR_EXPORT_LIB
    threadpoolutils::ThreadPoolProcessor<tagExportTransmitItem>* m_export_transmit_processor;
#endif

};
#endif // TRANSMITMANAGER_H
