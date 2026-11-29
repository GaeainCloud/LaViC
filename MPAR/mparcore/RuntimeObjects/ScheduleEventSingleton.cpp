#include "ScheduleEventSingleton.h"


QReadWriteLock mpar::ScheduleEventSingleton::gEventLst_mutex;
QList<mpar::ScheduleEvent*> mpar::ScheduleEventSingleton::gEventLst;
QHash<QByteArray, int> mpar::ScheduleEventSingleton::gEventLstIndices;
moodycamel::ConcurrentQueue<mpar::ScheduleEventTuple> mpar::ScheduleEventSingleton::q;

namespace mpar {

ScheduleEvent::ScheduleEvent(QObject* parent)
    : QObject(parent)
{

}


ScheduleEvent::ScheduleEvent(const EventType &event_type,
                             const BeamAngleType beam_az_angle,
                             const BeamAngleType beam_el_angle,
                             const SchdlEventTime transmite_time,
                             const SchdlEventTime dwell_time,
                             const RouteIDType route_id,
                             QObject* parent)
    : QObject(parent)
    , EventType_(event_type)
    , BeamAzAngle_(beam_az_angle)
    , BeamElAngle_(beam_el_angle)
    , TransmiteTime_(transmite_time)
    , DwellTime_(dwell_time)
    , RouteID_(route_id)
{

}

ScheduleEventSingleton &ScheduleEventSingleton::instance()
{
    static ScheduleEventSingleton instance;
    return instance;
}

QList<ScheduleEvent *> ScheduleEventSingleton::getScheduleEvents()
{
    QReadLocker locker(&gEventLst_mutex);
    return gEventLst;
}

void ScheduleEventSingleton::enqueueRadarEvent(BeamAngleType az,
                                               BeamAngleType el,
                                               BeamRequestOptions option)
{
    q.enqueue(std::make_tuple(az, el, option));
}

bool ScheduleEventSingleton::tryDequeueRadarEvent(ScheduleEventTuple &item)
{
    return q.try_dequeue(item);
}

void ScheduleEventSingleton::enqueueRadarEvents()
{
    static mpar::BeamRequestOptionHelper2 optionName2Enum;

    QReadLocker locker(&gEventLst_mutex);
    for(auto event : gEventLst) {
        enqueueRadarEvent(event->BeamAzAngle_,
                          event->BeamElAngle_,
                          optionName2Enum[event->EventType_]);
    }
}

void ScheduleEventSingleton::appendScheduleEvent(const std::string &event_type,
                                                 const BeamAngleType beam_az_angle,
                                                 const BeamAngleType beam_el_angle,
                                                 const SchdlEventTime transmite_time,
                                                 const SchdlEventTime dwell_time,
                                                 const RouteIDType route_id,
                                                 QObject* parent)
{
//    auto temp = QByteArray::number(beam_az_angle)
//                    .append(QByteArray::number(beam_el_angle))
//                    .append(QByteArray::fromStdString(event_type));
//    if (this->gEventLstIndices.contains(temp)) {
//        return;
//    }
//    if (!gEventLst.isEmpty()) {
//        auto last = gEventLst.last();
//        if (fabs(last->BeamAzAngle_ - beam_az_angle) < 1E-20
//            &&
//            fabs(last->BeamElAngle_ - beam_el_angle) < 1E-20
//            &&
//            last->EventType_ == event_type) {
//            // the last event is exactly the same, skip event addition
//        }
//    }
    auto se = new ScheduleEvent(event_type,
                                beam_az_angle,
                                beam_el_angle,
                                transmite_time,
                                dwell_time,
                                route_id,
                                parent);
    {
        QWriteLocker locker(&gEventLst_mutex);
        gEventLst.append(se);
//        auto size = gEventLst.size();
//        this->gEventLstIndices.insert(temp, size - 1);
    }
}

void ScheduleEventSingleton::purgeScheduleEvents()
{
    QWriteLocker locker(&gEventLst_mutex);
    qDeleteAll(this->gEventLst);
    this->gEventLst.clear();
    this->gEventLstIndices.clear();
}


}


