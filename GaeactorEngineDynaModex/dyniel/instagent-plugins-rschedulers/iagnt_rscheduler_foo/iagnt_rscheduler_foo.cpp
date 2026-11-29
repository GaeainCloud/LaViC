#include "iagnt_rscheduler_foo.h"

iagnt_rscheduler_foo::iagnt_rscheduler_foo(QObject *parent)
    : iagnt::ResourceSchedulerBase(parent)
{
    loadConfigFromJson(this->native_plugin_name_);
}

iagnt_rscheduler_foo::~iagnt_rscheduler_foo()
{
}

iagnt::ResourceSchedulerBase *iagnt_rscheduler_foo::create_plugin(QObject *parent)
{
    iagnt_rscheduler_foo* t(new iagnt_rscheduler_foo(parent));
    return t;
}

QString iagnt_rscheduler_foo::take_resource(const QString &borrower_agentId, gaeacomm::COMM_RESOURCE_TYPE &rscType, int &err)
{
    QString result;
    // your code goes below
    //
    //

    rscType = this->rscheduler_resource_type();
    err = 0;




    // update result
    result = "";





    //
    //
    // your code goes above
    iagnt::ResourceSchedulerBase::takeResourceBase(borrower_agentId);
    return result;
}

void iagnt_rscheduler_foo::recycle_resource(const QString &borrower_agentId, int &err)
{




    // your code goes above
    iagnt::ResourceSchedulerBase::recycleResourceBase(borrower_agentId);

}

void iagnt_rscheduler_foo::initialize_resources(iagnt::Instagent *agent)
{
    if (!agent) {
        return;
    }
}

