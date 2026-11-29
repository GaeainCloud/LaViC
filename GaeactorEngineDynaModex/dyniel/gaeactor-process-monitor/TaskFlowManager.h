#pragma once

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>
#include "httpserver/dto/AgentDto.hpp"
#include <taskflow/taskflow.hpp>
#include "httpserver.h"
#include "eventdriver.h"
#include "TaskThreadPool.h"
//#include "head_define.h"
#include <QJsonArray>

#include "InstagentVariableGlobals.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpace.h"
#endif
#include "AosKernelCommon.h"
#include "src/OriginalDateTime.h"
#include "script/AgentHandle.h"
#include "script/ScriptHelper.h"
namespace oatpp {
namespace parser {
namespace json {
namespace mapping {

class ObjectMapper;
}
}
}
}

namespace stdutils
{
class OriThread;
}

namespace iagnt
{
class InstagentScriptBase;
class InstagentAxnScript;
class InstagentOODAScript;
class StateEvaluatorSpaceManager;
class ExprtkScriptFunctionPool;
class StateEvaluatorSpace;
};


namespace geactorprocessmonitor {


enum E_EVENT_PROCESS_TYPE
{
    E_EVENT_PROCESS_TYPE_HTTP_INPUT,
};

#define E_EVENT_TYPE_ID_TRIGGER_TASKFLOW_RUN (3)
#define E_EVENT_TYPE_ID_TRIGGER_TASKFLOW_RUN_RESULT (4)

struct tagEventHttpInputItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    E_DATA_TYPE eDataType;
    std::string inputjsonstr;
};



struct tagConsensusParam
{
    std::string consensusParamSig;
    std::string consensusParamKeyword;
    std::string consensusParamName;
    std::string consensusParamNameI18n;

    std::string consensusParamType;
    std::vector<std::string> consensusParamDefault;
    std::string consensusParamUnit;

    UINT64 resultTimestamp;
    std::vector<std::string> consensusParamResultContent;

    iagnt::AgentVardefType m_varType;


    VariablesSpace::StateSpace *m_pSpace;
    void printf()
    {
        std::stringstream ss;
        ss<<"-----------------------------------------------------------------------------\n";
        ss<<"consensusParamSig "<<consensusParamSig<<"\n"
                  <<"consensusParamKeyword "<<consensusParamKeyword<<"\n"
                  <<"consensusParamName "<<consensusParamName<<"\n"
                  <<"consensusParamNameI18n "<<consensusParamNameI18n<<"\n"
                  <<"consensusParamType "<<consensusParamType<<"\n"
                  <<"consensusParamUnit "<<consensusParamUnit<<"\n";
        ss<<"consensusParamDefault ";
        for(auto item:consensusParamDefault)
        {
            ss<<item<<" ";
        }
        ss<<"\n";

        if(m_pSpace)
        {
            std::ostringstream ss;
            ss << m_pSpace->to_string();
            ss << "\n";
            std::cout << ss.str() << std::endl;
        }

        ss<<"\n-----------------------------------------------------------------------------\n";
        std::cout<<ss.str();
    }
    void update_timestamp()
    {
        resultTimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    }

    QJsonObject to_json()
    {
        QJsonObject obj;
        obj.insert("consensusParamSig", QString::fromStdString(consensusParamSig));
        obj.insert("consensusParamKeyword", QString::fromStdString(consensusParamKeyword));
        obj.insert("consensusParamName", QString::fromStdString(consensusParamName));
        obj.insert("consensusParamNameI18n", QString::fromStdString(consensusParamNameI18n));
        obj.insert("consensusParamType", QString::fromStdString(consensusParamType));
        obj.insert("consensusParamUnit", QString::fromStdString(consensusParamUnit));
        obj.insert("resultTimestamp", QString::number(resultTimestamp));

//        QJsonArray consensusParamDefaultar;
//        for(int i = 0; i < consensusParamDefault.size(); i++)
//        {
//            consensusParamDefaultar.append(QString::fromStdString(consensusParamDefault.at(i)));
//        }
//        obj.insert("consensusParamDefault", consensusParamDefaultar);

        QJsonArray consensusParamResultContentar;
        if(m_pSpace)
        {

#define PARSE_OBJ_TO_STRING(DATATYPE_MAP_TYPE,DATATYPE)\
	case DATATYPE_MAP_TYPE:\
	{\
        auto ptr = m_pSpace->get_variable_##DATATYPE##_ex();\
        if(ptr)\
        {\
            auto str = VariablesSpace::AgentHandle::parse_object_to_string(*ptr);\
            consensusParamResultContentar.append(QString::fromStdString(str));\
        }\
	}break;

#define PARSE_OBJ_TO_STRINGEX(DATATYPE_MAP_TYPE,DATATYPE)\
	case DATATYPE_MAP_TYPE:\
	{\
        auto ptr = m_pSpace->get_variable_##DATATYPE##_ex();\
        if(ptr)\
        {\
            auto str = VariablesSpace::AgentHandle::parse_object_to_string(*ptr);\
            consensusParamResultContentar = aos::AosKernelCommon::string_to_json_array(QString::fromStdString(str)); \
        }\
	}break;

            switch (m_varType)
            {
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_BOOL, DATATYPE_BOOL);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_CHAR, DATATYPE_CHAR);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_INTEGER_8, DATATYPE_INTEGER_8);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_INTEGER_16, DATATYPE_INTEGER_16);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_INTEGER_32, DATATYPE_INTEGER_32);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_UINTEGER_8, DATATYPE_UINTEGER_8);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_UINTEGER_16, DATATYPE_UINTEGER_16);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_UINTEGER_32, DATATYPE_UINTEGER_32);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_INTEGER, DATATYPE_INTEGER);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_ID, DATATYPE_ID);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_NUMBER, DATATYPE_NUMERICAL);
            PARSE_OBJ_TO_STRING(iagnt::AGENT_VARDEF_STRING, DATATYPE_STRING);

            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_POSITION, DATATYPE_POSITION);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_LOCATION, DATATYPE_LOCATION);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_ATTITUDE, DATATYPE_ATTITUDE);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_WAYPOINT, DATATYPE_WAYPOINT);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_BOOLS, DATATYPE_BOOLS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_CHARS, DATATYPE_CHARS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_BYTES, DATATYPE_BYTES);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_NUMERICALS, DATATYPE_NUMERICALS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_INTEGERS, DATATYPE_INTEGERS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_IDS, DATATYPE_IDS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_STRINGS, DATATYPE_STRINGS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_POSITIONS, DATATYPE_POSITIONS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_LOCATIONS, DATATYPE_LOCATIONS);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_ATTITUDES, DATATYPE_ATTITUDES);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_WAYPOINTS, DATATYPE_WAYPOINTS);

            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2b, DATATYPE_MAP_S2b);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2C, DATATYPE_MAP_S2C);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2S, DATATYPE_MAP_S2S);

            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2I8, DATATYPE_MAP_S2I8);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2I16, DATATYPE_MAP_S2I16);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2I32, DATATYPE_MAP_S2I32);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2I64, DATATYPE_MAP_S2I64);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2U8, DATATYPE_MAP_S2U8);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2U16, DATATYPE_MAP_S2U16);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2U32, DATATYPE_MAP_S2U32);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2ID, DATATYPE_MAP_S2ID);

            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2N, DATATYPE_MAP_S2N);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2P, DATATYPE_MAP_S2P);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2L, DATATYPE_MAP_S2L);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2A, DATATYPE_MAP_S2A);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_S2W, DATATYPE_MAP_S2W);

            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2b, DATATYPE_MAP_I2b);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2C, DATATYPE_MAP_I2C);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2S, DATATYPE_MAP_I2S);

            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2I8, DATATYPE_MAP_I2I8);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2I16, DATATYPE_MAP_I2I16);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2I32, DATATYPE_MAP_I2I32);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2I64, DATATYPE_MAP_I2I64);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2U8, DATATYPE_MAP_I2U8);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2U16, DATATYPE_MAP_I2U16);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2U32, DATATYPE_MAP_I2U32);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2ID, DATATYPE_MAP_I2ID);


            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2N, DATATYPE_MAP_I2N);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2P, DATATYPE_MAP_I2P);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2L, DATATYPE_MAP_I2L);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2A, DATATYPE_MAP_I2A);
            PARSE_OBJ_TO_STRINGEX(iagnt::AGENT_VARDEF_MAP_I2W, DATATYPE_MAP_I2W);

            }
        }
        obj.insert("consensusParamResultContent", consensusParamResultContentar);
        return obj;
    }

    void printf_val()
    {
        std::stringstream ss;

        ss<<consensusParamNameI18n<<" ";
        if (m_pSpace)
        {
            ss << m_pSpace->to_string() << " ";
        }
        ss<<"\n";
        std::cout<<ss.str();
    }
};

struct tagEvaluateNode
{
    std::string evalIdxSysSig;
    std::string evalIdxSysKeyword;
    std::string evalIdxSysName;
    std::string evalIdxSysNameI18n;
    std::string evalIdxSysType;
    std::vector<std::string> evalIdxSysDefault;
    std::string evalIdxSysUnit;
    QJsonObject evalIdxSysSchema;
    std::vector<std::string> evalIdxSysScript;
    INT32 evalIdxSysAccess;
    std::string evalIdxSysParentPath;
    std::string parentEvalSysSig;
    INT32 evalIdxSysBranchType;
    std::string consensusParamSig;

    tagConsensusParam *m_ptagConsensusParam;

    std::shared_ptr<VariablesSpace::tagChaiInstance> m_ptagChaiInstance;

    std::list<tagEvaluateNode *> m_prevNodes;
    std::list<tagEvaluateNode *> m_nextNodes;

    tf::Task taskInstance;
    void printf()
    {
        std::stringstream ss;
        ss<<"-----------------------------------------------------------------------------\n";
//        ss<<"evalIdxSysSig "<<evalIdxSysSig<<"\n"
//                  <<"evalIdxSysKeyword "<<evalIdxSysKeyword<<"\n"
//                  <<"evalIdxSysName "<<evalIdxSysName<<"\n"
//                  <<"evalIdxSysNameI18n "<<evalIdxSysNameI18n<<"\n"
//                  <<"evalIdxSysType "<<evalIdxSysType<<"\n"
//                  <<"evalIdxSysUnit "<<evalIdxSysUnit<<"\n";
//        ss<<"evalIdxSysDefault ";
//        for(auto item:evalIdxSysDefault)
//        {
//            ss<<item<<" ";
//        }
//        ss<<"\n";

//        ss<<"evalIdxSysScript ";
//        for(auto item:evalIdxSysScript)
//        {
//            ss<<item<<" ";
//        }
//        ss<<"\n";
//        ss<<"evalIdxSysAccess "<<evalIdxSysAccess<<"\n"
//                  <<"evalIdxSysParentPath "<<evalIdxSysParentPath<<"\n"
//                  <<"parentEvalSysSig "<<parentEvalSysSig<<"\n"
//                  <<"evalIdxSysBranchType "<<evalIdxSysBranchType<<"\n"
//                  <<"consensusParamSig "<<consensusParamSig<<"\n";

        auto _prevNodes_itor = m_prevNodes.begin();
        while(_prevNodes_itor != m_prevNodes.end())
        {
            ss<<" prev "<<(*_prevNodes_itor)->evalIdxSysNameI18n<<" \n";
            _prevNodes_itor++;
        }

        ss<<"                            [cur "<<this->evalIdxSysNameI18n<<"] \n";

        auto _nextNodes_itor = m_nextNodes.begin();
        while(_nextNodes_itor != m_nextNodes.end())
        {
            ss<<"                                                         next "<<(*_nextNodes_itor)->evalIdxSysNameI18n<<" \n";
            _nextNodes_itor++;
        }

        ss<<"\n-----------------------------------------------------------------------------\n";
        std::cout<<ss.str();
    }
};

struct tagEvaluateEdge
{
    std::string edgeSig;
    std::string evalIdxSysSigFrom;
    std::string evalIdxSysSigTo;
    double edgeWeight;
    tagEvaluateNode *m_pevalIdxSysSigFrom;
    tagEvaluateNode *m_pevalIdxSysSigTo;

    void printf()
    {
        std::stringstream ss;
        ss<<"-----------------------------------------------------------------------------\n";
        ss<<"edgeSig "<<edgeSig<<"\n"
                  <<"evalIdxSysSigFrom "<<evalIdxSysSigFrom<<"\n"
                  <<"evalIdxSysSigTo "<<evalIdxSysSigTo<<"\n"
                  <<"edgeWeight "<<edgeWeight<<"\n";
        ss<<"-----------------------------------------------------------------------------\n";
        std::cout<<ss.str();
    }
};


struct tagSystemEvaluatePlan
{
    std::string evalSysPlanSig;
    std::string evalSysPlanKeyword;
    std::string evalSysPlanName;
    std::string evalSysPlanNameI18n;
    std::unordered_map<std::string, tagConsensusParam> consensusParams;
    std::unordered_map<std::string, tagEvaluateNode> evaluateNodes;
    std::unordered_map<std::string, tagEvaluateEdge> evaluateEdges;

    std::shared_ptr<VariablesSpace::AgentHandleProcessor> m_pAgentHandleProcessor;

    tagSystemEvaluatePlan()
    {
        m_pAgentHandleProcessor = std::make_shared<VariablesSpace::AgentHandleProcessor>();
    }
    void clear()
    {
        m_pAgentHandleProcessor->get_pAgentScript()->clearChaiScripts(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_EVALUATE);
        m_pAgentHandleProcessor->get_pAgentHandle()->clearVariables();
        consensusParams.clear();
        evaluateNodes.clear();
        evaluateEdges.clear();
    }
    void printf()
    {
        std::cout<<"evalSysPlanSig "<<evalSysPlanSig<<"\n"
                  <<"evalSysPlanKeyword "<<evalSysPlanKeyword<<"\n"
                  <<"evalSysPlanName "<<evalSysPlanName<<"\n"
                  <<"evalSysPlanNameI18n "<<evalSysPlanNameI18n<<"\n";
//        auto consensusParams_itor = consensusParams.begin();
//        while(consensusParams_itor != consensusParams.end())
//        {
//            consensusParams_itor->second.printf();
//            consensusParams_itor++;
//        }

        auto evaluateNodes_itor = evaluateNodes.begin();
        while(evaluateNodes_itor != evaluateNodes.end())
        {
            evaluateNodes_itor->second.printf();
            evaluateNodes_itor++;
        }


//        auto evaluateEdges_itor = evaluateEdges.begin();
//        while(evaluateEdges_itor != evaluateEdges.end())
//        {
//            evaluateEdges_itor->second.printf();
//            evaluateEdges_itor++;
//        }

    }

    void printf_consensusParams_val()
    {
        auto consensusParams_itor = consensusParams.begin();
        while(consensusParams_itor != consensusParams.end())
        {
            consensusParams_itor->second.printf_val();
            consensusParams_itor++;
        }
    }

    QJsonObject getConsensusParamsJsobj()
    {
        QJsonObject consensusParamsobj;
        QJsonArray consensusParamsobjary;
        auto consensusParams_itor = consensusParams.begin();
        while(consensusParams_itor != consensusParams.end())
        {
            consensusParamsobjary.append(consensusParams_itor->second.to_json());
            consensusParams_itor++;
        }
        auto curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        consensusParamsobj.insert("timestamp",QString::number(curtimestamp));
        consensusParamsobj.insert("consensusParams",consensusParamsobjary);
        return consensusParamsobj;
    }

};


class TaskFlowManager
{
public:
    static TaskFlowManager & getInstance();
    virtual ~TaskFlowManager();

    void init();
    void start_HttpServer();
    void stop_HttpServer();
    void start();
    void stop();
    oatpp::Object<System_evaluate_plan_Dto> inputSystemEvaluatePlan(const oatpp::Object<System_evaluate_plan_Dto> &dto);

    QJsonObject getSystemEvaluatePlanResult();
    void register_taskflow_schedule(int code = 0);
    void set_anti_interference_comm(double newAnti_interference_comm);

    void setDectecprecision(double newDectecprecision);

    void setResolutionratio(double newResolutionratio);

private:
    TaskFlowManager();
    void http_data_input_slot(const E_DATA_TYPE& eDataType, std::string &&jsonstr);
    void deal_http_event_callback(tagEventHttpInputItem &&eventdata);

    void append_http_data_input_to_deal(E_DATA_TYPE &&eDataType, std::string &&jsonstr);


    void thread_httpserver_callback_Loop(void* param);
    bool httpdatareceive_callback(E_DATA_TYPE eDataType, const QJsonObject & obj);
    void eventdriver_callback(eventparam::event_param_base *pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype);
private:
    void deal_system_evaluate_plan_data(std::string &&jsonstr);
    void generate_taskflow();

    void trigger_taskflow_schedule();

    void save_taskflow_schedule_result(bool bsave);

private:

    std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper> m_jsonmapper;
    threadpoolutils::ThreadPoolProcessor<tagEventHttpInputItem>* m_phttpProcessor;
    HttpServer* m_phttpserver;
    stdutils::OriThread *m_pHttpServerRunningThread;
    tagSystemEvaluatePlan m_tagSystemEvaluatePlan;

    eventutils::UVEventDriver *m_pStepEventDriver;


    tf::Executor m_executor;
    tf::Taskflow m_taskflow;

    double anti_interference_comm = 0;

    double m_dectecprecision = 0;
    double m_resolutionratio = 0;

    QReadWriteLock m_evaluateResult_mutex;
    QJsonObject m_evaluateResult;

};
};
