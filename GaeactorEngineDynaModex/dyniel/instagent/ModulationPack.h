#ifndef MODULATIONPACK_H
#define MODULATIONPACK_H

#include <QObject>

namespace ifldmd {

class ModulationPack : public QObject
{
    Q_OBJECT
public:
    explicit ModulationPack(QObject *parent = nullptr);

    int comm_code() const;
    void set_comm_code(int newComm_code);

private:

    int comm_code_ = 0;

};

}



#endif // MODULATIONPACK_H
