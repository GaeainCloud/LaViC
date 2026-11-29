#include "gaeactor_processor_normal.h"
#include "src/OriginalDateTime.h"
#include <iostream>
#include "LocationHelper.h"
#include <h3Index.h>
#include <QTimer>

#include "easy/profiler.h"
#include "loghelper.h"
#include <sstream>
#include "runningmodeconfig.h"
#include "settingsconfig.h"
#define SUB_SIZE (7)

#define USING_LIST_TMP

#define H3_RES_BC_MASK ((uint64_t)(2047) << H3_BC_OFFSET)

namespace gaeactorenvironment_normal
{
namespace
{
constexpr UINT64 EVENT_UPDATE_INTERVAL_MS = 250;

bool event_update_interval_elapsed(UINT64 curTimestamp, TIMESTAMP_TYPE lastTimestamp)
{
    return lastTimestamp == 0 || curTimestamp < lastTimestamp || curTimestamp - lastTimestamp >= EVENT_UPDATE_INTERVAL_MS;
}

bool should_remove_event_state(const EventRuntimeState &state, UINT64 /*curTimestamp*/)
{
    switch(state.invalid_reason)
    {
    case EventInvalidReason::CoverageMiss:
        return true;
    case EventInvalidReason::SensorCleared:
    case EventInvalidReason::EntityCleared:
    case EventInvalidReason::ForceClear:
        return true;
    case EventInvalidReason::None:
        return false;
    }
    return false;
}

bool entity_pos_changed(const transdata_entityposinfo &oldPos, const transdata_entityposinfo &newPos)
{
    return oldPos.PARAM_pos_hexidx != newPos.PARAM_pos_hexidx ||
           oldPos.PARAM_longitude != newPos.PARAM_longitude ||
           oldPos.PARAM_latitude != newPos.PARAM_latitude ||
           oldPos.PARAM_amsl != newPos.PARAM_amsl ||
           oldPos.PARAM_ref != newPos.PARAM_ref ||
           oldPos.PARAM_roll != newPos.PARAM_roll ||
           oldPos.PARAM_pitch != newPos.PARAM_pitch ||
           oldPos.PARAM_yaw != newPos.PARAM_yaw ||
           oldPos.PARAM_speed != newPos.PARAM_speed ||
           oldPos.PARAM_attached != newPos.PARAM_attached ||
           oldPos.PARAM_attached_parent_agentid != newPos.PARAM_attached_parent_agentid;
}

bool event_info_needs_update(const EVENT_INFO &eventInfo,
                             const transdata_entityposinfo &newSensorPosInfo,
                             const transdata_entityposinfo &newEntityPosInfo,
                             UINT64 curTimestamp,
                             UINT64 lastEmitTimestamp)
{
    return entity_pos_changed(eventInfo.m_sensorposinfo, newSensorPosInfo) ||
           entity_pos_changed(eventInfo.m_entityposinfo, newEntityPosInfo) ||
           event_update_interval_elapsed(curTimestamp, lastEmitTimestamp);
}
}

HexIdexInfo::HexIdexInfo()
	:m_h3Index(H3_INIT),
	m_eHexidexStatus(E_HEXINDEX_STATUS_FREE)
{
	m_bValid.store(false);
}

void HexIdexInfo::init(const H3INDEX& h3, H3CellInfo &&h3cellinfo)
{
	m_h3Index = h3;
	m_h3CellInfo = std::move(h3cellinfo);
}

void HexIdexInfo::updateData(const TYPE_ULID& uildsrc, const H3INDEX& h3, const UINT32& basecell, const UINT32& resolution, const UINT64& digit_origin, E_DISPLAY_MODE eDdisplayMode, bool bRemove)
{
    EASY_FUNCTION(profiler::colors::Green)
	UINT64 digit_valid = digit_origin >> ((INDEX_MAPPING_RESOLUTION_MAX - m_h3CellInfo.resolution) * 3);
	if ((H3_INIT == m_h3Index) ||
		m_h3CellInfo.resolution > resolution ||
		m_h3CellInfo.basecell != basecell ||
		m_h3CellInfo.digit_valid != digit_valid)
	{
		return;
	}

	switch (eDdisplayMode)
	{
	case E_DISPLAY_MODE_ENTITY:
	{
		{
			QWriteLocker locker(&m_entitylist_mutex);

			if (bRemove)
			{
				const auto finditor = m_entitylist.find(uildsrc);
				if (finditor != m_entitylist.end())
				{
					m_entitylist.erase(finditor);
				}
			}
			else
			{
				const auto finditor = m_entitylist.find(uildsrc);
				if (finditor != m_entitylist.end())
				{
					finditor->second = true;
				}
				else
				{
					m_entitylist.insert(std::make_pair(uildsrc, true));
				}
			}
		}

		if (!m_entitylist.empty())
		{
			m_eHexidexStatus = static_cast<E_HEXINDEX_STATUS>(m_eHexidexStatus | E_HEXINDEX_STATUS_ENTITY);
		}
		else
		{
            m_eHexidexStatus = static_cast<E_HEXINDEX_STATUS>(m_eHexidexStatus & ~E_HEXINDEX_STATUS_ENTITY);
        }
        updateIntersect();
    }
	break;
	default:
		break;
	}
	if (!m_sensorlist.empty() || !m_entitylist.empty())
	{
		m_bValid.store(true);
	}
	else
	{
		m_bValid.store(false);
		m_eHexidexStatus = E_HEXINDEX_STATUS_FREE;
	}
}

void HexIdexInfo::updateData(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const H3INDEX& h3, E_DISPLAY_MODE eDdisplayMode, bool bRemove)
{
	if (H3_INIT == m_h3Index || m_h3Index != h3)
	{
		return;
	}

	switch (eDdisplayMode)
	{
	case E_DISPLAY_MODE_WAVE:
	{
		{
			QWriteLocker locker(&m_sensorlist_mutex);
			QPair<TYPE_ULID, TYPE_ULID> uildsrc = qMakePair(sensorulid, sensingmediaid);
			if (bRemove)
			{
				const auto finditor = m_sensorlist.find(uildsrc);
				if (finditor != m_sensorlist.end())
				{
					m_sensorlist.erase(finditor);
				}
			}
			else
			{
				const auto finditor = m_sensorlist.find(uildsrc);
				if (finditor != m_sensorlist.end())
				{
					finditor->second = true;
				}
				else
				{
					m_sensorlist.insert(std::make_pair(uildsrc, true));
				}
			}
		}
		if (!m_sensorlist.empty())
		{
			m_eHexidexStatus = static_cast<E_HEXINDEX_STATUS>(m_eHexidexStatus | E_HEXINDEX_STATUS_SENSOR);
		}
		else
		{
			m_eHexidexStatus = static_cast<E_HEXINDEX_STATUS>(m_eHexidexStatus & ~E_HEXINDEX_STATUS_SENSOR);
        }
        updateIntersect();
    }
	break;
	default:
		break;
	}
	if (!m_sensorlist.empty() || !m_entitylist.empty())
	{
		m_bValid.store(true);
	}
	else
	{
		m_bValid.store(false);
		m_eHexidexStatus = E_HEXINDEX_STATUS_FREE;
	}
}

E_HEXINDEX_STATUS HexIdexInfo::getHexidexStatus()
{
	return m_eHexidexStatus;
}

bool HexIdexInfo::isValid()
{
    return m_bValid.load();
}

void HexIdexInfo::updateIntersect()
{
    EASY_FUNCTION(profiler::colors::Red)
    if(m_eHexidexStatus == gaeactorenvironment_normal::E_HEXINDEX_STATUS_ALL)
    {
        tagIntersectInfo interscet;
        std::unordered_map<QPair<TYPE_ULID, TYPE_ULID>, bool> sensorlist = this->sensorlist();

        std::unordered_map<TYPE_ULID, bool> entitylist = this->entitylist();
        interscet.sensorlist = std::move(sensorlist);
        interscet.entitylist = std::move(entitylist);

        gaeactorenvironment_normal::H3IndexBufferManager::getInstance().appendIntersect(m_h3Index, std::move(interscet));
    }
    else
    {
        gaeactorenvironment_normal::H3IndexBufferManager::getInstance().removeIntersect(m_h3Index);
    }
}

std::unordered_map<QPair<TYPE_ULID, TYPE_ULID>, bool> HexIdexInfo::sensorlist()
{
	QReadLocker locker(&m_sensorlist_mutex);
	return m_sensorlist;
}

std::unordered_map<TYPE_ULID, bool> HexIdexInfo::entitylist()
{
	QReadLocker locker(&m_entitylist_mutex);
	return m_entitylist;
}

H3IndexBufferManager::H3IndexBufferManager()
{

}

INTERSECTINFOMAP& H3IndexBufferManager::IntersectInfoMap()
{
    return m_IntersectInfoMap;
}

QMutex *H3IndexBufferManager::IntersectInfoMap_update_mutex()
{
    return &m_IntersectInfoMap_update_mutex;
}

QReadWriteLock* H3IndexBufferManager::IntersectInfoMap_mutex()
{
    return &m_IntersectInfoMap_mutex;
}

H3IndexBufferManager &H3IndexBufferManager::getInstance()
{
	static H3IndexBufferManager h3indexbuffer;
	return h3indexbuffer;
}

H3IndexBufferManager::~H3IndexBufferManager()
{

}

H3CellInfo H3IndexBufferManager::getCellInfo(const H3INDEX& h3)
{
	H3CellInfo cellinfo;
	cellinfo.basecell = H3_GET_BASE_CELL(h3);
	cellinfo.resolution = H3_GET_RESOLUTION(h3);
//	cellinfo.resolution_basecell = ((int)((((h3)&H3_RES_BC_MASK) >> H3_BC_OFFSET)));
    UINT64 resolution_basecell_digit_origin = (UINT64)(h3 << (H3_NUM_BITS - H3_RES_OFFSET));
    cellinfo.resolution_basecell_digit_valid = resolution_basecell_digit_origin >> ((INDEX_MAPPING_RESOLUTION_MAX - cellinfo.resolution) * 3);
    UINT64 digit_origin = (UINT64)(h3)&H3_INIT;
    cellinfo.digit_valid = digit_origin >> ((INDEX_MAPPING_RESOLUTION_MAX - cellinfo.resolution) * 3);
	return cellinfo;
}

std::vector<HexIdexInfo*>  H3IndexBufferManager::getCellBuffersByEntityHex(const H3INDEX& h3)
{
	H3CellInfo h3cellinfo = getCellInfo(h3);
	std::vector<HexIdexInfo*>  hexindexinfos;
	hexindexinfos.resize(h3cellinfo.resolution + 1);
	for (int res = 0; res <= h3cellinfo.resolution; res++)
	{
		H3INDEX parentindex;
		if (E_SUCCESS == cellToParent(h3, res, &parentindex))
		{
			HexIdexInfo* pHexIdexInfo = getCellBufferByHex(parentindex);
			if (pHexIdexInfo)
			{
				hexindexinfos[res] = pHexIdexInfo;
			}
		}
	}
	return hexindexinfos;
}

HexIdexInfo* H3IndexBufferManager::getCellBufferByHex(const H3INDEX& h3)
{
    EASY_FUNCTION(profiler::colors::Green)
	HexIdexInfo* hexindexinfo = nullptr;
	H3CellInfo h3cellinfo = getCellInfo(h3);
    {
        QMutexLocker locker(&m_h3CellBuffer_mutex);
        auto _h3indexBuffer_itor = m_Cellbuffer.find(h3cellinfo.resolution_basecell_digit_valid);
        if (_h3indexBuffer_itor != m_Cellbuffer.end())
        {
            hexindexinfo = _h3indexBuffer_itor->second;
        }
    }
    if(hexindexinfo == nullptr)
    {
        hexindexinfo = new HexIdexInfo();
        hexindexinfo->init(h3, std::move(h3cellinfo));
        {
            QMutexLocker locker(&m_h3CellBuffer_mutex);
            m_Cellbuffer.insert(std::make_pair(hexindexinfo->m_h3CellInfo.resolution_basecell_digit_valid, hexindexinfo));
        }
    }
    return hexindexinfo;
}

void H3IndexBufferManager::lockIntersect()
{
    m_IntersectInfoMap_update_mutex.lock();
}

void H3IndexBufferManager::unlockIntersect()
{
    m_IntersectInfoMap_update_mutex.unlock();
}

void H3IndexBufferManager::appendIntersect(const H3INDEX &h3, tagIntersectInfo &&info)
{
    EASY_FUNCTION(profiler::colors::Green)
    QWriteLocker locker(&m_IntersectInfoMap_mutex);
    auto itor = m_IntersectInfoMap.find(h3);
    if(itor != m_IntersectInfoMap.end())
    {
        itor->second = std::move(info);
    }
    else
    {
        m_IntersectInfoMap.insert(std::make_pair(h3, std::move(info)));
    }
}


void H3IndexBufferManager::removeIntersect(const H3INDEX &h3)
{
    EASY_FUNCTION(profiler::colors::Green)
    QWriteLocker locker(&m_IntersectInfoMap_mutex);
    auto itor = m_IntersectInfoMap.find(h3);
    if(itor != m_IntersectInfoMap.end())
    {
        m_IntersectInfoMap.erase(itor);
    }
}

CELLBUFFERMAP H3IndexBufferManager::getCellbuffers()
{
    QMutexLocker locker(&m_h3CellBuffer_mutex);
    return m_Cellbuffer;
}

std::unordered_map<H3INDEX, tagIntersectInfo> H3IndexBufferManager::getIntersectInfos()
{
    EASY_FUNCTION(profiler::colors::Green)
    QMutexLocker _IntersectInfoMap_update_locker(&m_IntersectInfoMap_update_mutex);

    QReadLocker locker(&m_IntersectInfoMap_mutex);
    return m_IntersectInfoMap;
}

std::unordered_map<H3INDEX, tagIntersectInfo> H3IndexBufferManager::getIntersectInfos_by_cores(const TYPE_ULID &entityid)
{
    EASY_FUNCTION(profiler::colors::Green)
    std::unordered_map<H3INDEX, tagIntersectInfo> ret;
    {
        QMutexLocker _IntersectInfoMap_update_locker(&m_IntersectInfoMap_update_mutex);
        QReadLocker locker(&m_IntersectInfoMap_mutex);
        //返回的结果可能必须只会存在 或者 没有
        auto intersectInfos_itor = m_IntersectInfoMap.begin();
        while (intersectInfos_itor != m_IntersectInfoMap.end())
        {
            auto exist_itor = intersectInfos_itor->second.entitylist.find(entityid);
            if(exist_itor != intersectInfos_itor->second.entitylist.end())
            {
                ret.insert(std::make_pair(intersectInfos_itor->first, intersectInfos_itor->second));
            }
            intersectInfos_itor++;
        }
    }
    return ret;
}

std::unordered_map<H3INDEX, tagIntersectInfo> H3IndexBufferManager::getIntersectInfos_by_sensors(const TYPE_ULID &sensorid, const TYPE_ULID &sensingmediaid)
{
    EASY_FUNCTION(profiler::colors::Green)
    QPair<TYPE_ULID, TYPE_ULID> pair_val = qMakePair(sensorid, sensingmediaid);
    std::unordered_map<H3INDEX, tagIntersectInfo> ret;
    {
        QMutexLocker _IntersectInfoMap_update_locker(&m_IntersectInfoMap_update_mutex);
        QReadLocker locker(&m_IntersectInfoMap_mutex);
        //返回的结果可能必须只会存在 或者 没有
        auto intersectInfos_itor = m_IntersectInfoMap.begin();
        while (intersectInfos_itor != m_IntersectInfoMap.end())
        {
            auto exist_itor = intersectInfos_itor->second.sensorlist.find(pair_val);
            if(exist_itor != intersectInfos_itor->second.sensorlist.end())
            {
                ret.insert(std::make_pair(intersectInfos_itor->first, intersectInfos_itor->second));
            }
            intersectInfos_itor++;
        }
    }
    return ret;
}


void H3IndexBufferManager::deal_hexindex_entity(const TYPE_ULID& uildsrc, const H3INDEX& h3, E_DISPLAY_MODE eDdisplayMode, bool bRemove)
{
    EASY_FUNCTION(profiler::colors::Green)
	UINT32 basecell = H3_GET_BASE_CELL(h3);
	UINT32 resolution = H3_GET_RESOLUTION(h3);
	UINT64 digit_origin = (UINT64)(h3)&H3_INIT;

	std::vector<HexIdexInfo*> pHexIdexInfos = getCellBuffersByEntityHex(h3);
	if (!pHexIdexInfos.empty())
	{
		for (int index = 0; index < pHexIdexInfos.size(); index++)
		{
			HexIdexInfo* pHexIdexInfo = pHexIdexInfos[index];
			if (pHexIdexInfo)
			{
				pHexIdexInfo->updateData(uildsrc, h3, basecell, resolution, digit_origin, eDdisplayMode, bRemove);
			}
		}
	}
}

void H3IndexBufferManager::deal_hexindex_sensor(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const H3INDEX& h3, E_DISPLAY_MODE eDdisplayMode, bool bRemove)
{    
    EASY_FUNCTION(profiler::colors::Green)
	HexIdexInfo* pHexIdexInfo = getCellBufferByHex(h3);
	if (pHexIdexInfo)
	{
		pHexIdexInfo->updateData(sensorulid, sensingmediaid, h3, eDdisplayMode, bRemove);
	}
}

GaeactorProcessor& GaeactorProcessor::getInstance()
{
	static GaeactorProcessor gaeactorprocessor;
	return gaeactorprocessor;
}

GaeactorProcessor::~GaeactorProcessor()
{

}

void GaeactorProcessor::erase_event_runtime_state(const EVENT_KEY_TYPE &key)
{
    m_event_runtime_state_map.erase(key);
}

void GaeactorProcessor::mark_event_seen(const EVENT_KEY_TYPE &key, UINT64 curTimestamp)
{
    EventRuntimeState &state = m_event_runtime_state_map[key];
    state.invalid_reason = EventInvalidReason::None;
    state.last_seen_timestamp = curTimestamp;
    state.first_missing_timestamp = 0;
}

void GaeactorProcessor::mark_event_emitted(const EVENT_KEY_TYPE &key, UINT64 curTimestamp)
{
    EventRuntimeState &state = m_event_runtime_state_map[key];
    if(state.last_seen_timestamp == 0)
    {
        state.last_seen_timestamp = curTimestamp;
    }
    state.last_emit_timestamp = curTimestamp;
}

void GaeactorProcessor::mark_event_missing(const EVENT_KEY_TYPE &key, UINT64 curTimestamp, EventInvalidReason invalidReason)
{
    EventRuntimeState &state = m_event_runtime_state_map[key];
    if(state.invalid_reason != invalidReason || state.first_missing_timestamp == 0)
    {
        state.invalid_reason = invalidReason;
        state.first_missing_timestamp = curTimestamp;
    }
}

UINT64 GaeactorProcessor::event_last_emit_timestamp(const EVENT_KEY_TYPE &key, UINT64 fallbackTimestamp) const
{
    auto it = m_event_runtime_state_map.find(key);
    if(it != m_event_runtime_state_map.end() && it->second.last_emit_timestamp != 0)
    {
        return it->second.last_emit_timestamp;
    }
    return fallbackTimestamp;
}

bool GaeactorProcessor::event_should_remove(const EVENT_KEY_TYPE &key, UINT64 curTimestamp) const
{
    auto it = m_event_runtime_state_map.find(key);
    if(it != m_event_runtime_state_map.end())
    {
        return should_remove_event_state(it->second, curTimestamp);
    }
    return false;
}

void GaeactorProcessor::emit_remove_and_erase_event(std::unordered_map<EVENT_KEY_TYPE, QPair<EVENT_INFO,bool>>::iterator &eventIt,
                                                    UINT64 curTimestamp,
                                                    EventInvalidReason invalidReason,
                                                    EVENTS_HASHMAP &clearEventlist)
{
    mark_event_missing(eventIt->first, curTimestamp, invalidReason);
    EVENT_INFO &event_info = eventIt->second.first;
    event_info.m_timestamp = curTimestamp;
    clearEventlist.insert(std::make_pair(eventIt->first, eventIt->second.first));
    erase_event_runtime_state(eventIt->first);
    eventIt = m_exist_events_map.erase(eventIt);
}

void GaeactorProcessor::remove_events_by_entity(const TYPE_ULID &entityid,
                                                UINT64 curTimestamp,
                                                EventInvalidReason invalidReason,
                                                IDENTIFI_EVENT_INFO *eventinfo)
{
    QWriteLocker locker(&m_exist_events_map_mutex);
    EVENTS_HASHMAP *clearEventlist = eventinfo ? &std::get<1>(*eventinfo) : nullptr;
    auto it = m_exist_events_map.begin();
    while(it != m_exist_events_map.end())
    {
        if(it->first.entityid == entityid)
        {
            if(clearEventlist)
            {
                emit_remove_and_erase_event(it, curTimestamp, invalidReason, *clearEventlist);
            }
            else
            {
                mark_event_missing(it->first, curTimestamp, invalidReason);
                ++it;
            }
            continue;
        }
        ++it;
    }
}

void GaeactorProcessor::remove_events_by_sensor(const TYPE_ULID &sensorid,
                                                const TYPE_ULID &sensingmediaid,
                                                UINT64 curTimestamp,
                                                EventInvalidReason invalidReason,
                                                IDENTIFI_EVENT_INFO *eventinfo)
{
    QWriteLocker locker(&m_exist_events_map_mutex);
    EVENTS_HASHMAP *clearEventlist = eventinfo ? &std::get<1>(*eventinfo) : nullptr;
    auto it = m_exist_events_map.begin();
    while(it != m_exist_events_map.end())
    {
        if(it->first.sensorid == sensorid && it->first.sensingmediaid == sensingmediaid)
        {
            if(clearEventlist)
            {
                emit_remove_and_erase_event(it, curTimestamp, invalidReason, *clearEventlist);
            }
            else
            {
                mark_event_missing(it->first, curTimestamp, invalidReason);
                ++it;
            }
            continue;
        }
        ++it;
    }
}

void GaeactorProcessor::remove_events_by_sensor_owner(const TYPE_ULID &sensorid,
                                                      UINT64 curTimestamp,
                                                      EventInvalidReason invalidReason,
                                                      IDENTIFI_EVENT_INFO *eventinfo)
{
    QWriteLocker locker(&m_exist_events_map_mutex);
    EVENTS_HASHMAP *clearEventlist = eventinfo ? &std::get<1>(*eventinfo) : nullptr;
    auto it = m_exist_events_map.begin();
    while(it != m_exist_events_map.end())
    {
        if(it->first.sensorid == sensorid)
        {
            if(clearEventlist)
            {
                emit_remove_and_erase_event(it, curTimestamp, invalidReason, *clearEventlist);
            }
            else
            {
                mark_event_missing(it->first, curTimestamp, invalidReason);
                ++it;
            }
            continue;
        }
        ++it;
    }
}

void GaeactorProcessor::cleardata()
{
	{
		QReadLocker locker(&m_sensorInfosMap_mutex);
		auto _sensorInfosMap_itor = this->m_sensorInfosMap.begin();
		while (_sensorInfosMap_itor != this->m_sensorInfosMap.end())
		{
			tagHexindexSensorInfo* ptagHexindexSensorInfo = _sensorInfosMap_itor->second;
			if(ptagHexindexSensorInfo)
			{
				delete ptagHexindexSensorInfo;
			}

			_sensorInfosMap_itor++;
		}
	}
	{
		QWriteLocker locker(&m_sensorInfosMap_mutex);
		this->m_sensorInfosMap.clear();
	}
}

H3IndexBufferManager& GaeactorProcessor::getBuffer()
{
    return gaeactorenvironment_normal::H3IndexBufferManager::getInstance();
}

void GaeactorProcessor::deal_hexindex(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const H3INDEX& h3, E_DISPLAY_MODE eDdisplayMode, bool bRemove)
{    
    EASY_FUNCTION(profiler::colors::Green)
	switch (eDdisplayMode)
	{
	case E_DISPLAY_MODE_ENTITY:
	{
		if (bRemove)
		{
			clear_hexindex_entity(sensorulid, h3);
		}
		else
		{
			deal_hexindex_entity(sensorulid, h3);
		}
	}
	break;
	case E_DISPLAY_MODE_WAVE:
	{
		HEXIDX_ARRAY hexidxslist;
		hexidxslist.push_back(h3);

		if (bRemove)
		{
			clear_hexindex_sensor(sensorulid, sensingmediaid, hexidxslist);
		}
		else
		{
			deal_hexindex_sensor(sensorulid, sensingmediaid, hexidxslist);
		}
	}
	break;
	case E_DISPLAY_MODE_INTERSECTION:
		break;
	case E_DISPLAY_MODE_ECHO:
		break;
	default:
		break;
	}
}

void GaeactorProcessor::clear_hexindex_entity(const TYPE_ULID& uildsrc)
{
	QReadLocker locker(&m_entityInfosMap_mutex);
	auto entityinfo_itor = m_entityInfosMap.find(uildsrc);
	if (entityinfo_itor != m_entityInfosMap.end())
	{
        gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, entityinfo_itor->second.m_h3Index, E_DISPLAY_MODE_ENTITY, true);
		entityinfo_itor->second.m_bValid = false;
	}
}

void GaeactorProcessor::clear_hexindex_entity(const TYPE_ULID& uildsrc, const H3INDEX& h3)
{
	QReadLocker locker(&m_entityInfosMap_mutex);
	auto entityinfo_itor = m_entityInfosMap.find(uildsrc);
	if (entityinfo_itor != m_entityInfosMap.end())
	{
        if (/*entityinfo_itor->second.m_bValid &&*/ h3 == entityinfo_itor->second.m_h3Index)
		{
            gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, entityinfo_itor->second.m_h3Index, E_DISPLAY_MODE_ENTITY, true);
			entityinfo_itor->second.m_bValid = false;
		}
	}
}

void GaeactorProcessor::clear_hexindex_sensor(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid)
{
	{
		QReadLocker locker(&m_sensorInfosMap_mutex);
		auto sensorInfo_itor = m_sensorInfosMap.find(sensorulid);
		if (sensorInfo_itor != m_sensorInfosMap.end() && sensorInfo_itor->second)
		{
			tagHexindexSensorInfo *hexsensorinfo = sensorInfo_itor->second;
			hexsensorinfo->clear_hexindex_sensor(sensorulid, sensingmediaid);
		}
	}
}

void GaeactorProcessor::clear_hexindex_sensor(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const HEXIDX_ARRAY& hexidxslist)
{
	{
		QReadLocker locker(&m_sensorInfosMap_mutex);
		auto sensorInfo_itor = m_sensorInfosMap.find(sensorulid);
		if (sensorInfo_itor != m_sensorInfosMap.end() && sensorInfo_itor->second)
		{
			tagHexindexSensorInfo *hexsensorinfo = sensorInfo_itor->second;
			hexsensorinfo->clear_hexindex_sensor_by_hexidexlist(sensorulid, sensingmediaid, hexidxslist);
		}
	}
}

void GaeactorProcessor::deal_hexindex_entity(const TYPE_ULID& uildsrc, const H3INDEX& h3)
{
	bool bNewAppend = true;
	{
		QWriteLocker locker(&m_entityInfosMap_mutex);
		auto entityinfo_itor = m_entityInfosMap.find(uildsrc);
		if (entityinfo_itor != m_entityInfosMap.end())
        {
            bool bUpdateRemoveAppend = false;
			if (entityinfo_itor->second.m_h3Index != h3)
			{
//				if (entityinfo_itor->second.m_bValid)
				{
                    bUpdateRemoveAppend = true;
                    //此处添加交互关系map ，是因为存在更新，避免出现移除再添加时候的中间时间差，导致产生多余的移除再调教事件，当同个飞机的h3索引更新，移除之前先上锁，添加之后再解锁
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().lockIntersect();
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, entityinfo_itor->second.m_h3Index, E_DISPLAY_MODE_ENTITY, true);
				}
				entityinfo_itor->second.m_bValid = false;
			}
			else
			{
				entityinfo_itor->second.m_bValid = true;
			}
			if (!entityinfo_itor->second.m_bValid)
			{
				entityinfo_itor->second.m_bValid = true;
				entityinfo_itor->second.m_h3Index = h3;
                gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, h3, E_DISPLAY_MODE_ENTITY, false);
                if(bUpdateRemoveAppend)
                {
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().unlockIntersect();
                }
			}
			bNewAppend = false;
		}
	}
	if(bNewAppend)
	{
		tagHexindexEntityInfo hexindexentityinfo;
		hexindexentityinfo.m_h3Index = h3;
		hexindexentityinfo.m_bValid = true;
		{
			QWriteLocker locker(&m_entityInfosMap_mutex);
			m_entityInfosMap.insert(std::make_pair(uildsrc, std::move(hexindexentityinfo)));

            std::stringstream ss;
            ss<<"++++++++++++++++++++++++++total entity size:"<<m_entityInfosMap.size();
            TRACE_LOG_PRINT_EX2(ss);
		}
        gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, h3, E_DISPLAY_MODE_ENTITY, false);
	}
}

void GaeactorProcessor::update_hexindex_entity(const TYPE_ULID& uildsrc, const H3INDEX& h3,
                                               const FLOAT64 &hgt, const transdata_entityposinfo& _entityinfo,
                                               IDENTIFI_EVENT_INFO *eventinfo)
{
	EASY_FUNCTION(profiler::colors::Green)
    const bool bNeedClear = (h3 == 0);
	bool bNewAppend = true;
	{
		QWriteLocker locker(&m_entityInfosMap_mutex);
		auto entityinfo_itor = m_entityInfosMap.find(uildsrc);
		if (entityinfo_itor != m_entityInfosMap.end())
		{
            bool bUpdateRemoveAppend = false;
			if (entityinfo_itor->second.m_h3Index != h3)
			{
                //if (entityinfo_itor->second.m_bValid)
				{
                    bUpdateRemoveAppend = true;
                    //此处添加交互关系map ，是因为存在更新，避免出现移除再添加时候的中间时间差，导致产生多余的移除再调教事件，当同个飞机的h3索引更新，移除之前先上锁，添加之后再解锁
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().lockIntersect();

                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, entityinfo_itor->second.m_h3Index, E_DISPLAY_MODE_ENTITY, true);
				}
				entityinfo_itor->second.m_bValid = false;
			}
			else
			{
                entityinfo_itor->second.m_bValid = (h3 != 0) ? true : false;
                entityinfo_itor->second.m_h3Index = h3;
                entityinfo_itor->second.m_entityInfo = _entityinfo;
            }
            if (!entityinfo_itor->second.m_bValid)
            {
                entityinfo_itor->second.m_bValid = (h3 != 0) ? true : false;
                entityinfo_itor->second.m_h3Index = h3;
                entityinfo_itor->second.m_entityInfo = _entityinfo;
                entityinfo_itor->second.m_isSensor = (PROPERTY_GET_TYPE(_entityinfo.PARAM_sensor_property) == AGENT_ENTITY_PROPERTY_SENSOR) ? true : false;
                if(h3 != 0)
                {
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, h3, E_DISPLAY_MODE_ENTITY, false);
                }
                if(bUpdateRemoveAppend)
                {
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().unlockIntersect();
                }
            }

			bNewAppend = false;
		}
	}
    if(bNewAppend)
	{
		tagHexindexEntityInfo hexindexentityinfo;
        hexindexentityinfo.m_h3Index = h3;
        hexindexentityinfo.m_bValid = (h3 != 0) ? true : false;
		hexindexentityinfo.m_entityInfo = _entityinfo;
        hexindexentityinfo.m_isSensor = (PROPERTY_GET_TYPE(_entityinfo.PARAM_sensor_property) == AGENT_ENTITY_PROPERTY_SENSOR)? true : false;
		{
			QWriteLocker locker(&m_entityInfosMap_mutex);
			m_entityInfosMap.insert(std::make_pair(uildsrc, std::move(hexindexentityinfo)));

            std::stringstream ss;
            ss<<"++++++++++++++++++++++++++total entity size:"<<m_entityInfosMap.size();
            TRACE_LOG_PRINT_EX2(ss);

		}
        if(h3 != 0)
        {
            gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_entity(uildsrc, h3, E_DISPLAY_MODE_ENTITY, false);
        }
	}
    if(bNeedClear)
    {
#if 0
        UINT64 curTimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
#else
        UINT64 curTimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;
#endif
        remove_events_by_entity(uildsrc, curTimestamp, EventInvalidReason::EntityCleared, eventinfo);
        remove_events_by_sensor_owner(uildsrc, curTimestamp, EventInvalidReason::ForceClear, eventinfo);
    }
}

void GaeactorProcessor::deal_hexindex_sensor(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const HEXIDX_ARRAY& hexidxslist, const UINT32 &_silent_time)
{    
    EASY_FUNCTION(profiler::colors::Green)
	UINT32 silent_time = _silent_time;
	UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();

	bool bNewAppend = true;
	{
		QWriteLocker locker(&m_sensorInfosMap_mutex);
		auto sensorInfo_itor = m_sensorInfosMap.find(sensorulid);
		if (sensorInfo_itor != m_sensorInfosMap.end() && sensorInfo_itor->second)
		{
			tagHexindexSensorInfo *hexindexsensorinfo = sensorInfo_itor->second;
			auto ptagHexindexlistSensorInfo = hexindexsensorinfo->getHexindexlistSensorInfo(sensingmediaid);
			if (nullptr != ptagHexindexlistSensorInfo)
            {
                if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE())
                {
                    //清理旧的存在 新的不存在 的无效的
                    force_cover_update_hexindex_sensor_h3list_ex(sensorulid, sensingmediaid, hexidxslist, ptagHexindexlistSensorInfo);
                }
                ///////////////////////////////////////////////////////////////////////////////
				//新的存在 旧的不存在 / 新的存在 旧的存在但被设置无效的
				HEXIDX_ARRAY newapendhexidxslist;
				ptagHexindexlistSensorInfo->deal_newappend_hexindexs_by_h3list(newapendhexidxslist, hexidxslist, currentTimeStamp);
				for (auto newitem : newapendhexidxslist)
				{
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, newitem, E_DISPLAY_MODE_WAVE, false);
				}


				if (!hexidxslist.empty())
				{
					ptagHexindexlistSensorInfo->m_bValid = true;
					ptagHexindexlistSensorInfo->m_silent_time = silent_time;
					ptagHexindexlistSensorInfo->m_lastUpdateTimestamp = currentTimeStamp;
				}
				///////////////////////////////////////////////////////////////////////////////
			}
			else
			{
				tagHexindexlistSensorInfo *hexindexlistensorinfo = new tagHexindexlistSensorInfo;
				for (auto h3 : hexidxslist)
				{
					hexindexlistensorinfo->append_hexindexinfo(h3, currentTimeStamp);
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, h3, E_DISPLAY_MODE_WAVE, false);
				}
				if (!hexidxslist.empty())
				{
					hexindexlistensorinfo->m_bValid = true;
					hexindexlistensorinfo->m_silent_time = silent_time;
					hexindexlistensorinfo->m_lastUpdateTimestamp = currentTimeStamp;
				}
				hexindexsensorinfo->append_HexindexlistSensorInfo(sensingmediaid, std::move(hexindexlistensorinfo));
			}
			bNewAppend = false;
		}
	}
	if(bNewAppend)
	{
		tagHexindexSensorInfo *hexindexsensorinfo = new tagHexindexSensorInfo;

		tagHexindexlistSensorInfo *hexindexlistensorinfo = new tagHexindexlistSensorInfo;
		for (auto h3 : hexidxslist)
		{
			hexindexlistensorinfo->append_hexindexinfo(h3, currentTimeStamp);
            gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, h3, E_DISPLAY_MODE_WAVE, false);
		}
		if (!hexidxslist.empty())
		{
			hexindexlistensorinfo->m_bValid = true;
			hexindexlistensorinfo->m_silent_time = silent_time;
			hexindexlistensorinfo->m_lastUpdateTimestamp = currentTimeStamp;
		}

		hexindexsensorinfo->append_HexindexlistSensorInfo(sensingmediaid, std::move(hexindexlistensorinfo));
		{
			QWriteLocker locker(&m_sensorInfosMap_mutex);
			m_sensorInfosMap.insert(std::make_pair(sensorulid, std::move(hexindexsensorinfo)));

			//LOG_PRINT_STR_EX("++++++++++++++++++++++++++total sensor size:"+QString::number(m_sensorInfosMap.size()));
		}
	}
}
std::vector<UINT8> GaeactorProcessor::get_using_resolutions()
{
    QReadLocker locker(&m_resolutions_count_map_mutex);
    return m_resolutions_count_map_keys;
}

UINT8 GaeactorProcessor::get_using_max_resolution()
{
    QReadLocker locker(&m_resolutions_count_map_mutex);
    return m_resolution_max;
}

UINT8 GaeactorProcessor::get_using_min_resolution()
{
    QReadLocker locker(&m_resolutions_count_map_mutex);
    return m_resolution_min;
}



void GaeactorProcessor::update_hexindex_sensor(const TYPE_ULID &sensorulid,
                                               const TYPE_ULID &sensingmediaid,
                                               const HEXIDX_HGT_ARRAY  &_hexidxs,
                                               transdata_sensorposinfo &&_sensorinfo,
                                               POLYGON_LIST &&_polygon,
                                               IDENTIFI_EVENT_INFO *eventinfo)
{
	EASY_FUNCTION(profiler::colors::Green)
	UINT32 silent_time = _sensorinfo.PARAM_wave_silent_time_gap;
	UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    const bool bNeedClear = _hexidxs.empty() && _polygon.empty();
	bool bNewAppend = true;
	{
		QWriteLocker locker(&m_sensorInfosMap_mutex);
		auto sensorInfo_itor = m_sensorInfosMap.find(sensorulid);
		if (sensorInfo_itor != m_sensorInfosMap.end() && sensorInfo_itor->second)
		{
			tagHexindexSensorInfo *hexindexsensorinfo = sensorInfo_itor->second;

            hexindexsensorinfo->m_bValid = true;
            hexindexsensorinfo->m_sensorinfo = _sensorinfo;

			auto ptagHexindexlistSensorInfo = hexindexsensorinfo->getHexindexlistSensorInfo(sensingmediaid);
			if (nullptr != ptagHexindexlistSensorInfo)
            {
                if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_CLEAR_OLD_SENSOR_SENSINGMEDIA_FORCE_COVER_MODE())
                {
                    //清理旧的存在 新的不存在 的无效的
                    force_cover_update_hexindex_sensor_ex(sensorulid, sensingmediaid, _hexidxs, ptagHexindexlistSensorInfo);
                }
                ///////////////////////////////////////////////////////////////////////////////
                //新的存在 旧的不存在 / 新的存在 旧的存在但被设置无效的
				HEXIDX_ARRAY newapendhexidxslist;
				ptagHexindexlistSensorInfo->deal_newappend_hexindexs_by_h3list(newapendhexidxslist, _hexidxs,currentTimeStamp);
				for (auto newitem : newapendhexidxslist)
				{
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, newitem, E_DISPLAY_MODE_WAVE, false);
				}
				if (!_hexidxs.empty())
				{
                    ptagHexindexlistSensorInfo->m_sensorInfo = std::move(_sensorinfo);
                    ptagHexindexlistSensorInfo->m_polygon = std::move(_polygon);
					ptagHexindexlistSensorInfo->m_bValid = true;
					ptagHexindexlistSensorInfo->m_silent_time = silent_time;
					ptagHexindexlistSensorInfo->m_lastUpdateTimestamp = currentTimeStamp;
				}
				///////////////////////////////////////////////////////////////////////////////
			}
			else
			{
				tagHexindexlistSensorInfo *hexindexlistensorinfo = new tagHexindexlistSensorInfo;
				for (auto _hexidxs_item : _hexidxs)
				{
					const H3INDEX& h3 = _hexidxs_item.PARAM_seq_hexidx_element;

					hexindexlistensorinfo->append_hexindexinfo(h3, currentTimeStamp, _hexidxs_item);
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, h3, E_DISPLAY_MODE_WAVE, false);
				}
				if (!_hexidxs.empty())
				{
                    hexindexlistensorinfo->m_sensorInfo = std::move(_sensorinfo);
                    hexindexlistensorinfo->m_polygon = std::move(_polygon);
					hexindexlistensorinfo->m_bValid = true;
					hexindexlistensorinfo->m_silent_time = silent_time;
					hexindexlistensorinfo->m_lastUpdateTimestamp = currentTimeStamp;
				}

				hexindexsensorinfo->append_HexindexlistSensorInfo(sensingmediaid, std::move(hexindexlistensorinfo));
			}
			bNewAppend = false;
		}
	}
	if(bNewAppend)
	{
        tagHexindexSensorInfo *hexindexsensorinfo = new tagHexindexSensorInfo;
        hexindexsensorinfo->m_bValid = true;
        hexindexsensorinfo->m_sensorinfo = _sensorinfo;

		tagHexindexlistSensorInfo *hexindexlistensorinfo = new tagHexindexlistSensorInfo;

		for (auto _hexidxs_item : _hexidxs)
		{
			const H3INDEX& h3 = _hexidxs_item.PARAM_seq_hexidx_element;
            {
                UINT8 res = (UINT8)H3_GET_RESOLUTION(h3);

                QWriteLocker locker(&m_resolutions_count_map_mutex);
                auto _resolutions_count_map_itor = m_resolutions_count_map.find(res);
                if (_resolutions_count_map_itor != m_resolutions_count_map.end())
                {
                    m_resolutions_count_map.insert(std::make_pair(res, 1));
                    m_resolutions_count_map_keys.push_back(res);
                    std::sort(m_resolutions_count_map_keys.begin(), m_resolutions_count_map_keys.end());
                    m_resolution_min = (std::min)(m_resolution_min, res);
                    m_resolution_max = (std::max)(m_resolution_max, res);
                }
                else
                {
                    _resolutions_count_map_itor->second = _resolutions_count_map_itor->second + 1;
                }
            }
			hexindexlistensorinfo->append_hexindexinfo(h3, currentTimeStamp, _hexidxs_item);
            gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, h3, E_DISPLAY_MODE_WAVE, false);
		}
		if (!_hexidxs.empty())
		{
            hexindexlistensorinfo->m_sensorInfo = std::move(_sensorinfo);
            hexindexlistensorinfo->m_polygon = std::move(_polygon);
			hexindexlistensorinfo->m_bValid = true;
			hexindexlistensorinfo->m_silent_time = silent_time;
			hexindexlistensorinfo->m_lastUpdateTimestamp = currentTimeStamp;
		}

		hexindexsensorinfo->append_HexindexlistSensorInfo(sensingmediaid, std::move(hexindexlistensorinfo));
		{
			QWriteLocker locker(&m_sensorInfosMap_mutex);
			m_sensorInfosMap.insert(std::make_pair(sensorulid, std::move(hexindexsensorinfo)));

			//LOG_PRINT_STR_EX("++++++++++++++++++++++++++total sensor size:"+QString::number(m_sensorInfosMap.size()));
        }
    }
    if(bNeedClear)
    {
#if 0
        UINT64 curTimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
#else
        UINT64 curTimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;
#endif
        remove_events_by_sensor(sensorulid, sensingmediaid, curTimestamp, EventInvalidReason::SensorCleared, eventinfo);
    }
}

void GaeactorProcessor::force_cover_deal_hexindex_sensor(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const HEXIDX_ARRAY &hexidxslist, const UINT32 &_silent_time)
{
//    EASY_FUNCTION(profiler::colors::Green)
    {
        QWriteLocker locker(&m_sensorInfosMap_mutex);
        auto sensorInfo_itor = m_sensorInfosMap.find(sensorulid);
        if (sensorInfo_itor != m_sensorInfosMap.end() && sensorInfo_itor->second)
        {
            tagHexindexSensorInfo *hexindexsensorinfo = sensorInfo_itor->second;
            auto ptagHexindexlistSensorInfo = hexindexsensorinfo->getHexindexlistSensorInfo(sensingmediaid);
            if (nullptr != ptagHexindexlistSensorInfo)
            {
                //清理旧的存在 新的不存在 的无效的
                force_cover_update_hexindex_sensor_h3list_ex(sensorulid, sensingmediaid, hexidxslist, ptagHexindexlistSensorInfo);
            }
        }
    }
}


void GaeactorProcessor::force_cover_update_hexindex_sensor(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const HEXIDX_HGT_ARRAY &_hexidxs, transdata_sensorposinfo &&_sensorinfo, POLYGON_LIST &&_polygon)
{
    EASY_FUNCTION(profiler::colors::Green)
    {
        QWriteLocker locker(&m_sensorInfosMap_mutex);
        auto sensorInfo_itor = m_sensorInfosMap.find(sensorulid);
        if (sensorInfo_itor != m_sensorInfosMap.end() && sensorInfo_itor->second)
        {
            tagHexindexSensorInfo *hexindexsensorinfo = sensorInfo_itor->second;

            hexindexsensorinfo->m_bValid = true;
            hexindexsensorinfo->m_sensorinfo = _sensorinfo;

            auto ptagHexindexlistSensorInfo = hexindexsensorinfo->getHexindexlistSensorInfo(sensingmediaid);
            if (nullptr != ptagHexindexlistSensorInfo)
            {
                //清理旧的存在 新的不存在 的无效的
                force_cover_update_hexindex_sensor_ex(sensorulid, sensingmediaid, _hexidxs, ptagHexindexlistSensorInfo);
            }
        }
    }
}

void GaeactorProcessor::refresh_silent_timeout()
{
	UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
	QReadLocker locker(&m_sensorInfosMap_mutex);
	auto sensorInfo_itor = m_sensorInfosMap.begin();
	while (sensorInfo_itor != m_sensorInfosMap.end())
	{
		if(sensorInfo_itor->second)
		{
			const TYPE_ULID &sensorulid = sensorInfo_itor->first;
			tagHexindexSensorInfo *hexindexsensorinfo = sensorInfo_itor->second;
			hexindexsensorinfo->refresh_silent_timeout(sensorulid, currentTimeStamp);
		}
		sensorInfo_itor++;
	}
}

transdata_entityposinfo GaeactorProcessor::gettransdata_entityposinfo(const TYPE_ULID &ulid)
{
	QReadLocker locker(&m_entityInfosMap_mutex);
	auto itor2 = m_entityInfosMap.find(ulid);
	if (itor2 != m_entityInfosMap.cend())
	{
		return itor2->second.m_entityInfo;
	}
	return transdata_entityposinfo();
}

bool GaeactorProcessor::isEntityHaveSensorProperty(const TYPE_ULID &entityulid)
{
	//EASY_FUNCTION(profiler::colors::DeepOrange)
	bool isSensor = false;
	QReadLocker locker(&m_entityInfosMap_mutex);
	auto entityuliditor = m_entityInfosMap.find(entityulid);
	if (entityuliditor != m_entityInfosMap.end())
	{
		isSensor = entityuliditor->second.m_isSensor;
    }
    return isSensor;
}

void GaeactorProcessor::force_cover_update_hexindex_sensor_h3list_ex(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const HEXIDX_ARRAY &hexidxslist, tagHexindexlistSensorInfo *ptagHexindexlistSensorInfo)
{
    EASY_FUNCTION(profiler::colors::Green)
    //清理旧的存在 新的不存在 的无效的
    HEXIDX_ARRAY invalidhexidxslist;
    ptagHexindexlistSensorInfo->deal_invalid_hexindexs_by_h3list(invalidhexidxslist, hexidxslist);
    for (auto invaliditem : invalidhexidxslist)
    {
        gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, invaliditem, E_DISPLAY_MODE_WAVE, true);
    }

}

void GaeactorProcessor::force_cover_update_hexindex_sensor_ex(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const HEXIDX_HGT_ARRAY &_hexidxs,GaeactorProcessor::tagHexindexlistSensorInfo * ptagHexindexlistSensorInfo)
{
    EASY_FUNCTION(profiler::colors::Green)
    //清理旧的存在 新的不存在 的无效的
    HEXIDX_ARRAY invalidhexidxslist;
    ptagHexindexlistSensorInfo->deal_invalid_hexindexs_by_h3list(invalidhexidxslist, _hexidxs);
    for (auto invaliditem : invalidhexidxslist)
    {
        gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, invaliditem, E_DISPLAY_MODE_WAVE, true);
    }
}


transdata_sensorposinfo GaeactorProcessor::gettransdata_sensorposinfo(const TYPE_ULID &ulid)
{
	QReadLocker locker(&m_sensorInfosMap_mutex);
	auto sensorInfo_itor = m_sensorInfosMap.find(ulid);
	if (sensorInfo_itor != m_sensorInfosMap.cend() && sensorInfo_itor->second)
	{
		return sensorInfo_itor->second->m_sensorinfo;
	}
	return transdata_sensorposinfo();
}

transdata_sensorposinfo GaeactorProcessor::gettransdata_sensorposinfo_by_sensingmedia(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid)
{
	EASY_FUNCTION(profiler::colors::Green)
	QReadLocker locker(&m_sensorInfosMap_mutex);
	auto sensorInfo_itor = m_sensorInfosMap.find(sensorulid);
	if (sensorInfo_itor != m_sensorInfosMap.cend() && sensorInfo_itor->second)
	{
		return sensorInfo_itor->second->gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);
	}
	return transdata_sensorposinfo();
}
//#define INTERSECT_EVENT_AFTER

void GaeactorProcessor::refresh_event(IDENTIFI_EVENT_INFO &identifi_event_info)
{
	EVENTS_HASHMAP &addEventlist = std::get<0>(identifi_event_info);
	EVENTS_HASHMAP &clearEventlist = std::get<1>(identifi_event_info);
	EVENTS_HASHMAP &updateEventlist = std::get<2>(identifi_event_info);

	QWriteLocker locker(&m_exist_events_map_mutex);
	std::unordered_map<EVENT_KEY_TYPE, QPair<EVENT_INFO, bool>> &new_exist_events_map = m_exist_events_map;
	auto new_exist_events_map_itor = new_exist_events_map.begin();
	while(new_exist_events_map_itor != new_exist_events_map.end())
	{
		new_exist_events_map_itor->second.second = false;
		new_exist_events_map_itor++;
	}
    //static UINT64 m_ieventcount_sub = 0;
    //static UINT64 m_ieventcount_plus = 0;
#if 0
        UINT64 curTimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
#else
    UINT64 curTimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;
#endif

#if 1
    std::unordered_map<H3INDEX, tagIntersectInfo> intersectInfos = gaeactorenvironment_normal::H3IndexBufferManager::getInstance().getIntersectInfos();

    auto intersectInfos_itor = intersectInfos.begin();
    while (intersectInfos_itor != intersectInfos.end())
    {
        std::unordered_map<QPair<TYPE_ULID, TYPE_ULID>, bool> &sensorlist = intersectInfos_itor->second.sensorlist;
        std::unordered_map<TYPE_ULID, bool> &entitylist = intersectInfos_itor->second.entitylist;

        auto sensorlist_itor = sensorlist.begin();
        while (sensorlist_itor != sensorlist.end())
        {
            const TYPE_ULID &sensorulid = sensorlist_itor->first.first;
            const TYPE_ULID &sensingmediaid = sensorlist_itor->first.second;
            auto entitylist_itor = entitylist.begin();
            while (entitylist_itor != entitylist.end())
            {
                const TYPE_ULID & entityulid = entitylist_itor->first;
                if (sensorulid == entityulid)
                {
                    entitylist_itor++;
                    continue;
                }
                EVENT_KEY_TYPE eventtile = EVENT_KEY_TYPE{ sensorulid, entityulid, sensingmediaid };

                auto _exist_events_map_itor = new_exist_events_map.find(eventtile);
                if (_exist_events_map_itor != new_exist_events_map.end())
                {
                    EVENT_INFO & event_info = _exist_events_map_itor->second.first;

                    _exist_events_map_itor->second.second = true;
                    mark_event_seen(eventtile, curTimestamp);

                    //update exist event
                    auto new_sensorposinfo = gettransdata_entityposinfo(sensorulid);
                    auto new_entityposinfo = gettransdata_entityposinfo(entityulid);
                    //此处控制update事件的刷新频率，
                    //当场实体发生变化 或 运动实体发生变化 【感知位置发生变化】或 【感知位置未发生变化，但更新周期到了】上次更新时间间隔超过250ms，触发发送
                    //反之场实体未发生变化 且 运动实体未发生变化 且感知时间更新周期太短 ，则不触发该更新事件的发送
                    if(event_info_needs_update(event_info, new_sensorposinfo, new_entityposinfo, curTimestamp, event_last_emit_timestamp(eventtile, event_info.m_timestamp)))
                    {
                        event_info.m_sensorposinfo = std::move(new_sensorposinfo);
                        event_info.m_entityposinfo = std::move(new_entityposinfo);

                        event_info.m_sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);
                        event_info.m_distance = LocationHelper::greatDistanceM(event_info.m_sensorposinfo.PARAM_pos_hexidx, event_info.m_entityposinfo.PARAM_pos_hexidx);
                        event_info.m_entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                        if (event_info.m_entityisSensorProprety)
                        {
                            event_info.m_entityproprety = gettransdata_sensorposinfo(entityulid);
                        }
                        event_info.m_timestamp = curTimestamp;
                        updateEventlist.insert(std::make_pair(eventtile, _exist_events_map_itor->second.first));
                        mark_event_emitted(eventtile, curTimestamp);
                        //std::cout << "update event " << eventtile.sensorid << " " << eventtile.sensingmediaid << " " << eventtile.entityid << std::endl;
                    }
                }
                else
                {
                    //add new event
                    auto _sensorposinfo = gettransdata_entityposinfo(sensorulid);
                    auto _entityposinfo = gettransdata_entityposinfo(entityulid);

                    auto distance = LocationHelper::greatDistanceM(_sensorposinfo.PARAM_pos_hexidx, _entityposinfo.PARAM_pos_hexidx);

                    transdata_sensorposinfo _entityproprety;
                    bool _entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                    if (_entityisSensorProprety)
                    {
                        _entityproprety = gettransdata_sensorposinfo(entityulid);
                    }

                    transdata_sensorposinfo _sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);

                    EVENT_INFO eventinfo{ sensorulid,
                                         entityulid,
                                         sensingmediaid,
                                         std::move(_sensorposinfo),
                                         std::move(_entityposinfo),
                                         std::move(_sensorproprety),
                                         _entityisSensorProprety,
                                         std::move(_entityproprety),
                                         distance ,
                                         curTimestamp};

                    new_exist_events_map.insert(std::make_pair(eventtile, qMakePair(std::move(eventinfo), true)));
                    addEventlist.insert(std::make_pair(eventtile, new_exist_events_map.at(eventtile).first));
                    mark_event_seen(eventtile, curTimestamp);
                    mark_event_emitted(eventtile, curTimestamp);
                    //m_ieventcount_plus++;
                    //std::cout << "add event " << m_ieventcount_plus << " " << eventtile.sensingmediaid << " " << eventtile.entityid << std::endl;
                }
                entitylist_itor++;
            }
            sensorlist_itor++;
        }

        intersectInfos_itor++;
    }

#else
    {
        QMutexLocker IntersectInfoMap_update_mutex_locker(gaeactorenvironment_normal::H3IndexBufferManager::getInstance().IntersectInfoMap_update_mutex());
        QReadLocker IntersectInfoMap_mutex_locker(gaeactorenvironment_normal::H3IndexBufferManager::getInstance().IntersectInfoMap_mutex());

        auto intersectInfos_itor = gaeactorenvironment_normal::H3IndexBufferManager::getInstance().IntersectInfoMap().begin();
        while (intersectInfos_itor != gaeactorenvironment_normal::H3IndexBufferManager::getInstance().IntersectInfoMap().end())
        {
            std::unordered_map<QPair<TYPE_ULID, TYPE_ULID>, bool> &sensorlist = intersectInfos_itor->second.sensorlist;
            std::unordered_map<TYPE_ULID, bool> &entitylist = intersectInfos_itor->second.entitylist;

            auto sensorlist_itor = sensorlist.begin();
            while (sensorlist_itor != sensorlist.end())
            {
                const TYPE_ULID &sensorulid = sensorlist_itor->first.first;
                const TYPE_ULID &sensingmediaid = sensorlist_itor->first.second;
                auto entitylist_itor = entitylist.begin();
                while (entitylist_itor != entitylist.end())
                {
                    const TYPE_ULID & entityulid = entitylist_itor->first;
                    if (sensorulid == entityulid)
                    {
                        entitylist_itor++;
                        continue;
                    }
                    EVENT_KEY_TYPE eventtile = EVENT_KEY_TYPE{ sensorulid, entityulid, sensingmediaid };

                    auto _exist_events_map_itor = new_exist_events_map.find(eventtile);
                    if (_exist_events_map_itor != new_exist_events_map.end())
                    {
                        EVENT_INFO & event_info = _exist_events_map_itor->second.first;

                        _exist_events_map_itor->second.second = true;

                        //update exist event
                        auto new_sensorposinfo = gettransdata_entityposinfo(sensorulid);
                        auto new_entityposinfo = gettransdata_entityposinfo(entityulid);
                        //此处控制update事件的刷新频率，
                        //当场实体发生变化 或 运动实体发生变化 【感知位置发生变化】或 【感知位置未发生变化，但更新周期到了】上次更新时间间隔超过250ms，触发发送
                        //反之场实体未发生变化 且 运动实体未发生变化 且感知时间更新周期太短 ，则不触发该更新事件的发送
                        if(event_info.m_sensorposinfo.PARAM_pos_hexidx != new_sensorposinfo.PARAM_pos_hexidx ||
                            event_info.m_entityposinfo.PARAM_pos_hexidx != new_entityposinfo.PARAM_pos_hexidx /*||
                        curTimestamp - event_info.m_timestamp > 250*/)
                        {
                            event_info.m_sensorposinfo = std::move(new_sensorposinfo);
                            event_info.m_entityposinfo = std::move(new_entityposinfo);

                            event_info.m_sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);
                            event_info.m_distance = LocationHelper::greatDistanceM(event_info.m_sensorposinfo.PARAM_pos_hexidx, event_info.m_entityposinfo.PARAM_pos_hexidx);
                            event_info.m_entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                            if (event_info.m_entityisSensorProprety)
                            {
                                event_info.m_entityproprety = gettransdata_sensorposinfo(entityulid);
                            }
                            event_info.m_timestamp = curTimestamp;
                            updateEventlist.insert(std::make_pair(eventtile, _exist_events_map_itor->second.first));
                            //std::cout << "update event " << eventtile.sensorid << " " << eventtile.sensingmediaid << " " << eventtile.entityid << std::endl;
                        }
                    }
                    else
                    {
                        //add new event
                        auto _sensorposinfo = gettransdata_entityposinfo(sensorulid);
                        auto _entityposinfo = gettransdata_entityposinfo(entityulid);

                        auto distance = LocationHelper::greatDistanceM(_sensorposinfo.PARAM_pos_hexidx, _entityposinfo.PARAM_pos_hexidx);

                        transdata_sensorposinfo _entityproprety;
                        bool _entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                        if (_entityisSensorProprety)
                        {
                            _entityproprety = gettransdata_sensorposinfo(entityulid);
                        }

                        transdata_sensorposinfo _sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);

                        EVENT_INFO eventinfo{ sensorulid,
                                             entityulid,
                                             sensingmediaid,
                                             std::move(_sensorposinfo),
                                             std::move(_entityposinfo),
                                             std::move(_sensorproprety),
                                             _entityisSensorProprety,
                                             std::move(_entityproprety),
                                             distance ,
                                             curTimestamp};

                        new_exist_events_map.insert(std::make_pair(eventtile, qMakePair(std::move(eventinfo), true)));
                        addEventlist.insert(std::make_pair(eventtile, new_exist_events_map.at(eventtile).first));
                        //m_ieventcount_plus++;
                        //std::cout << "add event " << m_ieventcount_plus << " " << eventtile.sensingmediaid << " " << eventtile.entityid << std::endl;
                    }
                    entitylist_itor++;
                }
                sensorlist_itor++;
            }

            intersectInfos_itor++;
        }
    }

#endif


	auto clear_exist_events_map_itor = new_exist_events_map.begin();
	while (clear_exist_events_map_itor != new_exist_events_map.end())
		{
			if (!clear_exist_events_map_itor->second.second)
			{
				mark_event_missing(clear_exist_events_map_itor->first, curTimestamp, EventInvalidReason::CoverageMiss);
				if(event_should_remove(clear_exist_events_map_itor->first, curTimestamp))
				{
					emit_remove_and_erase_event(clear_exist_events_map_itor, curTimestamp, EventInvalidReason::CoverageMiss, clearEventlist);
					continue;
				}
			}
		clear_exist_events_map_itor++;
	}
}

void GaeactorProcessor::sweep_stale_events(IDENTIFI_EVENT_INFO &eventinfo)
{
    EVENTS_HASHMAP &clearEventlist = std::get<1>(eventinfo);
    QWriteLocker locker(&m_exist_events_map_mutex);
#if 0
    UINT64 curTimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
#else
    UINT64 curTimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;
#endif

    std::vector<EVENT_KEY_TYPE> keys;
    keys.reserve(m_event_runtime_state_map.size());
    for(const auto &runtimeIt : m_event_runtime_state_map)
    {
        keys.push_back(runtimeIt.first);
    }

    for(const EVENT_KEY_TYPE &key : keys)
    {
        auto it = m_exist_events_map.find(key);
        if(it != m_exist_events_map.end() && event_should_remove(key, curTimestamp))
        {
            emit_remove_and_erase_event(it, curTimestamp, EventInvalidReason::CoverageMiss, clearEventlist);
        }
    }
}

void GaeactorProcessor::refresh_events_by_cores(const TYPE_ULID &entityid, const H3INDEX &h3Indexsrc,const FLOAT64 &hgt,const transdata_entityposinfo& eninfo,IDENTIFI_EVENT_INFO& identifi_event_info)
{
    EASY_FUNCTION(profiler::colors::RichRed)
    EVENTS_HASHMAP &addEventlist = std::get<0>(identifi_event_info);
    EVENTS_HASHMAP &clearEventlist = std::get<1>(identifi_event_info);
    EVENTS_HASHMAP &updateEventlist = std::get<2>(identifi_event_info);

    QWriteLocker locker(&m_exist_events_map_mutex);
    std::unordered_map<EVENT_KEY_TYPE, QPair<EVENT_INFO, bool>> &new_exist_events_map = m_exist_events_map;
    auto new_exist_events_map_itor = new_exist_events_map.begin();
    while(new_exist_events_map_itor != new_exist_events_map.end())
    {
        //当前实体的存在的事件 重置 ，其他实体的不管
        if(new_exist_events_map_itor->first.entityid == entityid)
        {
            new_exist_events_map_itor->second.second = false;
        }
        new_exist_events_map_itor++;
    }
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
    static UINT64 m_ieventcount_sub = 0;
    static UINT64 m_ieventcount_plus = 0;
#endif
#if 0
        UINT64 curTimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
#else
    UINT64 curTimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;
#endif


    //获取当前实体存在的碰撞信息
    std::unordered_map<H3INDEX, tagIntersectInfo> intersectInfos = gaeactorenvironment_normal::H3IndexBufferManager::getInstance().getIntersectInfos_by_cores(entityid);

    //返回的结果可能必须只会存在 或者 没有
    auto intersectInfos_itor = intersectInfos.begin();
    while (intersectInfos_itor != intersectInfos.end())
    {
        std::unordered_map<QPair<TYPE_ULID, TYPE_ULID>, bool> &sensorlist = intersectInfos_itor->second.sensorlist;
        std::unordered_map<TYPE_ULID, bool> &entitylist = intersectInfos_itor->second.entitylist;

        auto sensorlist_itor = sensorlist.begin();
        while (sensorlist_itor != sensorlist.end())
        {
            const TYPE_ULID &sensorulid = sensorlist_itor->first.first;
            const TYPE_ULID &sensingmediaid = sensorlist_itor->first.second;
            auto entitylist_itor = entitylist.begin();
            while (entitylist_itor != entitylist.end())
            {
                const TYPE_ULID & entityulid = entitylist_itor->first;
                if (sensorulid == entityulid)
                {
                    entitylist_itor++;
                    continue;
                }

                //其他实体不管
                if (entityid != entityulid)
                {
                    entitylist_itor++;
                    continue;
                }

                EVENT_KEY_TYPE eventtile = EVENT_KEY_TYPE{ sensorulid, entityulid, sensingmediaid };

                auto _exist_events_map_itor = new_exist_events_map.find(eventtile);
                if (_exist_events_map_itor != new_exist_events_map.end())
                {
                    EVENT_INFO & event_info = _exist_events_map_itor->second.first;

                    _exist_events_map_itor->second.second = true;
                    mark_event_seen(eventtile, curTimestamp);

                    //update exist event
                    auto new_sensorposinfo = gettransdata_entityposinfo(sensorulid);
                    auto new_entityposinfo = gettransdata_entityposinfo(entityulid);
                    //此处控制update事件的刷新频率，
                    //当场实体发生变化 或 运动实体发生变化 【感知位置发生变化】或 【感知位置未发生变化，但更新周期到了】上次更新时间间隔超过250ms，触发发送
                    //反之场实体未发生变化 且 运动实体未发生变化 且感知时间更新周期太短 ，则不触发该更新事件的发送
                    if(event_info_needs_update(event_info, new_sensorposinfo, new_entityposinfo, curTimestamp, event_last_emit_timestamp(eventtile, event_info.m_timestamp)))
                    {
                        event_info.m_sensorposinfo = std::move(new_sensorposinfo);
                        event_info.m_entityposinfo = std::move(new_entityposinfo);

                        event_info.m_sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);
                        event_info.m_distance = LocationHelper::greatDistanceM(event_info.m_sensorposinfo.PARAM_pos_hexidx, event_info.m_entityposinfo.PARAM_pos_hexidx);
                        event_info.m_entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                        if (event_info.m_entityisSensorProprety)
                        {
                            event_info.m_entityproprety = gettransdata_sensorposinfo(entityulid);
                        }
                        event_info.m_timestamp = curTimestamp;
                        updateEventlist.insert(std::make_pair(eventtile, _exist_events_map_itor->second.first));
                        mark_event_emitted(eventtile, curTimestamp);
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
                        std::stringstream ss;
                        ss << "entity_event_detect update_event " << " " << eventtile.sensorid  << " " << eventtile.sensingmediaid << " " << eventtile.entityid;
                        TRACE_LOG_PRINT_EX2(ss);
#endif

                    }
                }
                else
                {
                    //add new event
                    auto _sensorposinfo = gettransdata_entityposinfo(sensorulid);
                    auto _entityposinfo = gettransdata_entityposinfo(entityulid);

                    auto distance = LocationHelper::greatDistanceM(_sensorposinfo.PARAM_pos_hexidx, _entityposinfo.PARAM_pos_hexidx);

                    transdata_sensorposinfo _entityproprety;
                    bool _entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                    if (_entityisSensorProprety)
                    {
                        _entityproprety = gettransdata_sensorposinfo(entityulid);
                    }

                    transdata_sensorposinfo _sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);

                    EVENT_INFO eventinfo{ sensorulid,
                                         entityulid,
                                         sensingmediaid,
                                         std::move(_sensorposinfo),
                                         std::move(_entityposinfo),
                                         std::move(_sensorproprety),
                                         _entityisSensorProprety,
                                         std::move(_entityproprety),
                                         distance ,
                                         curTimestamp};

                    new_exist_events_map.insert(std::make_pair(eventtile, qMakePair(std::move(eventinfo), true)));
                    addEventlist.insert(std::make_pair(eventtile, new_exist_events_map.at(eventtile).first));
                    mark_event_seen(eventtile, curTimestamp);
                    mark_event_emitted(eventtile, curTimestamp);
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
                    m_ieventcount_plus++;
                    std::stringstream ss;
                    ss << "entity_event_detect add_event " << m_ieventcount_plus << " " << eventtile.sensorid  << " " << eventtile.sensingmediaid << " " << eventtile.entityid;
                    TRACE_LOG_PRINT_EX2(ss);
#endif
                }
                entitylist_itor++;
            }
            sensorlist_itor++;
        }

        intersectInfos_itor++;
    }


    auto clear_exist_events_map_itor = new_exist_events_map.begin();
    while (clear_exist_events_map_itor != new_exist_events_map.end())
    {
        //其他实体不管
        if(clear_exist_events_map_itor->first.entityid != entityid)
        {
            clear_exist_events_map_itor++;
            continue;
	        }
	        if (!clear_exist_events_map_itor->second.second)
	        {
	            mark_event_missing(clear_exist_events_map_itor->first, curTimestamp, EventInvalidReason::CoverageMiss);
	            if(event_should_remove(clear_exist_events_map_itor->first, curTimestamp))
            {
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
                std::stringstream ss;
                m_ieventcount_sub++;
                ss << "entity_event_detect remove_event "<< m_ieventcount_sub <<" "<< clear_exist_events_map_itor->first.sensorid  << " " << clear_exist_events_map_itor->first.sensingmediaid << " " << clear_exist_events_map_itor->first.entityid;
                TRACE_LOG_PRINT_EX2(ss);
#endif
                emit_remove_and_erase_event(clear_exist_events_map_itor, curTimestamp, EventInvalidReason::CoverageMiss, clearEventlist);
                continue;
            }
	        }
        clear_exist_events_map_itor++;
    }
}

void GaeactorProcessor::refresh_events_by_sensors(const TYPE_ULID &sensorid, const TYPE_ULID &sensingmedia_id, const HEXIDX_HGT_ARRAY &hexidxslistret,IDENTIFI_EVENT_INFO& identifi_event_info)
{
    EASY_FUNCTION(profiler::colors::Green)
    EVENTS_HASHMAP &addEventlist = std::get<0>(identifi_event_info);
    EVENTS_HASHMAP &clearEventlist = std::get<1>(identifi_event_info);
    EVENTS_HASHMAP &updateEventlist = std::get<2>(identifi_event_info);

    QWriteLocker locker(&m_exist_events_map_mutex);
    std::unordered_map<EVENT_KEY_TYPE, QPair<EVENT_INFO, bool>> &new_exist_events_map = m_exist_events_map;
    auto new_exist_events_map_itor = new_exist_events_map.begin();
    while(new_exist_events_map_itor != new_exist_events_map.end())
    {
        //当前实体感知域存在的事件 重置 ，其他实体的不管
        if(((new_exist_events_map_itor->first.sensorid == sensorid) &&
             (new_exist_events_map_itor->first.sensingmediaid == sensingmedia_id)))
        {
            new_exist_events_map_itor->second.second = false;
        }
        new_exist_events_map_itor++;
    }
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
    static UINT64 m_ieventcount_sub = 0;
    static UINT64 m_ieventcount_plus = 0;
#endif

#if 0
        UINT64 curTimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
#else
    UINT64 curTimestamp = SettingsConfig::getInstance().m_simparams.m_sim_timestamp * 1000;
#endif


    //获取实体感知域存在的碰撞信息
    std::unordered_map<H3INDEX, tagIntersectInfo> intersectInfos = gaeactorenvironment_normal::H3IndexBufferManager::getInstance().getIntersectInfos_by_sensors(sensorid, sensingmedia_id);

    //返回的结果可能必须只会存在 或者 没有
    auto intersectInfos_itor = intersectInfos.begin();
    while (intersectInfos_itor != intersectInfos.end())
    {
        std::unordered_map<QPair<TYPE_ULID, TYPE_ULID>, bool> &sensorlist = intersectInfos_itor->second.sensorlist;
        std::unordered_map<TYPE_ULID, bool> &entitylist = intersectInfos_itor->second.entitylist;

        auto sensorlist_itor = sensorlist.begin();
        while (sensorlist_itor != sensorlist.end())
        {
            const TYPE_ULID &sensorulid = sensorlist_itor->first.first;
            const TYPE_ULID &sensingmediaid = sensorlist_itor->first.second;

            //当前实体感知域存在的事件 重置 ，其他实体的不管
            if(!((sensorulid == sensorid) && (sensingmediaid == sensingmedia_id)))
            {
                sensorlist_itor++;
                continue;
            }

            auto entitylist_itor = entitylist.begin();
            while (entitylist_itor != entitylist.end())
            {
                const TYPE_ULID & entityulid = entitylist_itor->first;
                if (sensorulid == entityulid)
                {
                    entitylist_itor++;
                    continue;
                }
                EVENT_KEY_TYPE eventtile = EVENT_KEY_TYPE{ sensorulid, entityulid, sensingmediaid };

                auto _exist_events_map_itor = new_exist_events_map.find(eventtile);
                if (_exist_events_map_itor != new_exist_events_map.end())
                {
                    EVENT_INFO & event_info = _exist_events_map_itor->second.first;

                    _exist_events_map_itor->second.second = true;
                    mark_event_seen(eventtile, curTimestamp);

                    //update exist event
                    auto new_sensorposinfo = gettransdata_entityposinfo(sensorulid);
                    auto new_entityposinfo = gettransdata_entityposinfo(entityulid);
                    //此处控制update事件的刷新频率，
                    //当场实体发生变化 或 运动实体发生变化 【感知位置发生变化】或 【感知位置未发生变化，但更新周期到了】上次更新时间间隔超过250ms，触发发送
                    //反之场实体未发生变化 且 运动实体未发生变化 且感知时间更新周期太短 ，则不触发该更新事件的发送
                    if(event_info_needs_update(event_info, new_sensorposinfo, new_entityposinfo, curTimestamp, event_last_emit_timestamp(eventtile, event_info.m_timestamp)))
                    {
                        event_info.m_sensorposinfo = std::move(new_sensorposinfo);
                        event_info.m_entityposinfo = std::move(new_entityposinfo);

                        event_info.m_sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);
                        event_info.m_distance = LocationHelper::greatDistanceM(event_info.m_sensorposinfo.PARAM_pos_hexidx, event_info.m_entityposinfo.PARAM_pos_hexidx);
                        event_info.m_entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                        if (event_info.m_entityisSensorProprety)
                        {
                            event_info.m_entityproprety = gettransdata_sensorposinfo(entityulid);
                        }
                        event_info.m_timestamp = curTimestamp;
                        updateEventlist.insert(std::make_pair(eventtile, _exist_events_map_itor->second.first));
                        mark_event_emitted(eventtile, curTimestamp);
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
                        std::stringstream ss;
                        ss << "sensor_event_detect update_event " << " " << eventtile.sensorid  << " " << eventtile.sensingmediaid << " " << eventtile.entityid;
                        TRACE_LOG_PRINT_EX2(ss);
#endif
                    }
                }
                else
                {
                    //add new event
                    auto _sensorposinfo = gettransdata_entityposinfo(sensorulid);
                    auto _entityposinfo = gettransdata_entityposinfo(entityulid);

                    auto distance = LocationHelper::greatDistanceM(_sensorposinfo.PARAM_pos_hexidx, _entityposinfo.PARAM_pos_hexidx);

                    transdata_sensorposinfo _entityproprety;
                    bool _entityisSensorProprety = isEntityHaveSensorProperty(entityulid);
                    if (_entityisSensorProprety)
                    {
                        _entityproprety = gettransdata_sensorposinfo(entityulid);
                    }

                    transdata_sensorposinfo _sensorproprety = gettransdata_sensorposinfo_by_sensingmedia(sensorulid, sensingmediaid);

                    EVENT_INFO eventinfo{ sensorulid,
                                         entityulid,
                                         sensingmediaid,
                                         std::move(_sensorposinfo),
                                         std::move(_entityposinfo),
                                         std::move(_sensorproprety),
                                         _entityisSensorProprety,
                                         std::move(_entityproprety),
                                         distance ,
                                         curTimestamp};

                    new_exist_events_map.insert(std::make_pair(eventtile, qMakePair(std::move(eventinfo), true)));
                    addEventlist.insert(std::make_pair(eventtile, new_exist_events_map.at(eventtile).first));
                    mark_event_seen(eventtile, curTimestamp);
                    mark_event_emitted(eventtile, curTimestamp);
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
                    m_ieventcount_plus++;
                    std::stringstream ss;
                    ss << "sensor_event_detect add_event " << m_ieventcount_plus << " " << eventtile.sensorid  << " " << eventtile.sensingmediaid << " " << eventtile.entityid;
                    TRACE_LOG_PRINT_EX2(ss);
#endif
                }
                entitylist_itor++;
            }
            sensorlist_itor++;
        }

        intersectInfos_itor++;
    }


    auto clear_exist_events_map_itor = new_exist_events_map.begin();
    while (clear_exist_events_map_itor != new_exist_events_map.end())
    {
        //当前实体感知域存在的事件 重置 ，其他实体的不管
        if(!((clear_exist_events_map_itor->first.sensorid == sensorid) &&
              (clear_exist_events_map_itor->first.sensingmediaid == sensingmedia_id)))
        {
            clear_exist_events_map_itor++;
            continue;
        }

	        if (!clear_exist_events_map_itor->second.second)
	        {
	            mark_event_missing(clear_exist_events_map_itor->first, curTimestamp, EventInvalidReason::CoverageMiss);
	            if(event_should_remove(clear_exist_events_map_itor->first, curTimestamp))
            {
#ifdef ENABLE_TRACE_LOG_LEVEL_EVENT_DETECT
                std::stringstream ss;
                m_ieventcount_sub++;
                ss << "sensor_event_detect remove_event "<< m_ieventcount_sub <<" "<< clear_exist_events_map_itor->first.sensorid  << " " << clear_exist_events_map_itor->first.sensingmediaid << " " << clear_exist_events_map_itor->first.entityid;
                TRACE_LOG_PRINT_EX2(ss);
#endif
                emit_remove_and_erase_event(clear_exist_events_map_itor, curTimestamp, EventInvalidReason::CoverageMiss, clearEventlist);
                continue;
            }
	        }
        clear_exist_events_map_itor++;
    }
}

void GaeactorProcessor::refresh_events_by_sensors_for_entity(const TYPE_ULID &sensorulid, IDENTIFI_EVENT_INFO &eventinfo)
{
    std::vector<TYPE_ULID> sensingmedia_keys;
    {
        QReadLocker locker(&m_sensorInfosMap_mutex);
        auto itor = m_sensorInfosMap.find(sensorulid);
        if(itor == m_sensorInfosMap.end()) return;
        if(itor->second) itor->second->get_sensingmedia_keys(sensingmedia_keys);
    }
    for(const auto &sensingmediaid : sensingmedia_keys)
    {
        IDENTIFI_EVENT_INFO _evt;
        refresh_events_by_sensors(sensorulid, sensingmediaid, {}, _evt);
        auto &add = std::get<0>(_evt);
        for(auto &kv : add) std::get<0>(eventinfo).insert(std::move(kv));
        auto &clr = std::get<1>(_evt);
        for(auto &kv : clr) std::get<1>(eventinfo).insert(std::move(kv));
        auto &upd = std::get<2>(_evt);
        for(auto &kv : upd) std::get<2>(eventinfo).insert(std::move(kv));
    }
}

GaeactorProcessor::GaeactorProcessor(QObject* parent /*= nullptr*/)
{
}

void GaeactorProcessor::tagHexindexlistSensorInfo::deal_silent_time_out(HEXIDX_ARRAY &clearhexidxslist, UINT64 currentTimeStamp)
{
    EASY_FUNCTION(profiler::colors::Green)
	clearhexidxslist.clear();
    if (this->m_bValid && this->m_silent_time != 0)
	{
        clearhexidxslist.reserve(m_hexIndexslist.size());
        {
            QWriteLocker locker(&m_hexIndexslist_mutex);
            auto hexindexslist_itor = m_hexIndexslist.begin();
            while (hexindexslist_itor != m_hexIndexslist.end())
            {
                if (!hexindexslist_itor->second.m_bHexidxValid)
                {
                    hexindexslist_itor++;
                    continue;
                }
                else
                {
                    if (fabs(currentTimeStamp - hexindexslist_itor->second.m_timestamp) > this->m_silent_time)
                    {
                        hexindexslist_itor->second.m_bHexidxValid = !hexindexslist_itor->second.m_bHexidxValid;
                        clearhexidxslist.push_back(hexindexslist_itor->first);

                        hexindexslist_itor = m_hexIndexslist.erase(hexindexslist_itor);
                        continue;
                    }
                }
                hexindexslist_itor++;
            }
        }
        {

            QReadLocker locker(&m_hexIndexslist_mutex);
            if (m_hexIndexslist.empty())
            {
                this->m_bValid = false;
            }
        }
	}
}

void GaeactorProcessor::tagHexindexlistSensorInfo::deal_clear_all_hexindexs(HEXIDX_ARRAY &clearhexidxslist)
{
	clearhexidxslist.clear();
	{
		clearhexidxslist.reserve(this->m_hexIndexslist.size());
		QReadLocker locker(&m_hexIndexslist_mutex);
		auto h3indexlist_itor = this->m_hexIndexslist.begin();
		while (h3indexlist_itor != this->m_hexIndexslist.end())
		{
			clearhexidxslist.push_back(h3indexlist_itor->first);
			h3indexlist_itor->second.m_bHexidxValid = false;
			h3indexlist_itor++;
		}
	}
	{
		QWriteLocker locker(&m_hexIndexslist_mutex);
		this->m_hexIndexslist.clear();
	}

	{

		QReadLocker locker(&m_hexIndexslist_mutex);
		if (m_hexIndexslist.empty())
		{
			this->m_bValid = false;
		}
	}
}

void GaeactorProcessor::tagHexindexlistSensorInfo::deal_clear_hexindexs_by_h3list(HEXIDX_ARRAY& clearhexidxslist, const HEXIDX_ARRAY &hexidxslist)
{
	clearhexidxslist.clear();
	//新的存在 旧的不存在 / 新的存在 旧的存在但被设置无效的

	clearhexidxslist.reserve(m_hexIndexslist.size());
	for (auto h3 : hexidxslist)
	{
		QWriteLocker locker(&m_hexIndexslist_mutex);
		auto oldh3indexlist_itor = this->m_hexIndexslist.find(h3);
		if (oldh3indexlist_itor != this->m_hexIndexslist.end())
		{
			if (oldh3indexlist_itor->second.m_bHexidxValid)
			{
				oldh3indexlist_itor->second.m_bHexidxValid = false;
				clearhexidxslist.push_back(h3);
				this->m_hexIndexslist.erase(oldh3indexlist_itor);
			}
		}
	}
	///////////////////////////////////////////////////////////////////////////////
	if (this->m_hexIndexslist.empty())
	{
		this->m_bValid = false;
	}
}

void GaeactorProcessor::tagHexindexlistSensorInfo::deal_invalid_hexindexs_by_h3list(HEXIDX_ARRAY &invalidhexidxslist, const HEXIDX_ARRAY &hexidxslist)
{
	invalidhexidxslist.clear();
	//清理旧的存在 新的不存在 的无效的
	invalidhexidxslist.reserve(this->m_hexIndexslist.size());
	///////////////////////////////////////////////////////////////////////////////
	QWriteLocker locker(&m_hexIndexslist_mutex);
	auto oldh3indexlist_itor = this->m_hexIndexslist.begin();
	while (oldh3indexlist_itor != this->m_hexIndexslist.end())
	{
		const H3INDEX & oldh3 = oldh3indexlist_itor->first;
		bool & bValid = oldh3indexlist_itor->second.m_bHexidxValid;
		if (bValid)
		{
			auto newhexidxslist_itor = std::find_if(hexidxslist.begin(),
													hexidxslist.end(), [&oldh3](const HEXIDX_ARRAY::value_type&vt) {
														return vt == oldh3;
													});
			if (newhexidxslist_itor == hexidxslist.end())
			{
				bValid = false;
				invalidhexidxslist.push_back(oldh3);
				oldh3indexlist_itor = this->m_hexIndexslist.erase(oldh3indexlist_itor);
				continue;
			}
		}
		oldh3indexlist_itor++;
	}
}

void GaeactorProcessor::tagHexindexlistSensorInfo::deal_invalid_hexindexs_by_h3list(HEXIDX_ARRAY &invalidhexidxslist, const HEXIDX_HGT_ARRAY &_hexidxs)
{
	invalidhexidxslist.clear();
	//清理旧的存在 新的不存在 的无效的
	invalidhexidxslist.reserve(this->m_hexIndexslist.size());

	///////////////////////////////////////////////////////////////////////////////
	QWriteLocker locker(&m_hexIndexslist_mutex);
	auto oldh3indexlist_itor = this->m_hexIndexslist.begin();
	while (oldh3indexlist_itor != this->m_hexIndexslist.end())
	{
		const H3INDEX & oldh3 = oldh3indexlist_itor->first;
		bool & bValid = oldh3indexlist_itor->second.m_bHexidxValid;
		if (bValid)
		{
			auto newhexidxslist_itor = std::find_if(_hexidxs.begin(),
													_hexidxs.end(), [&oldh3](const HEXIDX_HGT_ARRAY::value_type&vt) {
														return vt.PARAM_seq_hexidx_element == oldh3;
													});
			if (newhexidxslist_itor == _hexidxs.end())
			{
				bValid = false;
				invalidhexidxslist.push_back(oldh3);

				oldh3indexlist_itor = this->m_hexIndexslist.erase(oldh3indexlist_itor);
				continue;
			}
		}
		oldh3indexlist_itor++;
	}
}

void GaeactorProcessor::tagHexindexlistSensorInfo::deal_newappend_hexindexs_by_h3list(HEXIDX_ARRAY &newapendhexidxslist, const HEXIDX_ARRAY &hexidxslist, const UINT64 &currentTimeStamp)
{
	newapendhexidxslist.clear();
	//清理旧的存在 新的不存在 的无效的
	newapendhexidxslist.reserve(hexidxslist.size());
	///////////////////////////////////////////////////////////////////////////////
	//新的存在 旧的不存在 / 新的存在 旧的存在但被设置无效的
	for (auto h3 : hexidxslist)
	{
		bool bNewAppend = true;
		{
			QWriteLocker locker(&m_hexIndexslist_mutex);
			auto newoldh3indexlist_itor = this->m_hexIndexslist.find(h3);
			if (newoldh3indexlist_itor != this->m_hexIndexslist.end())
			{
				if (!newoldh3indexlist_itor->second.m_bHexidxValid)
				{
					newoldh3indexlist_itor->second.m_timestamp = currentTimeStamp;
					newoldh3indexlist_itor->second.m_bHexidxValid = true;
					newapendhexidxslist.push_back(h3);
				}
				else
				{
					newoldh3indexlist_itor->second.m_timestamp = currentTimeStamp;
				}
				bNewAppend = false;
			}
		}

		if(bNewAppend)
		{
			newapendhexidxslist.push_back(h3);
			append_hexindexinfo(h3, currentTimeStamp);
		}
	}
}

void GaeactorProcessor::tagHexindexlistSensorInfo::deal_newappend_hexindexs_by_h3list(HEXIDX_ARRAY &newapendhexidxslist, const HEXIDX_HGT_ARRAY &_hexidxs, const UINT64 &currentTimeStamp)
{
	newapendhexidxslist.clear();
	//清理旧的存在 新的不存在 的无效的
	newapendhexidxslist.reserve(_hexidxs.size());
	for (auto _hexidxs_item : _hexidxs)
	{
		const H3INDEX& h3 = _hexidxs_item.PARAM_seq_hexidx_element;
		bool bNewAppend = true;
		{
			QWriteLocker locker(&m_hexIndexslist_mutex);
			auto newoldh3indexlist_itor = this->m_hexIndexslist.find(h3);
			if (newoldh3indexlist_itor != this->m_hexIndexslist.end())
			{
				if (!newoldh3indexlist_itor->second.m_bHexidxValid)
				{
					newoldh3indexlist_itor->second.m_timestamp = currentTimeStamp;
					newoldh3indexlist_itor->second.m_bHexidxValid = true;
					newoldh3indexlist_itor->second.m_HexidxInfo = _hexidxs_item;
					newapendhexidxslist.push_back(h3);
				}
				else
				{
					newoldh3indexlist_itor->second.m_timestamp = currentTimeStamp;
				}

				bNewAppend = false;
			}
		}
		if(bNewAppend)
		{
			newapendhexidxslist.push_back(h3);
			append_hexindexinfo(h3, currentTimeStamp, _hexidxs_item);
		}
	}
}

void GaeactorProcessor::tagHexindexlistSensorInfo::append_hexindexinfo(const H3INDEX &h3, const UINT64 &currentTimeStamp, const transdata_param_seq_hexidx & _hexidxs_item)
{
	HEXIDX_TIME_STAMP_INFO hex_time_stamp_info;
	hex_time_stamp_info.m_bHexidxValid = true;
	hex_time_stamp_info.m_timestamp = currentTimeStamp;
	hex_time_stamp_info.m_HexidxInfo = _hexidxs_item;
	{
		QWriteLocker locker(&m_hexIndexslist_mutex);
		this->m_hexIndexslist.insert(std::make_pair(h3, std::move(hex_time_stamp_info)));
	}
}

GaeactorProcessor::tagHexindexSensorInfo::tagHexindexSensorInfo()
{

}

GaeactorProcessor::tagHexindexSensorInfo::~tagHexindexSensorInfo()
{
	QWriteLocker locker(&m_sensor_hexidx_info_map_mutex);
	auto _sensor_hexidx_info_map_itor = this->m_sensor_hexidx_info_map.begin();
	while (_sensor_hexidx_info_map_itor != this->m_sensor_hexidx_info_map.end())
	{
		tagHexindexlistSensorInfo* ptagHexindexlistSensorInfo = _sensor_hexidx_info_map_itor->second;
		if(ptagHexindexlistSensorInfo)
		{
			delete ptagHexindexlistSensorInfo;
		}

		_sensor_hexidx_info_map_itor++;
	}
	this->m_sensor_hexidx_info_map.clear();
}

void GaeactorProcessor::tagHexindexSensorInfo::append_HexindexlistSensorInfo(const TYPE_ULID &sensingmediaid, tagHexindexlistSensorInfo *info)
{
	QWriteLocker locker(&m_sensor_hexidx_info_map_mutex);
	this->m_sensor_hexidx_info_map.insert(std::make_pair(sensingmediaid, std::move(info)));
}

void GaeactorProcessor::tagHexindexSensorInfo::clear_hexindex_sensor(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid)
{
	QReadLocker locker(&m_sensor_hexidx_info_map_mutex);
	auto _sensor_hexidx_info_map_itor = this->m_sensor_hexidx_info_map.find(sensingmediaid);
	if (_sensor_hexidx_info_map_itor != this->m_sensor_hexidx_info_map.end() && _sensor_hexidx_info_map_itor->second)
	{
		HEXIDX_ARRAY clearhexidxslist;
		_sensor_hexidx_info_map_itor->second->deal_clear_all_hexindexs(clearhexidxslist);
		for (auto clearitem : clearhexidxslist)
		{
            gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, clearitem, E_DISPLAY_MODE_WAVE, true);
		}
	}
}

void GaeactorProcessor::tagHexindexSensorInfo::clear_hexindex_sensor_by_hexidexlist(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid, const HEXIDX_ARRAY &hexidxslist)
{
	QReadLocker locker(&m_sensor_hexidx_info_map_mutex);
	auto _sensor_hexidx_info_map_itor = this->m_sensor_hexidx_info_map.find(sensingmediaid);
	if (_sensor_hexidx_info_map_itor != this->m_sensor_hexidx_info_map.end() && _sensor_hexidx_info_map_itor->second)
	{
		//新的存在 旧的不存在 / 新的存在 旧的存在但被设置无效的
		HEXIDX_ARRAY clearhexidxslist;
		_sensor_hexidx_info_map_itor->second->deal_clear_hexindexs_by_h3list(clearhexidxslist, hexidxslist);
		for (auto newitem : clearhexidxslist)
		{
            gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, newitem, E_DISPLAY_MODE_WAVE, true);
		}
		///////////////////////////////////////////////////////////////////////////////
	}
}

transdata_sensorposinfo GaeactorProcessor::tagHexindexSensorInfo::gettransdata_sensorposinfo_by_sensingmedia(const TYPE_ULID &sensorulid, const TYPE_ULID &sensingmediaid)
{
	QReadLocker locker(&m_sensor_hexidx_info_map_mutex);
	auto _sensor_hexidx_info_map_itor = this->m_sensor_hexidx_info_map.find(sensingmediaid);
	if (_sensor_hexidx_info_map_itor != this->m_sensor_hexidx_info_map.end() && _sensor_hexidx_info_map_itor->second)
	{
		//if(_sensor_hexidx_info_map_itor->second->m_bValid)
		{
			return _sensor_hexidx_info_map_itor->second->m_sensorInfo;
		}
	}
	return transdata_sensorposinfo();
}

GaeactorProcessor::tagHexindexlistSensorInfo *GaeactorProcessor::tagHexindexSensorInfo::getHexindexlistSensorInfo(const TYPE_ULID &sensingmediaid)
{
	QReadLocker locker(&m_sensor_hexidx_info_map_mutex);
	GaeactorProcessor::tagHexindexlistSensorInfo * ptagHexindexlistSensorInfo = nullptr;
	auto _sensor_hexidx_info_map_itor = this->m_sensor_hexidx_info_map.find(sensingmediaid);
	if (_sensor_hexidx_info_map_itor != this->m_sensor_hexidx_info_map.end() && _sensor_hexidx_info_map_itor->second)
	{
		ptagHexindexlistSensorInfo = _sensor_hexidx_info_map_itor->second;
	}
	return ptagHexindexlistSensorInfo;
}

void GaeactorProcessor::tagHexindexSensorInfo::refresh_silent_timeout(const TYPE_ULID &sensorulid, UINT64 currentTimeStamp)
{
	auto _sensor_hexidx_info_map_itor = this->m_sensor_hexidx_info_map.begin();
	while (_sensor_hexidx_info_map_itor != this->m_sensor_hexidx_info_map.end() && _sensor_hexidx_info_map_itor->second)
	{
		const TYPE_ULID &sensingmediaid = _sensor_hexidx_info_map_itor->first;
		if (_sensor_hexidx_info_map_itor->second->m_bValid)
		{
			if (_sensor_hexidx_info_map_itor->second->m_silent_time == 0)
			{
				_sensor_hexidx_info_map_itor++;
				continue;
			}
			else
			{
				HEXIDX_ARRAY clearhexidxslist;
				_sensor_hexidx_info_map_itor->second->deal_silent_time_out(clearhexidxslist, currentTimeStamp);
				for (auto clearitem : clearhexidxslist)
				{
                    gaeactorenvironment_normal::H3IndexBufferManager::getInstance().deal_hexindex_sensor(sensorulid, sensingmediaid, clearitem, E_DISPLAY_MODE_WAVE, true);
				}
			}
		}
		_sensor_hexidx_info_map_itor++;
	}
}
}
