#ifndef DYNIELMATE_GLOBAL_H
#define DYNIELMATE_GLOBAL_H

#include <string>

namespace dynmt {

struct DynlMtInfoConsts
{
    std::string k_info = "info";
};

struct DynlMtCoreConsts
{
    std::string k_core = "core";
    std::string k_states = "states";
    std::string k_numbers = "numbers";
    std::string k_pack = "pack";
    std::string k_vars = "vars";
    std::string k_numberArrays = "numberArrays";
    std::string k_dim = "dim";
    std::string k_save = "save";
    std::string k_strings = "strings";
    std::string k_processingStepGrain = "processingStepGrain";
    std::string k_cycles = "cycles";
};

struct DynlMtStreamHubConsts
{
    std::string k_streams = "streams";
    std::string k_fxns = "fxns";
};


}

#endif // DYNIELMATE_GLOBAL_H
