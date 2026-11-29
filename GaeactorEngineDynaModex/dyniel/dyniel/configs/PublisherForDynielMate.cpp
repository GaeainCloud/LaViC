#include "PublisherForDynielMate.h"
#include "configs/DynielConfigs.h"

#include <iostream>

//#include "iceoryx_posh/popo/untyped_publisher.hpp"
//#include "iceoryx_posh/runtime/posh_runtime.hpp"

dyn::PublisherForDynielMate::PublisherForDynielMate(dyn::DynielConfigs* dyncfg, QObject *parent)
    : QObject{parent}
    , dyncfg_(dyncfg)
{

}

void dyn::PublisherForDynielMate::init()
{
//    if (dyncfg_ == nullptr) {
//        std::cout << "Dyniel Configurs is null when initialize publisher for dyniel mate" << std::endl;
//        return;
//    }
//    if (dyncfg_->voucher().size() >= iox::MAX_RUNTIME_NAME_LENGTH) {
//        std::cout << "Dyniel Configurs voucher size is greater than the max app name size." << std::endl;
//        return;
//    }
//    // prepare dyniel publisher settings
//    iox::RuntimeName_t appname;
//    appname.unsafe_assign(dyncfg_->voucher().toStdString());
//    iox::runtime::PoshRuntime::initRuntime(appname);
//    iox::popo::UntypedPublisher publisher({"Test", "SubTest", "Note"});

}

void dyn::PublisherForDynielMate::publish()
{
    if (dyncfg_ == nullptr) {
        return;
    }
    // publish data to dyniel mate
}
