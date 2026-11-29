#include "ModulationPack.h"

namespace ifldmd {

ModulationPack::ModulationPack(QObject *parent)
    : QObject(nullptr)
{

}

int ModulationPack::comm_code() const
{
    return comm_code_;
}

void ModulationPack::set_comm_code(int new_comm_code)
{
    comm_code_ = new_comm_code;
}





}
