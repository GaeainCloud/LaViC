#ifndef SCHEDULEEVENTSINGLETON_H
#define SCHEDULEEVENTSINGLETON_H

#include <QObject>
#include <QString>
#include <QReadWriteLock>
#include "mpar_export_globals.h"
#include <iostream>
#include "MPARGlobals.h"
#include "concurrentqueue.h"

namespace mpar {

class MPAR_EXPORT ScheduleEvent : public QObject
{
    Q_OBJECT
public:
    EventType       EventType_;
    BeamAngleType   BeamAzAngle_;
    BeamAngleType   BeamElAngle_;
    SchdlEventTime  TransmiteTime_;
    SchdlEventTime  DwellTime_;
    RouteIDType     RouteID_;

    explicit ScheduleEvent(QObject* parent);

    explicit ScheduleEvent(const EventType&    event_type,
                           const BeamAngleType   beam_az_angle,
                           const BeamAngleType   beam_el_angle,
                           const SchdlEventTime  transmite_time,
                           const SchdlEventTime  dwell_time,
                           const RouteIDType     route_id,
                           QObject* parent);
};


class MPAR_EXPORT ScheduleEventSingleton
{
public:

    static ScheduleEventSingleton& instance();

    QList<ScheduleEvent *> getScheduleEvents();

    void enqueueRadarEvent(BeamAngleType az,
                            BeamAngleType el,
                            BeamRequestOptions option);

    bool tryDequeueRadarEvent(ScheduleEventTuple& item);


    void enqueueRadarEvents();

    void appendScheduleEvent(const std::string &event_type,
                             const BeamAngleType beam_az_angle,
                             const BeamAngleType beam_el_angle,
                             const SchdlEventTime transmite_time,
                             const SchdlEventTime dwell_time,
                             const RouteIDType route_id,
                             QObject* parent);

    void purgeScheduleEvents();

private:
    ScheduleEventSingleton() = default;
    ~ScheduleEventSingleton() = default;
    ScheduleEventSingleton(const ScheduleEventSingleton&) = delete;
    ScheduleEventSingleton& operator=(const ScheduleEventSingleton&) = delete;

private:
    static QReadWriteLock gEventLst_mutex;

    static QList<ScheduleEvent*> gEventLst;

    static QHash<QByteArray, int> gEventLstIndices;

    static moodycamel::ConcurrentQueue<ScheduleEventTuple> q;

};


}



#endif // SCHEDULEEVENTSINGLETON_H
