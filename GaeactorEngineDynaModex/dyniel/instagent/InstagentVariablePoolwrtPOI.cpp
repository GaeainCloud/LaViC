#include "InstagentVariablePoolwrtPOI.h"
#include "InstagentVariable.h"
#include "InstagentVariables.h"
#include "PointOfInterest.h"
#include "VariableDecoratorBase.h"

iagnt::InstagentVariablePoolwrtPOI::InstagentVariablePoolwrtPOI(Instagent *agent,
                                                                PointOfInterest* poi,
                                                                InstagentVariableDefs *vardefs,
                                                                QObject *parent)
    : iagnt::InstagentVariablePool(vardefs, parent)
    , agent_(agent)
    , poi_(poi)
{

}

bool iagnt::InstagentVariablePoolwrtPOI::has_var(const QString &var)
{
    auto b = InstagentVariablePool::has_var(var);
    return b;
}

bool iagnt::InstagentVariablePoolwrtPOI::insert_var(InstagentVariable *var)
{
    auto b = InstagentVariablePool::insert_var(var);
    return b;
}

void iagnt::InstagentVariablePoolwrtPOI::init_decorator(const QString &var_name)
{
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if (pInstagentVariable && pInstagentVariable->require_decorator()) {
        pInstagentVariable->init_decorator(this->agent_, poi_->poiKey());
    }
}

void iagnt::InstagentVariablePoolwrtPOI::reset_var(InstagentOneVariableDef *vardef)
{
    InstagentVariablePool::reset_var(vardef);
}
