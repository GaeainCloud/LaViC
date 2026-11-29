#ifndef TRANSMITTOOL_H
#define TRANSMITTOOL_H
#include <QObject>
#include "base_define.h"
#include "transmitmanager.h"

#include "transformdata_define.h"
#include <QMutex>

#include "./proto/protoc/AgentRelationInfo.pb.h"

#include "./proto/protoc/CommStackFrameResultElement.pb.h"

namespace gaeactortransmit{
class GaeactorTransmit;
};

namespace ifldmd {
class InstSensingMediaSettingsBase;
class InstSensingMedia;
};

namespace iagnt {
class Instagent;
};

#if 0
template <typename T, int N>
class CircularBuffer {
public:
    CircularBuffer() : head(0), tail(0), size(0) {}

    void push(const T& value) {
        buffer[head] = value;
        head = (head + 1) % N;
        if (size < N) {
            size++;
        } else {
            tail = (tail + 1) % N;
        }
    }

    T pop() {
        if (size == 0) {
            throw std::out_of_range("Circular buffer is empty");
        }
        T value = buffer[tail];
        tail = (tail + 1) % N;
        size--;
        return value;
    }

    bool empty() const {
        return size == 0;
    }

    bool full() const {
        return size == N;
    }

private:
    T buffer[N];
    int head;
    int tail;
    int size;
};

#endif


class PosDataCircularBuffer{
public:
    typedef transdata_posatt_hexidx TRANS_POS_DATA;
    typedef transdata_posatt_hexidx* TRANS_POS_DATA_PTR;
    PosDataCircularBuffer();
    ~PosDataCircularBuffer();
    void init(int maxcount = 8192);
    // 存储数据
    bool write_data(TRANS_POS_DATA_PTR const pParam, UINT32 iParamLen = 1);

    bool write_data(const uint64_t& id, \
                   const UINT64 _pos_pack_index, \
                   const H3INDEX& h3index, \
                   const double& lat, \
                   const double& lon, \
                   const double& alt, \
                   const int& ref, \
                   const double& roll, \
                   const double& pitch, \
                   const double& yaw, \
                   const double &speed, \
                   const double &curdist, \
                   const double &sumdist, const double &fuel, \
                   const double &cost, \
                   const E_ENTITY_PROPERTY& e_sensor_preoperty, \
                   const uint64_t& agentEntityId, \
                   const bool &bAttached,\
                   const uint64_t& parentid);

    // 读取数据
    bool read_data(TRANS_POS_DATA_PTR const pBuffer, UINT32 iBufferLen = 1);

    UINT32 get_buffer_packs_count();
    void reset();

private:
    QMutex m_databuf_mutex;
    TRANS_POS_DATA_PTR m_pImportDataBuffer;									// 输入数据缓存
    UINT32 m_iImportDataBufferLen;								// 输入数据缓存长度
    UINT32 m_iImportDataBufferWriteIndex;					// 输入数据缓存写入位置
    UINT32 m_iImportDataBufferReadIndex;					// 输入数据缓存读取位置的前1位置
    UINT32 m_iBufferPacksCount;
};

class SensorDataCircularBuffer{
public:
    typedef BYTE TRANS_SENSOR_DATA;
    typedef BYTE* TRANS_SENSOR_DATA_PTR;
    SensorDataCircularBuffer();
    ~SensorDataCircularBuffer();
    void init(int maxcount = 1000);
    // 存储数据
    bool write_data(TRANS_SENSOR_DATA_PTR const pParam, UINT32 iParamLen);

    // 读取数据
    bool read_data(TRANS_SENSOR_DATA_PTR const pBuffer, UINT32 iBufferLen);

    bool read_data_direct(TRANS_SENSOR_DATA_PTR const pBuffer, UINT32 iBufferLen,UINT32 iPackcount);

    bool get_next_pack_len(UINT32 &iBufferLen);

    bool get_buffer_packs_len(std::list<UINT32> &_packslenlist);
    UINT32 get_buffer_bytes_count();
    void reset();
private:
    QMutex m_databuf_mutex;
    TRANS_SENSOR_DATA_PTR m_pImportDataBuffer;									// 输入数据缓存
    UINT32 m_iImportDataBufferLen;								// 输入数据缓存长度
    UINT32 m_iImportDataBufferWriteIndex;					// 输入数据缓存写入位置
    UINT32 m_iImportDataBufferReadIndex;					// 输入数据缓存读取位置的前1位置
    UINT32 m_iBufferBytesCount;
    std::list<UINT32> m_packslenlist;
};



class TransTool:public QObject
{
    Q_OBJECT
public:
    TransTool(const QString& transmit_channel_str ="", QObject *parent = nullptr);
    virtual ~TransTool();
    void start();
    void stop();

    void transHearbeat();
    void transCommSnr();
    void transSimParams();
    void refreshEdge();

    void syncBinaryData();

    void appendActorTypes(uint64_t idsnnum, const QString& nametype);

    void sendBinaryData(const BYTE *pOrignaldata, const UINT32 &iOrignallen);
    void sendBinaryDataSlot(const QByteArray &by);
    CHANNEL_INFO* applyforShareChannel();
    void* loanTransmitBuffer(const CHANNEL_INFO* channelinfo,UINT32 iLen);
    void publish(const CHANNEL_INFO *channelinfo);
    void deal_step_refresh_event();
    void sweep_stale_events();
    void transmitData(const E_CHANNEL_TRANSMITDATA_TYPE &channelTransmitDataType, void *pData, UINT32 iLen);
    void dataCallback(const BYTE *pData, UINT32 iLen);
    void setDataCallback(receive_data_callback func);

    void triggerEntityPosAttDataBufToSend();
    void triggerSensorDataBufToSend();
    void clearRuntimeBuffers();
    void transmitEntityPosData(const uint64_t& id, const double& lat, const double& lon);

    void transmitEntityPosAttData_poi_res(const TYPE_ULID& instagentid,
                                          const double& lat,
                                          const double& lon,
                                          const double& alt,
                                          const int& ref,
                                          const double& roll,
                                          const double& pitch,
                                          const double& yaw,
                                          const double &speed,
                                          const UINT64 &param1,
                                          const UINT64 &param2,
                                          const E_ENTITY_PROPERTY& e_sensor_preoperty,
                                          const bool& bClear);

    void transmitEntityPosAttData(iagnt::Instagent * pAgent,
                                  const TYPE_ULID& instagentid,
                                  const QString &m_agentKeyword,
                                  const TYPE_ULID& _agentEntityId,
                                  const double& lat,
                                  const double& lon,
                                  const double& alt,
                                  const int& ref,
                                  const double& roll,
                                  const double& pitch,
                                  const double& yaw,
                                  const double &speed,
                                  const double &curdist,
                                  const double &sumdist,
                                  const double &fuel,
                                  const double& cost,
                                  const E_ENTITY_PROPERTY& e_sensor_preoperty,
                                  const bool& bClear,
                                  const bool& bAttached);

    void transmitEntityPosAttDataToBuf(const TYPE_ULID& instagentid,
                                       const double& lat,
                                       const double& lon,
                                       const double& alt,
                                       const int& ref,
                                       const double& roll,
                                       const double& pitch,
                                       const double& yaw,
                                       const double &speed,
                                       const double &curdist,
                                       const double &sumdist,
                                       const double &fuel,
                                       const double &cost,
                                       const E_ENTITY_PROPERTY& e_sensor_preoperty,
                                       const uint64_t &agentEntityId,
                                       const bool& bClear,
                                       const bool& bAttached,
                                       const uint64_t &parentid);

    void transmitSpaceSensorData(const TYPE_ULID& instagentid,
                                 const TYPE_ULID& sensingmediaid,
                                 const UINT16& field_media_id,
                                 const TYPE_ULID& sensingmedia_modsig_id,
                                 const double& lat,
                                 const double& lon,
                                 const double& alt,
                                 const int& ref,
                                 const double& roll,
                                 const double& pitch,
                                 const double& yaw,
                                 const bool& bClear);

    void transmitCarteXYSpaceSensorListData(const TYPE_ULID& instagentid,
                                            const TYPE_ULID& sensingmediaid,
                                            const UINT16& field_media_id,
                                            const TYPE_ULID& sensingmedia_modsig_id,
                                            uint8_t usage_type,
                                            const std::vector<LAT_LNG>& latlons,
                                            const UINT32& abstProfileResolution,
                                            const double& lat,
                                            const double& lon,
                                            const double& alt,
                                            const int& ref,
                                            const double& roll,
                                            const double& pitch,
                                            const double& yaw,
                                            const bool& bClear,
                                            HEXIDX_ARRAY &h3indexlist,
                                            std::vector<transdata_param_seq_polygon> &_polygon,
                                            double &sensor_direction_pitch,
                                            double &_sensor_direction_azimuth);

    void transmitLatLngSpaceSensorListData(const TYPE_ULID& instagentid,
                                           const TYPE_ULID& sensingmediaid,
                                           const UINT16& field_media_id,
                                           const TYPE_ULID& sensingmedia_modsig_id,
                                           uint8_t usage_type,
                                           const std::vector<std::vector<LAT_LNG>>& abstProfileLonLat,
                                           const UINT32& abstProfileResolution,
                                           const double& lat,
                                           const double& lon,
                                           const double& alt,
                                           const int& ref,
                                           const double& roll,
                                           const double& pitch,
                                           const double& yaw,
                                           const bool& bClear);

    void transmitSensorData(const TYPE_ULID& instagentid,
                            const TYPE_ULID& sensingmedia_modsig_id,
                            const UINT16& field_media_id,
                            const TYPE_ULID& modsig_id,
                            const double& lat,
                            const double& lon,
                            const HEXIDX_ARRAY& hexidxslist,
                            const std::vector<transdata_param_seq_polygon> &_polygon,
                            const double &direction_pitch,
                            const double &direction_azimuth,
                            const ifldmd::InstSensingMediaSettingsBase *pInstSensingMediaSettingsBase,
                            const uint8_t& usage_type,
                            const int& slient_time_gap,
                            ifldmd::InstSensingMedia *smd = nullptr);

    void transmitSensorDataToBuf(const TYPE_ULID& instagentid,
                                 const TYPE_ULID& sensingmedia_modsig_id,
                                 const UINT16& field_media_id,
                                 const TYPE_ULID& modsig_id,
                                 const double& lat,
                                 const double& lon,
                                 const HEXIDX_ARRAY& hexidxslist,
                                 const std::vector<transdata_param_seq_polygon> &_polygon,
                                 const double &direction_pitch,
                                 const double &direction_azimuth,
                                 const ifldmd::InstSensingMediaSettingsBase * pInstSensingMediaSettingsBase,
                                 const uint8_t& usage_type,
                                 const int& slient_time_gap);



    void updateAgentRelationInfo(const msg::AgentRelationInfo::msg_AgentInfo &src,
                                 const msg::AgentRelationInfo::msg_AgentInfo &dst,
                                 const ::msg::AgentRelationInfo::E_RELATIONTYPE & relationType,
                                 const ::msg::AgentRelationInfo::E_REFRESHTYPE& refreshtype,
                                 const double &distance,
                                 const UINT8 &_wave_usage);



    void updateCommStackFrameResultInfo(const ::msg::CommStackFrameResultElement::msg_CommStackFrameResultElement& _CommStackFrameResultInfo);



    double longitude_scale(double lat);

    void xy2lonlat(double x,
                   double y,
                   double origin_loni,
                   double origin_lati,
                   double &loni,
                   double &lati);

    void lonlat2xy(double loni,
                   double lati,
                   double origin_loni,
                   double origin_lati,
                   double &x,
                   double &y);


    LAT_LNG rotatePoint(const LAT_LNG& p, const LAT_LNG& o, double angleInDegrees);


    TransmitManager *ptransmitmanager() const;

private:
    QThread *m_ptransmitmanagerThread;
    TransmitManager *m_ptransmitmanager;
    receive_data_callback m_func;
    QString m_transmit_channel_str;
    PosDataCircularBuffer m_posDataCircularBuffer;
    SensorDataCircularBuffer m_sensorDataCircularBuffer;


    UINT64 m_pos_pack_index = 0;
    UINT64 m_sensor_pack_index = 0;
};
#endif // TRANSMITTOOL_H
