#include "InstagentFeatures.h"
#include "Instagent.h"

namespace iagnt {
InstagentFeatures::InstagentFeatures(Instagent* agent, QObject *parent)
    : QObject(nullptr)
    , agent_(agent)
{

}

void InstagentFeatures::step()
{
    const auto rtdt = this->agent_->runtime_delta_t();
    ___consume_energy___(rtdt);
}

double InstagentFeatures::energy_percentage() const
{
    return energy_percentage_;
}

void InstagentFeatures::set_energy_percentage(double newEnergy_percentage)
{
    energy_percentage_ = newEnergy_percentage;
}

double InstagentFeatures::health_percentage() const
{
    return health_percentage_;
}

void InstagentFeatures::set_health_percentage(double newHealth_percentage)
{
    health_percentage_ = newHealth_percentage;
}

double InstagentFeatures::energy_consumption_rate() const
{
    return energy_consumption_rate_;
}

void InstagentFeatures::set_energy_consumption_rate(double newEnergy_consumption_rate)
{
    energy_consumption_rate_ = newEnergy_consumption_rate;
}

double InstagentFeatures::energy_current() const
{
    return energy_current_;
}

void InstagentFeatures::set_energy_current(double newEnergy_current)
{
    energy_current_ = newEnergy_current;
}

double InstagentFeatures::energy_total() const
{
    return energy_total_;
}

void InstagentFeatures::set_energy_total(double newEnergy_total)
{
    energy_total_ = newEnergy_total;
}

void InstagentFeatures::___consume_energy___(const double dt)
{
    this->energy_current_ = this->energy_current_ - this->energy_consumption_rate() * dt;
    this->energy_percentage_ = this->energy_current_ / this->energy_total_;
}

double InstagentFeatures::energy_energizing_rate() const
{
    return energy_energizing_rate_;
}

void InstagentFeatures::set_energy_energizing_rate(double newEnergy_energizing_rate)
{
    energy_energizing_rate_ = newEnergy_energizing_rate;
}
}
