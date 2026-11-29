#ifndef AOS_KERNEL_GEOMETRY_H
#define AOS_KERNEL_GEOMETRY_H

#include <QVector>

namespace aos {

typedef QVector<double> PointPack;
typedef QVector<PointPack> SeqPack;
typedef QVector<SeqPack> ArrayPack;
typedef QVector<ArrayPack> CubePack;

}

#endif // AOS_KERNEL_GEOMETRY_H
