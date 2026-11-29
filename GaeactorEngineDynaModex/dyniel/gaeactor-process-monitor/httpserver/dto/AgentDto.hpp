#ifndef AGENTDTO_H_
#define AGENTDTO_H_
#include <functional>
#include <QJsonObject>
#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/Types.hpp"

#include OATPP_CODEGEN_BEGIN(DTO)


////////////////////////////////////////////////////////////////////////////////
class System_evaluate_evalIdxSysSchema_Dto : public oatpp::DTO {

    DTO_INIT(System_evaluate_evalIdxSysSchema_Dto, DTO)
};

class System_evaluate_node_Dto : public oatpp::DTO {

    DTO_INIT(System_evaluate_node_Dto, DTO)
    DTO_FIELD(String, evalIdxSysSig);
    DTO_FIELD(String, evalIdxSysKeyword);
    DTO_FIELD(String, evalIdxSysName);
    DTO_FIELD(String, evalIdxSysNameI18n);
    DTO_FIELD(String, evalIdxSysType);
    DTO_FIELD(Vector<String>, evalIdxSysDefault);
    DTO_FIELD(String, evalIdxSysUnit);
    DTO_FIELD(Object<System_evaluate_evalIdxSysSchema_Dto>, evalIdxSysSchema);
    DTO_FIELD(Vector<String>, evalIdxSysScript);
    DTO_FIELD(Int32, evalIdxSysAccess);
    DTO_FIELD(String, evalIdxSysParentPath);
    DTO_FIELD(String, parentEvalSysSig);
    DTO_FIELD(Int32, evalIdxSysBranchType);
    DTO_FIELD(String, consensusParamSig);
};

class System_evaluate_edge_Dto : public oatpp::DTO {

    DTO_INIT(System_evaluate_edge_Dto, DTO)
    DTO_FIELD(String, edgeSig);
    DTO_FIELD(String, evalIdxSysSigFrom);
    DTO_FIELD(String, evalIdxSysSigTo);
    DTO_FIELD(Float64, edgeWeight);
};

class System_evaluate_consensus_param_Dto : public oatpp::DTO {

    DTO_INIT(System_evaluate_consensus_param_Dto, DTO)
    DTO_FIELD(String, consensusParamSig);
    DTO_FIELD(String, consensusParamKeyword);
    DTO_FIELD(String, consensusParamName);
    DTO_FIELD(String, consensusParamNameI18n);
    DTO_FIELD(String, consensusParamType);
    DTO_FIELD(Vector<String>, consensusParamDefault);
    DTO_FIELD(String, consensusParamUnit);
};

class System_evaluate_plan_Dto : public oatpp::DTO {

    DTO_INIT(System_evaluate_plan_Dto, DTO)
    DTO_FIELD(String, evalSysPlanSig);
    DTO_FIELD(String, evalSysPlanKeyword);
    DTO_FIELD(String, evalSysPlanName);
    DTO_FIELD(String, evalSysPlanNameI18n);
    DTO_FIELD(Vector<Object<System_evaluate_consensus_param_Dto>>, consensusParams);
    DTO_FIELD(Vector<Object<System_evaluate_node_Dto>>, evaluateNodes);
    DTO_FIELD(Vector<Object<System_evaluate_edge_Dto>>, evaluateEdges);
};

class System_evaluate_consensus_param_result_Dto : public oatpp::DTO {

    DTO_INIT(System_evaluate_consensus_param_result_Dto, DTO)
    DTO_FIELD(String, consensusParamSig);
    DTO_FIELD(String, consensusParamKeyword);
    DTO_FIELD(String, consensusParamName);
    DTO_FIELD(String, consensusParamNameI18n);
    DTO_FIELD(String, consensusParamType);
    DTO_FIELD(Vector<String>, consensusParamResultContent);
    DTO_FIELD(String, consensusParamUnit);
    DTO_FIELD(String, resultTimestamp);
};

class System_evaluate_result_Dto : public oatpp::DTO {

    DTO_INIT(System_evaluate_result_Dto, DTO)
    DTO_FIELD(String, timestamp);
    DTO_FIELD(Vector<Object<System_evaluate_consensus_param_result_Dto>>, consensusParams);
};

///////////////////////////////////////////////////////////////////////////////////////////////////

#include OATPP_CODEGEN_END(DTO)

enum E_DATA_TYPE
{
    E_DATA_TYPE_SYSTEM_EVALUATE_PLAN
};
typedef std::function<bool (E_DATA_TYPE, const QJsonObject &)> http_receive_callback;


#endif /* AGENTDTO_H_ */
