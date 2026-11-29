#ifndef BEAMARRANGEDATA_H
#define BEAMARRANGEDATA_H

#include <QObject>
#include <QHash>
#include "MPARGlobals.h"
#include "mpar_export_globals.h"

namespace mpar {

class MPARParam;

class MPAR_EXPORT BeamUnit : public QObject
{
    Q_OBJECT
public:
    explicit BeamUnit(QObject *parent);

    BeamIDType BeamID_ = 0;
    BeamAngleType alpha_ = 0.0;
    BeamAngleType beta_ = 0.0;
    BeamAngleType BeamAzAngle_ = 0.0;
    BeamAngleType BeamElAngle_ = 0.0;
    RadarAngleType RadarAz_ = 0.0;
    RadarAngleType RadarEl_ = 0.0;

};

class MPAR_EXPORT BeamArrangeData : public QObject
{
    Q_OBJECT
public:
    explicit BeamArrangeData(QObject *parent);

    void BeamArrange(MPARParam* mparparam);

    BeamUnit* getBeamUnitOrNull(BeamIDType BeamID);

    int getBeamArrangeNum();

    QList<BeamIDType> getBeamIdsOrdered() const;

private:

    void reorderBeamUnits();

    void addBeamUnit(BeamIDType BeamID,
                     BeamAngleType alpha,
                     BeamAngleType beta,
                     BeamAngleType BeamAzAngle,
                     BeamAngleType BeamElAngle,
                     RadarAngleType RadarAz,
                     RadarAngleType RadarEl);



    void purgeBeamUnits();

private:

    QList<BeamIDType> beamIdsOrdered_;

    /**
     * @brief beam_arrange_hash_
     * 波束数据索引数据包
     * BeamID -> BeamUnit
     */
    QHash<uint32_t, BeamUnit*> beam_arrange_hash_;

};


}


#endif // BEAMARRANGEDATA_H
