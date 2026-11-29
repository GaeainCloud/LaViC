#ifndef INSTAGENTFEATURES_H
#define INSTAGENTFEATURES_H

#include <QObject>

namespace iagnt {
class Instagent;
class InstagentFeatures : public QObject
{
    Q_OBJECT
public:
    explicit InstagentFeatures(Instagent* agent, QObject *parent);

    void step();

    double energy_percentage() const;
    void set_energy_percentage(double newEnergy_percentage);

    double health_percentage() const;
    void set_health_percentage(double newHealth_percentage);

    double energy_consumption_rate() const;
    void set_energy_consumption_rate(double newEnergy_consumption_rate);

    double energy_current() const;
    void set_energy_current(double newEnergy_current);

    double energy_total() const;
    void set_energy_total(double newEnergy_total);

    double energy_energizing_rate() const;
    void set_energy_energizing_rate(double newEnergy_energizing_rate);

private:

    void ___consume_energy___(const double dt);

private:

    /**
     * @brief agent_
     * parent agent
     */
    Instagent* agent_ = nullptr;

    /**
     * @brief energy_energizing_rate_
     * energy energizing rate will be initialized when instantiate the Instagent
     * this value holds the energy refuel/recharge augmentation rate
     */
    double energy_energizing_rate_ = 0;

    /**
     * @brief energy_consumption_rate_
     * energy consumption rate will be initialized when instantiate the Instagent
     * this value holds the energy consumption rate
     */
    double energy_consumption_rate_ = 0;  // use (J/s = W) Watts as the unit

    /**
     * @brief energy_current_
     * energy current equals the energy total initially, and then the use the energy
     * consumption rate to decrease the energy current value after each step
     */
    double energy_current_ = 0; // use (J) Joule as the unit

    /**
     * @brief energy_total_
     * energy total will be initialized when instantiate the Instagent
     */
    double energy_total_ = 100; // use (J) Joule as the unit

    /**
     * @brief energy_percentage_
     * simulate the agent energy cost, the energy will fall during the agent stepping states
     */
    double energy_percentage_ = 100;

    /**
     * @brief health_percentage_
     * simulate the agent health status, the health will change when physical influence take
     * effect, the health will be 0 if the agent crash
     */
    double health_percentage_ = 100;

};
}

#endif // INSTAGENTFEATURES_H
