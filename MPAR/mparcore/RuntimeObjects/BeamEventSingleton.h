#ifndef BEAMEVENTSINGLETON_H
#define BEAMEVENTSINGLETON_H

#include <QObject>
#include <QString>
#include "mpar_export_globals.h"
#include <iostream>
#include "MPARGlobals.h"
#include <QHash>

namespace mpar {

class MPAR_EXPORT BeamEventBase : public QObject {

    Q_OBJECT
public:

    EventType     EventType_;
    BeamIDType    BeamID_;
    RouteIDType   RouteID_;
    BeamAngleType BeamAzAngle_;
    BeamAngleType BeamElAngle_;
    ProdFrameType ProdFrame_;

    explicit BeamEventBase(QObject* parent);

    explicit BeamEventBase(EventType event_type,
                           BeamIDType beam_id,
                           RouteIDType  route_id,
                           BeamAngleType beam_az_angle,
                           BeamAngleType  beam_el_angle,
                           ProdFrameType prod_frame,
                           QObject* parent);

};


class MPARParam;
class MPAR_EXPORT BeamEventSingleton
{
public:

    static BeamEventSingleton& instance();

    void initBeamRequests(MPARParam* mparparam, ProdFrameType frameId, QObject* beamEventParent);

    QList<BeamEventBase*>& getBeamEventStorageRef(BeamRequestOptions beamEventOption);

    void appendBeamEvent(const EventType event_type,
                         const BeamIDType beam_id,
                         const RouteIDType  route_id,
                         const BeamAngleType beam_az_angle,
                         const BeamAngleType  beam_el_angle,
                         const ProdFrameType prod_frame,
                         QObject* parent);

    void removeBeamEvent(BeamRequestOptions beamEventOption,
                         int indexToRemove);

    void BeamRequestGen(const EventType event_type,
                        const BeamIDType beam_id,
                        const RouteIDType  route_id,
                        const BeamAngleType beam_az_angle,
                        const BeamAngleType  beam_el_angle,
                        const ProdFrameType prod_frame,
                        QObject* parent);

    void purgeBeamEvents(BeamRequestOptions beamEventOption);

    /**
     * @brief purgeBeamEvents
     * 删掉开头的size个event
     * @param beamEventOption
     * @param size
     */
    void purgeBeamEvents(BeamRequestOptions beamEventOption, int size);

    /**
     * @brief circleShiftBeamEvents
     * 提取列表开头的size个list对象，然后放到list尾部
     * @param beamEventOption 
     * @param size 
     */
    void circleShiftBeamEvents(BeamRequestOptions beamEventOption, int size);

    const QHash<BeamRequestOptions, int>& updateAndGetBeamEventNums(int ASBeamNum,int MaxEventNum);

private:
    BeamEventSingleton() = default;
    ~BeamEventSingleton() = default;
    BeamEventSingleton(const BeamEventSingleton&) = delete;
    BeamEventSingleton& operator=(const BeamEventSingleton&) = delete;

private:

    static BeamRequestOptionHelper2 BeamRequestOptionName2Enum_;
    static QHash<BeamRequestOptions, QList<BeamEventBase*>> beamEventCaches_;
//    static QHash<BeamRequestOptions, QList<BeamEventBase*>> beamEventCachesRecycle_;
    static QHash<BeamRequestOptions, int> beamEventNums_;

};

}



#endif // BEAMEVENTSINGLETON_H
