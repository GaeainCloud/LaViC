#ifndef DYNIELSTATEPOOL_H
#define DYNIELSTATEPOOL_H

#include "DynielConfigs.h"

namespace dyncfgs {
class DynCfgState;
}

namespace dyndtpl {
class DynielStatePool
{
public:
    static DynielStatePool& instance();

private:

    DynielStatePool()= default;
    ~DynielStatePool()= default;
    DynielStatePool(const DynielStatePool&)= delete;
    DynielStatePool& operator=(const DynielStatePool&)= delete;

private:

    QHash<QString, dyncfgs::OneState*> states_;

};

}



#endif // DYNIELSTATEPOOL_H
