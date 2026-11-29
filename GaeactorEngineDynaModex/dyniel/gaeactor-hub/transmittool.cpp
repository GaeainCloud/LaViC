#pragma execution_character_set("utf-8")
#include "transmittool.h"
#include "gaeactor_transmit_interface.h"
#include "LocationHelper.h"
#include "transmitmanager.h"
#include "loghelper.h"
#include "settingsconfig.h"
#include "InstFieldMediaGlobals.h"
#include "easy/profiler.h"
#include "head_define.h"
#include "src/OriginalDateTime.h"
#include "configmanager.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstSensingMedia.h"
#include "runningmodeconfig.h"
#include "./datadriver/driverpool.h"
#include "DynamicsBase.h"
#include "Instagent.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QTextStream>
#include <algorithm>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <unistd.h>

#include "gaeactor_processor_interface.h"
#include "DemCalculator.h"

#define M_PI 3.14159265358979323846
//为场数据缓冲区分配50M缓冲
#define SENSOR_DATA_BUFFER_SIZE (50*1024*1024)

//#define DISABLE_IOX

namespace {
constexpr const char* kPx4CtbrDynamicsClassName = "iagnt_dynamics_px4_ctbr";
#ifndef LAVIC_OODA_CHAIN_LOG_COMPILED
#define LAVIC_OODA_CHAIN_LOG_COMPILED 0
#endif

bool lavic_env_enabled(const char* name)
{
    const char* value = std::getenv(name);
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}

bool lavic_env_disabled(const char* name)
{
    const char* value = std::getenv(name);
    if(!value || value[0] == '\0')
    {
        return false;
    }
    const QString text = QString::fromLocal8Bit(value).trimmed().toLower();
    return text == QStringLiteral("0") ||
           text == QStringLiteral("false") ||
           text == QStringLiteral("off");
}

bool lavic_posatt_buffered_enabled()
{
    if(lavic_env_disabled("LAVIC_POSATT_BUFFERED"))
    {
        return false;
    }
    return !lavic_env_disabled("LAVIC_HIGH_SPEED_POSATT_BUFFERED");
}

UINT64 lavic_env_uint64(const char* name, UINT64 default_value, UINT64 min_value, UINT64 max_value)
{
    const char* value = std::getenv(name);
    if(value && value[0] != '\0')
    {
        char* end = nullptr;
        const unsigned long long parsed = std::strtoull(value, &end, 10);
        if(end != value)
        {
            return std::min(max_value, std::max(min_value, static_cast<UINT64>(parsed)));
        }
    }
    return default_value;
}

UINT64 lavic_smdinfo_publish_interval_ms()
{
    return lavic_env_uint64("LAVIC_RUNTIME_SMDINFO_PUBLISH_INTERVAL_MS", 100, 10, 2000);
}

bool lavic_smdinfo_throttle_enabled()
{
    return !lavic_env_disabled("LAVIC_SMDINFO_THROTTLE");
}

bool lavic_should_publish_smdinfo(const TYPE_ULID &instagentid,
                                  const TYPE_ULID &sensingmedia_modsig_id,
                                  const UINT16 &field_media_id,
                                  const TYPE_ULID &modsig_id,
                                  const uint8_t &usage_type,
                                  bool force)
{
    if(force || !lavic_smdinfo_throttle_enabled())
    {
        return true;
    }

    static QMutex smdinfo_publish_mutex;
    static std::unordered_map<std::string, qint64> last_publish_by_key;

    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    const UINT64 interval_ms = lavic_smdinfo_publish_interval_ms();
    const std::string key = std::to_string(instagentid) + "|" +
                            std::to_string(sensingmedia_modsig_id) + "|" +
                            std::to_string(field_media_id) + "|" +
                            std::to_string(modsig_id) + "|" +
                            std::to_string(static_cast<int>(usage_type));

    QMutexLocker locker(&smdinfo_publish_mutex);
    auto itor = last_publish_by_key.find(key);
    if(itor != last_publish_by_key.end() &&
       now_ms >= itor->second &&
       static_cast<UINT64>(now_ms - itor->second) < interval_ms)
    {
        return false;
    }

    last_publish_by_key[key] = now_ms;
    return true;
}

bool lavic_ooda_chain_log_enabled()
{
    if(!LAVIC_OODA_CHAIN_LOG_COMPILED)
    {
        return false;
    }
    const char* disabled = std::getenv("LAVIC_OODA_CHAIN_DISABLED");
    if(disabled && disabled[0] != '\0' && !(disabled[0] == '0' && disabled[1] == '\0'))
    {
        return false;
    }
    return lavic_env_enabled("LAVIC_OODA_CHAIN_FILE_LOG")
        || lavic_env_enabled("LAVIC_DEBUG_OODA_CHAIN")
        || lavic_env_enabled("LAVIC_DEBUG_COVERAGE_ECHO");
}

QString lavic_ooda_chain_log_path()
{
    const char* configured = std::getenv("LAVIC_OODA_CHAIN_LOG_FILE");
    if(configured && configured[0] != '\0')
    {
        return QString::fromLocal8Bit(configured);
    }
    const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
    if(log_dir && log_dir[0] != '\0')
    {
        return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_ooda_chain.log"));
    }
    return QStringLiteral("lavic_ooda_chain.log");
}

void append_lavic_ooda_chain_log(const QString& stage, const QString& detail)
{
    if(!lavic_ooda_chain_log_enabled())
    {
        return;
    }

    static QMutex log_mutex;
    QMutexLocker locker(&log_mutex);

    const QString path = lavic_ooda_chain_log_path();
    const QFileInfo file_info(path);
    if(!file_info.absolutePath().isEmpty())
    {
        QDir().mkpath(file_info.absolutePath());
    }

    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        return;
    }

    QTextStream stream(&file);
    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    stream << now_ms
           << " pid=" << static_cast<qulonglong>(getpid())
           << " [lavic_ooda_chain] stage=" << stage
           << " " << detail
           << " utc_ms=" << now_ms << "\n";
    if(lavic_env_enabled("LAVIC_OODA_CHAIN_FLUSH_EACH_LINE"))
    {
        stream.flush();
        file.flush();
    }
}

QString lavic_h3_list_for_log(const HEXIDX_ARRAY& hexidxslist)
{
    if(hexidxslist.empty())
    {
        return QStringLiteral("[]");
    }

    QString text;
    QTextStream stream(&text);
    stream << "[";
    const int total = static_cast<int>(hexidxslist.size());
    const int full_limit = 64;
    const int head_count = 16;
    const int tail_count = 8;
    if(total <= full_limit)
    {
        for(int i = 0; i < total; ++i)
        {
            if(i > 0)
            {
                stream << ",";
            }
            stream << static_cast<qulonglong>(hexidxslist.at(i));
        }
    }
    else
    {
        for(int i = 0; i < head_count; ++i)
        {
            if(i > 0)
            {
                stream << ",";
            }
            stream << static_cast<qulonglong>(hexidxslist.at(i));
        }
        stream << ",...(" << total << "),";
        for(int i = total - tail_count; i < total; ++i)
        {
            if(i > total - tail_count)
            {
                stream << ",";
            }
            stream << static_cast<qulonglong>(hexidxslist.at(i));
        }
    }
    stream << "]";
    return text;
}

bool lavic_is_echo_source_usage_for_coverage(uint8_t usage)
{
    return usage == static_cast<uint8_t>(ifldmd::WAVE_PTY_USAGE_DETECTION) ||
           usage == static_cast<uint8_t>(ifldmd::WAVE_PTY_USAGE__INFRARED) ||
           usage == static_cast<uint8_t>(ifldmd::WAVE_PTY_USAGE_SHOCKWAVE);
}

bool isPx4CtbrDynamics(iagnt::Instagent* agent, iagnt::DynamicsBase* dynamics)
{
    if(dynamics && dynamics->inherits(kPx4CtbrDynamicsClassName))
    {
        return true;
    }

    if(!agent)
    {
        return false;
    }

    const QString dynamicsKey = agent->current_dynamics_keyname();
    return dynamicsKey.compare(QStringLiteral("iagnt_dynamics_px4_ctbr"), Qt::CaseInsensitive) == 0
        || dynamicsKey.compare(QStringLiteral("PX4CTBR"), Qt::CaseInsensitive) == 0;
}

E_ENTITY_PROPERTY withPx4CtbrCrashStatus(iagnt::Instagent* agent, E_ENTITY_PROPERTY entity_property)
{
    if(!agent)
    {
        return entity_property;
    }

    auto dynamics = agent->current_dynamics_or_null();
    if(!isPx4CtbrDynamics(agent, dynamics))
    {
        return entity_property;
    }

    const bool dynamicsExited = dynamics && dynamics->working_status() == iagnt::AgentDynamicsWorkingExited;
    const bool crashStop = agent->lifespan_status() == iagnt::AgentLifeSpanExited
        && agent->get_lifespan_status() == iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP;
    if(dynamicsExited || crashStop)
    {
        PROPERTY_SET_RESERVED(entity_property, AGENT_ENTITY_PROPERTY_RESERVED_CRASHED);
    }
    return entity_property;
}
}

TransTool::TransTool(const QString &transmit_channel_str, QObject *parent)
    :QObject(parent),
    m_ptransmitmanagerThread(nullptr),
    m_ptransmitmanager(nullptr),
    m_transmit_channel_str(transmit_channel_str)
{
    m_posDataCircularBuffer.init();

    m_sensorDataCircularBuffer.init(SENSOR_DATA_BUFFER_SIZE);

#ifndef DISABLE_IOX
    m_ptransmitmanager = new TransmitManager(m_transmit_channel_str);
    m_ptransmitmanagerThread = new QThread();
    m_ptransmitmanager->moveToThread(m_ptransmitmanagerThread);
    m_ptransmitmanager->setDataCallback(std::bind(&TransTool::dataCallback, this, std::placeholders::_1, std::placeholders::_2));
    m_ptransmitmanagerThread->start(QThread::TimeCriticalPriority);
#endif
    //to do
#if defined(_MSC_VER) || defined(WIN64) || defined(_WIN64) || defined(__WIN64__) || defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
    DemCalculator::init_demservice_elevation_path("E:/Gaea/bin/win64/data/HGT");
#else
    DemCalculator::init_demservice_elevation_path("/home/lavic/core/serviceData/data/HGT");
#endif
}

TransTool::~TransTool()
{
    if(m_ptransmitmanagerThread)
    {
        m_ptransmitmanagerThread->quit();
        m_ptransmitmanagerThread->wait();
        m_ptransmitmanagerThread->deleteLater();
    }

    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->deleteLater();
    }
}

void TransTool::start()
{
    if(m_ptransmitmanager)
    {
        quint16 port =  SettingsConfig::getInstance().gaeactor_hub_websocketport();
        m_ptransmitmanager->start(port);
    }
}

void TransTool::stop()
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->stop();
    }
}

void TransTool::transHearbeat()
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->transHearbeat();
    }
}

void TransTool::transCommSnr()
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->transCommSnr();
    }
}

void TransTool::refreshEdge()
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->refreshEdge();
    }
}

void TransTool::syncBinaryData()
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->syncBinaryData();
    }
}



void TransTool::transSimParams()
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->transSimParams();
    }
}

void TransTool::appendActorTypes(uint64_t idsnnum, const QString &nametype)
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->appendActorTypes(idsnnum,nametype);
    }
}

void TransTool::sendBinaryData(const BYTE *pOrignaldata, const UINT32 &iOrignallen)
{
    if(m_ptransmitmanager)
    {
        return m_ptransmitmanager->sendBinaryData(pOrignaldata,iOrignallen);
    }
}

void TransTool::sendBinaryDataSlot(const QByteArray &by)
{
    if(m_ptransmitmanager)
    {
        int itotalsize = sizeof(uint32_t)+sizeof(uint32_t)+by.size();

        ::msg::SimParamsInfo::msg_BinaryData _binarydata;
        _binarydata.set_binarysize(itotalsize);
        _binarydata.mutable_binarydata()->resize(itotalsize);
        char* pdataptr = _binarydata.mutable_binarydata()->data();
        m_ptransmitmanager->packdata_calc_crc(pdataptr, (const BYTE *)by.data(), by.size());
        return m_ptransmitmanager->sendBinaryDataSlot(std::move(_binarydata));
    }
}


CHANNEL_INFO* TransTool::applyforShareChannel()
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->applyforShareChannel();
    }
    return nullptr;
}

void* TransTool::loanTransmitBuffer(const CHANNEL_INFO* channelinfo,UINT32 iLen)
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->loanTransmitBuffer(channelinfo,iLen);
    }
    return nullptr;
}

void TransTool::publish(const CHANNEL_INFO* channelinfo)
{
    if(m_ptransmitmanager)
    {
        return m_ptransmitmanager->publish(channelinfo);
    }
}

void TransTool::deal_step_refresh_event()
{
    if(m_ptransmitmanager)
    {
        return m_ptransmitmanager->deal_step_refresh_event();
    }
}

void TransTool::sweep_stale_events()
{
    if(m_ptransmitmanager)
    {
        return m_ptransmitmanager->sweep_stale_events();
    }
}


void TransTool::transmitData(const E_CHANNEL_TRANSMITDATA_TYPE &channelTransmitDataType,void * pData, UINT32 iLen)
{
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->transmitData(channelTransmitDataType, pData, iLen);
    }
}

void TransTool::dataCallback(const BYTE *pData, UINT32 iLen)
{
    EASY_FUNCTION(profiler::colors::Navy)
    m_func(pData, iLen);
}

void TransTool::setDataCallback(receive_data_callback func)
{
    m_func = std::move(func);
}

void TransTool::clearRuntimeBuffers()
{
    m_posDataCircularBuffer.reset();
    m_sensorDataCircularBuffer.reset();
    if(m_ptransmitmanager)
    {
        m_ptransmitmanager->clearRuntimeBuffers();
    }
}

void TransTool::triggerEntityPosAttDataBufToSend()
{
    if(!m_ptransmitmanager)
    {
        return;
    }
    auto deal_send_pre = [&](const UINT32& pre_send_num){
        size_t itotalsize = sizeof(transdata_posatt_hexidx)*pre_send_num;

        CHANNEL_INFO* publisherchannel = m_ptransmitmanager->applyforShareChannel();
        void * usrpayload = m_ptransmitmanager->loanTransmitBuffer(publisherchannel, itotalsize);

        if(usrpayload)
        {
            E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POSATT_ARRAY;
            BYTE *pDstData = reinterpret_cast<BYTE*>(usrpayload);
            memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
            memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &itotalsize, sizeof(UINT32));
            transdata_posatt_hexidx* ptransdata_posatt_hexidx = reinterpret_cast<transdata_posatt_hexidx*>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
            memset(ptransdata_posatt_hexidx,0,itotalsize);
#if 0
            for(int i = 0 ;i < pre_send_num;i++)
            {
                ptransdata_posatt_hexidx = ptransdata_posatt_hexidx+i;
                m_posDataCircularBuffer.read_data(ptransdata_posatt_hexidx);
            }
#else
            m_posDataCircularBuffer.read_data(ptransdata_posatt_hexidx, pre_send_num);
#endif

//            QString TRACESTR = QString("triggerSensorDataBufToSend publish packsize:%1 bytes:%2  %3kb")
//                                   .arg(QString::number(pre_send_num))
//                                   .arg(QString::number(itotalsize))
//                                   .arg(QString::number((double)(itotalsize)/1024.0f));

//            LOG_PRINT_STR_EX(TRACESTR);
#ifndef USING_GAEACTOR_EXPORT_LIB
            m_ptransmitmanager->publish(publisherchannel);
#else
            m_ptransmitmanager->transmitData(channelTransmitDataType, usrpayload, itotalsize);
#endif

        }
        else
        {
            LOG_PRINT_STR_EX("triggerEntityPosAttDataBufToSend can't publish");
        }
    };
    UINT32 ipackcount = m_posDataCircularBuffer.get_buffer_packs_count();
#ifdef _MSC_VER
    UINT32 pre_num = 500;
#else
    UINT32 pre_num = 250;
#endif
    UINT32 c = ipackcount % pre_num;
    UINT32 times = ipackcount/pre_num;
    UINT32 j = 0;
    for(j = 0; j < times; j++)
    {
        deal_send_pre(pre_num);
    }

    if(c>0)
    {
        deal_send_pre(c);
    }
}

//#define READ_PRE_BLOCK
void TransTool::triggerSensorDataBufToSend()
{
    if(nullptr == m_ptransmitmanager)
    {
        return;
    }
    auto deal_send_pre = [&](std::list<UINT32>& _packslenlist, const UINT32& pre_send_num){

#ifdef READ_PRE_BLOCK
        std::list<UINT32> _packslenlist_tmp;
#endif
        size_t itotalsize = sizeof(UINT32);
        for(int ipackindex = 0; ipackindex < pre_send_num; ipackindex++)
        {
            itotalsize += _packslenlist.front();
#ifdef READ_PRE_BLOCK
            _packslenlist_tmp.push_back(_packslenlist.front());
#endif
            _packslenlist.pop_front();
        }

        //size_t isize = sizeof(transdata_wave_smd_hexidx);

        CHANNEL_INFO* publisherchannel = m_ptransmitmanager->applyforShareChannel();
        void * usrpayload = m_ptransmitmanager->loanTransmitBuffer(publisherchannel, itotalsize);

        if(usrpayload)
        {
            E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_SENSOR_ARRAY;
            BYTE *pDstData = reinterpret_cast<BYTE*>(usrpayload);
            memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
            memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &itotalsize, sizeof(UINT32));

            BYTE * pTransdata_ptr = reinterpret_cast<BYTE*>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
            memset(pTransdata_ptr,0,itotalsize);

            UINT32 *ipackcount = reinterpret_cast<UINT32*>(pTransdata_ptr);
            memcpy(ipackcount, &pre_send_num, sizeof(UINT32));

            SensorDataCircularBuffer::TRANS_SENSOR_DATA_PTR pDataArray = reinterpret_cast<SensorDataCircularBuffer::TRANS_SENSOR_DATA_PTR>(pTransdata_ptr + sizeof(UINT32));

#ifdef READ_PRE_BLOCK
            for(int i = 0 ;i < pre_send_num;i++)
            {
                m_sensorDataCircularBuffer.read_data(pDataArray, _packslenlist.front());
                pDataArray = pDataArray + _packslenlist.front();
                _packslenlist.pop_front();
            }
#else
            m_sensorDataCircularBuffer.read_data_direct(pDataArray, itotalsize - sizeof(UINT32), pre_send_num);
#endif


//            QString TRACESTR = QString("triggerSensorDataBufToSend publish packsize:%1 bytes:%2  %3kb")
//                                   .arg(QString::number(pre_send_num))
//                                   .arg(QString::number(itotalsize))
//                                   .arg(QString::number((double)(itotalsize)/1024.0f));

//            LOG_PRINT_STR_EX(TRACESTR);

#ifndef USING_GAEACTOR_EXPORT_LIB
            m_ptransmitmanager->publish(publisherchannel);
#else
            m_ptransmitmanager->transmitData(channelTransmitDataType, usrpayload, itotalsize);
#endif
        }
        else
        {
            LOG_PRINT_STR_EX("triggerSensorDataBufToSend can't publish");
        }
    };
    std::list<UINT32> _packslenlist;
    m_sensorDataCircularBuffer.get_buffer_packs_len(_packslenlist);
    UINT32 ipackcount = _packslenlist.size();

#ifdef _MSC_VER
    UINT32 pre_num = 100;
#else
    UINT32 pre_num = 50;
#endif
    UINT32 c = ipackcount % pre_num;
    UINT32 times = ipackcount/pre_num;
    UINT32 j = 0;
    for(j = 0; j < times; j++)
    {
        deal_send_pre(_packslenlist, pre_num);
    }
    if(c > 0)
    {
        deal_send_pre(_packslenlist, c);
    }
}


void TransTool::transmitEntityPosData(const uint64_t &id, const double &lat, const double &lon)
{
    if(nullptr == m_ptransmitmanager)
    {
        return;
    }
    auto channelinfo = m_ptransmitmanager->applyforShareChannel();
    size_t isize = sizeof(transdata_pos_hexidx);
    void * usrpayload = m_ptransmitmanager->loanTransmitBuffer(channelinfo, isize);
    if (usrpayload)
    {
        E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POS;
        BYTE* pDstData = reinterpret_cast<BYTE*>(usrpayload);
        memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
        memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &isize, sizeof(UINT32));
        transdata_pos_hexidx* pData = reinterpret_cast<transdata_pos_hexidx*>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
        memset(pData, 0, isize);

        pData->PARAM_protocol_head.PARAM_source_ulid = id;
        H3INDEX h3index; 
        {
#if 1
            UINT8 entity_max_resolution = INDEX_MAPPING_RESOLUTION_ENTITY_POS;
#else
            UINT8 entity_max_resolution = gaeactorenvironment::GaeactorProcessorInterface::getInstance().get_using_max_resolution();
#endif // 0
            LocationHelper::getIndexInfo(h3index, lat, lon, entity_max_resolution);
        }
#ifdef TRANS_INDEX_TIMESTAMP
        pData->PARAM_payload_pos_hexidx.PARAM_pos_pack_index = m_pos_pack_index++;
        pData->PARAM_payload_pos_hexidx.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        pData->PARAM_payload_pos_hexidx.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
        pData->PARAM_payload_pos_hexidx.PARAM_pos_hexidx = h3index;
        pData->PARAM_payload_pos_hexidx.PARAM_latitude = lat*LON_LAT_ACCURACY;
        pData->PARAM_payload_pos_hexidx.PARAM_longitude = lon*LON_LAT_ACCURACY;

#ifndef USING_GAEACTOR_EXPORT_LIB
        m_ptransmitmanager->publish(channelinfo);
#else
        m_ptransmitmanager->transmitData(channelTransmitDataType, usrpayload, isize);
#endif
    }
}

void TransTool::transmitEntityPosAttData_poi_res(const TYPE_ULID &instagentid, const double &lat, const double &lon, const double &alt, const int &ref, const double &roll, const double &pitch, const double &yaw, const double &speed, const UINT64 &param1, const UINT64 &param2, const E_ENTITY_PROPERTY &e_sensor_preoperty, const bool &bClear)
{
#if 0
    transmitEntityPosAttDataToBuf(instagentid, lat, lon, alt, ref, roll, pitch, yaw,speed, curdist, sumdist, e_sensor_preoperty, bClear);
#else

    //        std::cout.precision(17);
    //    std::cout <<"["<< lon << " , " << lat << "]," << std::endl;
    auto channelinfo = m_ptransmitmanager->applyforShareChannel();
    size_t isize = sizeof(transdata_posatt_hexidx);
    void * usrpayload = m_ptransmitmanager->loanTransmitBuffer(channelinfo, isize);
    if(usrpayload)
    {
        E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POSATT;
        BYTE *pDstData = reinterpret_cast<BYTE*>(usrpayload);
        memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
        memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &isize, sizeof(UINT32));
        transdata_posatt_hexidx *pData = reinterpret_cast<transdata_posatt_hexidx *>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
        memset(pData,0,isize);

        pData->PARAM_protocol_head.PARAM_source_ulid = instagentid;
        H3INDEX h3index = 0;
        if(!bClear)
        {
            {
#if 1
                UINT8 entity_max_resolution = INDEX_MAPPING_RESOLUTION_ENTITY_POS;
#else
                UINT8 entity_max_resolution = gaeactorenvironment::GaeactorProcessorInterface::getInstance().get_using_max_resolution();
#endif // 0
                LocationHelper::getIndexInfo(h3index, lat, lon, entity_max_resolution);
            }
        }
#ifdef TRANS_INDEX_TIMESTAMP
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pos_pack_index = m_pos_pack_index++;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_sensor_property = e_sensor_preoperty;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pos_hexidx = h3index;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_latitude = lat*LON_LAT_ACCURACY;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_longitude = lon*LON_LAT_ACCURACY;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_amsl = alt*1000;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_ref = ref;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_roll = roll;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pitch = pitch;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_yaw = yaw;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_speed = speed*1000;

        memcpy((BYTE*)pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved, &param1, sizeof(UINT64));
        memcpy((BYTE*)(pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved) + sizeof(UINT64), &param2, sizeof(UINT64));

#ifndef USING_GAEACTOR_EXPORT_LIB
        m_ptransmitmanager->publish(channelinfo);
#else
        m_ptransmitmanager->transmitData(channelTransmitDataType, usrpayload, isize);
#endif
    }
    else
    {
        LOG_PRINT_STR_EX("triggerEntityPosAttDataBufToSend can't publish");
    }
#endif
}

void TransTool::transmitEntityPosAttData(iagnt::Instagent * pAgent,const TYPE_ULID& instagentid,const QString& m_agentKeyword, const TYPE_ULID& _agentEntityId, const double& lat, const double& lon, const double& alt, const int& ref, const double& roll, const double& pitch, const double& yaw, const double & speed, const double &curdist, const double &sumdist, const double &fuel, const double& cost, const E_ENTITY_PROPERTY& e_sensor_preoperty, const bool& bClear, const bool &bAttached)
{
#ifdef ENABLE_TRACE_LOG_LEVEL_STEP_UPDATE
    {
        std::stringstream ss;
        ss <<"event_driver_trigger update pos iid"<<instagentid<<" "<<(bClear ?" 0 ":" 1 ");
        TRACE_LOG_PRINT_EX2(ss);
    }
#endif
    UINT64 PARAM_attached_parent_agentid = 0;
    if(bAttached && pAgent && pAgent->mounting_parent() != nullptr)
    {
        PARAM_attached_parent_agentid = pAgent->mounting_parent()->agentId();
    }

    const E_ENTITY_PROPERTY entity_property = withPx4CtbrCrashStatus(pAgent, e_sensor_preoperty);

    auto collect_position_record=[&]()
    {
        if(runningmode::RunningModeConfig::getInstance().should_collect_agent_position_record())
        {
            EASY_FUNCTION(profiler::colors::DarkRed)

            ::msg::DebugInfo::msg_Debug_Agent_Pos _msg_Trans_pos;
            _msg_Trans_pos.set_time_step(geactorhub::ConfigManager::getInstance().dt());
            _msg_Trans_pos.set_path_length(curdist);
            _msg_Trans_pos.set_longitude(lon);
            _msg_Trans_pos.set_latitude(lat);
            _msg_Trans_pos.set_amsl(alt);
            _msg_Trans_pos.set_ref(ref);
            _msg_Trans_pos.set_roll(roll);
            _msg_Trans_pos.set_pitch(pitch);
            _msg_Trans_pos.set_yaw(yaw);
            _msg_Trans_pos.set_speed(speed);
            const QString dynamics_key = pAgent ? pAgent->current_dynamics_keyname() : QString();
            _msg_Trans_pos.set_agentkeyword(m_agentKeyword.toStdString()+"_"+dynamics_key.toStdString());

            ::msg::DebugInfo::E_DEBUG_STATUS_TYPE missionable = ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_UNKNOWN;
            ::msg::DebugInfo::E_DEBUG_STATUS_TYPE isnavigating = ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_UNKNOWN;
            iagnt::AgentLifeSpan  working_AgentLifeSpanstatus = iagnt::AgentLifeSpanInValid;
            iagnt::Instagent::E_LIFESPAN_STATUS  clear_AgentLifeSpanstatus = iagnt::Instagent::E_LIFESPAN_STATUS_INVALID;
            if(pAgent)
            {
                missionable = pAgent->missionable() ? ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE : ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE;
                auto dynamics = pAgent->current_dynamics_or_null();
                if(dynamics)
                {
                    isnavigating = dynamics->is_navigating() ? ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE : ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE;
                }

                working_AgentLifeSpanstatus = pAgent->lifespan_status();
                clear_AgentLifeSpanstatus = pAgent->get_lifespan_status();
            }

            _msg_Trans_pos.set_ismissionable(missionable);
            _msg_Trans_pos.set_isnavigating(isnavigating);
            _msg_Trans_pos.set_working_lifespan_status(working_AgentLifeSpanstatus);
            _msg_Trans_pos.set_clear_lifespan_status(clear_AgentLifeSpanstatus);
            if(pAgent && pAgent->mounting_parent() != nullptr)
            {
                _msg_Trans_pos.set_parent(pAgent->mounting_parent()->instagent_id());
            }
            else
            {
                _msg_Trans_pos.set_parent(0);
            }

            geactorhub::DriverPool::getInstance().append_debug_postionvar(::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_POS,instagentid, std::move(_msg_Trans_pos));
        }
    };

    const bool buffered_posatt =
        !bClear &&
        lavic_posatt_buffered_enabled();
    if(buffered_posatt)
    {
        transmitEntityPosAttDataToBuf(instagentid,
                                      lat,
                                      lon,
                                      alt,
                                      ref,
                                      roll,
                                      pitch,
                                      yaw,
                                      speed,
                                      curdist,
                                      sumdist,
                                      fuel,
                                      cost,
                                      entity_property,
                                      _agentEntityId,
                                      bClear,
                                      bAttached,
                                      PARAM_attached_parent_agentid);
        if(!bAttached)
        {
            collect_position_record();
        }
        return;
    }

    auto channelinfo = m_ptransmitmanager->applyforShareChannel();
    size_t isize = sizeof(transdata_posatt_hexidx);
    void * usrpayload = m_ptransmitmanager->loanTransmitBuffer(channelinfo, isize);
    if(usrpayload)
    {
        E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_POSATT;
        BYTE *pDstData = reinterpret_cast<BYTE*>(usrpayload);
        memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
        memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &isize, sizeof(UINT32));
        transdata_posatt_hexidx *pData = reinterpret_cast<transdata_posatt_hexidx *>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
        memset(pData,0,isize);

        pData->PARAM_protocol_head.PARAM_source_ulid = instagentid;
        H3INDEX h3index = 0;
        if(!bClear)
        {
            {
#if 1
                UINT8 entity_max_resolution = INDEX_MAPPING_RESOLUTION_ENTITY_POS;
#else
                UINT8 entity_max_resolution = gaeactorenvironment::GaeactorProcessorInterface::getInstance().get_using_max_resolution();
#endif // 0
                LocationHelper::getIndexInfo(h3index, lat, lon, entity_max_resolution);
            }
        }
#ifdef TRANS_INDEX_TIMESTAMP
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pos_pack_index = m_pos_pack_index++;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_sensor_property = entity_property;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pos_hexidx = h3index;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_latitude = lat*LON_LAT_ACCURACY;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_longitude = lon*LON_LAT_ACCURACY;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_amsl = alt*1000;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_ref = ref;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_roll = roll;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pitch = pitch;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_yaw = yaw;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_speed = speed*1000;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_attached = bAttached;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_attached_parent_agentid = PARAM_attached_parent_agentid;


        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[0] = curdist*1000;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[1] = sumdist*1000;

        BYTE *PARAM_reserved_PTR = (BYTE*)(pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved);
        UINT64 *PARAM_agentEntityId = (UINT64 *)(PARAM_reserved_PTR + sizeof(INT32)*2);

        (*PARAM_agentEntityId) = _agentEntityId;

        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[4] = fuel*1000;
        pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[5] = cost*1000;

#ifndef USING_GAEACTOR_EXPORT_LIB
        m_ptransmitmanager->publish(channelinfo);
#else
        m_ptransmitmanager->transmitData(channelTransmitDataType, usrpayload, isize);
#endif

        if(!bClear && !bAttached)
        {
            collect_position_record();
        }
    }
    else
    {
        LOG_PRINT_STR_EX("triggerEntityPosAttDataBufToSend can't publish");
    }
}

void TransTool::transmitEntityPosAttDataToBuf(const TYPE_ULID& instagentid, const double& lat, const double& lon, const double& alt, const int& ref, const double& roll, const double& pitch, const double& yaw, const double &speed, const double &curdist, const double &sumdist, const double &fuel, const double &cost, const E_ENTITY_PROPERTY& e_sensor_preoperty, const uint64_t& agentEntityId, const bool& bClear, const bool &bAttached,\
                                              const uint64_t& parentid)
{
    H3INDEX h3index = 0;
    if(!bClear)
    {
        {
#if 1
            UINT8 entity_max_resolution = INDEX_MAPPING_RESOLUTION_ENTITY_POS;
#else
            UINT8 entity_max_resolution = gaeactorenvironment::GaeactorProcessorInterface::getInstance().get_using_max_resolution();
#endif // 0
            LocationHelper::getIndexInfo(h3index, lat, lon, entity_max_resolution);
        }

    }
    m_posDataCircularBuffer.write_data(instagentid,
                                       m_pos_pack_index++,
                                       h3index,
                                       lat,
                                       lon,
                                       alt,
                                       ref,
                                       roll,
                                       pitch,
                                       yaw,
                                       speed,
                                       curdist,
                                       sumdist,
                                       fuel,
                                       cost,
                                       e_sensor_preoperty,
                                       agentEntityId,
                                       bAttached,
                                       parentid);
}



void TransTool::transmitSpaceSensorData(const TYPE_ULID& instagentid, const TYPE_ULID& sensingmediaid, const UINT16& field_media_id, const TYPE_ULID& sensingmedia_modsig_id, const double& lat, const double& lon, const double& alt, const int& ref, const double& roll, const double& pitch, const double& yaw, const bool& bClear)
{
    if(bClear)
    {
        this->transmitSensorData(instagentid,sensingmediaid, field_media_id, sensingmedia_modsig_id, 0, 0, HEXIDX_ARRAY(), std::vector<transdata_param_seq_polygon>(),0.0,0.0,nullptr, 0, 1);
    }
    else
    {
        H3INDEX h3index;
        LocationHelper::getIndexInfo(h3index,lat,lon,INDEX_MAPPING_RESOLUTION_ENTITY_SPACE_POS);
        HEXIDX_ARRAY indexlist;
        indexlist.push_back(h3index);
        std::vector<std::tuple<H3INDEX, CellBoundary> > boundarys;
        LocationHelper::getIndexBoundary(boundarys, indexlist);
        std::vector<transdata_param_seq_polygon> _polygon;
        for (auto boundaryitem : boundarys)
        {
            CellBoundary boundary = std::get<1>(boundaryitem);
            for (int v = 0; v < boundary.numVerts; v++)
            {
                LAT_LNG latlng{LocationHelper::radianToDegree(boundary.verts[v].lat), LocationHelper::radianToDegree(boundary.verts[v].lng)};
                transdata_param_seq_polygon _polygon_pt{(LON_LAT_TYPE)(latlng.lng * LON_LAT_ACCURACY), (LON_LAT_TYPE)(latlng.lat * LON_LAT_ACCURACY), 0};
                _polygon.emplace_back(std::move(_polygon_pt));
            }
            if(boundary.numVerts != 0)
            {
                LAT_LNG latlng{LocationHelper::radianToDegree(boundary.verts[0].lat), LocationHelper::radianToDegree(boundary.verts[0].lng)};
                transdata_param_seq_polygon _polygon_pt{(LON_LAT_TYPE)(latlng.lng * LON_LAT_ACCURACY), (LON_LAT_TYPE)(latlng.lat * LON_LAT_ACCURACY), 0};
                _polygon.emplace_back(std::move(_polygon_pt));
            }
        }
        HEXIDX_ARRAY h3idexlist;
        LocationHelper::getIndexSubChildCells(h3idexlist, h3index,INDEX_MAPPING_RESOLUTION_ENTITY_SPACE_POS-1,INDEX_MAPPING_RESOLUTION_ENTITY_SPACE_POS);

        this->transmitSensorData(instagentid,sensingmediaid, field_media_id, sensingmedia_modsig_id, lat, lon, h3idexlist, _polygon,0.0,0.0,nullptr,ifldmd::WAVE_PTY_USAGE_SPACEOVLP, 255);
    }
}


const double PI = acos(-1);
const double EARTH_RADIUS = 6378137.0;

const float LATLON_TO_CM = 1.113195f;


double TransTool::longitude_scale(double lat)
{
    auto data_limit = [](double d, double v1, double v2) {
        if (d < v1)
        {
            return v1;
        }
        else if (d > v2)
        {
            return v2;
        }
        else
        {
            return d;
        }
    };
    //    double y;
    //    y=cos(lat/57.3);
    //    if(y<0.01) y=0.01;
    //    return y;

    const double DEG2RAD = 0.01745329251994329576923690768489;
    auto scale = cos(lat * DEG2RAD);
    const double llimit = 0.01000000000;
    const double ulimit = 1.00000000000;
    return data_limit(scale, llimit, ulimit);
}

void TransTool::xy2lonlat(double x,
               double y,
               double origin_loni,
               double origin_lati,
               double &loni,
               double &lati)
{
    // dx dy 单位为米 origin_lati、origin_lonti、lati、lonti单位为度
    double dlati = 0.0;
    double dloni = 0.0;

    dlati = x * 100 / LATLON_TO_CM;
    dloni = y * 100 / LATLON_TO_CM / longitude_scale(origin_lati);
    lati = (origin_lati*1.0e7 + dlati) / 1.0e7;
    loni = (origin_loni*1.0e7 + dloni) / 1.0e7;
}

void TransTool::lonlat2xy(double loni,
               double lati,
               double origin_loni,
               double origin_lati,
               double &x,
               double &y)
{
    //单位为m
    //    int lati_int=lati*1e7;
    //    int lonti_int=lonti*1e7;
    //    int origin_lonti_int=origin_lonti*1e7;
    //    int origin_lati_int=origin_lati*1e7;
    double lati_int = lati * 1e7;
    double loni_int = loni * 1e7;
    double origin_loni_int = origin_loni * 1e7;
    double origin_lati_int = origin_lati * 1e7;
    x = (lati_int - origin_lati_int) * LATLON_TO_CM / 100.0;
    y = (loni_int - origin_loni_int) * LATLON_TO_CM*longitude_scale(origin_lati) / 100.0;
}


LAT_LNG TransTool::rotatePoint(const LAT_LNG& p, const LAT_LNG& o, double angleInDegrees) {
    double angleInRadians = angleInDegrees * M_PI / 180.0;
    double x1 = p.lng - o.lng;
    double y1 = p.lat - o.lat;
    double x2 = x1 * cos(angleInRadians) - y1 * sin(angleInRadians);
    double y2 = x1 * sin(angleInRadians) + y1 * cos(angleInRadians);
    return {y2 + o.lat, x2 + o.lng};
}

TransmitManager *TransTool::ptransmitmanager() const
{
    return m_ptransmitmanager;
}

void TransTool::transmitLatLngSpaceSensorListData(const TYPE_ULID& instagentid,const TYPE_ULID& sensingmediaid,const UINT16& field_media_id, const TYPE_ULID& sensingmedia_modsig_id, uint8_t usage_type, const std::vector<std::vector<LAT_LNG>>& abstProfileLonLat, const UINT32& abstProfileResolution, const double& lat, const double& lon, const double& alt, const int& ref, const double& roll, const double& pitch, const double& yaw, const bool& bClear)
{
    EASY_FUNCTION(profiler::colors::Green)
    if(bClear)
    {
        this->transmitSensorData(instagentid,sensingmediaid, field_media_id, sensingmedia_modsig_id, 0, 0, HEXIDX_ARRAY(), std::vector<transdata_param_seq_polygon>(),0.0,0.0,nullptr, usage_type, 1);
    }
    else
    {

        HEXIDX_ARRAY h3indexlist;
        for(auto geolatlngs:abstProfileLonLat)
        {
            std::vector<LatLng> latlngs_boundary;
            latlngs_boundary.resize(geolatlngs.size());
            for (int i = 0; i < geolatlngs.size(); i++)
            {
                latlngs_boundary[i].lat = LocationHelper::degreeToRadian(geolatlngs.at(i).lat);
                latlngs_boundary[i].lng = LocationHelper::degreeToRadian(geolatlngs.at(i).lng);
            }
            HEXIDX_ARRAY hexidxslist;
#ifdef USING_TARGET_RESOLUTION
            LocationHelper::getPolygonResulutionIndex(hexidxslist, latlngs_boundary, INDEX_MAPPING_RESOLUTION_AREA_POS);
#else
            LocationHelper::getPolygonIndex(hexidxslist,latlngs_boundary,INDEX_MAX_SIZE);
#endif
            h3indexlist.insert(h3indexlist.end(),hexidxslist.begin(),hexidxslist.end());
        }

        std::vector<transdata_param_seq_polygon> _polygon;
        //        std::vector<std::tuple<H3INDEX, CellBoundary> > boundarys = LocationHelper::getIndexBoundary(h3indexlist);
        //        for (auto boundaryitem : boundarys)
        //        {
        //            CellBoundary boundary = std::get<1>(boundaryitem);
        //            for (int v = 0; v < boundary.numVerts; v++)
        //            {
        //                LAT_LNG latlng{LocationHelper::radianToDegree(boundary.verts[v].lat), LocationHelper::radianToDegree(boundary.verts[v].lng)};
        //                transdata_param_seq_polygon _polygon_pt{(LON_LAT_TYPE)(latlng.lng * LON_LAT_ACCURACY), (LON_LAT_TYPE)(latlng.lat * LON_LAT_ACCURACY), 0};
        //                _polygon.emplace_back(std::move(_polygon_pt));
        //            }
        //            if(boundary.numVerts != 0)
        //            {
        //                LAT_LNG latlng{LocationHelper::radianToDegree(boundary.verts[0].lat), LocationHelper::radianToDegree(boundary.verts[0].lng)};
        //                transdata_param_seq_polygon _polygon_pt{(LON_LAT_TYPE)(latlng.lng * LON_LAT_ACCURACY), (LON_LAT_TYPE)(latlng.lat * LON_LAT_ACCURACY), 0};
        //                _polygon.emplace_back(std::move(_polygon_pt));
        //            }
        //        }
        
        this->transmitSensorData(instagentid,sensingmediaid, field_media_id, sensingmedia_modsig_id, lat, lon, h3indexlist, _polygon,0.0,0.0,nullptr,ifldmd::WAVE_PTY_USAGE_SPACEOVLP-1, 0);
    }
}

void TransTool::transmitCarteXYSpaceSensorListData(const TYPE_ULID& instagentid,const TYPE_ULID& sensingmediaid,const UINT16& field_media_id, const TYPE_ULID& sensingmedia_modsig_id, uint8_t usage_type, const std::vector<LAT_LNG>& latlons, const UINT32& abstProfileResolution, const double& lat, const double& lon, const double& alt, const int& ref, const double& roll, const double& pitch, const double& yaw, const bool& bClear,HEXIDX_ARRAY &h3indexlist, std::vector<transdata_param_seq_polygon> &_polygon, double &sensor_direction_pitch,double &_sensor_direction_azimuth)
{
    EASY_FUNCTION(profiler::colors::Red)
    if(bClear)
    {
        h3indexlist.clear();
        _polygon.clear();
        this->transmitSensorData(instagentid,sensingmediaid, field_media_id, sensingmedia_modsig_id, 0, 0, h3indexlist, _polygon,0.0,0.0,nullptr, usage_type, 1);
    }
    else
    {

#if 0
        std::vector<LAT_LNG> _latlonlist;
        _latlonlist.resize(latlons.size());
        for(int i = 0; i < latlons.size(); i++)
        {
            auto item = latlons.at(i);
            double x = item.lng;
            double y = item.lat;
            double lonref = lon;
            double latref = lat;
            double loni;
            double lati;
            xy2lonlat(x, y, lonref, latref, loni, lati);
            LAT_LNG pttmp = LAT_LNG{lati,loni};
            LAT_LNG pt = rotatePoint(pttmp, LAT_LNG{lat,lon},270-yaw);
            _latlonlist[i].lat = pt.lat;
            _latlonlist[i].lng = pt.lng;
        }

//        h3indexlist = LocationHelper::getPolygonResulutionIndex(_latlonlist, abstProfileResolution);

        std::unordered_map<H3INDEX, bool> _exist;
        HEXIDX_ARRAY h3indexlist;
        h3indexlist.resize(_latlonlist.size());
        for (int i = 0; i < _latlonlist.size(); i++)
        {
            auto latlngitem = _latlonlist.at(i);
            H3INDEX h3index;
            LocationHelper::getIndexInfo(h3index, latlngitem.lat, latlngitem.lng, abstProfileResolution);
            auto _exist_itor = _exist.find(h3index);
            if(_exist_itor == _exist.end())
            {
                h3indexlist[i] = h3index;
            }
        }
#else
        h3indexlist.clear();
        std::unordered_map<H3INDEX, bool> _exist;
        h3indexlist.resize(latlons.size());
        for(int i = 0; i < latlons.size(); i++)
        {
            auto &item = latlons.at(i);
            LAT_LNG pttmp;
            xy2lonlat(item.lng+3.5, item.lat, lon, lat, pttmp.lng, pttmp.lat);
            LAT_LNG latlngitem = rotatePoint(pttmp, LAT_LNG{lat,lon},270 - yaw);
            H3INDEX h3index;
            LocationHelper::getIndexInfo(h3index, latlngitem.lat, latlngitem.lng, abstProfileResolution);
            //            auto _exist_itor = _exist.find(h3index);
            //            if(_exist_itor == _exist.end())
            //            {
            h3indexlist[i] = std::move(h3index);
            //            }
        }
#endif

        _polygon.clear();
        //        std::vector<std::tuple<H3INDEX, CellBoundary> > boundarys = LocationHelper::getIndexBoundary(h3indexlist);
        //        for (auto boundaryitem : boundarys)
        //        {
        //            CellBoundary boundary = std::get<1>(boundaryitem);
        //            for (int v = 0; v < boundary.numVerts; v++)
        //            {
        //                LAT_LNG latlng{LocationHelper::radianToDegree(boundary.verts[v].lat), LocationHelper::radianToDegree(boundary.verts[v].lng)};
        //                transdata_param_seq_polygon _polygon_pt{(LON_LAT_TYPE)(latlng.lng * LON_LAT_ACCURACY), (LON_LAT_TYPE)(latlng.lat * LON_LAT_ACCURACY), 0};
        //                _polygon.emplace_back(std::move(_polygon_pt));
        //            }
        //            if(boundary.numVerts != 0)
        //            {
        //                LAT_LNG latlng{LocationHelper::radianToDegree(boundary.verts[0].lat), LocationHelper::radianToDegree(boundary.verts[0].lng)};
        //                transdata_param_seq_polygon _polygon_pt{(LON_LAT_TYPE)(latlng.lng * LON_LAT_ACCURACY), (LON_LAT_TYPE)(latlng.lat * LON_LAT_ACCURACY), 0};
        //                _polygon.emplace_back(std::move(_polygon_pt));
        //            }
        //        }

    }
}

void TransTool::transmitSensorData(const TYPE_ULID& instagentid,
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
                                   const uint8_t &usage_type,
                                   const int &slient_time_gap,
                                   ifldmd::InstSensingMedia * smd)
{
#if 0
    transmitSensorDataToBuf(instagentid, sensingmedia_modsig_id, field_media_id, modsig_id, lat, lon, hexidxslist, _polygon, direction_pitch, direction_azimuth,pInstSensingMediaSettingsBase, usage_type, slient_time_gap);
#else
    //////////////////////////////////////////////////////////////////////////////////////////
    size_t ibufsize =  sizeof(UINT16) + sizeof(transdata_param_seq_hexidx) * hexidxslist.size() + sizeof(UINT16) + sizeof(transdata_param_seq_polygon) * _polygon.size();
    size_t isize = sizeof(transdata_wave_smd_hexidx) + ibufsize;
    auto channelinfo = m_ptransmitmanager->applyforShareChannel();
    void * usrpayload = m_ptransmitmanager->loanTransmitBuffer(channelinfo, isize);

    if(usrpayload)
    {
        E_CHANNEL_TRANSMITDATA_TYPE channelTransmitDataType = E_CHANNEL_TRANSMITDATA_TYPE_ENTITY_SENSOR;
        BYTE *pDstData = reinterpret_cast<BYTE*>(usrpayload);
        memcpy(pDstData, &channelTransmitDataType, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
        memcpy(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &isize, sizeof(UINT32));
        transdata_wave_smd_hexidx *pData = reinterpret_cast<transdata_wave_smd_hexidx *>(pDstData + sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(UINT32));
        memset(pData,0,isize);
        pData->PARAM_protocol_head.PARAM_source_ulid = instagentid;
#ifdef TRANS_INDEX_TIMESTAMP
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sensor_pack_index = m_sensor_pack_index++;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
//        if(ifldmd::WAVE_PTY_USAGE_ECHOSENSE == usage_type)
//        {
//            std::cout<<"generate "<<(double)pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_timestamp<<" ECHOSENSE "<<sensingmedia_modsig_id<<" hexlist size " <<hexidxslist.size()<<" polygon size "<<_polygon.size()<<std::endl;
//        }
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_source_sensingmediaid = sensingmedia_modsig_id;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_silent_time_gap = slient_time_gap;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_field_media_id = field_media_id;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_modsig_id = modsig_id;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_usage = usage_type;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_pitch = direction_pitch;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_azimuth = direction_azimuth;

        if(usage_type == static_cast<uint8_t>(ifldmd::WAVE_PTY_USAGE_ECHOSENSE) ||
            usage_type == static_cast<uint8_t>(ifldmd::WAVE_PTY_USAGE_DETECTION))
        {
            append_lavic_ooda_chain_log(QStringLiteral("sensing_field_tx"),
                                        QStringLiteral("agent=%1 source_smd=%2 modsig=%3 usage=%4 hex=%5 polygon=%6 silent_gap=%7 lat=%8 lon=%9 dir_pitch=%10 dir_azimuth=%11 timestamp=%12 sim=%13 has_smd=%14 smd_valid=%15 last_speed_zero=%16 lst_update=%17 h3_list=%18")
                                            .arg(instagentid)
                                            .arg(sensingmedia_modsig_id)
                                            .arg(modsig_id)
                                            .arg(static_cast<int>(usage_type))
                                            .arg(static_cast<qulonglong>(hexidxslist.size()))
                                            .arg(static_cast<qulonglong>(_polygon.size()))
                                            .arg(slient_time_gap)
                                            .arg(lat)
                                            .arg(lon)
                                            .arg(direction_pitch)
                                            .arg(direction_azimuth)
                                            .arg(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_timestamp)
                                            .arg(static_cast<double>(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY)
                                            .arg(smd ? 1 : 0)
                                            .arg(smd && smd->is_valid() ? 1 : 0)
                                            .arg(smd && smd->is_last_speed_zero() ? 1 : 0)
                                            .arg(smd ? static_cast<qulonglong>(smd->lst_update_timestamp()) : 0)
                                            .arg(lavic_h3_list_for_log(hexidxslist)));
        }

        if(pInstSensingMediaSettingsBase)
        {
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_elecmag_wave_properties = pInstSensingMediaSettingsBase->get_emgwpty();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sound_wave_properties = pInstSensingMediaSettingsBase->get_sndwpty();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_mean_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_mean_sgnfcnt()*1000;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_std_dvtn_sgnfcnt()*1000;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_distbtn = pInstSensingMediaSettingsBase->get_wave_freq_distbtn();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_frequency_scale = pInstSensingMediaSettingsBase->get_wave_frequency_scale();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_power_in_watts = pInstSensingMediaSettingsBase->get_pwr_watts();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_propagation_model = pInstSensingMediaSettingsBase->get_ppgt_mdl();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_gaingraph = pInstSensingMediaSettingsBase->get_wave_gaingraph();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_snd_rcv = pInstSensingMediaSettingsBase->get_sndrcv();
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_radius = pInstSensingMediaSettingsBase->radius();
        }
        else
        {
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_elecmag_wave_properties = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sound_wave_properties = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_mean_sgnfcnt = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_distbtn = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_frequency_scale = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_power_in_watts = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_propagation_model = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_gaingraph = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_snd_rcv = 0;
            pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_radius = 0;
        }

        if(lavic_is_echo_source_usage_for_coverage(usage_type))
        {
            geactorhub::DriverPool::getInstance().noteCoverageSourceFrame(instagentid,
                                                                          sensingmedia_modsig_id,
                                                                          modsig_id,
                                                                          usage_type,
                                                                          pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo,
                                                                          lat,
                                                                          lon);
        }

        //std::cout << " usage "<<sensingmediaid<<" "<<hexidxslist.size()<<" "<<_polygon.size()<<" "<<(int)usage_type<<std::endl;
        pData->PARAM_payload_wave_smd_hexidx.PARAM_payload_buffer.PARAM_buffer_count = ibufsize;

        FLOAT64 hgt_min = 9999999999.0;
        FLOAT64 hgt_max = -9999999999.0;
        if(ibufsize > 0)
        {
            BYTE *p_byte_buffer = (BYTE*)(pData->PARAM_payload_wave_smd_hexidx.PARAM_payload_buffer.PARAM_seq_buffer);
            /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            transdata_payload_hexidx *ptransdata_payload_hexidx = GET_HEXIDX_STRUCT_PTR(p_byte_buffer);
            ptransdata_payload_hexidx->PARAM_qty_hexidx = hexidxslist.size();
            if(!hexidxslist.empty())
            {
                for(int i = 0; i < _polygon.size();i++)
                {
                    auto it = _polygon.at(i);
                    hgt_min = (std::min)(it.PARAM_amsl/1000.0f ,hgt_min);
                    hgt_max = (std::max)(it.PARAM_amsl/1000.0f ,hgt_max);
                }
                for(int i = 0; i < hexidxslist.size();i++)
                {
                    ptransdata_payload_hexidx->PARAM_seq_hexidx[i].PARAM_seq_hexidx_element = hexidxslist.at(i);
                    ptransdata_payload_hexidx->PARAM_seq_hexidx[i].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgt0 = (hgt_min-100)*1000;
                    ptransdata_payload_hexidx->PARAM_seq_hexidx[i].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgtn = (hgt_max+100)*1000;
                }
            }
            /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            transdata_payload_polygon *ptransdata_payload_polygon = GET_POLYGON_STRUCT_PTR(p_byte_buffer);
            ptransdata_payload_polygon->PARAM_qty_polygon = _polygon.size();
            if(!_polygon.empty())
            {
                memcpy(ptransdata_payload_polygon->PARAM_seq_polygon, _polygon.data(), sizeof(transdata_param_seq_polygon) * _polygon.size());
            }
            /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        }
        //std::cout << " ----------transmitSensorData "<<std::endl;

#ifndef USING_GAEACTOR_EXPORT_LIB
        m_ptransmitmanager->publish(channelinfo);
#else
        m_ptransmitmanager->transmitData(channelTransmitDataType, usrpayload, isize);
#endif

        auto collect_sensordata=[&]()
        {
            if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
            {
                EASY_FUNCTION(profiler::colors::DarkRed)

                ::msg::DebugInfo::msg_Debug_Agent_sensor _msg_Trans_pos;
                _msg_Trans_pos.set_agentid(instagentid);
                _msg_Trans_pos.set_sensingmdedia(sensingmedia_modsig_id);
                ::msg::DebugInfo::msg_Debug_sensorposinfo sensorinfo;


                sensorinfo.set_param_sensor_pack_index(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sensor_pack_index);
                sensorinfo.set_param_timestamp(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_timestamp);
                sensorinfo.set_param_sim_timestamp(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sim_timestamp);
                sensorinfo.set_param_source_sensingmediaid(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_source_sensingmediaid);
                sensorinfo.set_param_elecmag_wave_properties(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_elecmag_wave_properties);
                sensorinfo.set_param_sound_wave_properties(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sound_wave_properties);
                sensorinfo.set_param_wave_freq_mean_sgnfcnt(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_mean_sgnfcnt);
                sensorinfo.set_param_wave_freq_std_dvtn_sgnfcnt(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_std_dvtn_sgnfcnt);
                sensorinfo.set_param_wave_freq_distbtn(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_distbtn);
                sensorinfo.set_param_wave_frequency_scale(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_frequency_scale);
                sensorinfo.set_param_wave_usage(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_usage);
                sensorinfo.set_param_wave_snd_rcv(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_snd_rcv);
                sensorinfo.set_param_wave_silent_time_gap(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_silent_time_gap);
                sensorinfo.set_param_wave_field_media_id(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_field_media_id);
                sensorinfo.set_param_wave_modsig_id(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_modsig_id);

                sensorinfo.set_param_wave_power_in_watts(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_power_in_watts);
                sensorinfo.set_param_wave_propagation_model(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_propagation_model);

                sensorinfo.set_param_wave_direction_pitch(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_pitch);
                sensorinfo.set_param_wave_direction_azimuth(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_azimuth);
                sensorinfo.set_param_wave_gaingraph(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_gaingraph);
                sensorinfo.set_param_wave_direction_radius(pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_radius);
                *_msg_Trans_pos.mutable_sensorinfo() = std::move(sensorinfo);

                if(ibufsize > 0)
                {
                    if(!hexidxslist.empty())
                    {
                        for(int i = 0; i < hexidxslist.size();i++)
                        {
                            ::msg::DebugInfo::msg_transdata_param_seq_hexidx hexidx;
                            hexidx.set_param_seq_hexidx_element(hexidxslist.at(i));
                            ::msg::AgentPositionInfo::msg_transdata_param_seq_hexidx_hgt _msg_transdata_param_seq_hexidx_hgt;
                            _msg_transdata_param_seq_hexidx_hgt.set_param_seq_hexidx_hgt0((hgt_min-100)*1000);
                            _msg_transdata_param_seq_hexidx_hgt.set_param_seq_hexidx_hgtn((hgt_max+100)*1000);
                            _msg_transdata_param_seq_hexidx_hgt.set_param_wave_info_entropy(0);
                            *hexidx.mutable_param_seq_hexidx_hgt() = _msg_transdata_param_seq_hexidx_hgt;
                            *_msg_Trans_pos.add_hexidxslist()=std::move(hexidx);
                        }
                    }

                    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    if(!_polygon.empty())
                    {
                        for(int i = 0; i < _polygon.size();i++)
                        {
                            ::msg::AgentPositionInfo::msg_TYPE_POLYGON_PT polygon_pts;
                            polygon_pts.set_param_longitude(_polygon.at(i).PARAM_longitude);
                            polygon_pts.set_param_latitude(_polygon.at(i).PARAM_latitude);
                            polygon_pts.set_param_amsl(_polygon.at(i).PARAM_amsl);
                            //TO DO SET terrain_elevation                            
                            {
                                double PARAM_longitude = _polygon.at(i).PARAM_longitude / LON_LAT_ACCURACY;
                                double PARAM_latitude = _polygon.at(i).PARAM_latitude / LON_LAT_ACCURACY;
                                double terrain_elevation = 0.0;//DemCalculator::get_elevation(PARAM_longitude, PARAM_latitude);
                                polygon_pts.set_param_terrain_elevation(terrain_elevation);
                            }

                            polygon_pts.set_param_ref(_polygon.at(i).PARAM_ref);
                            *_msg_Trans_pos.add_polygonlist()=std::move(polygon_pts);
                        }
                    }
                    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                }

                geactorhub::DriverPool::getInstance().append_debug_sensorvar(::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_SENSOR,instagentid, std::move(_msg_Trans_pos));
            }
        };



        if(runningmode::RunningModeConfig::getInstance().get_USING_TRANS_MODE_SMDINFODATA())
        {
            if(smd)
            {
                ifldmd::InstSensingMediaSettingsBase * psetting = smd->settings();
                if(psetting)
                {
                    ::msg::AgentPositionInfo::msg_transdata_smd _msg_transdata_smd;
                    _msg_transdata_smd.set_m_sensorid(QString::number(instagentid).toStdString());
                    _msg_transdata_smd.set_m_fieldid((QString::number(field_media_id).toStdString()));
                    _msg_transdata_smd.set_m_sensingmediaid((QString::number(modsig_id).toStdString()));
                    _msg_transdata_smd.set_radius(smd->custom_radius());
                    _msg_transdata_smd.set_lat(lat);
                    _msg_transdata_smd.set_lon(lon);
                    _msg_transdata_smd.set_direction_pitch(direction_pitch);
                    _msg_transdata_smd.set_direction_azimuth(direction_azimuth);
                    _msg_transdata_smd.set_usage_type(usage_type);
                    _msg_transdata_smd.set_dpch(psetting->dpch());
                    _msg_transdata_smd.set_dazm(psetting->dazm());
                    _msg_transdata_smd.set_pch(psetting->pch());
                    _msg_transdata_smd.set_azm(psetting->azm());

                    const bool smdinfo_valid = !(hexidxslist.empty() && _polygon.empty());
                    if(!smdinfo_valid)
                    {
                        _msg_transdata_smd.set_bvalid(false);
                    }
                    else
                    {
                        _msg_transdata_smd.set_bvalid(true);
                    }

                    if(!lavic_should_publish_smdinfo(instagentid,
                                                     sensingmedia_modsig_id,
                                                     field_media_id,
                                                     modsig_id,
                                                     usage_type,
                                                     !smdinfo_valid))
                    {
                        return;
                    }

                    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_SMDINFO;
                    uint32_t irecvlen = _msg_transdata_smd.ByteSizeLong();
                    QByteArray by;
                    by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
                    memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
                    memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
                    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
                    _msg_transdata_smd.SerializeToArray(data, irecvlen);
                    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                    this->sendBinaryData((const BYTE *)by.data(),by.size());

                }
            }
        }
    }
    else
    {
        std::cout << " +++++++++++++++++++++++ un transmitSensorData "<<std::endl;
    }
#endif
}

void TransTool::transmitSensorDataToBuf(const TYPE_ULID &instagentid,
                                        const TYPE_ULID &sensingmedia_modsig_id,
                                        const UINT16 &field_media_id,
                                        const TYPE_ULID &modsig_id,
                                        const double &lat,
                                        const double &lon,
                                        const HEXIDX_ARRAY &hexidxslist,
                                        const std::vector<transdata_param_seq_polygon> &_polygon,
                                        const double &direction_pitch,
                                        const double &direction_azimuth,
                                        const ifldmd::InstSensingMediaSettingsBase *pInstSensingMediaSettingsBase,
                                        const uint8_t &usage_type,
                                        const int &slient_time_gap)
{
    //////////////////////////////////////////////////////////////////////////////////////////
    size_t ibufsize =  sizeof(UINT16) + sizeof(transdata_param_seq_hexidx) * hexidxslist.size() + sizeof(UINT16) + sizeof(transdata_param_seq_polygon) * _polygon.size();
    size_t isize = sizeof(transdata_wave_smd_hexidx) + ibufsize;
    std::vector<BYTE> dataarray;
    dataarray.resize(isize);
    transdata_wave_smd_hexidx *pData = reinterpret_cast<transdata_wave_smd_hexidx *>(dataarray.data());
    memset(pData,0,isize);
    pData->PARAM_protocol_head.PARAM_source_ulid = instagentid;
#ifdef TRANS_INDEX_TIMESTAMP
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sensor_pack_index = m_sensor_pack_index++;
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_source_sensingmediaid = sensingmedia_modsig_id;
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_silent_time_gap = slient_time_gap;
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_field_media_id = field_media_id;
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_modsig_id = modsig_id;
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_usage = usage_type;
    pData->PARAM_payload_wave_smd_hexidx.PARAM_payload_buffer.PARAM_buffer_count = ibufsize;

    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_pitch = direction_pitch;
    pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_direction_azimuth = direction_azimuth;

    if(pInstSensingMediaSettingsBase)
    {
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_elecmag_wave_properties = pInstSensingMediaSettingsBase->get_emgwpty();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sound_wave_properties = pInstSensingMediaSettingsBase->get_sndwpty();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_mean_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_mean_sgnfcnt()*1000;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = pInstSensingMediaSettingsBase->get_wave_freq_std_dvtn_sgnfcnt()*1000;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_distbtn = pInstSensingMediaSettingsBase->get_wave_freq_distbtn();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_frequency_scale = pInstSensingMediaSettingsBase->get_wave_frequency_scale();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_power_in_watts = pInstSensingMediaSettingsBase->get_pwr_watts();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_propagation_model = pInstSensingMediaSettingsBase->get_ppgt_mdl();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_gaingraph = pInstSensingMediaSettingsBase->get_wave_gaingraph();
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_snd_rcv = pInstSensingMediaSettingsBase->get_sndrcv();
    }
    else
    {
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_elecmag_wave_properties = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_sound_wave_properties = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_mean_sgnfcnt = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_std_dvtn_sgnfcnt = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_freq_distbtn = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_frequency_scale = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_power_in_watts = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_propagation_model = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_gaingraph = 0;
        pData->PARAM_payload_wave_smd_hexidx.m_sensorinfo.PARAM_wave_snd_rcv = 0;
    }


    //std::cout << " usage "<<sensingmediaid<<" "<<hexidxslist.size()<<" "<<_polygon.size()<<" "<<(int)usage_type<<std::endl;

    if(ibufsize > 0)
    {
        BYTE *p_byte_buffer = (BYTE*)(pData->PARAM_payload_wave_smd_hexidx.PARAM_payload_buffer.PARAM_seq_buffer);

        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        transdata_payload_hexidx *ptransdata_payload_hexidx = GET_HEXIDX_STRUCT_PTR(p_byte_buffer);
        ptransdata_payload_hexidx->PARAM_qty_hexidx = hexidxslist.size();
        if(!hexidxslist.empty())
        {
            FLOAT64 hgt_min = 9999999999.0;
            FLOAT64 hgt_max = -9999999999.0;

            for(int i = 0; i < _polygon.size();i++)
            {
                auto it = _polygon.at(i);
                hgt_min = (std::min)(it.PARAM_amsl/1000.0f ,hgt_min);
                hgt_max = (std::max)(it.PARAM_amsl/1000.0f ,hgt_max);
            }
            for(int i = 0; i < hexidxslist.size();i++)
            {
                ptransdata_payload_hexidx->PARAM_seq_hexidx[i].PARAM_seq_hexidx_element = hexidxslist.at(i);
                ptransdata_payload_hexidx->PARAM_seq_hexidx[i].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgt0 = (hgt_min-100)*1000.0f;
                ptransdata_payload_hexidx->PARAM_seq_hexidx[i].PARAM_seq_hexidx_hgt.PARAM_seq_hexidx_hgtn = (hgt_max+100)*1000.0f;
            }
        }
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        transdata_payload_polygon *ptransdata_payload_polygon = GET_POLYGON_STRUCT_PTR(p_byte_buffer);
        ptransdata_payload_polygon->PARAM_qty_polygon = _polygon.size();
        if(!_polygon.empty())
        {
            memcpy(ptransdata_payload_polygon->PARAM_seq_polygon, _polygon.data(), sizeof(transdata_param_seq_polygon) * _polygon.size());
        }
        /////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    }
    m_sensorDataCircularBuffer.write_data(dataarray.data(), isize);
}

void TransTool::updateAgentRelationInfo(const ::msg::AgentRelationInfo::msg_AgentInfo& src,
                                        const ::msg::AgentRelationInfo::msg_AgentInfo& dst,
                                        const ::msg::AgentRelationInfo::E_RELATIONTYPE & relationType,
                                        const ::msg::AgentRelationInfo::E_REFRESHTYPE& refreshtype,
                                        const double & distance,
                                        const UINT8& _wave_usage)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    ::msg::AgentRelationInfo::msg_AgentRelationInfo _AgentRelationInfo;
    *_AgentRelationInfo.mutable_src_agent() = /*std::move*/(src);
    *_AgentRelationInfo.mutable_dst_agent() = /*std::move*/(dst);
    _AgentRelationInfo.set_relationtype(relationType);
    _AgentRelationInfo.set_refreshtype(refreshtype);
    _AgentRelationInfo.set_updatetimestamp(QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()).toStdString());
    _AgentRelationInfo.set_distance(distance);
    _AgentRelationInfo.set_usage(_wave_usage);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_AGENT_RELATION;
    uint32_t irecvlen = _AgentRelationInfo.ByteSizeLong();
    QByteArray by;
    by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
    memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
    _AgentRelationInfo.SerializeToArray(data, irecvlen);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    this->sendBinaryData((const BYTE *)by.data(),by.size());
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
}

void TransTool::updateCommStackFrameResultInfo(const msg::CommStackFrameResultElement::msg_CommStackFrameResultElement &_CommStackFrameResultInfo)
{
    E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_AGENT_COMMSTACK_RESULT;
    uint32_t irecvlen = _CommStackFrameResultInfo.ByteSizeLong();
    QByteArray by;
    by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
    memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
    memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
    _CommStackFrameResultInfo.SerializeToArray(data, irecvlen);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    this->sendBinaryData((const BYTE *)by.data(),by.size());
}

PosDataCircularBuffer::PosDataCircularBuffer()
    :m_pImportDataBuffer(nullptr),
    m_iImportDataBufferLen(0),
    m_iImportDataBufferWriteIndex(1),
    m_iImportDataBufferReadIndex(0)
{
}

PosDataCircularBuffer::~PosDataCircularBuffer()
{
    if(m_pImportDataBuffer)
    {
        delete []m_pImportDataBuffer;
    }
    m_iImportDataBufferLen = 0;
    m_iImportDataBufferReadIndex	= 0;
    m_iImportDataBufferWriteIndex	= 1;
    m_iBufferPacksCount = 0;
}

void PosDataCircularBuffer::init(int maxcount)
{
    m_iImportDataBufferLen = maxcount;
    try
    {
        m_pImportDataBuffer = new TRANS_POS_DATA[m_iImportDataBufferLen];\
    }
    catch (...)
    {
        m_iImportDataBufferLen = 0;
        m_pImportDataBuffer = nullptr;
    };

    if (m_pImportDataBuffer)
    {
        memset(m_pImportDataBuffer, 0, m_iImportDataBufferLen*sizeof(TRANS_POS_DATA));\
    }
    m_iImportDataBufferReadIndex	= 0;
    m_iImportDataBufferWriteIndex	= 1;
    m_iBufferPacksCount = 0;
}

bool PosDataCircularBuffer::write_data(const TRANS_POS_DATA_PTR pParam, UINT32 iParamLen)
{
    QMutexLocker locker(&m_databuf_mutex);
    if (pParam == NULL ||
        iParamLen <= 0 ||
        iParamLen>=m_iImportDataBufferLen)
    {
        LOG_PRINT_STR_EX("input request invalid");
        return false;
    }


    // 判断数据被覆盖，写入指针判断
    if ((m_iImportDataBufferLen+m_iImportDataBufferReadIndex\
         -m_iImportDataBufferWriteIndex)%m_iImportDataBufferLen < iParamLen)
    {
        // 丢失该包，防止丢失整个缓存
        LOG_PRINT_STR_EX("buffer full");
        return false;
    }


    if (m_iImportDataBufferWriteIndex+iParamLen <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_POS_DATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex, \
               (TRANS_POS_DATA_PTR)pParam, sizeof(TRANS_POS_DATA)*iParamLen);
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_POS_DATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex, (TRANS_POS_DATA_PTR)pParam, sizeof(TRANS_POS_DATA)*(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex));
        memcpy((TRANS_POS_DATA_PTR)m_pImportDataBuffer, (TRANS_POS_DATA_PTR)pParam +(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex), sizeof(TRANS_POS_DATA)*(iParamLen-(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex)));
    }

    m_iImportDataBufferWriteIndex += iParamLen;
    m_iImportDataBufferWriteIndex %= m_iImportDataBufferLen;
    m_iBufferPacksCount += iParamLen;
    return true;
}

bool PosDataCircularBuffer::write_data(const uint64_t& id, \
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
                                      const double &sumdist, \
                                      const double &fuel, \
                                      const double &cost, \
                                      const E_ENTITY_PROPERTY& e_sensor_preoperty, \
                                      const uint64_t &agentEntityId, \
                                      const bool &bAttached, \
                                      const uint64_t &parentid)
{
    QMutexLocker locker(&m_databuf_mutex);
    UINT32 iParamLen = 1;

    // 判断数据被覆盖，写入指针判断
    if ((m_iImportDataBufferLen+m_iImportDataBufferReadIndex\
         -m_iImportDataBufferWriteIndex)%m_iImportDataBufferLen < 1)
    {
        // 丢失该包，防止丢失整个缓存
        LOG_PRINT_STR_EX("buffer full");
        return false;
    }


//    if (m_iImportDataBufferWriteIndex+iParamLen <= m_iImportDataBufferLen)
//    {
//        // 末端拷贝
//        memcpy((TRANSDATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex, \
//               (TRANSDATA_PTR)pParam, sizeof(TRANSDATA)*iParamLen);
//    }
//    else
//    {
//        // 两端拷贝
//        memcpy((TRANSDATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex, (TRANSDATA_PTR)pParam, sizeof(TRANSDATA)*(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex));
//        memcpy((TRANSDATA_PTR)m_pImportDataBuffer, (TRANSDATA_PTR)pParam +(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex), sizeof(TRANSDATA)*(iParamLen-(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex)));
//    }


    TRANS_POS_DATA_PTR pData = (TRANS_POS_DATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex;

    pData->PARAM_protocol_head.PARAM_source_ulid = id;
#ifdef TRANS_INDEX_TIMESTAMP
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pos_pack_index = _pos_pack_index;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_sim_timestamp = geactorhub::ConfigManager::getInstance().sim_timestamp()*LON_LAT_ACCURACY;
#endif
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_sensor_property = e_sensor_preoperty;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pos_hexidx = h3index;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_latitude = lat*LON_LAT_ACCURACY;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_longitude = lon*LON_LAT_ACCURACY;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_amsl = alt*1000;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_ref = ref;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_roll = roll;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_pitch = pitch;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_yaw = yaw;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_speed = speed*1000;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_attached = bAttached;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_attached_parent_agentid = parentid;

    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[0] = curdist*1000;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[1] = sumdist*1000;

    BYTE *PARAM_reserved_PTR = reinterpret_cast<BYTE*>(pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved);
    UINT64 *PARAM_agentEntityId = reinterpret_cast<UINT64 *>(PARAM_reserved_PTR + sizeof(INT32)*2);
    (*PARAM_agentEntityId) = agentEntityId;

    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[4] = fuel*1000;
    pData->PARAM_payload_pos_hexidx.m_entityposinfo.PARAM_reserved[5] = cost*1000;

    m_iImportDataBufferWriteIndex += iParamLen;
    m_iImportDataBufferWriteIndex %= m_iImportDataBufferLen;
    m_iBufferPacksCount += iParamLen;
    return true;
}

bool PosDataCircularBuffer::read_data(const TRANS_POS_DATA_PTR pBuffer, UINT32 iBufferLen)
{
    QMutexLocker locker(&m_databuf_mutex);

    if (pBuffer == NULL \
        || iBufferLen<=0 || iBufferLen>=m_iImportDataBufferLen)
    {
        LOG_PRINT_STR_EX("input request invalid");
        return false;
    }

    // 检测数据是否够长度，读取指针判断
    if ((m_iImportDataBufferLen+m_iImportDataBufferWriteIndex\
         -(m_iImportDataBufferReadIndex+1))%m_iImportDataBufferLen < iBufferLen)
    {
        // 数据不够
        LOG_PRINT_STR_EX("buffer no enough to read");
        return false;
    }

    if (m_iImportDataBufferReadIndex+1+iBufferLen <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_POS_DATA_PTR)pBuffer, (TRANS_POS_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_POS_DATA)*iBufferLen);
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_POS_DATA_PTR)pBuffer, (TRANS_POS_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_POS_DATA)*(m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1)));
        memcpy((TRANS_POS_DATA_PTR)pBuffer+m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1), (TRANS_POS_DATA_PTR)m_pImportDataBuffer, sizeof(TRANS_POS_DATA)*(iBufferLen-(m_iImportDataBufferLen -(m_iImportDataBufferReadIndex+1))));
    }

    m_iImportDataBufferReadIndex += iBufferLen;
    m_iImportDataBufferReadIndex %= m_iImportDataBufferLen;
    m_iBufferPacksCount -= iBufferLen;
    return true;
}

UINT32 PosDataCircularBuffer::get_buffer_packs_count()
{
    QMutexLocker locker(&m_databuf_mutex);
    return m_iBufferPacksCount;
}

void PosDataCircularBuffer::reset()
{
    QMutexLocker locker(&m_databuf_mutex);
    m_iImportDataBufferReadIndex = 0;
    m_iImportDataBufferWriteIndex = 1;
    m_iBufferPacksCount = 0;
}



SensorDataCircularBuffer::SensorDataCircularBuffer()
    :m_pImportDataBuffer(nullptr),
    m_iImportDataBufferLen(0),
    m_iImportDataBufferWriteIndex(1),
    m_iImportDataBufferReadIndex(0)
{
}

SensorDataCircularBuffer::~SensorDataCircularBuffer()
{
    if(m_pImportDataBuffer)
    {
        delete []m_pImportDataBuffer;
    }
    m_iImportDataBufferLen = 0;
    m_iImportDataBufferReadIndex	= 0;
    m_iImportDataBufferWriteIndex	= 1;
    m_iBufferBytesCount = 0;
}

void SensorDataCircularBuffer::init(int maxcount)
{
    m_iImportDataBufferLen = maxcount;
    try
    {
        m_pImportDataBuffer = new TRANS_SENSOR_DATA[m_iImportDataBufferLen];\
    }
    catch (...)
    {
        m_iImportDataBufferLen = 0;
        m_pImportDataBuffer = nullptr;
    };

    if (m_pImportDataBuffer)
    {
        memset(m_pImportDataBuffer, 0, m_iImportDataBufferLen*sizeof(TRANS_SENSOR_DATA));\
    }
    m_iImportDataBufferReadIndex	= 0;
    m_iImportDataBufferWriteIndex	= 1;
    m_iBufferBytesCount = 0;
}

bool SensorDataCircularBuffer::write_data(const TRANS_SENSOR_DATA_PTR pParam, UINT32 iParamLen)
{
    QMutexLocker locker(&m_databuf_mutex);
    UINT32 iSaveLen = sizeof(iParamLen)+iParamLen;
    if (pParam == NULL ||
        iParamLen <= 0 ||
        iSaveLen>=m_iImportDataBufferLen)
    {
        LOG_PRINT_STR_EX("input request invalid");
        return false;
    }

    // 判断数据被覆盖，写入指针判断
    if ((m_iImportDataBufferLen+m_iImportDataBufferReadIndex\
         -m_iImportDataBufferWriteIndex)%m_iImportDataBufferLen < iSaveLen)
    {
        // 丢失该包，防止丢失整个缓存
        LOG_PRINT_STR_EX("buffer no enough to read");
        return false;
    }


    //拷贝长度
    if (m_iImportDataBufferWriteIndex+ sizeof(iParamLen) <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex, \
               (TRANS_SENSOR_DATA_PTR)&iParamLen, sizeof(iParamLen));
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer + m_iImportDataBufferWriteIndex, (TRANS_SENSOR_DATA_PTR)&iParamLen, sizeof(TRANS_SENSOR_DATA) * (m_iImportDataBufferLen - m_iImportDataBufferWriteIndex));
        memcpy((TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer, ((TRANS_SENSOR_DATA_PTR)&iParamLen) + (m_iImportDataBufferLen - m_iImportDataBufferWriteIndex), sizeof(TRANS_SENSOR_DATA)*(sizeof(iParamLen)-(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex)));
    }

    m_iImportDataBufferWriteIndex += sizeof(iParamLen);
    m_iImportDataBufferWriteIndex %= m_iImportDataBufferLen;

    //拷贝数据
    if (m_iImportDataBufferWriteIndex+iParamLen <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex, \
               (TRANS_SENSOR_DATA_PTR)pParam, sizeof(TRANS_SENSOR_DATA)*iParamLen);
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+m_iImportDataBufferWriteIndex, (TRANS_SENSOR_DATA_PTR)pParam, sizeof(TRANS_SENSOR_DATA)*(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex));
        memcpy((TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer, (TRANS_SENSOR_DATA_PTR)pParam +(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex), sizeof(TRANS_SENSOR_DATA)*(iParamLen-(m_iImportDataBufferLen-m_iImportDataBufferWriteIndex)));
    }

    m_iImportDataBufferWriteIndex += iParamLen;
    m_iImportDataBufferWriteIndex %= m_iImportDataBufferLen;
    m_iBufferBytesCount += sizeof(iParamLen) + iParamLen;
    m_packslenlist.push_back(sizeof(iParamLen) + iParamLen);
    return true;
}

bool SensorDataCircularBuffer::read_data(const TRANS_SENSOR_DATA_PTR pBuffer, UINT32 iBufferLen)
{
    QMutexLocker locker(&m_databuf_mutex);

    if (pBuffer == NULL ||
        iBufferLen <= 0 ||
        iBufferLen >= m_iImportDataBufferLen)
    {
        LOG_PRINT_STR_EX("input request invalid");
        return false;
    }
    UINT32 ireadBufferLen = 0;

    // 检测数据是否够长度，读取指针判断
    if ((m_iImportDataBufferLen+m_iImportDataBufferWriteIndex\
         -(m_iImportDataBufferReadIndex+1))%m_iImportDataBufferLen < sizeof(ireadBufferLen))
    {
        // 数据不够
        LOG_PRINT_STR_EX("buffer no enough to read packlen");
        return false;
    }

    if (m_iImportDataBufferReadIndex+1+sizeof(ireadBufferLen) <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)&ireadBufferLen, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(ireadBufferLen));
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)&ireadBufferLen, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_SENSOR_DATA)*(m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1)));
        memcpy(((TRANS_SENSOR_DATA_PTR)&ireadBufferLen) + m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1), (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer, sizeof(TRANS_SENSOR_DATA)*(sizeof(ireadBufferLen)-(m_iImportDataBufferLen -(m_iImportDataBufferReadIndex+1))));
    }

    if (ireadBufferLen <= 0 || ireadBufferLen != iBufferLen || m_packslenlist.front() !=  iBufferLen)
    {
        LOG_PRINT_STR_EX("can read len is unmatch request len");
        return false;
    }

    //////////////////////////////////////////////////////////////////////////
    // 读取参数数据
    // 检测数据是否够长度，读取指针判断
    if ((m_iImportDataBufferLen+m_iImportDataBufferWriteIndex\
         -(m_iImportDataBufferReadIndex+1))%m_iImportDataBufferLen < iBufferLen + sizeof(iBufferLen))
    {
        // 数据不够
        LOG_PRINT_STR_EX("buffer no enough to read packdata");
        return false;
    }

    m_iImportDataBufferReadIndex += sizeof(iBufferLen);
    m_iImportDataBufferReadIndex %= m_iImportDataBufferLen;

    if (m_iImportDataBufferReadIndex+1+iBufferLen <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)pBuffer, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_SENSOR_DATA)*iBufferLen);
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)pBuffer, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_SENSOR_DATA)*(m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1)));
        memcpy((TRANS_SENSOR_DATA_PTR)pBuffer+m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1), (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer, sizeof(TRANS_SENSOR_DATA)*(iBufferLen-(m_iImportDataBufferLen -(m_iImportDataBufferReadIndex+1))));
    }

    m_iImportDataBufferReadIndex += iBufferLen;
    m_iImportDataBufferReadIndex %= m_iImportDataBufferLen;
    m_iBufferBytesCount -= (sizeof(iBufferLen) + iBufferLen);
    m_packslenlist.pop_front();
    return true;
}

bool SensorDataCircularBuffer::read_data_direct(const TRANS_SENSOR_DATA_PTR pBuffer, UINT32 iBufferLen, UINT32 iPackcount)
{

    QMutexLocker locker(&m_databuf_mutex);

    if (pBuffer == NULL ||
        iBufferLen <= 0 ||
        iBufferLen >= m_iImportDataBufferLen ||
        iPackcount <= 0)
    {
        LOG_PRINT_STR_EX("input request invalid");
        return false;
    }

    if (m_iImportDataBufferReadIndex+1+iBufferLen <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)pBuffer, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_SENSOR_DATA)*iBufferLen);
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)pBuffer, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_SENSOR_DATA)*(m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1)));
        memcpy((TRANS_SENSOR_DATA_PTR)pBuffer+m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1), (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer, sizeof(TRANS_SENSOR_DATA)*(iBufferLen-(m_iImportDataBufferLen -(m_iImportDataBufferReadIndex+1))));
    }

    m_iImportDataBufferReadIndex += iBufferLen;
    m_iImportDataBufferReadIndex %= m_iImportDataBufferLen;
    m_iBufferBytesCount -= iBufferLen;
    for(int i = 0; i < iPackcount; i++)
    {
        m_packslenlist.pop_front();
    }
    return true;
}

bool SensorDataCircularBuffer::get_next_pack_len(UINT32 &iBufferLen)
{
    QMutexLocker locker(&m_databuf_mutex);
    // 检测数据是否够长度，读取指针判断
    if ((m_iImportDataBufferLen+m_iImportDataBufferWriteIndex\
         -(m_iImportDataBufferReadIndex+1))%m_iImportDataBufferLen < sizeof(iBufferLen))
    {
        // 数据不够
        LOG_PRINT_STR_EX("buffer no enough to read packlen");
        return false;
    }

    if (m_iImportDataBufferReadIndex+1+sizeof(iBufferLen) <= m_iImportDataBufferLen)
    {
        // 末端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)&iBufferLen, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(iBufferLen));
    }
    else
    {
        // 两端拷贝
        memcpy((TRANS_SENSOR_DATA_PTR)&iBufferLen, (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer+(m_iImportDataBufferReadIndex+1), sizeof(TRANS_SENSOR_DATA)*(m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1)));
        memcpy(((TRANS_SENSOR_DATA_PTR)&iBufferLen) + m_iImportDataBufferLen-(m_iImportDataBufferReadIndex+1), (TRANS_SENSOR_DATA_PTR)m_pImportDataBuffer, sizeof(TRANS_SENSOR_DATA)*(sizeof(iBufferLen)-(m_iImportDataBufferLen -(m_iImportDataBufferReadIndex+1))));
    }

    if (iBufferLen <= 0 || m_packslenlist.front() !=  iBufferLen)
    {
        LOG_PRINT_STR_EX("can read len is unmatch request len");
        return false;
    }
    return true;
}

bool SensorDataCircularBuffer::get_buffer_packs_len(std::list<UINT32> &_packslenlist)
{
    QMutexLocker locker(&m_databuf_mutex);
    if(m_packslenlist.empty())
    {
        return false;
    }
    _packslenlist = m_packslenlist;
    return true;
}


UINT32 SensorDataCircularBuffer::get_buffer_bytes_count()
{
    QMutexLocker locker(&m_databuf_mutex);
    return m_iBufferBytesCount;
}

void SensorDataCircularBuffer::reset()
{
    QMutexLocker locker(&m_databuf_mutex);
    m_iImportDataBufferReadIndex = 0;
    m_iImportDataBufferWriteIndex = 1;
    m_iBufferBytesCount = 0;
    m_packslenlist.clear();
}
