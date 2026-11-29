#ifndef GAEACTOR_UTIILS_EVENTDRIVER_H
#define GAEACTOR_UTIILS_EVENTDRIVER_H
#include <QObject>
#include <uv.h>
#include "base_define.h"
#include <QJsonObject>
#include <QReadWriteLock>
#include "gaeactor_utils_global.h"



////////////////////////////////////////////////////////////////////////////////////////
typedef UINT32 E_EVENT_TYPE_ID;

typedef UINT32 E_EVENT_PARAM_TYPE;

typedef UINT32 E_EVENT_PLUGIN_TYPE;
////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////
#define E_EVENT_TYPE_ID_UNKOWN  (0)
#define E_EVENT_TYPE_ID_HEARTBEAT (0xffffffff-1)
#define E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE (0xffffffff)
////////////////////////////////////////////////////////////////////////////////////////
#define E_EVENT_PARAM_TYPE_UNKWON  (0)
////////////////////////////////////////////////////////////////////////////////////////
#define E_EVENT_PLUGIN_TYPE_UNKWON  (0)
////////////////////////////////////////////////////////////////////////////////////////



namespace eventparam
{
////////////////////////////////////////////////////////////////////////////////////////
class GAEACTOR_UTILS_EXPORT event_param_base
{
public:
    event_param_base()
        :m_event_param_type(E_EVENT_PARAM_TYPE_UNKWON)
        {};
    virtual ~event_param_base(){}
    inline bool is_auto_delete() const{ return m_auto_delete;};
    inline void set_auto_delete(bool newAuto_delete){m_auto_delete = newAuto_delete;};
public:
    E_EVENT_PARAM_TYPE m_event_param_type;
    bool m_auto_delete;
};
}
namespace stdutils
{
class OriThread;
};

typedef struct event* EVENT_PTR;

typedef struct event_base * EVENT_BASE_PTR;


class Snowflake;
namespace eventutils
{
struct GAEACTOR_UTILS_EXPORT tagEventPayload
{
    UINT64 m_itime;
    E_EVENT_TYPE_ID m_eventtype;
    UINT64 m_day_senscod_offset_s;
    UINT64 m_prev_with_offset_s;
    UINT64 m_next_with_offset_s;

    UINT64 m_day_senscod_offset_ms;
    UINT64 m_prev_with_offset_ms;
    UINT64 m_next_with_offset_ms;

    std::list<eventparam::event_param_base*> m_event_param_ptrs;

    tagEventPayload * m_prev_;
    tagEventPayload * m_next_;
    tagEventPayload();

    tagEventPayload(UINT64 itime, E_EVENT_TYPE_ID eventtype, UINT64 idayoffset);

    ~tagEventPayload();

    void clear();

    void setPrev(tagEventPayload * prev_);

    void setNext(tagEventPayload * next_);

    void append_event_param_ptr(eventparam::event_param_base* param,bool bAutoDelte = false);
};

/////////////////////////////////////////////////////////////////////////////////////
enum E_EVENT_UPDATE_TYPE:BYTE
{
    E_EVENT_UPDATE_TYPE_ONCE,
    E_EVENT_UPDATE_TYPE_ONCE_TRIGGER,
    E_EVENT_UPDATE_TYPE_REPEAT_PERIOD,
    E_EVENT_UPDATE_TYPE_REPEAT_TIMES
};

enum EVENT_ITEM_STATUS
{
    EVENT_ITEM_STATUS_UNRUNING,
    EVENT_ITEM_STATUS_RUNNING,
    EVENT_ITEM_STATUS_PAUSE,
    EVENT_ITEM_STATUS_CLOSE
};

enum E_RUNNING_STATUS_TYPE
{
    E_RUNNING_STATUS_TYPE_FREE,
    E_RUNNING_STATUS_TYPE_START,
    E_RUNNING_STATUS_TYPE_PAUSE,
    E_RUNNING_STATUS_TYPE_RESUME,
    E_RUNNING_STATUS_TYPE_STOP

};
/////////////////////////////////////////////////////////////////////////////////////
struct GAEACTOR_UTILS_EXPORT tagEventInfo
{
    UINT64 m_eventId;
    UINT64 timeout;
    UINT64 per_timeout_peroid_start_time;
    UINT64 cur_timeout;
    UINT32 cur_repeattimes;
    bool bEnableAdjustFreq;
    bool bEnableAdjustSpeed;
    bool bEnablePause;
	E_EVENT_UPDATE_TYPE e_update_type;
    UINT32 repeattimes;
    tagEventPayload peventpayload;
    EVENT_ITEM_STATUS m_event_status;

    uint64_t trigger_pause_already_wait_timeout_sim_no_speed;
    uint64_t trigger_resume_need_wait_timeout_sim_no_speed;
    uint64_t trigger_pause_already_wait_timeout_sim;
    uint64_t trigger_resume_need_wait_timeout_sim;

    tagEventInfo();
    ~tagEventInfo();
    void reset_period(const TIMESTAMP_TYPE& currentTimeStamp );
    void updatePauseTimeout(UINT64 sim_plan_wait_timeout, UINT64 _heartbeat_one_second_sim_step_second);
    void updatePauseTimeout_spd(UINT64 _heartbeat_one_second_sim_step_second);
};


//struct uv_loop_t;
typedef std::function<void (eventparam::event_param_base*, const UINT64&, const E_EVENT_TYPE_ID&)> event_callback;



class UVEventDriver;

struct GAEACTOR_UTILS_EXPORT tagUVDealEvent
{
    UVEventDriver* m_pUVEventDriver;
    uv_timer_t m_timer;
    tagEventInfo m_eventdata;
};

class GAEACTOR_UTILS_EXPORT UVEventDriver : public QObject
{
    Q_OBJECT
public:
    UVEventDriver(QObject *pParent = nullptr);
    virtual ~UVEventDriver();
    void start();
    void stop();
    void set_speed_coeff(double speedCoeff);
    void exit();
    virtual double get_running_speed();
    virtual uint64_t get_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_old_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_mintimeout();

    bool addevent_unrun(tagEventInfo &&eventinfo);
    bool addevent_run(tagEventInfo &&eventinfo);
    bool removeevent(const tagEventInfo& eventinfo);

    void alive(tagUVDealEvent *dealevent);
    bool dealEvent(const UINT64 &eventid, const tagEventPayload &flightevent, bool bTrigger = false);

    bool dealEventCallback(const tagEventInfo &m_eventdata);
    bool modifyevent(const UINT64 & eventid,const tagEventInfo& eventinfo);
    bool stop_clearevent(const UINT64 & eventid);
    bool stop_event(const UINT64 & eventid);
    bool start_event(const UINT64 & eventid);
    UINT64 update_event_timeout(const UINT64 & eventid,UINT64 timeout);
    UINT64 update_event_speed(const UINT64 & eventid,double speedcoff);
    void quit();
    uv_loop_t* getEventLoop();

    void set_event_callback(event_callback newEvent_callback);
    E_RUNNING_STATUS_TYPE running_status() const;
    void setRunning_status(E_RUNNING_STATUS_TYPE newRunning_status);

    void event_pause();
    void event_resume();
    void event_start();
    void event_stop();

    void start_event_timer(tagUVDealEvent& dealevent, uint64_t timeout);

    void do_close_timer_event(tagUVDealEvent *dealevent);
    bool do_clear_timer_event(tagUVDealEvent *dealevent);

private:
    void thread_callback_Loop(void* param);

    bool triggerNextEvent(const UINT64 &eventid, const tagEventPayload &flightevent);

    void updatePauseTimeout(tagUVDealEvent& dealevent);
    void updateTimeout(tagUVDealEvent& dealevent, UINT64 new_timeout);
    void restart_event_timer(tagUVDealEvent &dealevent, UINT32 newtimeout);

    UINT64 update_event_timer(tagUVDealEvent &dealevent,double speedCoeff);

    bool clearevent(const UINT64 & eventid);

    void add_event_timer_to_stop(tagUVDealEvent* event);
    void deal_event_timer_list_to_stop();

    void add_event_timer_to_close(tagUVDealEvent* event);
    void deal_event_timer_list_to_close();

    void add_event_timer_to_start(tagUVDealEvent* event, const std::tuple<uint64_t, uint64_t>& timeout);
    void deal_event_timer_list_to_start();
private:
    stdutils::OriThread *m_pRunningThread;
    uv_loop_t* m_loop;

    QReadWriteLock m_events_mutex;
    std::unordered_map<UINT64, tagUVDealEvent> m_events;

    std::atomic<bool> m_bLoopRnning;

    event_callback m_event_callback;

    E_RUNNING_STATUS_TYPE m_running_status;

    UINT64 m_heart_ms;

    QReadWriteLock m_start_timer_queue_mutex;
    std::unordered_map<tagUVDealEvent*, std::tuple<uint64_t,uint64_t>> m_start_timer_queue;

    QReadWriteLock m_stop_timer_queue_mutex;
    std::unordered_map<tagUVDealEvent*, bool> m_stop_timer_queue;

    QReadWriteLock m_close_timer_queue_mutex;
    std::unordered_map<tagUVDealEvent*, bool> m_close_timer_queue;

    Snowflake* m_pSnowflake;
};

class EventDriver;

struct GAEACTOR_UTILS_EXPORT tagDealEvent
{
    EventDriver* m_pEventDriver;
    timeval tv;
    EVENT_PTR m_ptimer_event;
    tagEventInfo m_eventdata;

    bool brestart_event;
    tagDealEvent();
    ~tagDealEvent();
};

class GAEACTOR_UTILS_EXPORT EventDriver : public QObject
{
    Q_OBJECT
public:
    EventDriver(QObject *pParent = nullptr);
    ~EventDriver();
    void start();
    void stop();
    void set_speed_coeff(double speedCoeff);
    void exit();

    virtual double get_running_speed();
    virtual uint64_t get_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_old_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_mintimeout();

    bool addevent_unrun(tagEventInfo &&eventinfo);
    bool addevent_run(tagEventInfo &&eventinfo);
    bool removeevent(const tagEventInfo& eventinfo);

    void alive(tagDealEvent *dealevent);
    bool dealEvent(const UINT64 &eventid, const tagEventPayload &flightevent, bool bTrigger = false);

    bool dealEventCallback(const tagEventInfo &m_eventdata);
    bool modifyevent(const UINT64 & eventid,const tagEventInfo& eventinfo);
    bool clearevent(const UINT64 & eventid);
    bool stop_clearevent(const UINT64 & eventid);
    bool stop_event(const UINT64 & eventid);
    bool start_event(const UINT64 & eventid);
    UINT64 update_event_timeout(const UINT64 & eventid,UINT64 timeout);
    UINT64 update_event_speed(const UINT64 & eventid,double speedcoff);

    void set_event_callback(event_callback newEvent_callback);

    void readd_event_to_loop(tagDealEvent *dealevent);

    E_RUNNING_STATUS_TYPE running_status() const;
    void setRunning_status(E_RUNNING_STATUS_TYPE newRunning_status);

    void event_pause();
    void event_resume();
    void event_start();
    void event_stop();
    void start_event_timer(tagDealEvent& dealevent, uint64_t timeout);
private:
    void thread_callback_Loop(void* param);

    bool triggerNextEvent(const UINT64 &eventid, const tagEventPayload &flightevent);


    void updatePauseTimeout(tagDealEvent& dealevent);
    void updateTimeout(tagDealEvent& dealevent, UINT64 new_timeout);

    void restart_event_timer(tagDealEvent &dealevent, UINT32 newtimeout);

    void add_event_to_loop(tagDealEvent &dealevent);
    void remove_event_from_loop(tagDealEvent &dealevent);

    UINT64 update_event_timer(tagDealEvent &dealevent,double speedCoeff);
private:
    stdutils::OriThread *m_pRunningThread;
    EVENT_BASE_PTR base;

    QReadWriteLock m_events_mutex;
    std::unordered_map<UINT64, tagDealEvent> m_events;

    std::atomic<bool> m_bLoopRnning;

    event_callback m_event_callback;


    E_RUNNING_STATUS_TYPE m_running_status;
    UINT64 m_heart_ms;


    Snowflake* m_pSnowflake;
};
};
#endif // EVENTDRIVER_H
