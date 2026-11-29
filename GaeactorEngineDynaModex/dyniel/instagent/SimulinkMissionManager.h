#ifndef SIMULINKMISSIONMANAGER_H
#define SIMULINKMISSIONMANAGER_H

#include <QObject>

namespace iagnt {

class SimulinkMissionManager : public QObject
{
    Q_OBJECT
public:
    explicit SimulinkMissionManager(QObject *parent = nullptr);

signals:

};


}


#endif // SIMULINKMISSIONMANAGER_H
