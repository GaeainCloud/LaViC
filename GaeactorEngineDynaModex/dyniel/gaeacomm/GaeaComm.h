#ifndef GAEACOMM_H
#define GAEACOMM_H

#include <QObject>
#include <QJsonValue>
#include <QString>
#include <atomic>




#include "gaeacomm_export_global.h"

#include "ConnectionGraph.h"
#include "ConnectionChannels.h"
#include "ConnectionRedis.h"


namespace msg {
namespace CommStackFrameElement {
class msg_CommStackFrameElement;
class msg_CommStackFrameElement_Array;
};
};

#ifdef USE_FASTRTPS_DDS
#include <fastdds/dds/domain/DomainParticipantFactory.hpp>
#include <fastdds/dds/publisher/Publisher.hpp>
#include <fastdds/dds/subscriber/Subscriber.hpp>
#include <fastdds/dds/topic/Topic.hpp>
#include <fastdds/dds/publisher/DataWriter.hpp>
#include <fastdds/dds/subscriber/DataReader.hpp>
#include <fastdds/dds/core/status/StatusMask.hpp>

#include "CommStringPubSubTypes.h"
#include "CommString.h"
#include "CommDoublePubSubTypes.h"
#include "CommDouble.h"
using namespace eprosima::fastdds::dds;
#endif


///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct tagCommStackFrameKEY
{
    UINT64 agentIdSnd;
    UINT64 agentIdRcv;
    QString cmmstkUsage;
    QString engineKeyedName;
}COMM_STACK_FRAME_KEY;

namespace std {
template<> struct hash<COMM_STACK_FRAME_KEY> {
    size_t operator()(const COMM_STACK_FRAME_KEY& p)const {
        return hash<UINT64>()(p.agentIdSnd) ^ \
               hash<UINT64>()(p.agentIdRcv) ^ \
               hash<QString>()(p.cmmstkUsage) ^ \
               hash<QString>()(p.engineKeyedName) ;
    }
};
template <>
struct equal_to<COMM_STACK_FRAME_KEY> {
    bool operator()(const COMM_STACK_FRAME_KEY& left, const COMM_STACK_FRAME_KEY& right) const {
        return std::tie(left.agentIdSnd, left.agentIdRcv, left.cmmstkUsage, left.engineKeyedName) == std::tie(right.agentIdSnd, right.agentIdRcv, right.cmmstkUsage, right.engineKeyedName);

    }
};
};

//#define USING_COMM_STACK_QUEUE
namespace gaeacomm {

/**
 *
 * apply myers singleton pattern to the class
 *
 *
 *
*/



class GAEACOMM_EXPORT GaeaComm : public QObject
{
    Q_OBJECT
public:

    typedef std::function<void (const QString&, const QString&, const QString&, const QString&, const QString&)> COMM_SENT_STRING_PARAMS_CALLBACK;
    typedef std::function<void (const QString&, const QString&, const QString&, const QString&, const double&)> COMM_SENT_DOUBLE_PARAMS_CALLBACK;
    typedef std::function<void (const QString&, const QString&, const QString&, const QString&, const double&, const double&, const double&,const double& )> COMM_SENT_POSITION_PARAMS_CALLBACK;
    typedef std::function<void (const QString&, const QString&, const QString&, const QString&, const double&, const double&, const double&, const int&,const double& )> COMM_SENT_LOCATION_PARAMS_CALLBACK;

    typedef std::function<void (const QString&, const QString&, const QString&, const QString&, const QString&, const uint64_t& , const float &, const float &)> COMM_STACK_SENT_FRAME_PARAMS_CALLBACK;


    typedef std::function<void (const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdat)> COMM_STACK_SENT_FRAME_CALLBACK;

    static GaeaComm& getInstance();

    /**
     * @brief isInContact
     * @param agentId1
     * @param agentId2
     * @return
     */
    bool isCommRoutingViable(const QString& agentId1, const QString& agentId2);

    /**
     * @brief commSend
     * use DDS to send message to agent
     * @param agentIdSnd
     * @param agentIdRcv
     * @param topic
     * @param subtopic
     * @param params
     * @return
     */
    void commSend(const QString& agentIdSnd,
                  const QString& agentIdRcv,
                  const QString& topic,
                  const QString& subtopic,
                  const QString& params);

    void commSend(const QString& agentIdSnd,
                  const QString& agentIdRcv,
                  const QString& topic,
                  const QString& subtopic,
                  const double params);

    void commSendPosition(const QString& agentIdSnd,
                          const QString& agentIdRcv,
                          const QString& topic,
                          const QString& subtopic,
                          const double x,
                          const double y,
                          const double z,
                          const double &sim_timestamp);

    void commSendLocation(const QString& agentIdSnd,
                          const QString& agentIdRcv,
                          const QString& topic,
                          const QString& subtopic,
                          const double &lon,
                          const double &lat,
                          const double &hgt,
                          const int &ref,
                          const double &sim_timestamp);

public:

    void commStackSend(const QString& agentIdSnd,
                       const QString& agentIdRcv,
                       const QString& cmmstkUsage,
                       const QString& engineKeyedName,
                       const QString& frameHexTxt);

    void commStackSendSnr(const QString& agentIdSnd,
                          const QString& agentIdRcv,
                          const QString& cmmstkUsage,
                          const QString& engineKeyedName,
                          const QString& frameHexTxt,
                          const float &snr,
                          const float &sinr);
private:
    void commStackRecive(const QString& agentIdSnd,
                         const QString& agentIdRcv,
                         const QString& cmmstkUsage,
                         const QString& engineKeyedName,
                         const QString& frameHexTxt,
                         const float& ber,
                         const float& fer,
                         const uint64_t &i_frame_timestamp);

private:
    void bytearray2intbits(const QByteArray &ba, std::vector<int> &intbits);

    void intbits2bytearray(const std::vector<int> &intbits, QByteArray &ba);

public:
    void deal_receive_protobuf_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata);
    void deal_receive_protobuf_data_ex_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement *pdata);
public:
#ifdef USE_FASTRTPS_DDS

    void initializeDDS();

signals:
    void stringDataReceived(const QString& data);
    void doubleDataReceived(double data);

private:

    GaeaComm() : listener(this) {};
    ~GaeaComm() = default;
    GaeaComm(const GaeaComm&) = delete;
    GaeaComm &operator=(const GaeaComm&) = delete;
    void endDDS();
    void publish(CommType::CommString&);
    void publish(CommType::CommDouble&);



    DomainParticipant* participant;
    Publisher* publisher;
    Subscriber* subscriber;
    Topic* commStringTopic;
    Topic* commDoubleTopic;
    DataWriter* commStringWriter;
    DataWriter* commDoubleWriter;
    DataReader* commStringReader;
    DataReader* commDoubleReader;
    TypeSupport commString = TypeSupport(new CommType::CommStringPubSubType());
    TypeSupport commDouble = TypeSupport(new CommType::CommDoublePubSubType());

    class Listener : public DataReaderListener {
    public:
        Listener(GaeaComm* parent) : parent_(parent) {}

        void on_subscription_matched(DataReader*, const SubscriptionMatchedStatus&) override {
            // Handle the subscription match here
        }

        void on_data_available(DataReader* reader) override {
            // Determine the type of data (string or double) and emit the corresponding signal
            if (reader == parent_->commStringReader) {
                CommType::CommString data;
                SampleInfo info;
                if (reader->take_next_sample(&data, &info) == ReturnCode_t::RETCODE_OK) {
                    if (info.instance_state == ALIVE) {
                        emit parent_->stringDataReceived(QString::fromStdString(data.message()));
                    }
                }
            } else if (reader == parent_->commDoubleReader) {
                CommType::CommDouble data;
                SampleInfo info;
                if (reader->take_next_sample(&data, &info) == ReturnCode_t::RETCODE_OK) {
                    if (info.instance_state == ALIVE) {
                        emit parent_->doubleDataReceived(data.message());
                    }
                }
            }
        }

    private:
        GaeaComm* parent_;
    };

    Listener  listener;

#elif defined(USE_SIMPLE_QT_SIGSLOT)

    ~GaeaComm();
    GaeaComm(const GaeaComm&) = default;
    GaeaComm &operator=(const GaeaComm&) = default;

#else

#endif

    void set_comm_sent_string_params_callback(COMM_SENT_STRING_PARAMS_CALLBACK _comm_sent_string_params_callback);
    void set_comm_sent_double_params_callback(COMM_SENT_DOUBLE_PARAMS_CALLBACK _comm_sent_double_params_callback);
    void set_comm_sent_position_params_callback(COMM_SENT_POSITION_PARAMS_CALLBACK _comm_sent_position_params_callback);
    void set_comm_sent_location_params_callback(COMM_SENT_LOCATION_PARAMS_CALLBACK _comm_sent_location_params_callback);
    void set_comm_stack_sent_frame_params_callback(COMM_STACK_SENT_FRAME_PARAMS_CALLBACK _comm_stack_sent_frame_params_callback);

#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    void set_comm_stack_sent_frame_callback(COMM_STACK_SENT_FRAME_CALLBACK _comm_stack_frame_callbak);
#endif

    ConnectionGraph& conn_graph();

    ConnectionChannels& conn_channel();
private:

    GaeaComm();
private:
         // initialization status of the singleton
    std::atomic<bool> initialized_ = false;

    // use the status to hold the routing table source
    std::atomic<bool> use_ideal_routing_ = false;

    // use the status to hold the comm cluster service switch
    std::atomic<bool> use_comm_cluster_switch_ = false;



private:
    COMM_SENT_STRING_PARAMS_CALLBACK m_comm_sent_string_params_callback;
    COMM_SENT_DOUBLE_PARAMS_CALLBACK m_comm_sent_double_params_callback;
    COMM_SENT_POSITION_PARAMS_CALLBACK m_comm_sent_position_params_callback;
    COMM_SENT_LOCATION_PARAMS_CALLBACK m_comm_sent_location_params_callback;

    COMM_STACK_SENT_FRAME_PARAMS_CALLBACK m_comm_stack_sent_frame_params_callback;


public:
    void publish_data();
private:

    ConnectionGraph conn_graph_;

    ConnectionChannels conn_channel_;
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    COMM_STACK_SENT_FRAME_CALLBACK m_comm_stack_frame_callbak;
#else
    COMM_CHANNEL_INFO m_publish_channel_comm_stack_send_to_commclusterservice;
    COMM_CHANNEL_INFO m_subscribe_channel_comm_stack_recv_from_commclusterservice;
#endif

    bool m_bEnable_ecal_trans;
    QReadWriteLock m_msg_CommStackFrameElement_array_mutex;
#ifdef USING_COMM_STACK_QUEUE
    std::list<::msg::CommStackFrameElement::msg_CommStackFrameElement> m_msg_CommStackFrameElement_array;
#else
    std::unordered_map<COMM_STACK_FRAME_KEY, std::tuple<::msg::CommStackFrameElement::msg_CommStackFrameElement*, bool>> m_msg_CommStackFrameElement_array;
#endif
    std::atomic<uint64_t> m_frame_index;
};


}
#endif // GAEACOMM_H
