#ifndef TRANSITIONMANAGERBASE_H
#define TRANSITIONMANAGERBASE_H

#include <QObject>

namespace iagnt {

class TaskPackageBase;
class MissionManagerBase;
class TransitionManagerBase : public QObject
{
    Q_OBJECT
public:
    explicit TransitionManagerBase(iagnt::TaskPackageBase* transition_course,
                                   QObject *parent);

    virtual ~TransitionManagerBase();
    int crs_index_to() const;

    bool is_transitioning() const;
    void set_is_transitioning(bool newIs_transitioning);

    void step(const double& v,
              const double& dt,
              double& lon,
              double& lat,
              double&hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& azimuth);

    void step_prev(double& lon,
              double& lat,
              double&hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& azimuth);

    bool overshoot();

    virtual bool init_transition_settings(MissionManagerBase* parent, const int to_index);

protected:

    void set_crs_index_to(int newCrs_index_to);
    iagnt::TaskPackageBase *transition_course() const;

private:

    bool is_transitioning_ = false;
    int crs_index_to_ = 0;

    iagnt::TaskPackageBase* transition_course_ = nullptr;

protected:

    iagnt::MissionManagerBase* parent_ = nullptr;
};

}


#endif // TRANSITIONMANAGERBASE_H
