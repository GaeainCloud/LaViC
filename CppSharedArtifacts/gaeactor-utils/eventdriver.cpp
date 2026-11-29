#include "eventdriver.h"
#include "src/OriginalThread.h"
#include "src/OriginalDateTime.h"
#include <QDateTime>


#include <event2/event.h>
#include <limits.h>
#include "snowflake.h"
#include "loghelper.h"

#define MIN_TIMEOUT (1)

#define PAUSE_TIME_OUT_MS   (0xFFFFFFFFFFFFFFFF)
namespace eventutils
{
void timer_callback(uv_timer_t* handle)
{
    tagUVDealEvent *dealevent = reinterpret_cast<tagUVDealEvent *>(handle->data);
    if (dealevent)
    {
        //if (dealevent->m_pUVEventDriver->isExist())
        //{
        //  dealevent->m_pUVEventDriver->quit();
        //}


        if (dealevent->m_pUVEventDriver)
        {
            dealevent->m_pUVEventDriver->dealEventCallback(dealevent->m_eventdata);
        }

        dealevent->m_eventdata.reset_period(uv_now(dealevent->m_pUVEventDriver->getEventLoop()));

        switch (dealevent->m_eventdata.e_update_type)
        {
        case E_EVENT_UPDATE_TYPE_ONCE:
        case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
        {
            if (dealevent->m_pUVEventDriver)
            {
                dealevent->m_pUVEventDriver->do_close_timer_event(dealevent);
                dealevent->m_pUVEventDriver->dealEvent(dealevent->m_eventdata.m_eventId, dealevent->m_eventdata.peventpayload, (dealevent->m_eventdata.e_update_type == E_EVENT_UPDATE_TYPE_ONCE_TRIGGER)? true : false);
            }
        }break;

        case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
        {
            dealevent->m_pUVEventDriver->alive(dealevent);
        }break;
        case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
        {
            if (dealevent->m_eventdata.cur_repeattimes < dealevent->m_eventdata.repeattimes)
            {
                if (dealevent->m_pUVEventDriver)
                {
                    dealevent->m_pUVEventDriver->start_event_timer(*dealevent, dealevent->m_eventdata.cur_timeout);
                }
                dealevent->m_eventdata.cur_repeattimes++;
            }
            else
            {
                dealevent->m_pUVEventDriver->do_close_timer_event(dealevent);
            }
        }break;
        default:
            break;
        }


    }
};

void timer_close_callback(uv_handle_t* handle)
{
    tagUVDealEvent *dealevent = reinterpret_cast<tagUVDealEvent *>(handle->data);
    if (dealevent)
    {
        if (dealevent->m_pUVEventDriver)
        {
            dealevent->m_pUVEventDriver->do_clear_timer_event(dealevent);
        }
    }
};


tagEventPayload::tagEventPayload()
{
    m_itime = 0;
    m_eventtype = E_EVENT_TYPE_ID_UNKOWN;
    m_day_senscod_offset_s = 0;
    m_prev_with_offset_s = 0;
    m_next_with_offset_s = 0;
    m_day_senscod_offset_ms = 0;
    m_prev_with_offset_ms = 0;
    m_next_with_offset_ms = 0;
    m_prev_ = nullptr;
    m_next_ = nullptr;
}

tagEventPayload::tagEventPayload(UINT64 itime, E_EVENT_TYPE_ID eventtype, UINT64 idayoffset)
{
    m_itime = itime;
    m_eventtype = eventtype;
    m_day_senscod_offset_s = idayoffset;
    m_prev_with_offset_s = 0;
    m_next_with_offset_s = 0;
    m_day_senscod_offset_ms = idayoffset * 1000;
    m_prev_with_offset_ms = 0;
    m_next_with_offset_ms = 0;
    m_prev_ = nullptr;
    m_next_ = nullptr;
}

tagEventPayload::~tagEventPayload()
{
    //clear();
}

void tagEventPayload::clear()
{
    for(auto event_param_ptr: m_event_param_ptrs)
    {
        if(event_param_ptr && event_param_ptr->is_auto_delete())
        {
            delete event_param_ptr;
        }
    }
    m_event_param_ptrs.clear();
}

void tagEventPayload::setPrev(tagEventPayload * prev_)
{
    m_prev_ = prev_;
    if (prev_)
    {
        m_prev_with_offset_s = m_itime - prev_->m_itime;
        m_prev_with_offset_ms = m_prev_with_offset_s * 1000;
    }
}

void tagEventPayload::setNext(tagEventPayload * next_)
{
    m_next_ = next_;
    if (next_)
    {
        m_next_with_offset_s = next_->m_itime - m_itime;
        m_next_with_offset_ms = m_next_with_offset_s * 1000;

    }
}

void tagEventPayload::append_event_param_ptr(eventparam::event_param_base* param,bool bAutoDelte/* = false*/)
{
    if(nullptr == param)
    {
        return;
    }
    param->set_auto_delete(bAutoDelte);
    m_event_param_ptrs.push_back(param);
}



tagEventInfo::tagEventInfo()
    :m_eventId(0),
    timeout(0),
    bEnableAdjustFreq(true),
    bEnableAdjustSpeed(false),
    bEnablePause(true),
    e_update_type(E_EVENT_UPDATE_TYPE_ONCE),
    repeattimes(0),
    m_event_status(EVENT_ITEM_STATUS_UNRUNING),
    trigger_pause_already_wait_timeout_sim_no_speed(0),
    trigger_resume_need_wait_timeout_sim_no_speed(0),
    trigger_pause_already_wait_timeout_sim(0),
    trigger_resume_need_wait_timeout_sim(0)
{
}

tagEventInfo::~tagEventInfo()
{
    //        if(flightevent)
    //        {
    //            delete flightevent;
    //        }
}

void tagEventInfo::reset_period(const TIMESTAMP_TYPE& currentTimeStamp )
{
    this->per_timeout_peroid_start_time = currentTimeStamp;
    this->trigger_pause_already_wait_timeout_sim_no_speed = 0;
}

void tagEventInfo::updatePauseTimeout(UINT64 sim_plan_wait_timeout, UINT64 _heartbeat_one_second_sim_step_second)
{
    //计算在当前仿真的速度下 物理发生的描述 推演了多少 仿真的秒数
    //获取事件已经等待的超时时间，该次事件等待超时启动时间戳 - 当前时间戳 [仿真时间]
    trigger_pause_already_wait_timeout_sim_no_speed += sim_plan_wait_timeout;

    trigger_pause_already_wait_timeout_sim_no_speed = trigger_pause_already_wait_timeout_sim_no_speed < timeout ? trigger_pause_already_wait_timeout_sim_no_speed : timeout;

    //获取事件还需要等待的超时时间，超时时间-已经等待的时间   [仿真时间]
    trigger_resume_need_wait_timeout_sim_no_speed = fabs(timeout - trigger_pause_already_wait_timeout_sim_no_speed);

    trigger_pause_already_wait_timeout_sim = trigger_pause_already_wait_timeout_sim_no_speed / _heartbeat_one_second_sim_step_second;
    trigger_resume_need_wait_timeout_sim = trigger_resume_need_wait_timeout_sim_no_speed / _heartbeat_one_second_sim_step_second;
    /*
        std::stringstream ss;
        ss << "---------等待--------- 仿真时间已经等待 " << trigger_pause_already_wait_timeout_sim_no_speed << " 真实时间已经等待 " << trigger_pause_already_wait_timeout_sim << " 仿真时间需要等待 " << trigger_resume_need_wait_timeout_sim_no_speed << " 真实时间需要等待 " << trigger_resume_need_wait_timeout_sim;
        std::cout << ss.str() << std::endl;
        */
}

void tagEventInfo::updatePauseTimeout_spd(UINT64 _heartbeat_one_second_sim_step_second)
{
    trigger_pause_already_wait_timeout_sim = trigger_pause_already_wait_timeout_sim_no_speed / _heartbeat_one_second_sim_step_second;
    trigger_resume_need_wait_timeout_sim = (trigger_resume_need_wait_timeout_sim_no_speed / _heartbeat_one_second_sim_step_second) ;
    /*
        std::stringstream ss;
        ss << "---------等待--------- 仿真时间已经等待 " << trigger_pause_already_wait_timeout_sim_no_speed << " 真实时间已经等待 " << trigger_pause_already_wait_timeout_sim << " 仿真时间需要等待 " << trigger_resume_need_wait_timeout_sim_no_speed << " 真实时间需要等待 " << trigger_resume_need_wait_timeout_sim;
        std::cout << ss.str() << std::endl;
        */
}

UVEventDriver::UVEventDriver(QObject *pParent /*= nullptr*/)
    :QObject(pParent),
    m_pRunningThread(nullptr),
    m_loop(nullptr),
    m_heart_ms(0),
    m_pSnowflake(nullptr)
{
    m_pSnowflake = new Snowflake();
    m_pSnowflake->setHostId(0x77);
    m_pSnowflake->setWorkerId(0x88);

    m_bLoopRnning.store(false);
#if 0
    m_loop = uv_default_loop();
#else
    m_loop = (uv_loop_t*)malloc(sizeof(uv_loop_t));
    uv_loop_init(m_loop);
#endif
    m_pRunningThread = new stdutils::OriThread(std::bind(&UVEventDriver::thread_callback_Loop, this, std::placeholders::_1), this);
    m_pRunningThread->start();
}

UVEventDriver::~UVEventDriver()
{
    exit();
    if (m_pRunningThread)
    {
        delete m_pRunningThread;
        m_pRunningThread = nullptr;
    }
    uv_loop_close(m_loop);

#if 0
#else
    free(m_loop);
#endif

    if(m_pSnowflake)
    {
        delete m_pSnowflake;
    }
}

void UVEventDriver::start()
{
    m_bLoopRnning.store(true);
}

void UVEventDriver::stop()
{
    {
        QReadLocker locker(&m_events_mutex);
        auto itor = m_events.begin();
        while (itor != m_events.end())
        {
            if(itor->second.m_eventdata.m_event_status != EVENT_ITEM_STATUS_UNRUNING)
            {
                if(itor->second.m_eventdata.m_event_status != EVENT_ITEM_STATUS_CLOSE)
                {
                    do_close_timer_event(&itor->second);
                }
            }
            else
            {
                itor->second.m_eventdata.peventpayload.clear();
                itor = m_events.erase(itor);
                continue;
            }

            itor++;
        }
    }
    //    {
    //        QWriteLocker locker(&m_events_mutex);
    //        m_events.clear();
    //    }
    m_bLoopRnning.store(false);
    quit();
}


void UVEventDriver::set_speed_coeff(double speedCoeff)
{
    std::cout << "cur speed coeff " << speedCoeff << std::endl;
    {
        QWriteLocker locker(&m_events_mutex);
        auto itor = m_events.begin();
        while (itor != m_events.end())
        {
            tagUVDealEvent &dealevent = itor->second;
            if(dealevent.m_eventdata.bEnableAdjustSpeed)
            {
                UINT64 new_timeout = update_event_timer(dealevent, speedCoeff);
                if(new_timeout != dealevent.m_eventdata.cur_timeout)
                {
                    updateTimeout(dealevent, new_timeout);
                    if(dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
                    {
                        restart_event_timer(dealevent, new_timeout);
                    }
                }
            }
            itor++;
        }
    }
}

void UVEventDriver::exit()
{
    stop();
}

double UVEventDriver::get_running_speed()
{
    return 1.0;
}

uint64_t UVEventDriver::get_heartbeat_one_second_sim_step_second()
{
    return 1;
}

uint64_t UVEventDriver::get_old_heartbeat_one_second_sim_step_second()
{
    return 1;
}


uint64_t UVEventDriver::get_mintimeout()
{
    return MIN_TIMEOUT;
}



bool UVEventDriver::addevent_unrun(tagEventInfo &&eventinfo)
{
    if (m_loop)
    {
        QWriteLocker locker(&m_events_mutex);
        auto _events_itor = std::find_if(m_events.begin(),
                                         m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                             return vt.first == eventinfo.m_eventId;
                                         });
        if (_events_itor == m_events.end())
        {
            UINT64 _eventId = eventinfo.m_eventId;
            tagUVDealEvent dealeventinfo;
            dealeventinfo.m_eventdata = std::move(eventinfo);
            dealeventinfo.m_pUVEventDriver = this;

            dealeventinfo.m_eventdata.cur_repeattimes = 0;
            UINT64 new_timeout = update_event_timer(dealeventinfo, get_running_speed());
            updateTimeout(dealeventinfo,new_timeout);

            dealeventinfo.m_eventdata.m_event_status = EVENT_ITEM_STATUS_UNRUNING;


            m_events.insert(std::make_pair(_eventId, std::move(dealeventinfo)));
            tagUVDealEvent &dealevent = m_events[_eventId];

            dealevent.m_timer.data = &dealevent;

            dealevent.m_timer.close_cb = timer_close_callback;
            dealevent.m_timer.timer_cb = timer_callback;

            uv_timer_init(m_loop, &dealevent.m_timer);

            return true;
        }
        return false;
    }
    return false;
}

bool UVEventDriver::addevent_run(tagEventInfo&& eventinfo)
{
    if (m_loop)
    {
        QWriteLocker locker(&m_events_mutex);
        auto _events_itor = std::find_if(m_events.begin(),
                                         m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                             return vt.first == eventinfo.m_eventId;
                                         });
        if (_events_itor == m_events.end())
        {
            UINT64 _eventId = eventinfo.m_eventId;
            m_events.insert(std::make_pair(_eventId, tagUVDealEvent()));

            tagUVDealEvent &dealevent = m_events[_eventId];
            dealevent.m_eventdata = std::move(eventinfo);
            dealevent.m_pUVEventDriver = this;

            dealevent.m_eventdata.cur_repeattimes = 0;

            UINT64 new_timeout = update_event_timer(dealevent, get_running_speed());
            updateTimeout(dealevent, new_timeout);
            dealevent.m_eventdata.reset_period(uv_now(m_loop));
            dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;

            dealevent.m_timer.data = &dealevent;

            dealevent.m_timer.close_cb = timer_close_callback;
            dealevent.m_timer.timer_cb = timer_callback;

            uv_timer_init(m_loop, &dealevent.m_timer);

            dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim = dealevent.m_eventdata.cur_timeout;
            start_event_timer(dealevent, dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim);

            return true;
        }
        return false;
    }
    return false;
}

bool UVEventDriver::removeevent(const tagEventInfo& eventinfo)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventinfo.m_eventId;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        if(dealevent.m_eventdata.m_event_status != EVENT_ITEM_STATUS_UNRUNING)
        {
            if(dealevent.m_eventdata.m_event_status != EVENT_ITEM_STATUS_CLOSE)
            {
                do_close_timer_event(&dealevent);
            }
        }
        else
        {
            dealevent.m_eventdata.peventpayload.clear();
            m_events.erase(_events_itor);
        }
        return true;
    }
    return false;
}

bool UVEventDriver::do_clear_timer_event(tagUVDealEvent *dealevent)
{
    return clearevent(dealevent->m_eventdata.m_eventId);
}

void UVEventDriver::alive(tagUVDealEvent *dealevent)
{
    //    if (dealevent->m_pUVEventDriver &&
    //        (dealevent->m_eventdata.peventpayload.m_eventtype == E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE) &&
    //        ((dealevent->m_pUVEventDriver->running_status() == E_RUNNING_STATUS_TYPE_START) ||
    //         (dealevent->m_pUVEventDriver->running_status() == E_RUNNING_STATUS_TYPE_RESUME)))
    //    {
    //        //                m_heart_ms += get_heartbeat_one_second_sim_step_second();
    //        if(m_heart_ms % 15 ==0)
    //        {
    //            std::cout << "-----libuv Timer event callback " << m_heart_ms <<" "<<dealevent->m_eventdata.m_eventId<< std::endl;
    //        }
    //        m_heart_ms++;
    //    }
}

bool UVEventDriver::dealEvent(const UINT64 & eventid,const tagEventPayload& flightevent, bool bTrigger)
{
    if (bTrigger)
    {
        triggerNextEvent(eventid,flightevent);
        return true;
    }
    return false;
}

bool UVEventDriver::dealEventCallback(const tagEventInfo &m_eventdata)
{
    if(m_event_callback)
    {
        if(m_eventdata.peventpayload.m_event_param_ptrs.empty())
        {
            m_event_callback(nullptr, m_eventdata.m_eventId, m_eventdata.peventpayload.m_eventtype);
        }
        else
        {
            for(auto event_param_ptr : m_eventdata.peventpayload.m_event_param_ptrs)
            {
                if(event_param_ptr)
                {
                    m_event_callback(event_param_ptr, m_eventdata.m_eventId, m_eventdata.peventpayload.m_eventtype);
                }
            }
        }
    }
    return true;
}

bool UVEventDriver::modifyevent(const UINT64 &eventid, const tagEventInfo &eventinfo)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata = eventinfo;

        UINT64 new_timeout = update_event_timer(dealevent, get_running_speed());

        if(new_timeout != dealevent.m_eventdata.cur_timeout)
        {
            updateTimeout(dealevent, new_timeout);
            if (dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
            {
                restart_event_timer(dealevent, new_timeout);
            }
        }
        return true;
    }
    return false;
}

bool UVEventDriver::clearevent(const UINT64 & eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata.peventpayload.clear();
        m_events.erase(_events_itor);
        //std::cout << "-----libuv close Timer event callback " << eventid<<" event size: "<<m_events.size()<< std::endl;
        return true;
    }
    return false;
}

void UVEventDriver::add_event_timer_to_stop(tagUVDealEvent *event)
{
    QWriteLocker locker(&m_stop_timer_queue_mutex);

    if(m_stop_timer_queue.find(event) != m_stop_timer_queue.end())
    {
        m_stop_timer_queue.at(event) = true;
    }
    else
    {
        m_stop_timer_queue.insert(std::make_pair(event, true));
    }
}

void UVEventDriver::deal_event_timer_list_to_stop()
{
    QWriteLocker locker(&m_stop_timer_queue_mutex);
    auto itor = m_stop_timer_queue.begin();
    while(itor != m_stop_timer_queue.end())
    {
        tagUVDealEvent &dealevent = *(itor->first);
        uv_timer_stop(&dealevent.m_timer);
        itor++;
    }
    m_stop_timer_queue.clear();
}

void UVEventDriver::add_event_timer_to_close(tagUVDealEvent *event)
{
    QWriteLocker locker(&m_close_timer_queue_mutex);

    if(m_close_timer_queue.find(event) != m_close_timer_queue.end())
    {
        m_close_timer_queue.at(event) = true;
    }
    else
    {
        m_close_timer_queue.insert(std::make_pair(event, true));
    }
}

void UVEventDriver::deal_event_timer_list_to_close()
{
    QWriteLocker locker(&m_close_timer_queue_mutex);
    auto itor = m_close_timer_queue.begin();
    while(itor != m_close_timer_queue.end())
    {
        tagUVDealEvent &dealevent = *(itor->first);
        uv_close((uv_handle_t*)&dealevent.m_timer, timer_close_callback);
        itor++;
    }
    m_close_timer_queue.clear();
}

void UVEventDriver::add_event_timer_to_start(tagUVDealEvent *event, const std::tuple<uint64_t, uint64_t> &timeout)
{
    QWriteLocker locker(&m_start_timer_queue_mutex);

    if(m_start_timer_queue.find(event) != m_start_timer_queue.end())
    {
        m_start_timer_queue.at(event) = timeout;
    }
    else
    {
        m_start_timer_queue.insert(std::make_pair(event, timeout));
    }
}

void UVEventDriver::deal_event_timer_list_to_start()
{
    QWriteLocker locker(&m_start_timer_queue_mutex);
    auto itor = m_start_timer_queue.begin();
    while(itor != m_start_timer_queue.end())
    {
        tagUVDealEvent &dealevent = *(itor->first);
        uv_timer_start(&dealevent.m_timer, timer_callback, std::get<0>(itor->second), std::get<1>(itor->second)); // 注册定时器事件处理函数
        itor++;
    }
    m_start_timer_queue.clear();
}

bool UVEventDriver::stop_clearevent(const UINT64 &eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        if(dealevent.m_eventdata.m_event_status != EVENT_ITEM_STATUS_UNRUNING)
        {
            if(dealevent.m_eventdata.m_event_status != EVENT_ITEM_STATUS_CLOSE)
            {
                do_close_timer_event(&dealevent);
            }
        }
        else
        {
            dealevent.m_eventdata.peventpayload.clear();
            m_events.erase(_events_itor);
        }
        return true;
    }
    return false;
}

bool UVEventDriver::stop_event(const UINT64 &eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        if(dealevent.m_eventdata.m_event_status != EVENT_ITEM_STATUS_UNRUNING)
        {
            dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_UNRUNING;
            add_event_timer_to_stop(&dealevent);
        }
        return true;
    }
    return false;
}

bool UVEventDriver::start_event(const UINT64 &eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata.reset_period(uv_now(m_loop));
        dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;

        dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim = dealevent.m_eventdata.cur_timeout;
        start_event_timer(dealevent, dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim);
        return true;
    }
    return false;
}




UINT64 UVEventDriver::update_event_timeout(const UINT64 &eventid, UINT64 timeout)
{
    std::cout << "libevent loop update timeout" << std::endl;
    UINT64 iTrigger_timeout = 0;
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata.timeout = timeout;

        UINT64 new_timeout = update_event_timer(dealevent, get_running_speed());
        if(new_timeout != dealevent.m_eventdata.cur_timeout)
        {
            updateTimeout(dealevent, new_timeout);
            if (dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
            {
                restart_event_timer(dealevent, new_timeout);
            }
        }
        iTrigger_timeout = new_timeout;
    }
    return iTrigger_timeout;
}

UINT64 UVEventDriver::update_event_speed(const UINT64 &eventid, double speedcoff)
{
    UINT64 iTrigger_timeout = 0;
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagUVDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagUVDealEvent &dealevent = _events_itor->second;
        UINT64 new_timeout = (UINT64)((double)(dealevent.m_eventdata.timeout) / speedcoff);
        iTrigger_timeout = new_timeout;
        if(new_timeout != dealevent.m_eventdata.cur_timeout)
        {
            updateTimeout(dealevent, new_timeout);
            if (dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
            {
                restart_event_timer(dealevent, new_timeout);
            }
        }
    }
    return iTrigger_timeout;
}

void UVEventDriver::quit()
{
    if (uv_loop_alive(m_loop))
    {
        std::cout << "uv event loop stoping" << std::endl;
        uv_stop(m_loop);
    }
}

uv_loop_t* UVEventDriver::getEventLoop()
{
    return m_loop;
}

void UVEventDriver::thread_callback_Loop(void* param)
{
    deal_event_timer_list_to_stop();
    deal_event_timer_list_to_start();
    deal_event_timer_list_to_close();
    if (m_bLoopRnning.load())
    {
        //std::cout << "uv event loop running1" << std::endl;
        uv_run(m_loop, UV_RUN_NOWAIT);
    }
    else
    {
        stdutils::OriDateTime::sleep(1);
    }
    //std::cout << "uv event loop running2" << std::endl;
}

bool UVEventDriver::triggerNextEvent(const UINT64 & eventid, const tagEventPayload& flightevent)
{
    if (flightevent.m_next_)
    {
        tagEventPayload * _next_ = flightevent.m_next_;
        tagEventInfo eventinfo;
        eventinfo.e_update_type = E_EVENT_UPDATE_TYPE_ONCE_TRIGGER;
        //        eventinfo.m_eventId = eventid;
        eventinfo.m_eventId = m_pSnowflake->GetId();
        eventinfo.timeout = flightevent.m_next_with_offset_ms;
        eventinfo.repeattimes = 0;
        eventinfo.peventpayload.clear();
        eventinfo.peventpayload = *_next_;
        TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        eventinfo.peventpayload.m_itime = curtimestamp+flightevent.m_next_with_offset_ms;
        this->addevent_run(std::move(eventinfo));
        return true;
    }
    return false;
}


void UVEventDriver::updatePauseTimeout(tagUVDealEvent& dealevent)
{
    UINT64 currentTimeStamp = uv_now(m_loop);
    UINT64 _heartbeat_one_second_sim_step_second = 1;
    if (dealevent.m_eventdata.bEnableAdjustSpeed)
    {
        _heartbeat_one_second_sim_step_second = get_heartbeat_one_second_sim_step_second();
    }

    UINT64 sim_plan_wait_timeout = fabs(currentTimeStamp - dealevent.m_eventdata.per_timeout_peroid_start_time) * _heartbeat_one_second_sim_step_second;

    dealevent.m_eventdata.updatePauseTimeout(sim_plan_wait_timeout, _heartbeat_one_second_sim_step_second);
}


void UVEventDriver::updateTimeout(tagUVDealEvent& dealevent, UINT64 new_timeout)
{
    //调整之后的 定时时间间隔
    dealevent.m_eventdata.cur_timeout = new_timeout <= get_mintimeout() ? get_mintimeout() : new_timeout;

    if (dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_PAUSE)
    {
        UINT64 _heartbeat_one_second_sim_step_second = 1;
        if (dealevent.m_eventdata.bEnableAdjustSpeed)
        {
            _heartbeat_one_second_sim_step_second = get_heartbeat_one_second_sim_step_second();
        }
        dealevent.m_eventdata.updatePauseTimeout_spd(_heartbeat_one_second_sim_step_second);
    }
}

void UVEventDriver::restart_event_timer( tagUVDealEvent &dealevent, UINT32 newtimeout)
{
    add_event_timer_to_stop(&dealevent);
    UINT64 currentTimeStamp = uv_now(m_loop);
    //此时是在旧的倍速下获取的时间间隔
    UINT64 _heartbeat_one_second_sim_step_second = 1;
    if (dealevent.m_eventdata.bEnableAdjustSpeed)
    {
        _heartbeat_one_second_sim_step_second = get_heartbeat_one_second_sim_step_second();
    }
    //需要应用旧的倍速得到 已经仿真的时间
    UINT64 sim_plan_wait_timeout = fabs(currentTimeStamp - dealevent.m_eventdata.per_timeout_peroid_start_time) * get_old_heartbeat_one_second_sim_step_second();

    dealevent.m_eventdata.updatePauseTimeout(sim_plan_wait_timeout, _heartbeat_one_second_sim_step_second);

    dealevent.m_eventdata.per_timeout_peroid_start_time = currentTimeStamp;
    dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;
    start_event_timer(dealevent, dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim);
}

UINT64 UVEventDriver::update_event_timer(tagUVDealEvent &dealevent,double speedCoeff)
{
    UINT64 new_timeout = 0;
    if(dealevent.m_eventdata.bEnableAdjustSpeed)
    {
        new_timeout = dealevent.m_eventdata.timeout / speedCoeff;
        if(dealevent.m_eventdata.bEnableAdjustFreq)
        {
            //根据物理1s  推进仿真的秒数 计算出 需要多少物理1s 来 延迟这个timeout
            double real_need_timeout_ms = dealevent.m_eventdata.timeout / get_heartbeat_one_second_sim_step_second();
            new_timeout = real_need_timeout_ms;
        }
    }
    else
    {
        new_timeout = dealevent.m_eventdata.timeout;
    }
    return new_timeout;
}



void UVEventDriver::start_event_timer(tagUVDealEvent &dealevent, uint64_t timeout)
{
    UINT64 repeat_timeout = 0;
    switch (dealevent.m_eventdata.e_update_type)
    {
    case E_EVENT_UPDATE_TYPE_ONCE:
    case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
    case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
    {
        repeat_timeout = (timeout == PAUSE_TIME_OUT_MS) ? PAUSE_TIME_OUT_MS : 0;
    }break;
    case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
    {
        repeat_timeout = (timeout == PAUSE_TIME_OUT_MS) ? PAUSE_TIME_OUT_MS : dealevent.m_eventdata.cur_timeout;
    }break;
    default:
        break;
    }
    //    uv_timer_start(&dealevent.m_timer, timer_callback, timeout, repeat_timeout); // 注册定时器事件处理函数

    add_event_timer_to_start(&dealevent, std::make_tuple(timeout ,repeat_timeout));

}

void UVEventDriver::do_close_timer_event(tagUVDealEvent *dealevent)
{
    //    std::cout << "-----libuv close Timer event trigger " << dealevent->m_eventdata.m_eventId<< std::endl;
    dealevent->m_eventdata.m_event_status = EVENT_ITEM_STATUS_CLOSE;
    //    uv_close((uv_handle_t*)&dealevent->m_timer,dealevent->m_timer.close_cb);
    //    uv_close((uv_handle_t*)&dealevent->m_timer,timer_close_callback);
    add_event_timer_to_close(dealevent);
}

void UVEventDriver::set_event_callback(event_callback newEvent_callback)
{
    m_event_callback = std::move(newEvent_callback);
}

E_RUNNING_STATUS_TYPE UVEventDriver::running_status() const
{
    return m_running_status;
}

void UVEventDriver::setRunning_status(E_RUNNING_STATUS_TYPE newRunning_status)
{
    switch (newRunning_status) {
    case E_RUNNING_STATUS_TYPE_START:
    {
        event_start();
    }break;
    case E_RUNNING_STATUS_TYPE_PAUSE:
    {
        if (m_running_status == E_RUNNING_STATUS_TYPE_START ||
            m_running_status == E_RUNNING_STATUS_TYPE_RESUME)
        {
            event_pause();
        }
    }break;

    case E_RUNNING_STATUS_TYPE_RESUME:
    {
        if (m_running_status == E_RUNNING_STATUS_TYPE_PAUSE)
        {
            event_resume();
        }
    }break;

    case E_RUNNING_STATUS_TYPE_STOP:
    {
        event_stop();
    }break;

    default:
        break;
    }
    m_running_status = newRunning_status;
}



void UVEventDriver::event_pause()
{
    auto itor = m_events.begin();
    while (itor != m_events.end())
    {
        tagUVDealEvent& dealevent = itor->second;
        if (dealevent.m_eventdata.bEnablePause &&
            dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
        {
            add_event_timer_to_stop(&dealevent);

            updatePauseTimeout(dealevent);

            dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_PAUSE;

            start_event_timer(dealevent, PAUSE_TIME_OUT_MS);
        }
        itor++;
    }

    std::stringstream ss;
    ss << "---------------------------------------暂停仿真---------------------------------------1";
    TRACE_LOG_PRINT_EX2(ss);
}


void UVEventDriver::event_resume()
{
    //当前时间戳
    auto itor = m_events.begin();
    while (itor != m_events.end())
    {
        tagUVDealEvent& dealevent = itor->second;
        if (dealevent.m_eventdata.bEnablePause &&
            dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_PAUSE)
        {
            add_event_timer_to_stop(&dealevent);

            //根据当前时间戳 以及 事件已经等待的超时时间 ，计算一个该事件超时周期内的起始时间戳
            dealevent.m_eventdata.per_timeout_peroid_start_time = uv_now(m_loop);
            dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;

            start_event_timer(dealevent, dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim);
        }
        itor++;
    }

    std::stringstream ss;
    ss << "---------------------------------------继续仿真---------------------------------------1";
    TRACE_LOG_PRINT_EX2(ss);
}

void UVEventDriver::event_start()
{
    std::stringstream ss;
    ss << "---------------------------------------开始仿真---------------------------------------1";
    TRACE_LOG_PRINT_EX2(ss);
}

void UVEventDriver::event_stop()
{
    auto itor = m_events.begin();
    while (itor != m_events.end())
    {
        tagUVDealEvent& dealevent = itor->second;
        if (dealevent.m_eventdata.bEnablePause)
        {
            if(itor->second.m_eventdata.m_event_status != EVENT_ITEM_STATUS_UNRUNING)
            {
                if(itor->second.m_eventdata.m_event_status != EVENT_ITEM_STATUS_CLOSE)
                {
                    do_close_timer_event(&itor->second);
                }
            }
            else
            {
                itor->second.m_eventdata.peventpayload.clear();
                itor = m_events.erase(itor);
                continue;
            }
        }
        itor++;
    }
    std::stringstream ss;
    ss << "---------------------------------------终止仿真---------------------------------------1";
    TRACE_LOG_PRINT_EX2(ss);
}


// 回调函数，定时器触发时调用
void timerCallback(evutil_socket_t fd, short events, void *arg) {

    tagDealEvent *dealevent = reinterpret_cast<tagDealEvent*>(arg);
    if(dealevent)
    {
        if (dealevent->m_pEventDriver)
        {
            dealevent->m_pEventDriver->dealEventCallback(dealevent->m_eventdata);
        }
        //更新记录本次超时计时开始的时间
        dealevent->m_eventdata.reset_period(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());

        switch (dealevent->m_eventdata.e_update_type)
        {
        case E_EVENT_UPDATE_TYPE_ONCE:
        case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
        {
            dealevent->m_eventdata.m_event_status = EVENT_ITEM_STATUS_UNRUNING;
            event_del((struct event*)dealevent->m_ptimer_event);
            if(dealevent->m_pEventDriver)
            {
                dealevent->m_pEventDriver->dealEvent(dealevent->m_eventdata.m_eventId, dealevent->m_eventdata.peventpayload, (dealevent->m_eventdata.e_update_type == E_EVENT_UPDATE_TYPE_ONCE_TRIGGER)? true : false);
                dealevent->m_pEventDriver->clearevent(dealevent->m_eventdata.m_eventId);
            }
        }break;
        case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
        {
            if(dealevent->m_pEventDriver)
            {
                dealevent->m_pEventDriver->readd_event_to_loop(dealevent);
                dealevent->m_pEventDriver->alive(dealevent);
            }
        }break;
        case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
        {
            if (dealevent->m_eventdata.cur_repeattimes < dealevent->m_eventdata.repeattimes)
            {
                if(dealevent->m_pEventDriver)
                {
                    dealevent->m_pEventDriver->readd_event_to_loop(dealevent);
                }
                dealevent->m_eventdata.cur_repeattimes++;
            }
            else
            {
                event_del((struct event*)dealevent->m_ptimer_event);
                if (dealevent->m_pEventDriver)
                {
                    dealevent->m_pEventDriver->clearevent(dealevent->m_eventdata.m_eventId);
                }
            }

        }break;
        default:
            break;
        }
    }
}


EventDriver::EventDriver(QObject *pParent /*= nullptr*/)
    :QObject(pParent),
    m_pRunningThread(nullptr),
    base(nullptr),
    m_heart_ms(0),
    m_pSnowflake(nullptr)
{
    m_pSnowflake = new Snowflake();
    m_pSnowflake->setHostId(0x77);
    m_pSnowflake->setWorkerId(0x88);

#ifdef _WIN32
    // 初始化 Winsock 库
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
    m_bLoopRnning.store(false);
    // 初始化 libevent
    base = event_base_new();

    m_pRunningThread = new stdutils::OriThread(std::bind(&EventDriver::thread_callback_Loop, this, std::placeholders::_1), this);
    m_pRunningThread->start();
}

EventDriver::~EventDriver()
{
    exit();
    if (m_pRunningThread)
    {
        delete m_pRunningThread;
        m_pRunningThread = nullptr;
    }

    event_base_free(base);
#ifdef _WIN32
    // 清理 Winsock 库
    WSACleanup();
#endif

    if(m_pSnowflake)
    {
        delete m_pSnowflake;
    }
}

void EventDriver::start()
{
    m_bLoopRnning.store(true);
}

void EventDriver::stop()
{
    {
        QReadLocker locker(&m_events_mutex);
        auto itor = m_events.begin();
        while (itor != m_events.end())
        {
            remove_event_from_loop(itor->second);
            itor++;
        }
    }
    {
        QWriteLocker locker(&m_events_mutex);
        m_events.clear();
    }
    m_bLoopRnning.store(false);

    // 停止事件循环
    event_base_loopbreak(base);

    event_base_free(base);
}


void EventDriver::set_speed_coeff(double speedCoeff)
{
    std::cout << "libev event update speed coeff " << speedCoeff << std::endl;
    {
        QWriteLocker locker(&m_events_mutex);
        auto itor = m_events.begin();
        while (itor != m_events.end())
        {
            tagDealEvent &dealevent = itor->second;
            if(dealevent.m_eventdata.bEnableAdjustSpeed)
            {
                UINT64 new_timeout = update_event_timer(dealevent , speedCoeff);
                if(new_timeout != dealevent.m_eventdata.cur_timeout)
                {
                    updateTimeout(dealevent, new_timeout);
                    if(dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
                    {
                        restart_event_timer(dealevent, new_timeout);
                    }
                }
            }
            itor++;
        }
    }
}

void EventDriver::exit()
{
    stop();
}

double EventDriver::get_running_speed()
{
    return 1.0;
}

uint64_t EventDriver::get_heartbeat_one_second_sim_step_second()
{
    return 1;
}

uint64_t EventDriver::get_old_heartbeat_one_second_sim_step_second()
{
    return 1;
}

uint64_t EventDriver::get_mintimeout()
{
    return MIN_TIMEOUT;
}


bool EventDriver::addevent_unrun(tagEventInfo &&eventinfo)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventinfo.m_eventId;
                                     });
    if (_events_itor == m_events.end())
    {
        UINT64 _eventId = eventinfo.m_eventId;
        m_events.insert(std::make_pair(_eventId, tagDealEvent()));

        tagDealEvent &dealevent = m_events[_eventId];
        dealevent.m_eventdata = std::move(eventinfo);
        dealevent.m_pEventDriver = this;

        dealevent.m_eventdata.cur_repeattimes = 0;
        UINT64 new_timeout = update_event_timer(dealevent, get_running_speed());
        updateTimeout(dealevent,new_timeout);

        dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_UNRUNING;


        dealevent.tv.tv_sec = dealevent.m_eventdata.cur_timeout / 1000;
        dealevent.tv.tv_usec = (dealevent.m_eventdata.cur_timeout % 1000)*1000;


        switch (dealevent.m_eventdata.e_update_type)
        {
        case E_EVENT_UPDATE_TYPE_ONCE:
        case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
        {
            // 创建定时器事件
            dealevent.m_ptimer_event = event_new(base, -1, EV_PERSIST, timerCallback, &dealevent);
        }break;
        case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
        case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
        {
            // 创建定时器事件
            dealevent.m_ptimer_event = event_new(base, -1, EV_PERSIST, timerCallback, &dealevent);
        }break;
        default:
            break;
        }

        return true;
    }
    return false;
}

bool EventDriver::addevent_run(tagEventInfo&& eventinfo)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventinfo.m_eventId;
                                     });
    if (_events_itor == m_events.end())
    {
        UINT64 _eventId = eventinfo.m_eventId;
        m_events.insert(std::make_pair(_eventId, tagDealEvent()));

        tagDealEvent &dealevent = m_events[_eventId];
        dealevent.m_eventdata = std::move(eventinfo);
        dealevent.m_pEventDriver = this;

        dealevent.m_eventdata.cur_repeattimes = 0;
        UINT64 new_timeout = update_event_timer(dealevent, get_running_speed());
        updateTimeout(dealevent,new_timeout);

        dealevent.m_eventdata.reset_period(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;

        //std::cout << "+++++add next event " << " except: " << dealeventinfo.m_eventdata.timeout << " ms speed coeff " << m_speedCoeff << " set real by speed:" << dealeventinfo.m_eventdata.cur_timeout <<" ms "<< std::endl;
        dealevent.tv.tv_sec = dealevent.m_eventdata.cur_timeout / 1000;
        dealevent.tv.tv_usec = (dealevent.m_eventdata.cur_timeout % 1000)*1000;

        switch (dealevent.m_eventdata.e_update_type)
        {
        case E_EVENT_UPDATE_TYPE_ONCE:
        case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
        {
            // 创建定时器事件
            dealevent.m_ptimer_event = event_new(base, -1, EV_PERSIST, timerCallback, &dealevent);
        }break;
        case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
        case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
        {
            // 创建定时器事件
            dealevent.m_ptimer_event = event_new(base, -1, EV_PERSIST, timerCallback, &dealevent);
        }break;
        default:
            break;
        }

        add_event_to_loop(dealevent);
        return true;
    }
    return false;

}

bool EventDriver::removeevent(const tagEventInfo& eventinfo)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventinfo.m_eventId;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;

        remove_event_from_loop(dealevent);

        dealevent.m_eventdata.peventpayload.clear();
        m_events.erase(_events_itor);
        return true;
    }
    return false;
}

void EventDriver::alive(tagDealEvent *dealevent)
{
    if (dealevent->m_pEventDriver &&
        (dealevent->m_eventdata.peventpayload.m_eventtype == E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE) &&
        ((dealevent->m_pEventDriver->running_status() == E_RUNNING_STATUS_TYPE_START) ||
         (dealevent->m_pEventDriver->running_status() == E_RUNNING_STATUS_TYPE_RESUME)))
    {

        //                m_heart_ms += get_heartbeat_one_second_sim_step_second();
        if(m_heart_ms % 15 ==0)
        {
            std::cout << "-----libev Timer event callback " << m_heart_ms <<" "<<dealevent->m_eventdata.m_eventId<< std::endl;
        }
        m_heart_ms++;
    }
}

bool EventDriver::dealEvent(const UINT64 & eventid,const tagEventPayload& flightevent, bool bTrigger)
{
    if (bTrigger)
    {
        triggerNextEvent(eventid,flightevent);
        return true;
    }
    return false;
}

bool EventDriver::dealEventCallback(const tagEventInfo &m_eventdata)
{
    if(m_event_callback)
    {
        if(m_eventdata.peventpayload.m_event_param_ptrs.empty())
        {
            m_event_callback(nullptr, m_eventdata.m_eventId, m_eventdata.peventpayload.m_eventtype);
        }
        else
        {
            for(auto event_param_ptr : m_eventdata.peventpayload.m_event_param_ptrs)
            {
                if(event_param_ptr)
                {
                    m_event_callback(event_param_ptr, m_eventdata.m_eventId, m_eventdata.peventpayload.m_eventtype);
                }
            }
        }
    }
    return true;
}

bool EventDriver::modifyevent(const UINT64 &eventid, const tagEventInfo &eventinfo)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata = eventinfo;

        UINT64 new_timeout = update_event_timer(dealevent , get_running_speed());

        if(new_timeout != dealevent.m_eventdata.cur_timeout)
        {
            updateTimeout(dealevent, new_timeout);
            if(dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
            {
                restart_event_timer(dealevent, new_timeout);
            }
        }
        return true;
    }
    return false;
}

bool EventDriver::clearevent(const UINT64 & eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata.peventpayload.clear();
        m_events.erase(_events_itor);
        return true;
    }
    return false;
}

bool EventDriver::stop_clearevent(const UINT64 &eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;
        remove_event_from_loop(dealevent);

        dealevent.m_eventdata.peventpayload.clear();
        m_events.erase(_events_itor);
        return true;
    }
    return false;
}

bool EventDriver::stop_event(const UINT64 &eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;
        remove_event_from_loop(dealevent);

        return true;
    }
    return false;
}

bool EventDriver::start_event(const UINT64 &eventid)
{
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata.reset_period(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;
        add_event_to_loop(dealevent);

        return true;
    }
    return false;
}




UINT64 EventDriver::update_event_timeout(const UINT64 &eventid, UINT64 timeout)
{
    UINT64 iTrigger_timeout = 0;
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;
        dealevent.m_eventdata.timeout = timeout;
        UINT64 new_timeout = update_event_timer(dealevent, get_running_speed());
        iTrigger_timeout = new_timeout;
        if(new_timeout != dealevent.m_eventdata.cur_timeout)
        {
            updateTimeout(dealevent, new_timeout);
            if(dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
            {
                restart_event_timer(dealevent, new_timeout);
            }
        }
    }
    return iTrigger_timeout;
}

UINT64 EventDriver::update_event_speed(const UINT64 &eventid, double speedcoff)
{
    UINT64 iTrigger_timeout = 0;
    QWriteLocker locker(&m_events_mutex);
    auto _events_itor = std::find_if(m_events.begin(),
                                     m_events.end(), [&](const std::unordered_map<UINT64, tagDealEvent>::value_type &vt) {
                                         return vt.first == eventid;
                                     });
    if (_events_itor != m_events.end())
    {
        tagDealEvent &dealevent = _events_itor->second;
        UINT64 new_timeout = (UINT64)((double)(dealevent.m_eventdata.timeout) / speedcoff);
        iTrigger_timeout = new_timeout;
        if(new_timeout != dealevent.m_eventdata.cur_timeout)
        {
            updateTimeout(dealevent, new_timeout);
            if(dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
            {
                restart_event_timer(dealevent, new_timeout);
            }
        }
    }
    return iTrigger_timeout;
}




void EventDriver::thread_callback_Loop(void* param)
{
    if (m_bLoopRnning.load())
    {
//        std::cout << "libevent loop unrunning" << std::endl;
// 进入事件循环
#if 0
        event_base_dispatch(base);
#else
        event_base_loop(base, 0);
#endif
    }
}

bool EventDriver::triggerNextEvent(const UINT64 & eventid, const tagEventPayload& flightevent)
{
    if (flightevent.m_next_)
    {
        tagEventPayload * _next_ = flightevent.m_next_;
        tagEventInfo eventinfo;
        eventinfo.e_update_type = E_EVENT_UPDATE_TYPE_ONCE_TRIGGER;
        //        eventinfo.m_eventId = eventid;
        eventinfo.m_eventId = m_pSnowflake->GetId();
        eventinfo.timeout = flightevent.m_next_with_offset_ms;
        eventinfo.repeattimes = 0;
        eventinfo.peventpayload.clear();
        eventinfo.peventpayload = *_next_;
        TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        eventinfo.peventpayload.m_itime = curtimestamp+flightevent.m_next_with_offset_ms;
        this->addevent_run(std::move(eventinfo));
        return true;
    }
    return false;
}



void EventDriver::updatePauseTimeout(tagDealEvent& dealevent)
{
    UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    UINT64 _heartbeat_one_second_sim_step_second = 1;
    if (dealevent.m_eventdata.bEnableAdjustSpeed)
    {
        _heartbeat_one_second_sim_step_second = get_heartbeat_one_second_sim_step_second();
    }

    UINT64 sim_plan_wait_timeout = fabs(currentTimeStamp - dealevent.m_eventdata.per_timeout_peroid_start_time) * _heartbeat_one_second_sim_step_second;

    dealevent.m_eventdata.updatePauseTimeout(sim_plan_wait_timeout, _heartbeat_one_second_sim_step_second);
}


void EventDriver::updateTimeout(tagDealEvent& dealevent, UINT64 new_timeout)
{
    //调整之后的 定时时间间隔
    dealevent.m_eventdata.cur_timeout = new_timeout <= get_mintimeout() ? get_mintimeout() : new_timeout;
    if (dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_PAUSE)
    {
        UINT64 _heartbeat_one_second_sim_step_second = 1;
        if (dealevent.m_eventdata.bEnableAdjustSpeed)
        {
            _heartbeat_one_second_sim_step_second = get_heartbeat_one_second_sim_step_second();
        }

        dealevent.m_eventdata.updatePauseTimeout_spd(_heartbeat_one_second_sim_step_second);
    }
}

void EventDriver::restart_event_timer( tagDealEvent &dealevent, UINT32 newtimeout)
{
    remove_event_from_loop(dealevent);

    UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    //此时是在旧的倍速下获取的时间间隔
    UINT64 _heartbeat_one_second_sim_step_second = 1;
    if (dealevent.m_eventdata.bEnableAdjustSpeed)
    {
        _heartbeat_one_second_sim_step_second = get_heartbeat_one_second_sim_step_second();
    }
    //需要应用旧的倍速得到 已经仿真的时间
    UINT64 sim_plan_wait_timeout = fabs(currentTimeStamp - dealevent.m_eventdata.per_timeout_peroid_start_time) * get_old_heartbeat_one_second_sim_step_second();

    dealevent.m_eventdata.updatePauseTimeout(sim_plan_wait_timeout, _heartbeat_one_second_sim_step_second);

    dealevent.m_eventdata.per_timeout_peroid_start_time = currentTimeStamp;
    dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;

    start_event_timer(dealevent, dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim);
}

void EventDriver::add_event_to_loop(tagDealEvent &dealevent)
{
    //记录一次超时计时开始的时间
    dealevent.m_eventdata.per_timeout_peroid_start_time = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    switch (dealevent.m_eventdata.e_update_type)
    {
    case E_EVENT_UPDATE_TYPE_ONCE:
    case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
    {
        // 添加定时器事件
        event_add(dealevent.m_ptimer_event, &dealevent.tv);
        //        event_base_once(base,-1,EV_TIMEOUT,timerCallback,&dealevent, &dealevent.tv);
    }break;
    case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
    case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
    {
        // 添加定时器事件
        event_add(dealevent.m_ptimer_event, &dealevent.tv);
    }break;
    default:
        break;
    }
}

void EventDriver::remove_event_from_loop(tagDealEvent &dealevent)
{
    switch (dealevent.m_eventdata.e_update_type)
    {
    case E_EVENT_UPDATE_TYPE_ONCE:
    case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
    {
        //        // 停止事件循环
        //        event_del((struct event*)dealevent.m_ptimer_event);
    }break;
    case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
    case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
    {
        // 停止事件循环
        event_del((struct event*)dealevent.m_ptimer_event);
    }break;
    default:
        break;
    }
}

UINT64 EventDriver::update_event_timer(tagDealEvent &dealevent, double speedCoeff)
{
    UINT64 new_timeout = 0;
    if(dealevent.m_eventdata.bEnableAdjustSpeed)
    {
        new_timeout = dealevent.m_eventdata.timeout / speedCoeff;
        if(dealevent.m_eventdata.bEnableAdjustFreq)
        {
            //根据物理1s  推进仿真的秒数 计算出 需要多少物理1s 来 延迟这个timeout
            double real_need_timeout_ms = dealevent.m_eventdata.timeout / get_heartbeat_one_second_sim_step_second();
            new_timeout = real_need_timeout_ms;
        }
    }
    else
    {
        new_timeout = dealevent.m_eventdata.timeout;
    }
    return new_timeout;
}

void EventDriver::set_event_callback(event_callback newEvent_callback)
{
    m_event_callback = std::move(newEvent_callback);
}

void EventDriver::readd_event_to_loop( tagDealEvent *dealevent)
{
    if(dealevent->brestart_event)
    {
        //移除首次小于超时时间的事件，
        event_del((struct event*)dealevent->m_ptimer_event);
        //更新超时事件，并添加事件
        dealevent->brestart_event = false;
        dealevent->tv.tv_sec = dealevent->m_eventdata.cur_timeout / 1000;
        dealevent->tv.tv_usec = (dealevent->m_eventdata.cur_timeout % 1000)*1000;
        // 添加定时器事件
        event_add(dealevent->m_ptimer_event, &dealevent->tv);
    }
}


E_RUNNING_STATUS_TYPE EventDriver::running_status() const
{
    return m_running_status;
}

void EventDriver::setRunning_status(E_RUNNING_STATUS_TYPE newRunning_status)
{
    switch (newRunning_status) {
    case E_RUNNING_STATUS_TYPE_START:
    {
        event_start();
    }break;
    case E_RUNNING_STATUS_TYPE_PAUSE:
    {
        if (m_running_status == E_RUNNING_STATUS_TYPE_START ||
            m_running_status == E_RUNNING_STATUS_TYPE_RESUME)
        {
            event_pause();
        }
    }break;

    case E_RUNNING_STATUS_TYPE_RESUME:
    {
        if (m_running_status == E_RUNNING_STATUS_TYPE_PAUSE)
        {
            event_resume();
        }
    }break;

    case E_RUNNING_STATUS_TYPE_STOP:
    {
        event_stop();
    }break;

    default:
        break;
    }
    m_running_status = newRunning_status;
}


void EventDriver::event_pause()
{
    auto itor = m_events.begin();
    while (itor != m_events.end())
    {
        tagDealEvent& dealevent = itor->second;
        if (dealevent.m_eventdata.bEnablePause &&
            dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_RUNNING)
        {
            remove_event_from_loop(dealevent);

            updatePauseTimeout(dealevent);

            dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_PAUSE;

            start_event_timer(dealevent, PAUSE_TIME_OUT_MS);
        }
        itor++;
    }

    std::stringstream ss;
    ss << "---------------------------------------暂停仿真---------------------------------------2";
    std::cout<< ss.str()<<std::endl;
}


void EventDriver::event_resume()
{
    //当前时间戳
    auto itor = m_events.begin();
    while (itor != m_events.end())
    {
        tagDealEvent& dealevent = itor->second;
        if (dealevent.m_eventdata.bEnablePause &&
            dealevent.m_eventdata.m_event_status == EVENT_ITEM_STATUS_PAUSE)
        {
            remove_event_from_loop(dealevent);

            //根据当前时间戳 以及 事件已经等待的超时时间 ，计算一个该事件超时周期内的起始时间戳
            dealevent.m_eventdata.per_timeout_peroid_start_time = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            dealevent.m_eventdata.m_event_status = EVENT_ITEM_STATUS_RUNNING;

            start_event_timer(dealevent, dealevent.m_eventdata.trigger_resume_need_wait_timeout_sim);

        }
        itor++;
    }

    std::stringstream ss;
    ss << "---------------------------------------继续仿真---------------------------------------2";
    std::cout<< ss.str()<<std::endl;
}

void EventDriver::event_start()
{
    std::stringstream ss;
    ss << "---------------------------------------开始仿真---------------------------------------2";
    std::cout<< ss.str()<<std::endl;
}

void EventDriver::event_stop()
{
    auto itor = m_events.begin();
    while (itor != m_events.end())
    {
        tagDealEvent& dealevent = itor->second;
        if (dealevent.m_eventdata.bEnablePause)
        {
            remove_event_from_loop(itor->second);
            itor = m_events.erase(itor);
            continue;
        }
        itor++;
    }
    std::stringstream ss;
    ss << "---------------------------------------终止仿真---------------------------------------2";
    std::cout<< ss.str()<<std::endl;
}

void EventDriver::start_event_timer(tagDealEvent& dealevent, uint64_t timeout)
{
    //对于变更事件的超时事件【怎对加减速/调整超时时间间隔的情况】，调整后首次执行的事件的超时时间，考虑该事件已经等待超时的时间，所以超时事件的首次超时事件非长期周期超时的时间，第一次触发后才调整为长期周期超时的时间，计算尚需等待的时间
    dealevent.tv.tv_sec = timeout/ 1000;
    dealevent.tv.tv_usec = (timeout % 1000)*1000;

    //标记第一次超时之后需要调整超时时间为长期周期超时的时间
    dealevent.brestart_event = true;

    // 添加定时器事件
    event_add(dealevent.m_ptimer_event, &dealevent.tv);
}

tagDealEvent::tagDealEvent()
{
    brestart_event = false;
    m_ptimer_event = nullptr;
}

tagDealEvent::~tagDealEvent()
{
    switch (m_eventdata.e_update_type)
    {
    case E_EVENT_UPDATE_TYPE_ONCE:
    case E_EVENT_UPDATE_TYPE_ONCE_TRIGGER:
    {
        if(m_ptimer_event)
        {
            event_free(m_ptimer_event);
        }
    }break;
    case E_EVENT_UPDATE_TYPE_REPEAT_TIMES:
    case E_EVENT_UPDATE_TYPE_REPEAT_PERIOD:
    {
        if(m_ptimer_event)
        {
            event_free(m_ptimer_event);
        }
    }break;
    default:
        break;
    }
}
}



