#ifndef GAEACTOR_HUB_EVENTDRIVER_H
#define GAEACTOR_HUB_EVENTDRIVER_H
#include "eventdriver.h"

#define E_EVENT_TYPE_ID_STEP (1)
#define E_EVENT_TYPE_ID_COMMSNR (2)
#define E_EVENT_TYPE_ID_SIMPARAMS (3)
#define E_EVENT_TYPE_ID_ACTION (4)
#define E_EVENT_TYPE_ID_RUNTIME (5)
#define E_EVENT_TYPE_ID_DELAY_SET_SPEED (6)
#define E_EVENT_TYPE_ID_DELAY_SET_ACTION (7)
#define E_EVENT_TYPE_ID_INSTAGENT_ACTION (8)
#define E_EVENT_TYPE_ID_INSTAGENT_CRITERION (9)
#define E_EVENT_TYPE_ID_OODA_UPDATE (10)
#define E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS (11)
#define E_EVENT_TYPE_ID_ECAL_PUBLISH_COMMSTACKFRAME (12)
#define E_EVENT_TYPE_ID_REFRESHEDGE (13)
#define E_EVENT_TYPE_ID_SYNCBINARYDATA (14)



namespace eventutils
{
class GaeactorHubUVEventDriver : public UVEventDriver
{
    Q_OBJECT
public:
    GaeactorHubUVEventDriver(QObject *pParent = nullptr);
    ~GaeactorHubUVEventDriver();

    virtual double get_running_speed();
    virtual uint64_t get_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_old_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_mintimeout();
};

class GaeactorHubEventDriver : public EventDriver
{
    Q_OBJECT
public:
    GaeactorHubEventDriver(QObject *pParent = nullptr);
    ~GaeactorHubEventDriver();

    virtual double get_running_speed();
    virtual uint64_t get_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_old_heartbeat_one_second_sim_step_second();
    virtual uint64_t get_mintimeout();
};
};
#endif // EVENTDRIVER_H
