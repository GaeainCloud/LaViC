#include "TaskFlowManager.h"

#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "src/OriginalThread.h"
#include "DataBaseSaveManager.h"
#include "GengineCommon.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#include "ExprtkScriptFunctionPool.h"
#endif
#include "./InstagentScript/InstagentAxnScript.h"
#include "./InstagentScript/InstagentOODAScript.h"
#include "settingsconfig.h"
#include "gaeactor-process-monitor.h"

#define IS_CONTAINS_PARAM_STRING(DOC,KEYWORD) (doc.HasMember(#KEYWORD) && doc[#KEYWORD].IsString())

#define IS_CONTAINS_PARAM_ARRAY(DOC,KEYWORD) (doc.HasMember(#KEYWORD) && doc[#KEYWORD].IsArray())

#define IS_CONTAINS_PARAM_INT(DOC,KEYWORD) (doc.HasMember(#KEYWORD) && doc[#KEYWORD].IsInt())

#define IS_CONTAINS_PARAM_DOUBLE(DOC,KEYWORD) (doc.HasMember(#KEYWORD) && doc[#KEYWORD].IsDouble())

#define IS_CONTAINS_PARAM_BOOL(DOC,KEYWORD) (doc.HasMember(#KEYWORD) && doc[#KEYWORD].IsBool())

#define IS_CONTAINS_PARAM_OBJECT(DOC,KEYWORD) (doc.HasMember(#KEYWORD) && doc[#KEYWORD].IsObject())

#define DISTILL_PARAM_STRING(DOC,KEYWORD) (doc[#KEYWORD].GetString())

#define DISTILL_PARAM_ARRAY(DOC,KEYWORD) (doc[#KEYWORD].GetArray())

#define DISTILL_PARAM_INT(DOC,KEYWORD) (doc[#KEYWORD].GetInt())

#define DISTILL_PARAM_DOUBLE(DOC,KEYWORD) (doc[#KEYWORD].GetDouble())

#define DISTILL_PARAM_BOOL(DOC,KEYWORD) (doc[#KEYWORD].GetBool())

namespace geactorprocessmonitor {


TaskFlowManager &TaskFlowManager::getInstance()
{
    static TaskFlowManager taskflowmanager;
    return taskflowmanager;
}

TaskFlowManager::TaskFlowManager()
    :m_phttpProcessor(nullptr),
    m_phttpserver(nullptr),
    m_pHttpServerRunningThread(nullptr),
    m_pStepEventDriver(nullptr)
{
    m_jsonmapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
    m_jsonmapper->getSerializer()->getConfig()->useBeautifier = false;
    INT32 usingThreads = 1;//runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().gaeactor_hub_http_event_threads : 1;
    std::cout<<" gaeactor_hub_http_event_threads "<< usingThreads <<"\n";
    m_phttpProcessor = new threadpoolutils::ThreadPoolProcessor<tagEventHttpInputItem>(" gaeactor_hub_http_event_threads ",usingThreads);
    m_phttpProcessor->set_deal_event_func_callback(std::bind(&TaskFlowManager::deal_http_event_callback, this,std::placeholders::_1));
    m_phttpserver = new HttpServer(nullptr);
    m_phttpserver->setDataCallback(std::bind(&TaskFlowManager::httpdatareceive_callback,this, std::placeholders::_1, std::placeholders::_2));

    m_pHttpServerRunningThread = new stdutils::OriThread(std::bind(&TaskFlowManager::thread_httpserver_callback_Loop, this, std::placeholders::_1),this);
    init();
}

TaskFlowManager::~TaskFlowManager()
{
    if(m_phttpProcessor)
    {
        delete m_phttpProcessor;
        m_phttpProcessor = nullptr;
    }
    if(m_pHttpServerRunningThread)
    {
        delete m_pHttpServerRunningThread;
        m_pHttpServerRunningThread = nullptr;
    }

    if(m_phttpserver)
    {
        delete m_phttpserver;
    }

    if(m_pStepEventDriver)
    {
        delete m_pStepEventDriver;
    }

}

void TaskFlowManager::init()
{
    m_pStepEventDriver = new eventutils::UVEventDriver(nullptr);
    m_pStepEventDriver->set_event_callback(std::bind(&TaskFlowManager::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
    m_pStepEventDriver->start();
}



void TaskFlowManager::start_HttpServer()
{
    if(m_pHttpServerRunningThread)
    {
        m_pHttpServerRunningThread->start();
    }
}

void TaskFlowManager::stop_HttpServer()
{
    if(m_pHttpServerRunningThread)
    {
        m_pHttpServerRunningThread->stop();
    }
}


void TaskFlowManager::start()
{
    start_HttpServer();
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_START);
    QString path = QCoreApplication::applicationDirPath()+"/data/SystemEvaluatePlan/EvaluatePlan.json";
    auto ret = aos::AosKernelCommon::read_json_file_object(path);
    deal_system_evaluate_plan_data(aos::AosKernelCommon::json_object_to_string(ret).toStdString());

    generate_taskflow();
//    register_taskflow_schedule();
}

void TaskFlowManager::stop()
{
    stop_HttpServer();
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_STOP);
}


void TaskFlowManager::thread_httpserver_callback_Loop(void *param)
{
    m_phttpserver->run();
    stdutils::OriDateTime::sleep(1);
}

bool TaskFlowManager::httpdatareceive_callback(E_DATA_TYPE eDataType, const QJsonObject &obj)
{
    return true;
}



void TaskFlowManager::eventdriver_callback(eventparam::event_param_base *pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype)
{
    switch (eventtype)
    {
    case E_EVENT_TYPE_ID_TRIGGER_TASKFLOW_RUN:
    {
        m_executor.run(m_taskflow).wait();
        save_taskflow_schedule_result(false);
    }
    break;
    case E_EVENT_TYPE_ID_TRIGGER_TASKFLOW_RUN_RESULT:
    {
        m_executor.run(m_taskflow).wait();
        save_taskflow_schedule_result(true);
    }
    break;
    default:break;
    }
}

void TaskFlowManager::deal_http_event_callback(tagEventHttpInputItem &&eventdata)
{
    if(eventdata.m_process_type == E_EVENT_PROCESS_TYPE_HTTP_INPUT)
    {
        this->http_data_input_slot(eventdata.eDataType, std::move(eventdata.inputjsonstr));
    }
}


void TaskFlowManager::http_data_input_slot(const E_DATA_TYPE &eDataType, std::string &&jsonstr)
{
    switch(eDataType)
    {
    case E_DATA_TYPE_SYSTEM_EVALUATE_PLAN:
    {
        deal_system_evaluate_plan_data(std::move(jsonstr));

        generate_taskflow();
        register_taskflow_schedule(E_EVENT_TYPE_ID_TRIGGER_TASKFLOW_RUN);
    }break;
    default:
    {
    }
    break;
    }
}

oatpp::Object<System_evaluate_plan_Dto> TaskFlowManager::inputSystemEvaluatePlan(const oatpp::Object<System_evaluate_plan_Dto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    //std::cout<<"*************recv agent data:"<<QString::fromStdString(result).toStdString()<<"\n";

    append_http_data_input_to_deal(E_DATA_TYPE_SYSTEM_EVALUATE_PLAN, std::move(result));
    return dto;

}

QJsonObject TaskFlowManager::getSystemEvaluatePlanResult()
{
    QReadLocker locker(&m_evaluateResult_mutex);
    return m_evaluateResult;
}


void TaskFlowManager::append_http_data_input_to_deal(E_DATA_TYPE &&eDataType, std::string &&jsonstr)
{
    if(m_phttpProcessor)
    {
        tagEventHttpInputItem _tagEventHttpInputItem{E_EVENT_PROCESS_TYPE_HTTP_INPUT,
                                                     std::move(eDataType),
                                                     std::move(jsonstr)};
        m_phttpProcessor->appendEvent(std::move(_tagEventHttpInputItem));
    }
}


void TaskFlowManager::deal_system_evaluate_plan_data(std::string &&jsonstr)
{
    rapidjson::Document doc;
    m_taskflow.clear();
    doc.Parse(jsonstr.c_str());
    m_tagSystemEvaluatePlan.clear();
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////
    auto QJsonObject2RapidJsonDocument=[](const QJsonObject& qjsonobject, rapidjson::Document &doc_tmp){
        doc_tmp.Parse(aos::AosKernelCommon::json_object_to_string(qjsonobject).toStdString().c_str());
    };

    auto DocumentRapidJson2QJsonObject=[](const rapidjson::Document &doc_tmp)->QJsonObject{
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        doc_tmp.Accept(writer);
        QJsonObject ret = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(buffer.GetString()));
        return ret;
    };

    auto ValueRapidJson2QJsonObject=[](const rapidjson::Value &doc_tmp)->QJsonObject{
        rapidjson::StringBuffer buffer;
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        doc_tmp.Accept(writer);
        QJsonObject ret = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(buffer.GetString()));
        return ret;
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(IS_CONTAINS_PARAM_STRING(val, evalSysPlanSig))
    {
        m_tagSystemEvaluatePlan.evalSysPlanSig = IS_CONTAINS_PARAM_STRING(doc, evalSysPlanSig);
    }

    if(IS_CONTAINS_PARAM_STRING(val, evalSysPlanKeyword))
    {
        m_tagSystemEvaluatePlan.evalSysPlanKeyword = IS_CONTAINS_PARAM_STRING(doc, evalSysPlanKeyword);
    }

    if(IS_CONTAINS_PARAM_STRING(val, evalSysPlanName))
    {
        m_tagSystemEvaluatePlan.evalSysPlanName = IS_CONTAINS_PARAM_STRING(doc, evalSysPlanName);
    }

    if(IS_CONTAINS_PARAM_STRING(val, evalSysPlanNameI18n))
    {
        m_tagSystemEvaluatePlan.evalSysPlanNameI18n = IS_CONTAINS_PARAM_STRING(doc, evalSysPlanNameI18n);
    }

    if(IS_CONTAINS_PARAM_ARRAY(doc,consensusParams))
    {
        auto create_consensusParams = [&](tagConsensusParam& _tagConsensusParam, const QStringList& strs)
        {
#define PARSE_STR_TO_OBJ_TO_CUSVARIABLES(DATATYPE_MAP_TYPE,DATATYPE,STRING)\
	case DATATYPE_MAP_TYPE:\
	{\
		VariablesSpace::DATATYPE val;\
		if (!STRING.isEmpty())\
		{\
			VariablesSpace::AgentHandle::parse_string_to_object((STRING), val); \
		}\
		m_tagSystemEvaluatePlan.m_pAgentHandleProcessor->get_pAgentHandle()->m_AgentSpaceManager.createVariable(_tagConsensusParam.consensusParamSig, val, 0);\
	}break;

            QJsonArray _varData = aos::AosKernelCommon::stringlist_to_json_array(strs);
            QString varDefault = "";
            switch (_tagConsensusParam.m_varType)
            {
            case iagnt::AGENT_VARDEF_BOOL:
            {
                if (_varData.empty())
                {
                    varDefault = "false";
                }
                else
                {
                    varDefault = _varData.at(0).toString();
                }
            }break;
            case iagnt::AGENT_VARDEF_CHAR:
            case iagnt::AGENT_VARDEF_INTEGER_8:
            case iagnt::AGENT_VARDEF_INTEGER_16:
            case iagnt::AGENT_VARDEF_INTEGER_32:
            case iagnt::AGENT_VARDEF_UINTEGER_8:
            case iagnt::AGENT_VARDEF_UINTEGER_16:
            case iagnt::AGENT_VARDEF_UINTEGER_32:
            case iagnt::AGENT_VARDEF_INTEGER:
            case iagnt::AGENT_VARDEF_ID:
            case iagnt::AGENT_VARDEF_NUMBER:
            {
                if (_varData.empty())
                {
                    varDefault = "0";
                }
                else
                {
                    varDefault = _varData.at(0).toString();
                }
            }
            case iagnt::AGENT_VARDEF_STRING:
            {
                if (_varData.empty())
                {
                    varDefault = "";
                }
                else
                {
                    varDefault = _varData.at(0).toString();
                }
            }
            break;
            default:
            {
                if (_varData.empty())
                {
                    varDefault = "";
                }
                else
                {
                    varDefault = aos::AosKernelCommon::json_array_to_string(_varData);
                }
            }
            break;
            }
            switch (_tagConsensusParam.m_varType)
            {
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_BOOL, DATATYPE_BOOL, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_CHAR, DATATYPE_CHAR, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER_8, DATATYPE_INTEGER_8, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER_16, DATATYPE_INTEGER_16, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER_32, DATATYPE_INTEGER_32, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_8, DATATYPE_UINTEGER_8, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_16, DATATYPE_UINTEGER_16, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_32, DATATYPE_UINTEGER_32, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER, DATATYPE_INTEGER, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_ID, DATATYPE_ID, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_NUMBER, DATATYPE_NUMERICAL, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_STRING, DATATYPE_STRING, varDefault);

                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_POSITION, DATATYPE_POSITION, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_LOCATION, DATATYPE_LOCATION, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_ATTITUDE, DATATYPE_ATTITUDE, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_WAYPOINT, DATATYPE_WAYPOINT, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_BOOLS, DATATYPE_BOOLS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_CHARS, DATATYPE_CHARS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_BYTES, DATATYPE_BYTES, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_NUMERICALS, DATATYPE_NUMERICALS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGERS, DATATYPE_INTEGERS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_IDS, DATATYPE_IDS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_STRINGS, DATATYPE_STRINGS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_POSITIONS, DATATYPE_POSITIONS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_LOCATIONS, DATATYPE_LOCATIONS, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_ATTITUDES, DATATYPE_ATTITUDES, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_WAYPOINTS, DATATYPE_WAYPOINTS, varDefault);

                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2b, DATATYPE_MAP_S2b, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2C, DATATYPE_MAP_S2C, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2S, DATATYPE_MAP_S2S, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I8, DATATYPE_MAP_S2I8, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I16, DATATYPE_MAP_S2I16, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I32, DATATYPE_MAP_S2I32, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I64, DATATYPE_MAP_S2I64, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U8, DATATYPE_MAP_S2U8, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U16, DATATYPE_MAP_S2U16, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U32, DATATYPE_MAP_S2U32, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2ID, DATATYPE_MAP_S2ID, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2N, DATATYPE_MAP_S2N, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2P, DATATYPE_MAP_S2P, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2L, DATATYPE_MAP_S2L, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2A, DATATYPE_MAP_S2A, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2W, DATATYPE_MAP_S2W, varDefault);

                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2b, DATATYPE_MAP_I2b, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2C, DATATYPE_MAP_I2C, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2S, DATATYPE_MAP_I2S, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I8, DATATYPE_MAP_I2I8, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I16, DATATYPE_MAP_I2I16, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I32, DATATYPE_MAP_I2I32, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I64, DATATYPE_MAP_I2I64, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U8, DATATYPE_MAP_I2U8, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U16, DATATYPE_MAP_I2U16, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U32, DATATYPE_MAP_I2U32, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2ID, DATATYPE_MAP_I2ID, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2N, DATATYPE_MAP_I2N, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2P, DATATYPE_MAP_I2P, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2L, DATATYPE_MAP_I2L, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2A, DATATYPE_MAP_I2A, varDefault);
                PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2W, DATATYPE_MAP_I2W, varDefault);
            default:break;
            }

            std::optional<std::reference_wrapper<VariablesSpace::StateSpace>>  StateSpace_ = m_tagSystemEvaluatePlan.m_pAgentHandleProcessor->get_pAgentHandle()->m_AgentSpaceManager.getVariable(_tagConsensusParam.consensusParamSig);
            if (StateSpace_.has_value())
            {
                _tagConsensusParam.m_pSpace = &StateSpace_.value().get();
            }
        };
        const auto&  consensusParams = doc["consensusParams"];
        for (rapidjson::SizeType i = 0; i < consensusParams.Size(); i++)
        {
            tagConsensusParam _tagConsensusParam;
            _tagConsensusParam.consensusParamSig = consensusParams[i]["consensusParamSig"].GetString();
            _tagConsensusParam.consensusParamKeyword = consensusParams[i]["consensusParamKeyword"].GetString();
            _tagConsensusParam.consensusParamName = consensusParams[i]["consensusParamName"].GetString();
            _tagConsensusParam.consensusParamNameI18n = consensusParams[i]["consensusParamNameI18n"].GetString();
            _tagConsensusParam.consensusParamType = consensusParams[i]["consensusParamType"].GetString();
            _tagConsensusParam.consensusParamUnit = consensusParams[i]["consensusParamUnit"].GetString();

            _tagConsensusParam.m_varType = iagnt::vardefname2type[QString::fromStdString(_tagConsensusParam.consensusParamType)];

            const auto&  consensusParamDefault = consensusParams[i]["consensusParamDefault"];
            _tagConsensusParam.consensusParamDefault.resize(consensusParamDefault.Size());

            QStringList strs;
            strs.reserve(consensusParamDefault.Size());
            for (rapidjson::SizeType j = 0; j < consensusParamDefault.Size(); j++)
            {
                _tagConsensusParam.consensusParamDefault[j] = consensusParamDefault[j].GetString();
                strs.push_back(QString::fromStdString(_tagConsensusParam.consensusParamDefault[j]));
            }

            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            create_consensusParams(_tagConsensusParam, strs);
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            m_tagSystemEvaluatePlan.consensusParams.insert(std::make_pair(_tagConsensusParam.consensusParamSig, std::move(_tagConsensusParam)));
        }
    }
    if(IS_CONTAINS_PARAM_ARRAY(doc, evaluateNodes))
    {
        const auto&  evaluateNodes = doc["evaluateNodes"];
        for (rapidjson::SizeType i = 0; i < evaluateNodes.Size(); i++)
        {            tagEvaluateNode _tagEvaluateNode;
            _tagEvaluateNode.evalIdxSysSig = evaluateNodes[i]["evalIdxSysSig"].GetString();
            _tagEvaluateNode.evalIdxSysKeyword = evaluateNodes[i]["evalIdxSysKeyword"].GetString();
            _tagEvaluateNode.evalIdxSysName = evaluateNodes[i]["evalIdxSysName"].GetString();
            _tagEvaluateNode.evalIdxSysNameI18n = evaluateNodes[i]["evalIdxSysNameI18n"].GetString();
            _tagEvaluateNode.evalIdxSysType = evaluateNodes[i]["evalIdxSysType"].GetString();
            _tagEvaluateNode.evalIdxSysUnit = evaluateNodes[i]["evalIdxSysUnit"].GetString();
            _tagEvaluateNode.evalIdxSysAccess = evaluateNodes[i]["evalIdxSysAccess"].GetInt();
            _tagEvaluateNode.evalIdxSysParentPath = evaluateNodes[i]["evalIdxSysParentPath"].GetString();
            _tagEvaluateNode.parentEvalSysSig = evaluateNodes[i]["parentEvalSysSig"].GetString();
            _tagEvaluateNode.evalIdxSysBranchType = evaluateNodes[i]["evalIdxSysBranchType"].GetInt();
            _tagEvaluateNode.consensusParamSig = evaluateNodes[i]["consensusParamSig"].GetString();

            const auto&  evalIdxSysDefault = evaluateNodes[i]["evalIdxSysDefault"];
            _tagEvaluateNode.evalIdxSysDefault.resize(evalIdxSysDefault.Size());
            for (rapidjson::SizeType j = 0; j < evalIdxSysDefault.Size(); j++)
            {
                _tagEvaluateNode.evalIdxSysDefault[j] = evalIdxSysDefault[j].GetString();
            }

            const auto&  evalIdxSysScript = evaluateNodes[i]["evalIdxSysScript"];
            _tagEvaluateNode.evalIdxSysScript.resize(evalIdxSysScript.Size());
            std::string script_Expression;
            for (rapidjson::SizeType j = 0; j < evalIdxSysScript.Size(); j++)
            {
                _tagEvaluateNode.evalIdxSysScript[j] = evalIdxSysScript[j].GetString();
                if (!_tagEvaluateNode.evalIdxSysScript[j].empty())
                {
                    script_Expression += _tagEvaluateNode.evalIdxSysScript[j];
                    script_Expression += "\n";
                }
            }
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            if(!script_Expression.empty())
            {
                m_tagSystemEvaluatePlan.m_pAgentHandleProcessor->get_pAgentScript()->createChaiScript(0,gng::GengineCommon::generate_random_positive_uint64(),_tagEvaluateNode.evalIdxSysSig, script_Expression,true,nullptr, VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_EVALUATE);
                auto pChaiScript = m_tagSystemEvaluatePlan.m_pAgentHandleProcessor->get_pAgentScript()->getChaiScript(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_EVALUATE,_tagEvaluateNode.evalIdxSysSig);
                if (pChaiScript.has_value())
                {
                    _tagEvaluateNode.m_ptagChaiInstance = pChaiScript.value();
                    _tagEvaluateNode.m_ptagChaiInstance->m_pChaiScript.add_global(chaiscript::var(m_tagSystemEvaluatePlan.m_pAgentHandleProcessor->get_pAgentHandle().get()), "Root");
                    m_tagSystemEvaluatePlan.m_pAgentHandleProcessor->get_pAgentHandle()->registerEvaluateChaiScript(_tagEvaluateNode.m_ptagChaiInstance);
                }
            }
            else
            {
                _tagEvaluateNode.m_ptagChaiInstance = nullptr;
            }
            //////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            const auto& evalIdxSysSchema = evaluateNodes[i]["evalIdxSysSchema"];
            _tagEvaluateNode.evalIdxSysSchema = ValueRapidJson2QJsonObject(evalIdxSysSchema);


            if(!_tagEvaluateNode.consensusParamSig.empty() && m_tagSystemEvaluatePlan.consensusParams.find(_tagEvaluateNode.consensusParamSig) != m_tagSystemEvaluatePlan.consensusParams.end())
            {
                _tagEvaluateNode.m_ptagConsensusParam = &m_tagSystemEvaluatePlan.consensusParams[_tagEvaluateNode.consensusParamSig];
            }

            m_tagSystemEvaluatePlan.evaluateNodes.insert(std::make_pair(_tagEvaluateNode.evalIdxSysSig, std::move(_tagEvaluateNode)));
        }
    }
    if(IS_CONTAINS_PARAM_ARRAY(doc, evaluateEdges))
    {
        const auto&  evaluateEdges = doc["evaluateEdges"];
        for (rapidjson::SizeType i = 0; i < evaluateEdges.Size(); i++)
        {
            tagEvaluateEdge _tagEvaluateEdge;
            _tagEvaluateEdge.m_pevalIdxSysSigFrom = nullptr;
            _tagEvaluateEdge.m_pevalIdxSysSigTo = nullptr;
            _tagEvaluateEdge.edgeSig = evaluateEdges[i]["edgeSig"].GetString();
            _tagEvaluateEdge.evalIdxSysSigFrom = evaluateEdges[i]["evalIdxSysSigFrom"].GetString();
            _tagEvaluateEdge.evalIdxSysSigTo = evaluateEdges[i]["evalIdxSysSigTo"].GetString();
            _tagEvaluateEdge.edgeWeight = evaluateEdges[i]["edgeWeight"].GetDouble();

            if(m_tagSystemEvaluatePlan.evaluateNodes.find(_tagEvaluateEdge.evalIdxSysSigFrom) != m_tagSystemEvaluatePlan.evaluateNodes.end())
            {
                _tagEvaluateEdge.m_pevalIdxSysSigFrom = &m_tagSystemEvaluatePlan.evaluateNodes[_tagEvaluateEdge.evalIdxSysSigFrom];
            }

            if(m_tagSystemEvaluatePlan.evaluateNodes.find(_tagEvaluateEdge.evalIdxSysSigTo) != m_tagSystemEvaluatePlan.evaluateNodes.end())
            {
                _tagEvaluateEdge.m_pevalIdxSysSigTo = &m_tagSystemEvaluatePlan.evaluateNodes[_tagEvaluateEdge.evalIdxSysSigTo];
            }
            if(_tagEvaluateEdge.m_pevalIdxSysSigFrom)
            {

                if(_tagEvaluateEdge.m_pevalIdxSysSigTo)
                {
                    _tagEvaluateEdge.m_pevalIdxSysSigFrom->m_nextNodes.push_back(_tagEvaluateEdge.m_pevalIdxSysSigTo);
                    _tagEvaluateEdge.m_pevalIdxSysSigTo->m_prevNodes.push_back(_tagEvaluateEdge.m_pevalIdxSysSigFrom);
                }
            }

            m_tagSystemEvaluatePlan.evaluateEdges.insert(std::make_pair(_tagEvaluateEdge.edgeSig, std::move(_tagEvaluateEdge)));
        }
    }
    //    m_tagSystemEvaluatePlan.printf();
}


void TaskFlowManager::generate_taskflow()
{
    std::function<void (const tagEvaluateNode & item)> taskfunc = [](const tagEvaluateNode &item)->void
    {
        std::cout<<"do task"<<item.evalIdxSysNameI18n<<"\n";
    };
    {
        auto evaluateNodes_itor = m_tagSystemEvaluatePlan.evaluateNodes.begin();
        while(evaluateNodes_itor != m_tagSystemEvaluatePlan.evaluateNodes.end())
        {
            tagEvaluateNode &item_ = evaluateNodes_itor->second;
            item_.taskInstance = m_taskflow.emplace([&](){

                                               std::string evalIdxSysSig = item_.evalIdxSysSig;
                                               tagConsensusParam *ptagConsensusParam = item_.m_ptagConsensusParam;
                                               if(ptagConsensusParam == nullptr)
                                               {
                                                   return ;
                                               }

                                               if (item_.m_ptagChaiInstance)
                                               {
                                                   item_.m_ptagChaiInstance->Evaluate();
                                               }
                                          })/*.name()*/.name(item_.evalIdxSysNameI18n);
            evaluateNodes_itor++;
        }
    }

    {
        auto evaluateNodes2_itor = m_tagSystemEvaluatePlan.evaluateNodes.begin();
        while(evaluateNodes2_itor != m_tagSystemEvaluatePlan.evaluateNodes.end())
        {
            tagEvaluateNode &curitem = evaluateNodes2_itor->second;
#if 0
            auto _prevNodes_itor = curitem.m_prevNodes.begin();
            while(_prevNodes_itor != curitem.m_prevNodes.end())
            {
                tf::Task &prev_taskInstance = (*_prevNodes_itor)->taskInstance;
                curitem.taskInstance.succeed(prev_taskInstance);
                _prevNodes_itor++;
            }
#else
            auto _nextNodes_itor = curitem.m_nextNodes.begin();
            while(_nextNodes_itor != curitem.m_nextNodes.end())
            {
                tf::Task &next_taskInstance = (*_nextNodes_itor)->taskInstance;
                curitem.taskInstance.precede(next_taskInstance);
                _nextNodes_itor++;
            }
#endif
            evaluateNodes2_itor++;
        }
    }
    m_taskflow.dump(std::cout);
}

void TaskFlowManager::register_taskflow_schedule(int code)
{
    UINT64 timeout = SettingsConfig::getInstance().evaluate_process_timeinterval();
//    UINT64 timeout = 10;
    TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    eventutils::tagEventInfo eventinfo;
    eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
    eventinfo.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
    eventinfo.timeout = timeout;
    eventinfo.bEnableAdjustSpeed = true;
    eventinfo.repeattimes = 0;
    eventinfo.peventpayload.m_eventtype = code;
    eventinfo.peventpayload.m_itime = curtimestamp + timeout;

    std::stringstream ss2;
    ss2<<"\n-------------------------"<<stdutils::OriDateTime::currentDateTimeTimestamptoString()<<"-------------------------\n";
    std::cout<<ss2.str();
//#if 0
//            tagTimelineitem::tagEventAgent* pitem = &timelineitem.eventidlist.back();

//            eventparam::event_param_ptr_obj *pptr_obj = new eventparam::event_param_ptr_obj(pitem);
//            if(pptr_obj)
//            {
//                eventinfo.peventpayload.append_event_param_ptr(pptr_obj, true);
//            }
//#else
//    eventparam::event_param_tirgger_runtime *ptirgger_runtimej = new eventparam::event_param_tirgger_runtime(item.eventid,
//                                                                                                             item.agentid,
//                                                                                                             item.patternAgentsid,
//                                                                                                             item.timestampstart,
//                                                                                                             item.iTimeout);
//    if(ptirgger_runtimej)
//    {
//        eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
//    }
//#endif

    m_pStepEventDriver->addevent_run(std::move(eventinfo));
}

void TaskFlowManager::trigger_taskflow_schedule()
{
    m_executor.run(m_taskflow).wait();
    save_taskflow_schedule_result(true);
//    register_taskflow_schedule();
}

void TaskFlowManager::save_taskflow_schedule_result(bool bsave)
{
    m_tagSystemEvaluatePlan.printf_consensusParams_val();
    auto ret = m_tagSystemEvaluatePlan.getConsensusParamsJsobj();
    {
        QWriteLocker locker(&m_evaluateResult_mutex);
        m_evaluateResult = ret;
    }
    if(bsave)
    {
        std::string path = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_DEBUGINFO_CFG).toStdString()+"/EvaluateResult.json";
        std::cout<<" save path "<<path<<"\n";
        aos::AosKernelCommon::write_json_file_object(QString::fromStdString(path), ret);
        //    qDebug()<<m_tagSystemEvaluatePlan.getConsensusParamsJsobj();
        QJsonObject jsonobj;
        jsonobj.insert("status","finished");
        jsonobj.insert("resultfilepath",QString::fromStdString(path));
        jsonobj.insert("content",ret);
        geactorprocessmonitor::GaeactorProcessMonitor::getInstance().send_custom_cmd_process_by_ecal("deal_evaluate_taskflow_finished","gaeactorhub", aos::AosKernelCommon::json_object_to_string(jsonobj));
        //    geactorprocessmonitor::GaeactorProcessMonitor::getInstance().setRunningFinished(false);

    }
}

void TaskFlowManager::setResolutionratio(double newResolutionratio)
{
    m_resolutionratio = newResolutionratio;
}

void TaskFlowManager::setDectecprecision(double newDectecprecision)
{
    m_dectecprecision = newDectecprecision;
}

void TaskFlowManager::set_anti_interference_comm(double newAnti_interference_comm)
{
    anti_interference_comm = newAnti_interference_comm;
}
}



