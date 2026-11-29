#include "AgentHandle.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdlib>
#include <list>
#include <QMutex>
#include <sstream>
#include <iomanip>
#include <mutex>
#include <unordered_map>
#include "include/chaiscript/chaiscript.hpp"
#include "include/chaiscript/chaiscript_stdlib.hpp"
#include "proto/protoc/CustomTransInfo.pb.h"

#include "ScriptHelper.h"

#include "Instagent.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstagentPool.h"
#include "InstagentScript/InstagentAxnScript.h"
#include "InstagentScript/InstagentOODAScript.h"
#include "InstagentScript/ScenarioLifecycleCtrlsScript.h"
#include "AosKernelCommon.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "InstagentWaypointPack.h"
#include "DataBaseEvaluateManager.h"


#include "PointOfInterest.h"
#include "InstagentVariablePoolwrtPOI.h"


#include "easy/profiler.h"
namespace VariablesSpace {

namespace {

struct ScriptTraceThrottleBucket
{
	UINT64 window_start_ms = 0;
	UINT32 emitted = 0;
	UINT32 suppressed = 0;
	std::string last_content;
};

struct ScriptTraceThrottleResult
{
	bool should_emit = true;
	std::string suppressed_summary;
};

UINT64 steadyNowMs()
{
	return static_cast<UINT64>(std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now().time_since_epoch()).count());
}

int scriptTraceRateLimit()
{
	static const int limit = []() {
		const char* env = std::getenv("LAVIC_SCRIPT_TRACE_RATE_LIMIT");
		if(env && env[0] != '\0')
		{
			char* end = nullptr;
			const long parsed = std::strtol(env, &end, 10);
			if(end != env && parsed >= 0)
			{
				return static_cast<int>(parsed);
			}
		}
		return 5;
	}();
	return limit;
}

UINT64 scriptTraceRateWindowMs()
{
	static const UINT64 window_ms = []() {
		const char* env = std::getenv("LAVIC_SCRIPT_TRACE_RATE_WINDOW_MS");
		if(env && env[0] != '\0')
		{
			char* end = nullptr;
			const unsigned long parsed = std::strtoul(env, &end, 10);
			if(end != env && parsed >= 100)
			{
				return static_cast<UINT64>(parsed);
			}
		}
		return static_cast<UINT64>(1000);
	}();
	return window_ms;
}

bool scriptTraceStdoutEnabled()
{
	static const bool enabled = []() {
		const char* env = std::getenv("LAVIC_SCRIPT_TRACE_STDOUT");
		if(env == nullptr)
		{
			return false;
		}
		std::string value(env);
		std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});
		return !(value.empty() || value == "0" || value == "false" || value == "off");
	}();
	return enabled;
}

std::mutex& scriptTraceThrottleMutex()
{
	static std::mutex mutex;
	return mutex;
}

std::unordered_map<std::string, ScriptTraceThrottleBucket>& scriptTraceThrottleBuckets()
{
	static std::unordered_map<std::string, ScriptTraceThrottleBucket> buckets;
	return buckets;
}

std::string scriptTraceTypeName(const tagChaiInstance* ptagChaiInstance)
{
	if(!ptagChaiInstance)
	{
		return "";
	}

	switch(ptagChaiInstance->m_eScriptType)
	{
	case tagChaiInstance::E_SCRIPT_TYPE_ACTION:
		return "action";
	case tagChaiInstance::E_SCRIPT_TYPE_OODA:
		return "ooda";
	case tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE:
		return "scenariolife";
	case tagChaiInstance::E_SCRIPT_TYPE_EVALUATE:
		return "evaluate";
	default:
		return "";
	}
}

std::string truncateScriptTraceContent(const std::string& content)
{
	constexpr size_t kMaxSummaryContent = 240;
	if(content.size() <= kMaxSummaryContent)
	{
		return content;
	}
	return content.substr(0, kMaxSummaryContent) + "...";
}

std::string scriptTraceThrottleKey(const tagChaiInstance* ptagChaiInstance,
								   iagnt::AgentIdType agent_id,
								   bool is_error)
{
	std::stringstream key;
	key<<agent_id<<"|"<<(is_error ? "error" : "print");
	if(ptagChaiInstance)
	{
		key<<"|"<<scriptTraceTypeName(ptagChaiInstance)
		   <<"|"<<ptagChaiInstance->m_script_id
		   <<"|"<<ptagChaiInstance->m_script_name;
	}
	return key.str();
}

ScriptTraceThrottleResult throttleScriptTrace(const tagChaiInstance* ptagChaiInstance,
											  iagnt::AgentIdType agent_id,
											  bool is_error,
											  const std::string& content)
{
	ScriptTraceThrottleResult result;
	const int limit = scriptTraceRateLimit();
	if(limit <= 0)
	{
		return result;
	}

	const UINT64 window_ms = scriptTraceRateWindowMs();
	const UINT64 now_ms = steadyNowMs();
	std::lock_guard<std::mutex> lock(scriptTraceThrottleMutex());
	auto& bucket = scriptTraceThrottleBuckets()[scriptTraceThrottleKey(ptagChaiInstance, agent_id, is_error)];
	if(bucket.window_start_ms == 0 || now_ms - bucket.window_start_ms >= window_ms)
	{
		if(bucket.suppressed > 0)
		{
			std::stringstream summary;
			summary<<"[lavic_script_trace_suppressed]"
				   <<" count="<<bucket.suppressed
				   <<" window_ms="<<window_ms
				   <<" last=\""<<truncateScriptTraceContent(bucket.last_content)<<"\"";
			result.suppressed_summary = summary.str();
		}
		bucket.window_start_ms = now_ms;
		bucket.emitted = 0;
		bucket.suppressed = 0;
		bucket.last_content.clear();
	}

	if(bucket.emitted < static_cast<UINT32>(limit))
	{
		bucket.emitted++;
		return result;
	}

	bucket.suppressed++;
	bucket.last_content = content;
	result.should_emit = false;
	return result;
}

std::string buildScriptTraceConsoleText(const std::string& str, const tagChaiInstance* ptagChaiInstance)
{
	if(ptagChaiInstance == nullptr)
	{
		return str;
	}
	return ptagChaiInstance->m_script_info + "\n" + str;
}

}



#if 0
	//#define REGISTER_CHAISCRIPT_VARIABLE(varname) \
    //    pChaiScript->add(chaiscript::fun(&EventVariables::set_##varname), #varname);\
    //    pChaiScript->add(chaiscript::fun(&EventVariables::get_##varname), #varname);
#else
#define REGISTER_CHAISCRIPT_VARIABLE(varname) \
    pChaiScript->add(chaiscript::fun(&EventVariables::m_##varname), #varname);
#endif

	EventVariables::EventVariables()
	{
		reset();
	}
	EventVariables::~EventVariables()
	{
	}
	EventVariables::EventVariables(const EventVariables& other)
	{
		if (this != &other) // 自赋值检查
		{
			m_alon = other.m_alon;
			m_alat = other.m_alat;
			m_ahgt = other.m_ahgt;
			m_abdist = other.m_abdist;
			m_aref = other.m_aref;
			m_asimtime = other.m_asimtime;
			m_aid = other.m_aid;
			m_usage = other.m_usage;
			m_modsig = other.m_modsig;
			m_field = other.m_field;
			m_poi_key = other.m_poi_key;
			m_bid = other.m_bid;
			m_blon = other.m_blon;
			m_blat = other.m_blat;
			m_bhgt = other.m_bhgt;
			m_bref = other.m_bref;
			m_bsimtime = other.m_bsimtime;
			m_event_type = other.m_event_type;
			m_event_timestamp = other.m_event_timestamp;
			m_a_sensingid = other.m_a_sensingid;
			m_self_id = other.m_self_id;
			m_self_iffcode = other.m_self_iffcode;
			m_a_iffcode = other.m_a_iffcode;
			m_b_iffcode = other.m_b_iffcode;
			m_sensorulidType = other.m_sensorulidType;
			m_entityulidType = other.m_entityulidType;
		}
	}
	EventVariables::EventVariables(EventVariables&& other)
	{
		if (this != &other) // 自赋值检查
		{
			m_alon = other.m_alon;
			m_alat = other.m_alat;
			m_ahgt = other.m_ahgt;
			m_abdist = other.m_abdist;
			m_aref = other.m_aref;
			m_asimtime = other.m_asimtime;
			m_aid = other.m_aid;
			m_usage = other.m_usage;
			m_modsig = other.m_modsig;
			m_field = other.m_field;
			m_poi_key = other.m_poi_key;
			m_bid = other.m_bid;
			m_blon = other.m_blon;
			m_blat = other.m_blat;
			m_bhgt = other.m_bhgt;
			m_bref = other.m_bref;
			m_bsimtime = other.m_bsimtime;
			m_event_type = other.m_event_type;
			m_event_timestamp = other.m_event_timestamp;
			m_a_sensingid = other.m_a_sensingid;
			m_self_id = other.m_self_id;
			m_self_iffcode = other.m_self_iffcode;
			m_a_iffcode = other.m_a_iffcode;
			m_b_iffcode = other.m_b_iffcode;
			m_sensorulidType = other.m_sensorulidType;
			m_entityulidType = other.m_entityulidType;
		}
	}

	EventVariables& EventVariables::operator=(const EventVariables& other)
	{
		if (this != &other) // 自赋值检查
		{
			m_alon = other.m_alon;
			m_alat = other.m_alat;
			m_ahgt = other.m_ahgt;
			m_abdist = other.m_abdist;
			m_aref = other.m_aref;
			m_asimtime = other.m_asimtime;
			m_aid = other.m_aid;
			m_usage = other.m_usage;
			m_modsig = other.m_modsig;
			m_field = other.m_field;
			m_poi_key = other.m_poi_key;
			m_bid = other.m_bid;
			m_blon = other.m_blon;
			m_blat = other.m_blat;
			m_bhgt = other.m_bhgt;
			m_bref = other.m_bref;
			m_bsimtime = other.m_bsimtime;
			m_event_type = other.m_event_type;
			m_event_timestamp = other.m_event_timestamp;
			m_a_sensingid = other.m_a_sensingid;
			m_self_id = other.m_self_id;
			m_self_iffcode = other.m_self_iffcode;
			m_a_iffcode = other.m_a_iffcode;
			m_b_iffcode = other.m_b_iffcode;
			m_sensorulidType = other.m_sensorulidType;
			m_entityulidType = other.m_entityulidType;
		}
		return *this;
	}

	void EventVariables::reset()
	{
		std::string str_default = "0";
		double d_default = 0;
		m_alon = d_default;
		m_alat = d_default;
		m_ahgt = d_default;
		m_abdist = d_default;
		m_aref = d_default;
		m_asimtime = d_default;
		m_aid = d_default;
		m_usage = d_default;
		m_modsig = d_default;
		m_field = d_default;

		m_poi_key = str_default;
		m_bid = d_default;

		m_blon = d_default;
		m_blat = d_default;
		m_bhgt = d_default;
		m_bref = d_default;
		m_bsimtime = d_default;

		m_event_type = d_default;
		m_event_timestamp = d_default;

		m_a_sensingid = d_default;

		m_self_id = d_default;
		m_self_iffcode = str_default;
		m_a_iffcode = str_default;
		m_b_iffcode = str_default;

		m_sensorulidType = d_default;
		m_entityulidType = d_default;
	}

	std::string EventVariables::to_string() const
	{
		std::ostringstream ss;
		ss << std::fixed << std::setprecision(10) << "alon:" << to_string_value(m_alon) << "\n"
			<< "alat:" << to_string_value(m_alat) << "\n"
			<< "ahgt:" << to_string_value(m_ahgt) << "\n"
			<< "abdist:" << to_string_value(m_abdist) << "\n"
			<< "aref:" << to_string_value(m_aref) << "\n"
			<< "asimtime:" << to_string_value(m_asimtime) << "\n"
			<< "aid:" << to_string_value(m_aid) << "\n"
			<< "usage:" << to_string_value(m_usage) << "\n"
			<< "modsig:" << to_string_value(m_modsig) << "\n"
			<< "field:" << to_string_value(m_field) << "\n"
			<< "poi_key:" << to_string_value(m_poi_key) << "\n"
			<< "bid:" << to_string_value(m_bid) << "\n"
			<< "blon:" << to_string_value(m_blon) << "\n"
			<< "blat:" << to_string_value(m_blat) << "\n"
			<< "bhgt:" << to_string_value(m_bhgt) << "\n"
			<< "bref:" << to_string_value(m_bref) << "\n"
			<< "bsimtime:" << to_string_value(m_bsimtime) << "\n"
			<< "event_type:" << to_string_value(m_event_type) << "\n"
			<< "event_timestamp:" << to_string_value(m_event_timestamp) << "\n"
			<< "a_sensingid:" << to_string_value(m_a_sensingid) << "\n"
			<< "self_id:" << to_string_value(m_self_id) << "\n"
			<< "self_iffcode:" << to_string_value(m_self_iffcode) << "\n"
			<< "a_iffcode:" << to_string_value(m_a_iffcode) << "\n"
			<< "b_iffcode:" << to_string_value(m_b_iffcode) << "\n"
			<< "sensorulidType:" << to_string_value(m_sensorulidType) << "\n"
			<< "entityulidType:" << to_string_value(m_entityulidType) << "\n";
		return ss.str();
	}

	void EventVariables::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
	}

	void EventVariables::registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
		if (nullptr == pChaiScript)
		{
			return;
		}
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::user_type<EventVariables>(), "EventVariables");
		pChaiScript->add(chaiscript::constructor<EventVariables()>(), "EventVariables");
		pChaiScript->add(chaiscript::constructor<EventVariables(const EventVariables&)>(), "EventVariables");

		pChaiScript->add(chaiscript::fun(static_cast<EventVariables & (EventVariables::*)(const EventVariables&)>(&EventVariables::operator=)), "=");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](EventVariables& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
		pChaiScript->add(chaiscript::fun(&EventVariables::to_string), "to_string");

		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const EventVariables& handle) -> void { handle.printf(pChaiScriptInstance); }), "print");

#if 0
		// 添加赋值运算符支持，使fbb能被EventVariables赋值
		pChaiScript->add(chaiscript::fun([](EventVariables& lhs, EventVariables& rhs) -> EventVariables& {
			// 复制所有成员变量
			lhs.set_alon(rhs.get_alon());
			lhs.set_alat(rhs.get_alat());
			lhs.set_ahgt(rhs.get_ahgt());
			lhs.set_abdist(rhs.get_abdist());
			lhs.set_aref(rhs.get_aref());
			lhs.set_asimtime(rhs.get_asimtime());
			lhs.set_aid(rhs.get_aid());
			lhs.set_usage(rhs.get_usage());
			lhs.set_modsig(rhs.get_modsig());
			lhs.set_field(rhs.get_field());

			lhs.set_poi_key(rhs.get_poi_key());
			lhs.set_bid(rhs.get_bid());

			lhs.set_blon(rhs.get_blon());
			lhs.set_blat(rhs.get_blat());
			lhs.set_bhgt(rhs.get_bhgt());
			lhs.set_bref(rhs.get_bref());
			lhs.set_bsimtime(rhs.get_bsimtime());

			lhs.set_event_type(rhs.get_event_type());
			lhs.set_event_timestamp(rhs.get_event_timestamp());

			lhs.set_a_sensingid(rhs.get_a_sensingid());

			lhs.set_self_id(rhs.get_self_id());
			lhs.set_self_iffcode(rhs.get_self_iffcode());
			lhs.set_a_iffcode(rhs.get_a_iffcode());
			lhs.set_b_iffcode(rhs.get_b_iffcode());

			lhs.set_sensorulidType(rhs.get_sensorulidType());
			lhs.set_entityulidType(rhs.get_entityulidType());

			return lhs;
		}), "=");
#endif

		REGISTER_CHAISCRIPT_VARIABLE(alon);
		REGISTER_CHAISCRIPT_VARIABLE(alat);
		REGISTER_CHAISCRIPT_VARIABLE(ahgt);
		REGISTER_CHAISCRIPT_VARIABLE(abdist);
		REGISTER_CHAISCRIPT_VARIABLE(aref);
		REGISTER_CHAISCRIPT_VARIABLE(asimtime);
		REGISTER_CHAISCRIPT_VARIABLE(aid);
		REGISTER_CHAISCRIPT_VARIABLE(usage);
		REGISTER_CHAISCRIPT_VARIABLE(modsig);
		REGISTER_CHAISCRIPT_VARIABLE(field);

		REGISTER_CHAISCRIPT_VARIABLE(poi_key);
		REGISTER_CHAISCRIPT_VARIABLE(bid);

		REGISTER_CHAISCRIPT_VARIABLE(blon);
		REGISTER_CHAISCRIPT_VARIABLE(blat);
		REGISTER_CHAISCRIPT_VARIABLE(bhgt);
		REGISTER_CHAISCRIPT_VARIABLE(bref);
		REGISTER_CHAISCRIPT_VARIABLE(bsimtime);

		REGISTER_CHAISCRIPT_VARIABLE(event_type);
		REGISTER_CHAISCRIPT_VARIABLE(event_timestamp);

		REGISTER_CHAISCRIPT_VARIABLE(a_sensingid);

		REGISTER_CHAISCRIPT_VARIABLE(self_id);
		REGISTER_CHAISCRIPT_VARIABLE(self_iffcode);
		REGISTER_CHAISCRIPT_VARIABLE(a_iffcode);
		REGISTER_CHAISCRIPT_VARIABLE(b_iffcode);

		REGISTER_CHAISCRIPT_VARIABLE(sensorulidType);
		REGISTER_CHAISCRIPT_VARIABLE(entityulidType);
	}


	bool AgentScript::addChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, iagnt::ScriptEngineIdType _script_id, const std::string& scriptName, std::shared_ptr<tagChaiInstance> pChaiInstance)
	{
		if (!pChaiInstance) {
			return false;
		}
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			auto it = pchais->find(_script_id);
			if (it != pchais->end()) {
				// Script with this name already exists, replace it
				it->second = pChaiInstance;
			}
			else {
				// Add new script
				pchais->insert(std::make_pair(_script_id, pChaiInstance));
			}
			return true;
		}
		return false;
	};

	bool AgentScript::removeChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const std::string& scriptName)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			auto it = std::find_if(pchais->begin(),
				pchais->end(),
				[&scriptName](const std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>::value_type& vt) {
				return vt.second->m_script_name == scriptName;
			});
			if (it != pchais->end()) {
				pchais->erase(it);
				return true;
			}
		}
		return false;
	};

	bool AgentScript::removeChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const iagnt::ScriptEngineIdType& script_id)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			auto it = pchais->find(script_id);
			if (it != pchais->end())
			{
				pchais->erase(it);
				return true;
			}
		}
		return false;
	}

	std::optional<std::shared_ptr<tagChaiInstance>> AgentScript::getChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const std::string& scriptName)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			auto it = std::find_if(pchais->begin(),
				pchais->end(),
				[&scriptName](const std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>::value_type& vt) {
				return vt.second->m_script_name == scriptName;
			});
			if (it != pchais->end()) {
				return it->second;
			}
		}
		return std::nullopt;
	};


	std::optional<std::shared_ptr<tagChaiInstance>> AgentScript::getChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const iagnt::ScriptEngineIdType& script_id)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			auto it = pchais->find(script_id);
			if (it != pchais->end())
			{
				return it->second;
			}
		}
		return std::nullopt;
	}

	bool AgentScript::hasChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const std::string& scriptName)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			auto it = std::find_if(pchais->begin(),
				pchais->end(),
				[&scriptName](const std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>::value_type& vt) {
				return vt.second->m_script_name == scriptName;
			});
			return it != pchais->end();
		}
		return false;
	};

	bool AgentScript::hasChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const iagnt::ScriptEngineIdType& script_id)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			auto it = pchais->find(script_id);
			return it != pchais->end();
		}
		return false;
	}

	bool AgentScript::updateChaiScriptExpression(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const std::string& scriptName, const std::string& script_Expression)
	{
		auto scriptinstance = getChaiScript(_eScriptType, scriptName);
		if (scriptinstance.has_value() && scriptinstance.value())
		{
			scriptinstance.value()->updateExpression(script_Expression);
			return true;
		}
		return false;
	}
	bool AgentScript::updateChaiScriptExpression(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const iagnt::ScriptEngineIdType& script_id, const std::string& script_Expression)
	{
		auto scriptinstance = getChaiScript(_eScriptType, script_id);
		if (scriptinstance.has_value() && scriptinstance.value())
		{
			scriptinstance.value()->updateExpression(script_Expression);
			return true;
		}
		return false;
	}

	bool AgentScript::updateChaiScriptActived(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const std::string& scriptName, bool _activated)
	{
		auto scriptinstance = getChaiScript(_eScriptType, scriptName);
		if (scriptinstance.has_value() && scriptinstance.value())
		{
			scriptinstance.value()->update_script_activated(_activated);
			return true;
		}
		return false;
	}

	bool AgentScript::updateChaiScriptActived(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const iagnt::ScriptEngineIdType& script_id, bool _activated)
	{
		auto scriptinstance = getChaiScript(_eScriptType, script_id);
		if (scriptinstance.has_value() && scriptinstance.value())
		{
			scriptinstance.value()->update_script_activated(_activated);
			return true;
		}
		return false;
	}

	void AgentScript::clearChaiScripts(tagChaiInstance::E_SCRIPT_TYPE _eScriptType)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			pchais->clear();
		}
	};

	std::vector<iagnt::ScriptEngineIdType> AgentScript::listChaiScripts(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, bool activated_only/* = false*/)
	{
		std::vector<iagnt::ScriptEngineIdType> scriptNames;

		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = getChais(_eScriptType);
		if (pchais)
		{
			scriptNames.reserve(pchais->size());
			for (const auto& pair : *pchais)
			{
				if (pair.second->m_eScriptType == _eScriptType)
				{
					if (activated_only && !pair.second->script_activated())
					{
						continue;
					}
					scriptNames.push_back(pair.first);
				}
			}
		}
		return scriptNames;
	};

	std::shared_ptr<tagChaiInstance> AgentScript::createChaiScript(iagnt::AgentIdType _agent_id,iagnt::ScriptEngineIdType _script_id, const std::string& scriptName, const std::string& script_Expression, bool _activated, iagnt::InstagentScriptBase* pInstagentScriptBase, tagChaiInstance::E_SCRIPT_TYPE _eScriptType, bool bLoadFile)
	{
		if (!hasChaiScript(_eScriptType, _script_id))
		{
			try {
				std::shared_ptr<tagChaiInstance> pChaiScriptInstance = std::make_shared<tagChaiInstance>();
				if (pChaiScriptInstance)
				{
					//pChaiScriptInstance->m_script_id = _script_id;
					//pChaiScriptInstance->m_eScriptType = _eScriptType;
					//pChaiScriptInstance->m_script_name = scriptName;
					//pChaiScriptInstance->m_script_Expression = script_Expression;
					//pChaiScriptInstance->m_pInstagentScriptBase = pInstagentScriptBase;
					//pChaiScriptInstance->m_activated = _activated;
					//pChaiScriptInstance->m_pChaiScript = std::make_shared<chaiscript::ChaiScript>();
					//if (pChaiScriptInstance->m_pChaiScript)
					#if 0
					auto printf_objects = [](std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
					{
						if (nullptr == pChaiScriptInstance)
						{
							return;
				}

						chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
						if (nullptr == pChaiScript)
						{
							return;
						}
						std::stringstream buffer;
						buffer << "===== Global Objects =====\n";
						for (const auto& obj : pChaiScript->get_state().engine_state.m_global_objects) {
							buffer << "Object: " << obj.first /*<< " | Type: " << pChaiScript->eval<std::string>("type(" + obj.first + ").name()")*/ << "\n";
						}
						AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
					};
					printf_objects(&pChaiScriptInstance->m_pChaiScript);
					#endif
					{
						addChaiScript(_eScriptType, _script_id, scriptName, pChaiScriptInstance);
					}
				}
			}
			catch (const std::exception& e) {
				std::cerr << "Initialization exception: " << e.what() << std::endl;
			}
			//return getChaiScript(_eScriptType, _script_id).value();
		}
		auto ptr = getChaiScript(_eScriptType, _script_id);
		if (ptr.has_value() && ptr.value())
		{			
			ptr.value()->m_agent_id = _agent_id;
			ptr.value()->m_bLoadFile = bLoadFile;
			ptr.value()->m_script_id = _script_id;
			ptr.value()->m_eScriptType = _eScriptType;
			ptr.value()->m_script_name = scriptName;
			ptr.value()->updateExpression(script_Expression);
			ptr.value()->m_pInstagentScriptBase = pInstagentScriptBase;
			ptr.value()->update_script_activated(_activated);
			ptr.value()->get_script_info();
			return ptr.value();
		}
		return nullptr;
	};


	std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* AgentScript::getChais(tagChaiInstance::E_SCRIPT_TYPE _eScriptType)
	{
		std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* pchais = nullptr;
		switch (_eScriptType)
		{
		case tagChaiInstance::E_SCRIPT_TYPE_ACTION:
		{
			pchais = &m_actionchais;
		}
		break;
		case tagChaiInstance::E_SCRIPT_TYPE_OODA:
		{
			pchais = &m_oodachais;
		}
		break;
		case tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE:
		{
			pchais = &m_scenarioLifechais;
		}
		break;
		case tagChaiInstance::E_SCRIPT_TYPE_EVALUATE:
		{
			pchais = &m_evaluatechais;
		}
		break;
		default:break;
		}
		return pchais;
	}

	void AgentScript::reevaluate_callback(iagnt::ScriptEngineIdType _script_id, iagnt::InstagentScriptBase* m_pInstagentScriptBase)
	{
	}
	void AgentScript::printf_actions(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		std::ostringstream ss;
		ss << "**********************************************actions********************************************** " << m_actionchais.size() << "\n";

		auto itor = m_actionchais.begin();
		while (itor != m_actionchais.end())
		{
			if (itor->second)
			{
				ss << "scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " expression:\n" << itor->second->expression() << "\n";
			}
			itor++;
		}
		ss << "**********************************************actions**********************************************\n";
		AgentHandleProcessorPool::instance().script_trace_print(ss.str(), pChaiScriptInstance.get());
	}

	void AgentScript::printf_oodas(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		std::ostringstream ss;
		ss << "**********************************************oodas********************************************** " << m_oodachais.size() << "\n";

		auto itor = m_oodachais.begin();
		while (itor != m_oodachais.end())
		{
			if (itor->second)
			{
				ss << "scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " expression:\n" << itor->second->expression() << "\n";
			}
			itor++;
		}
		ss << "**********************************************oodas**********************************************\n";
		AgentHandleProcessorPool::instance().script_trace_print(ss.str(), pChaiScriptInstance.get());
	}

	void AgentScript::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		printf_actions(pChaiScriptInstance);
		printf_oodas(pChaiScriptInstance);
	}

	void AgentScript::printf_objects(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
		if (nullptr == pChaiScript)
		{
			return;
		}
		// 打印所有全局变量和函数
		std::stringstream buffer;
		buffer << "===== Global Objects =====\n";
		for (const auto& obj : pChaiScript->get_state().engine_state.m_global_objects) {
			buffer << "Object: " << obj.first /*<< " | Type: " << pChaiScript->eval<std::string>("type(" + obj.first + ").name()")*/ << "\n";
		}
		AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
	}

	void AgentScript::printf_funcs(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
		if (nullptr == pChaiScript)
		{
			return;
		}
		// 打印所有全局函数
		std::stringstream buffer;
		buffer << "===== Global Functions =====\n";
		for (const auto& func : pChaiScript->get_state().engine_state.m_functions) {
			buffer << "Function: " << func.first << "\n";
		}
		AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
	}

	void AgentScript::printf_all(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
		if (nullptr == pChaiScript)
		{
			return;
		}
		// 打印所有全局函数
		std::stringstream buffer;
		buffer << "===== Script all =====\n";
		buffer << pChaiScript->eval<std::string>("dump_system()") << "\n";
		AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
	}

	bool AgentScript::engage(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		return true;
	}

	void AgentScript::initAgent(iagnt::Instagent* pAgent)
	{
		auto readFileToString = [](const std::string& filename)->std::string {
			std::ifstream file(filename);
			if (!file) {
				throw std::runtime_error("无法打开文件: " + filename);
			}

			std::stringstream buffer;
			buffer << file.rdbuf();
			return buffer.str();
		};
		auto axnids = pAgent->axn_ids_ordered();
		for (int i = 0; i < axnids.size(); i++)
		{
			auto scriptid = axnids.at(i);
			auto paxn = pAgent->axn_or_null(scriptid);
			auto expression = paxn->expression();
			if (!expression.isEmpty() && paxn->axnActivated())
			{
				paxn->set_agent_script(this);

				std::string script_Expression;
				bool bLoadFile = false;
				if (expression.contains(".chai"))
				{
#if 0
					script_Expression = readFileToString(paxn->axnExpression_.at(0).toStdString());
#else
					script_Expression = paxn->axnExpression_.at(0).toStdString();
					bLoadFile = true;
#endif
				}
				else
				{
					script_Expression = expression.toStdString();
				}
				createChaiScript(pAgent->agentId(),scriptid, paxn->axnKeyword().toStdString(), script_Expression, paxn->axnActivated(), paxn, tagChaiInstance::E_SCRIPT_TYPE_ACTION, bLoadFile);
			}
		}
		auto oodaids = pAgent->ooda_ids_ordered();
		for (int i = 0; i < oodaids.size(); i++)
		{
			auto scriptid = oodaids.at(i);
			auto pooda = pAgent->ooda_or_null(scriptid);
			auto expression = pooda->expression();
			if (!expression.isEmpty() && pooda->oodaActivated())
			{
				pooda->set_agent_script(this);
				std::string script_Expression;
				bool bLoadFile = false;
				if (expression.contains(".chai"))
				{
#if 0
					script_Expression = readFileToString(paxn->axnExpression_.at(0).toStdString());
#else
					script_Expression = pooda->oodaScript_.at(0).toStdString();
					bLoadFile = true;
#endif
				}
				else
				{
					script_Expression = expression.toStdString();
				}
				createChaiScript(pAgent->agentId(), scriptid, "", script_Expression, pooda->oodaActivated(), pooda, tagChaiInstance::E_SCRIPT_TYPE_OODA, bLoadFile);
			}
		}
		//printf();
	}



	AgentHandle::AgentHandle()
		:m_pAgent(nullptr)
	{
		m_AgentSpaceManager.init(&m_Variables,&m_Waypointpacks, &m_ActionsVariables, &m_Pois);
	}

	AgentHandle::~AgentHandle()
	{
		clearVariables();
		clearActionsVariables();
	}

	void AgentHandle::clearVariables()
	{
		//QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
#ifdef USING_ONE_SAPCE
		auto itor = m_Variables.begin();
		while (itor != m_Variables.end())
		{
			itor->second.release();
			itor++;
		}
#endif
		m_Variables.clear();
	}

	void AgentHandle::clearActionsVariables()
	{
		//QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
#ifdef USING_ONE_SAPCE
		auto itor = m_ActionsVariables.begin();
		while (itor != m_ActionsVariables.end())
		{
			auto itor2 = itor->second.begin();
			while (itor2 != itor->second.end())
			{
				itor2->second.release();
				itor2++;
			}
			itor++;
		}
#endif
		m_ActionsVariables.clear();
	}


	void AgentHandle::clearActionsVariables(const std::string& actionname)
	{
#ifdef USING_ONE_SAPCE
		auto itor = m_ActionsVariables.find(actionname);
		if (itor != m_ActionsVariables.end())
		{
			auto itor2 = itor->second.begin();
			while (itor2 != itor->second.end())
			{
				itor2->second.release();
				itor2++;
			}
			m_ActionsVariables.erase(itor);
		}
#endif
	}


	void AgentHandle::reset()
	{
		clearVariables();
		clearActionsVariables();
		m_Event.reset();
	}

	void AgentHandle::registerVariablesToChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}
		{
			//QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
			auto itor = m_Variables.begin();
			while (itor != m_Variables.end())
			{
				itor->second.registerChaiScript(pChaiScriptInstance);
				itor++;
			}
		}
	}
	void AgentHandle::registerVariablesChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		VariablesSpace::AgentHandle::registerDataTypeChaiScript(pChaiScriptInstance);
	}

	void AgentHandle::registerChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		VariablesSpace::AgentHandle::registerDataTypeChaiScript(pChaiScriptInstance);
		if (pChaiScriptInstance->m_eScriptType == tagChaiInstance::E_SCRIPT_TYPE_ACTION)
		{
			auto itor = m_ActionsVariables.find(pChaiScriptInstance->m_script_name);
			if (itor != m_ActionsVariables.end())
			{
				auto itor2 = itor->second.begin();
				while (itor2 != itor->second.end())
				{
					itor2->second.registerChaiScript(pChaiScriptInstance);
					itor2++;
				}
			}
		}
	}

	void AgentHandle::registerEvaluateChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		if (pChaiScriptInstance->m_eScriptType == tagChaiInstance::E_SCRIPT_TYPE_EVALUATE)
		{
			chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
			registerVariablesToChaiScript(pChaiScriptInstance);
			register_normal_func<int>(pChaiScriptInstance);
			register_normal_func<long>(pChaiScriptInstance);
			register_normal_func<long long>(pChaiScriptInstance);
			register_normal_func<unsigned>(pChaiScriptInstance);
			register_normal_func<unsigned long>(pChaiScriptInstance);
			register_normal_func<unsigned long long>(pChaiScriptInstance);
			register_normal_func<float>(pChaiScriptInstance);
			register_normal_func<double>(pChaiScriptInstance);
			register_normal_func<long double>(pChaiScriptInstance);

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const std::string& val) -> void { AgentHandleProcessorPool::instance().script_trace_print(val, pChaiScriptInstance.get(),false); }), "print_no_newline");
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			registerMathFuncChaiScript(pChaiScriptInstance);
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//EventVariables::registerDataTypeChaiScript(pChaiScriptInstance);
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			DATATYPE_POSITION::registerDataTypeChaiScript(pChaiScriptInstance);
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			DATATYPE_LOCATION::registerDataTypeChaiScript(pChaiScriptInstance);
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			DATATYPE_ATTITUDE::registerDataTypeChaiScript(pChaiScriptInstance);
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			DATATYPE_WAYPOINT::registerDataTypeChaiScript(pChaiScriptInstance);
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			StateSpace::registerDataTypeChaiScript(pChaiScriptInstance);

			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::user_type<AgentHandle>(), "AgentHandle");
			pChaiScript->add(chaiscript::constructor<AgentHandle()>(), "AgentHandle");

			pChaiScript->add_global(chaiscript::var(pChaiScriptInstance->m_script_id), "script_id");
			pChaiScript->add_global(chaiscript::var(pChaiScriptInstance->m_script_name), "script_name");
			pChaiScript->add_global(chaiscript::var(pChaiScriptInstance->m_script_Expression), "script_expression");

			pChaiScript->add(chaiscript::fun(&AgentHandle::m_Variables), "variables");
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf(pChaiScriptInstance); }), "print");
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](AgentHandle& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
			pChaiScript->add(chaiscript::fun(&AgentHandle::to_string), "to_string");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](AgentHandle& handle) ->void {handle.printf_variables(pChaiScriptInstance); }), "printf_variables");
			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			registerDtoFuncChaiScript(pChaiScriptInstance);
			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


			pChaiScript->add(chaiscript::user_type<tagSqlExecItem>(), "SqlExecItem");
			pChaiScript->add(chaiscript::constructor<tagSqlExecItem()>(), "SqlExecItem");


			pChaiScript->add(chaiscript::constructor<tagSqlExecItem(const tagSqlExecItem&)>(), "SqlExecItem");
			pChaiScript->add(chaiscript::fun(static_cast<tagSqlExecItem & (tagSqlExecItem::*)(const tagSqlExecItem&)>(&tagSqlExecItem::operator=)), "=");
			pChaiScript->add(chaiscript::fun(static_cast<bool (tagSqlExecItem::*)(const tagSqlExecItem&) const>(&tagSqlExecItem::operator==)), "==");
			pChaiScript->add(chaiscript::fun(static_cast<bool (tagSqlExecItem::*)(const tagSqlExecItem&) const>(&tagSqlExecItem::operator!=)), "!=");
			pChaiScript->add(chaiscript::fun(static_cast<std::string(tagSqlExecItem::*)() const>(&tagSqlExecItem::to_string)), "to_string");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](tagSqlExecItem& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");


			pChaiScript->add(chaiscript::user_type<tagSqlResultItem>(), "SqlResultItem");
			pChaiScript->add(chaiscript::constructor<tagSqlResultItem()>(), "SqlResultItem");


			pChaiScript->add(chaiscript::constructor<tagSqlResultItem(const tagSqlResultItem&)>(), "SqlResultItem");
			pChaiScript->add(chaiscript::fun(static_cast<tagSqlResultItem & (tagSqlResultItem::*)(const tagSqlResultItem&)>(&tagSqlResultItem::operator=)), "=");
			pChaiScript->add(chaiscript::fun(static_cast<bool (tagSqlResultItem::*)(const tagSqlResultItem&) const>(&tagSqlResultItem::operator==)), "==");
			pChaiScript->add(chaiscript::fun(static_cast<bool (tagSqlResultItem::*)(const tagSqlResultItem&) const>(&tagSqlResultItem::operator!=)), "!=");
			pChaiScript->add(chaiscript::fun(static_cast<std::string(tagSqlResultItem::*)() const>(&tagSqlResultItem::to_string)), "to_string");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](tagSqlResultItem& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");

			pChaiScript->add(chaiscript::fun(&tagSqlExecItem::sql), "sql");
			pChaiScript->add(chaiscript::fun(&tagSqlExecItem::ret_val), "sql_result");
			pChaiScript->add(chaiscript::fun(&tagSqlResultItem::result), "result");

			pChaiScript->add(chaiscript::fun([](tagSqlExecItem& l, size_t i) {return l[i]; }), "[]");
			pChaiScript->add(chaiscript::fun([](tagSqlExecItem& l) {return l.size(); }), "size");
			pChaiScript->add(chaiscript::fun([](tagSqlResultItem& m, const std::string& k) {return m[k]; }), "[]");

			register_list<tagSqlResultItem>(pChaiScriptInstance, "DATATYPE_SQLRESULTITEM_LIST");
			register_vector<tagSqlResultItem>(pChaiScriptInstance, "DATATYPE_SQLRESULTITEM_VECTOR");
			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const std::list<DATATYPE_MAP_S2S>& val) -> void {std::stringstream buffer; buffer << container_to_string(val); AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get()); }), "print");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const std::vector<DATATYPE_MAP_S2S>& val) -> void {std::stringstream buffer; buffer << container_to_string(val); AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get()); }), "print");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const tagSqlExecItem& val) -> void {val.printf(pChaiScriptInstance); }), "print");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const tagSqlResultItem& val) -> void {val.printf(pChaiScriptInstance); }), "print");


			/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

			{
				chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

				chaiscript::utility::add_class<E_EVENT_MODE>(*m,
					"E_EVENT_MODE",
					{
						REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_NULL),
						REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_ADD),
						REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_REMOVE),
						REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_UPDATE)
					}
				);

				pChaiScript->add(m);


				pChaiScript->add(chaiscript::fun([](const E_EVENT_MODE& val) -> std::string
				{
					std::string str;
					switch (val)
					{
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_NULL);
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_ADD);
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_REMOVE);
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_UPDATE);
					default:
						break;
					}
					return str;
				}), "to_string");

				pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_EVENT_MODE& val) -> void
				{
					std::string str;
					switch (val)
					{
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_NULL);
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_ADD);
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_REMOVE);
						GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_UPDATE);
					default:
						break;
					}
					AgentHandleProcessorPool::instance().script_trace_print(str,pChaiScriptInstance.get());
				}), "print");
			}
			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			{
				chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

				chaiscript::utility::add_class<E_WAVE_PTY_USAGE_TYPE>(*m,
					"E_WAVE_PTY_USAGE_TYPE",
					{
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_UNDEFINED),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_ECHOSENSE),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_INTFERNCE),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_SUPRESSOR),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_LASERBURN),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_VIBRATION),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_MCRWVBURN),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_SHOCKWAVE),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_DETECTION),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_EXPLOSION),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_SPACEOVLP),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE___COMM___),
						REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE__INFRARED)
					}
				);

				pChaiScript->add(m);


				pChaiScript->add(chaiscript::fun([](const E_WAVE_PTY_USAGE_TYPE& val) -> std::string
				{
					std::string str;
					switch (val)
					{
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_UNDEFINED);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_ECHOSENSE);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_INTFERNCE);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SUPRESSOR);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_LASERBURN);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_VIBRATION);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_MCRWVBURN);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SHOCKWAVE);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_DETECTION);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_EXPLOSION);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SPACEOVLP);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE___COMM___);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE__INFRARED)
					default:
						break;
					}
					return str;
				}), "to_string");

				pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_WAVE_PTY_USAGE_TYPE& val) -> void
				{
					std::string str;
					switch (val)
					{
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_UNDEFINED);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_ECHOSENSE);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_INTFERNCE);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SUPRESSOR);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_LASERBURN);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_VIBRATION);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_MCRWVBURN);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SHOCKWAVE);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_DETECTION);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_EXPLOSION);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SPACEOVLP);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE___COMM___);
						GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE__INFRARED)
					default:
						break;
					}
					AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
				}), "print");
			}
			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& sqlstr) {
				return DataBaseEvaluateManager::getInstance().exec_sql(sqlstr);
			}), "eval");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode, const DATATYPE_STRING& actionkeyword) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_target_agent_action_count(QString::fromStdString(iffcode), QString::fromStdString(actionkeyword));
			}), "eval_action_count");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode, const DATATYPE_STRING& actionkeyword) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_target_agent_action_timestamp(QString::fromStdString(iffcode), QString::fromStdString(actionkeyword));
			}), "eval_action_timestamp");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode, const DATATYPE_STRINGS& oodatypes_) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_count(QString::fromStdString(iffcode), oodatypes);
			}), "eval_ooda_count");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode, const DATATYPE_STRINGS& oodatypes_, int index = 1) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_index(QString::fromStdString(iffcode), oodatypes, index);
			}), "eval_ooda_index");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_detect_times(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type_a = 2,int fbb_event_type_b = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_REMOVE, E_EVENT_MODE fbb_event_type_b = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_times(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type_a, (int)fbb_event_type_b);
			}), "eval_o1_timestamp");
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_REMOVE) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_times(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type_a, (int)E_EVENT_MODE_ADD);
			}), "eval_o1_timestamp");
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_times(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)E_EVENT_MODE_REMOVE, (int)E_EVENT_MODE_ADD);
			}), "eval_o1_timestamp");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_detect_totaltime(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type_a = 2,int fbb_event_type_b = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_REMOVE, E_EVENT_MODE fbb_event_type_b = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_totaltime(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type_a, (int)fbb_event_type_b);
			}), "eval_o1_duration");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_REMOVE) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_totaltime(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type_a, (int)E_EVENT_MODE_ADD);
			}), "eval_o1_duration");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_totaltime(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)E_EVENT_MODE_REMOVE, (int)E_EVENT_MODE_ADD);
			}), "eval_o1_duration");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_detect_time_index(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type = 1,int index = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD, int index = 1) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_time_index(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type, index);
			}), "sql_exec_get_detect_time_index");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_time_index(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type, 1);
			}), "sql_exec_get_detect_time_index");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_time_index(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, (int)E_EVENT_MODE_ADD, 1);
			}), "sql_exec_get_detect_time_index");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_detect_index_time_with_action(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage, const QString &iffcode, const QString &actionkeyword,int fbb_event_type = 1,int index = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode, const DATATYPE_STRING& actionkeyword, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD, int index = 1) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_index_time_with_action(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, QString::fromStdString(iffcode), QString::fromStdString(actionkeyword), (int)fbb_event_type, index);
			}), "sql_exec_get_detect_index_time_with_action");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode, const DATATYPE_STRING& actionkeyword, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_index_time_with_action(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, QString::fromStdString(iffcode), QString::fromStdString(actionkeyword), (int)fbb_event_type, 1);
			}), "sql_exec_get_detect_index_time_with_action");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode, const DATATYPE_STRING& actionkeyword) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_index_time_with_action(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, QString::fromStdString(iffcode), QString::fromStdString(actionkeyword), (int)E_EVENT_MODE_ADD, 1);
			}), "sql_exec_get_detect_index_time_with_action");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_detect_index_time_with_ooda(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage, const QString &iffcode, const QString &ooda_type,int fbb_event_type = 1,int index = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode, const DATATYPE_STRING& ooda_type, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD, int index = 1) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_index_time_with_ooda(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, QString::fromStdString(iffcode), QString::fromStdString(ooda_type), (int)fbb_event_type, index);
			}), "sql_exec_get_detect_index_time_with_ooda");
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode, const DATATYPE_STRING& ooda_type, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_index_time_with_ooda(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, QString::fromStdString(iffcode), QString::fromStdString(ooda_type), (int)fbb_event_type, 1);
			}), "sql_exec_get_detect_index_time_with_ooda");
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode, const DATATYPE_STRING& ooda_type) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detect_index_time_with_ooda(QString::fromStdString(iffcode_a), QString::fromStdString(iffcode_b), (UINT8)usage, QString::fromStdString(iffcode), QString::fromStdString(ooda_type), (int)E_EVENT_MODE_ADD, 1);
			}), "sql_exec_get_detect_index_time_with_ooda");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_action_action_intervaltime(const QString &iffcode_a, const QString &actionkeyword_a,const QString &iffcode_b, const QString &actionkeyword_b);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRING& actionkeyword_a, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRING& actionkeyword_b) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_action_action_intervaltime(QString::fromStdString(iffcode_a), QString::fromStdString(actionkeyword_a), QString::fromStdString(iffcode_b), QString::fromStdString(actionkeyword_b));
			}), "sql_exec_get_action_action_intervaltime");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_ooda_action_intervaltime(const QString &iffcode_a, const QStringList &oodatypes,const QString &iffcode_b, const QString &actionkeyword,int oodaindex = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRING& actionkeyword, int oodaindex = 1) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_action_intervaltime(QString::fromStdString(iffcode_a), oodatypes, QString::fromStdString(iffcode_b), QString::fromStdString(actionkeyword), oodaindex);
			}), "sql_exec_get_ooda_action_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRING& actionkeyword) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_action_intervaltime(QString::fromStdString(iffcode_a), oodatypes, QString::fromStdString(iffcode_b), QString::fromStdString(actionkeyword), 1);
			}), "sql_exec_get_ooda_action_intervaltime");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_ooda_detectevent_intervaltime(const QString &iffcode_a, const QStringList &oodatypes,const QString &iffcode_m,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type = 1,int oodaindex = 1,int detectindex = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_, const DATATYPE_STRING& iffcode_m, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD, int oodaindex = 1, int detectindex = 1) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_detectevent_intervaltime(QString::fromStdString(iffcode_a), oodatypes, QString::fromStdString(iffcode_m), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type, oodaindex, detectindex);
			}), "sql_exec_get_ooda_detectevent_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_, const DATATYPE_STRING& iffcode_m, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD, int oodaindex = 1) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_detectevent_intervaltime(QString::fromStdString(iffcode_a), oodatypes, QString::fromStdString(iffcode_m), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type, oodaindex, 1);
			}), "sql_exec_get_ooda_detectevent_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_, const DATATYPE_STRING& iffcode_m, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_detectevent_intervaltime(QString::fromStdString(iffcode_a), oodatypes, QString::fromStdString(iffcode_m), QString::fromStdString(iffcode_b), (UINT8)usage, (int)fbb_event_type, 1, 1);
			}), "sql_exec_get_ooda_detectevent_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_, const DATATYPE_STRING& iffcode_m, const DATATYPE_STRING& iffcode_b, const E_WAVE_PTY_USAGE_TYPE& usage) {
				QStringList oodatypes;
				oodatypes.reserve(oodatypes_.size());
				auto itor = oodatypes_.begin();
				while (itor != oodatypes_.end())
				{
					oodatypes.push_back(QString::fromStdString(*itor));
					itor++;
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_detectevent_intervaltime(QString::fromStdString(iffcode_a), oodatypes, QString::fromStdString(iffcode_m), QString::fromStdString(iffcode_b), (UINT8)usage, (int)E_EVENT_MODE_ADD, 1, 1);
			}), "sql_exec_get_ooda_detectevent_intervaltime");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_detectevent_action_intervaltime(const QString &iffcode_m,const QString &iffcode_n, const UINT8 &usage,const QString &iffcode_b, const QString &actionkeyword,int fbb_event_type = 1,int detectindex = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m, const DATATYPE_STRING& iffcode_n, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRING& actionkeyword, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD, int detectindex = 1) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_action_intervaltime(QString::fromStdString(iffcode_m), QString::fromStdString(iffcode_n), (UINT8)usage, QString::fromStdString(iffcode_b), QString::fromStdString(actionkeyword), (int)fbb_event_type, detectindex);
			}), "sql_exec_get_detectevent_action_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m, const DATATYPE_STRING& iffcode_n, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRING& actionkeyword, E_EVENT_MODE fbb_event_type = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_action_intervaltime(QString::fromStdString(iffcode_m), QString::fromStdString(iffcode_n), (UINT8)usage, QString::fromStdString(iffcode_b), QString::fromStdString(actionkeyword), (int)fbb_event_type, 1);
			}), "sql_exec_get_detectevent_action_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m, const DATATYPE_STRING& iffcode_n, const E_WAVE_PTY_USAGE_TYPE& usage, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRING& actionkeyword) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_action_intervaltime(QString::fromStdString(iffcode_m), QString::fromStdString(iffcode_n), (UINT8)usage, QString::fromStdString(iffcode_b), QString::fromStdString(actionkeyword), (int)E_EVENT_MODE_ADD, 1);
			}), "sql_exec_get_detectevent_action_intervaltime");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_detectevent_detectevent_intervaltime(const QString &iffcode_m_a,const QString &iffcode_n_a, const UINT8 &usage_a,const QString &iffcode_m_b,const QString &iffcode_n_b, const UINT8 &usage_b,int fbb_event_type_a = 1,int fbb_event_type_b = 1,int detectindex_a = 1,int detectindex_b = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m_a, const DATATYPE_STRING& iffcode_n_a, const E_WAVE_PTY_USAGE_TYPE& usage_a, const DATATYPE_STRING& iffcode_m_b, const DATATYPE_STRING& iffcode_n_b, const E_WAVE_PTY_USAGE_TYPE& usage_b, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_ADD, E_EVENT_MODE fbb_event_type_b = E_EVENT_MODE_ADD, int detectindex_a = 1, int detectindex_b = 1) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_detectevent_intervaltime(QString::fromStdString(iffcode_m_a), QString::fromStdString(iffcode_n_a), (UINT8)usage_a, QString::fromStdString(iffcode_m_b), QString::fromStdString(iffcode_n_b), (UINT8)usage_b, (int)fbb_event_type_a, (int)fbb_event_type_b, detectindex_a, detectindex_b);
			}), "sql_exec_get_detectevent_detectevent_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m_a, const DATATYPE_STRING& iffcode_n_a, const E_WAVE_PTY_USAGE_TYPE& usage_a, const DATATYPE_STRING& iffcode_m_b, const DATATYPE_STRING& iffcode_n_b, const E_WAVE_PTY_USAGE_TYPE& usage_b, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_ADD, E_EVENT_MODE fbb_event_type_b = E_EVENT_MODE_ADD, int detectindex_a = 1) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_detectevent_intervaltime(QString::fromStdString(iffcode_m_a), QString::fromStdString(iffcode_n_a), (UINT8)usage_a, QString::fromStdString(iffcode_m_b), QString::fromStdString(iffcode_n_b), (UINT8)usage_b, (int)fbb_event_type_a, (int)fbb_event_type_b, detectindex_a, 1);
			}), "sql_exec_get_detectevent_detectevent_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m_a, const DATATYPE_STRING& iffcode_n_a, const E_WAVE_PTY_USAGE_TYPE& usage_a, const DATATYPE_STRING& iffcode_m_b, const DATATYPE_STRING& iffcode_n_b, const E_WAVE_PTY_USAGE_TYPE& usage_b, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_ADD, E_EVENT_MODE fbb_event_type_b = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_detectevent_intervaltime(QString::fromStdString(iffcode_m_a), QString::fromStdString(iffcode_n_a), (UINT8)usage_a, QString::fromStdString(iffcode_m_b), QString::fromStdString(iffcode_n_b), (UINT8)usage_b, (int)fbb_event_type_a, (int)fbb_event_type_b, 1, 1);
			}), "sql_exec_get_detectevent_detectevent_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m_a, const DATATYPE_STRING& iffcode_n_a, const E_WAVE_PTY_USAGE_TYPE& usage_a, const DATATYPE_STRING& iffcode_m_b, const DATATYPE_STRING& iffcode_n_b, const E_WAVE_PTY_USAGE_TYPE& usage_b, E_EVENT_MODE fbb_event_type_a = E_EVENT_MODE_ADD) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_detectevent_intervaltime(QString::fromStdString(iffcode_m_a), QString::fromStdString(iffcode_n_a), (UINT8)usage_a, QString::fromStdString(iffcode_m_b), QString::fromStdString(iffcode_n_b), (UINT8)usage_b, (int)fbb_event_type_a, (int)E_EVENT_MODE_ADD, 1, 1);
			}), "sql_exec_get_detectevent_detectevent_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_m_a, const DATATYPE_STRING& iffcode_n_a, const E_WAVE_PTY_USAGE_TYPE& usage_a, const DATATYPE_STRING& iffcode_m_b, const DATATYPE_STRING& iffcode_n_b, const E_WAVE_PTY_USAGE_TYPE& usage_b) {
				return DataBaseEvaluateManager::getInstance().sql_exec_get_detectevent_detectevent_intervaltime(QString::fromStdString(iffcode_m_a), QString::fromStdString(iffcode_n_a), (UINT8)usage_a, QString::fromStdString(iffcode_m_b), QString::fromStdString(iffcode_n_b), (UINT8)usage_b, (int)E_EVENT_MODE_ADD, (int)E_EVENT_MODE_ADD, 1, 1);
			}), "sql_exec_get_detectevent_detectevent_intervaltime");

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//tagSqlExecItem sql_exec_get_ooda_ooda_intervaltime(const QString &iffcode_a, const QStringList &oodatypes_a,const QString &iffcode_b, const QStringList &oodatypes_b,int oodaindex_a = 1,int oodaindex_b = 1);
			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_a_, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRINGS& oodatypes_b_, int oodaindex_a = 1, int oodaindex_b = 1) {
				QStringList oodatypes_a;
				{
					oodatypes_a.reserve(oodatypes_a_.size());
					auto itor = oodatypes_a_.begin();
					while (itor != oodatypes_a_.end())
					{
						oodatypes_a.push_back(QString::fromStdString(*itor));
						itor++;
					}
				}

				QStringList oodatypes_b;
				{
					oodatypes_b.reserve(oodatypes_b_.size());
					auto itor = oodatypes_b_.begin();
					while (itor != oodatypes_b_.end())
					{
						oodatypes_b.push_back(QString::fromStdString(*itor));
						itor++;
					}
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_ooda_intervaltime(QString::fromStdString(iffcode_a), oodatypes_a, QString::fromStdString(iffcode_b), oodatypes_b, oodaindex_a, oodaindex_b);
			}), "sql_exec_get_ooda_ooda_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_a_, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRINGS& oodatypes_b_, int oodaindex_a = 1) {
				QStringList oodatypes_a;
				{
					oodatypes_a.reserve(oodatypes_a_.size());
					auto itor = oodatypes_a_.begin();
					while (itor != oodatypes_a_.end())
					{
						oodatypes_a.push_back(QString::fromStdString(*itor));
						itor++;
					}
				}

				QStringList oodatypes_b;
				{
					oodatypes_b.reserve(oodatypes_b_.size());
					auto itor = oodatypes_b_.begin();
					while (itor != oodatypes_b_.end())
					{
						oodatypes_b.push_back(QString::fromStdString(*itor));
						itor++;
					}
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_ooda_intervaltime(QString::fromStdString(iffcode_a), oodatypes_a, QString::fromStdString(iffcode_b), oodatypes_b, oodaindex_a, 1);
			}), "sql_exec_get_ooda_ooda_intervaltime");

			pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& iffcode_a, const DATATYPE_STRINGS& oodatypes_a_, const DATATYPE_STRING& iffcode_b, const DATATYPE_STRINGS& oodatypes_b_) {
				QStringList oodatypes_a;
				{
					oodatypes_a.reserve(oodatypes_a_.size());
					auto itor = oodatypes_a_.begin();
					while (itor != oodatypes_a_.end())
					{
						oodatypes_a.push_back(QString::fromStdString(*itor));
						itor++;
					}
				}

				QStringList oodatypes_b;
				{
					oodatypes_b.reserve(oodatypes_b_.size());
					auto itor = oodatypes_b_.begin();
					while (itor != oodatypes_b_.end())
					{
						oodatypes_b.push_back(QString::fromStdString(*itor));
						itor++;
					}
				}
				return DataBaseEvaluateManager::getInstance().sql_exec_get_ooda_ooda_intervaltime(QString::fromStdString(iffcode_a), oodatypes_a, QString::fromStdString(iffcode_b), oodatypes_b, 1, 1);
			}), "sql_exec_get_ooda_ooda_intervaltime");


			///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([](const tagSqlExecItem& ret, const std::string& keyword) {
				int val = 0;
				if (!ret.ret_val.empty())
				{
					const std::string& valstr = ret.ret_val.begin()->result.at(keyword);
					if (!valstr.empty())
					{
						val = QString::fromStdString(valstr).toInt();
					}
				}
				return val;
			}), "distill_val_int");


			pChaiScript->add(chaiscript::fun([](const tagSqlExecItem& ret, const std::string& keyword) {
				double val = 0.0;
				if (!ret.ret_val.empty())
				{
					const std::string& valstr = ret.ret_val.begin()->result.at(keyword);
					if (!valstr.empty())
					{
						val = QString::fromStdString(valstr).toDouble();
					}
				}
				return val;
			}), "distill_val_double");


			pChaiScript->add(chaiscript::fun([](const tagSqlExecItem& ret) {
				double val = 0.0;
				if (!ret.ret_val.empty())
				{
					const std::string& valstr = ret.ret_val.begin()->result.at("COUNT(*)");
					if (!valstr.empty())
					{
						val = QString::fromStdString(valstr).toDouble();
					}
				}
				return val;
			}), "distill_val_count");

			pChaiScript->add(chaiscript::fun([](const tagSqlExecItem& ret) {
				double val = 0.0;
				if (!ret.ret_val.empty())
				{
					const std::string& valstr = ret.ret_val.begin()->result.at("timestamp_interval");
					if (!valstr.empty())
					{
						val = QString::fromStdString(valstr).toDouble();
					}
				}
				return val;
			}), "distill_val_timestamp_interval");

			

			////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const std::string& title) -> double {
				double val = 0.0;
				auto value = handle.m_AgentSpaceManager.getVariable<VariablesSpace::DATATYPE_NUMERICAL>(title);
				if (value.has_value())
				{
					val = value.value().get();
				}
				return val;
			}), "get_item_result");

			pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const std::string& title, const double& val)->bool {
				return handle.m_AgentSpaceManager.updateVariable<VariablesSpace::DATATYPE_NUMERICAL>(title, val);
			}), "set_item_result");

		}
#if 0
		auto printf_objects = [](std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
		{
			// 打印所有全局变量和函数
			std::stringstream buffer;
			buffer << "===== Global Objects =====\n";
			for (const auto& obj : pChaiScript->get_state().engine_state.m_global_objects) {
				buffer << "Object: " << obj.first /*<< " | Type: " << pChaiScript->eval<std::string>("type(" + obj.first + ").name()")*/ <<"\n";
			}
			AgentHandleProcessorPool::instance().script_trace_print(buffer.str());
		};
		printf_objects(&pChaiScriptInstance->m_pChaiScript);
#endif
	}

	void AgentHandle::registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}



		register_normal_func<int>(pChaiScriptInstance);
		register_normal_func<long>(pChaiScriptInstance);
		register_normal_func<long long>(pChaiScriptInstance);
		register_normal_func<unsigned>(pChaiScriptInstance);
		register_normal_func<unsigned long>(pChaiScriptInstance);
		register_normal_func<unsigned long long>(pChaiScriptInstance);
		register_normal_func<float>(pChaiScriptInstance);
		register_normal_func<double>(pChaiScriptInstance);
		register_normal_func<long double>(pChaiScriptInstance);

		chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
		if (nullptr == pChaiScript)
		{
			return;
		}
		//pChaiScript->add(chaiscript::fun([](const std::string& val) -> void { AgentHandleProcessorPool::instance().script_trace_print(val); }), "print");
		pChaiScript->add(chaiscript::fun([&pChaiScriptInstance](const std::string& val) -> void { AgentHandleProcessorPool::instance().script_trace_print(val, pChaiScriptInstance.get(),false); }), "print_no_newline");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		EventVariables::registerDataTypeChaiScript(pChaiScriptInstance);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		DATATYPE_POSITION::registerDataTypeChaiScript(pChaiScriptInstance);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		DATATYPE_LOCATION::registerDataTypeChaiScript(pChaiScriptInstance);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		DATATYPE_ATTITUDE::registerDataTypeChaiScript(pChaiScriptInstance);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		DATATYPE_WAYPOINT::registerDataTypeChaiScript(pChaiScriptInstance);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		StateSpace::registerDataTypeChaiScript(pChaiScriptInstance);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		registerMathFuncChaiScript(pChaiScriptInstance);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		registerAgentVariablesChaiScript(pChaiScriptInstance);
		registerAgentFuncChaiScript(pChaiScriptInstance);

		registerProtocFuncChaiScript(pChaiScriptInstance);
		registerFormationFuncChaiScript(pChaiScriptInstance);

		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		registerDtoFuncChaiScript(pChaiScriptInstance);
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		registerEnumDataTypeChaiScript(pChaiScriptInstance);
	}

	void AgentHandle::registerEnumDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
	{
		if (nullptr == pChaiScriptInstance)
		{
			return;
		}

		chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
		if (nullptr == pChaiScript)
		{
			return;
		}
		{
			chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

			chaiscript::utility::add_class<E_DYN_SHIFT_OPTION>(*m,
				"E_DYN_SHIFT_OPTION",
				{
					REGISTER_ENUM_TO_SCRIPT_EX(E_DYN_SHIFT_OPTION_WPK_DIRECT),
					REGISTER_ENUM_TO_SCRIPT_EX(E_DYN_SHIFT_OPTION_WPK_WITH_PREPARE_MODE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_DYN_SHIFT_OPTION_TAGENT_WPS),
					REGISTER_ENUM_TO_SCRIPT_EX(E_DYN_SHIFT_OPTION_TARGET_WPS),
					REGISTER_ENUM_TO_SCRIPT_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_PREPARE_MODE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS),
					REGISTER_ENUM_TO_SCRIPT_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE)
				}
			);

			pChaiScript->add(m);


			pChaiScript->add(chaiscript::fun([](const E_DYN_SHIFT_OPTION& val) -> std::string
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_WPK_DIRECT);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_WPK_WITH_PREPARE_MODE);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TAGENT_WPS);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_PREPARE_MODE);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE);
				default:
					break;
				}
				return str;
			}), "to_string");

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_DYN_SHIFT_OPTION& val) -> void
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_WPK_DIRECT);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_WPK_WITH_PREPARE_MODE);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TAGENT_WPS);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_PREPARE_MODE);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS);
					GET_ENUM_TYPE_STRING_EX(E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE);
				default:
					break;
				}
				AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
			}), "print");
		}

		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		{
			chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

			chaiscript::utility::add_class<E_DETACH_TO_DYN_SHIFT_MODE_PARAMS>(*m,
				"E_DETACH_TO_DYN_SHIFT_MODE_PARAMS",
				{
					REGISTER_ENUM_TO_SCRIPT_EX(E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER),
					REGISTER_ENUM_TO_SCRIPT_EX(E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY)
				}
			);

			pChaiScript->add(m);


			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_DETACH_TO_DYN_SHIFT_MODE_PARAMS& val) -> std::string
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER);
					GET_ENUM_TYPE_STRING_EX(E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY);
				default:
					break;
				}
				return str;
			}), "to_string");

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_DETACH_TO_DYN_SHIFT_MODE_PARAMS& val) -> void
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER);
					GET_ENUM_TYPE_STRING_EX(E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY);
				default:
					break;
				}
				AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
			}), "print");
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		{
			chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

			chaiscript::utility::add_class<E_EVENT_MODE>(*m,
				"E_EVENT_MODE",
				{
					REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_NULL),
					REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_ADD),
					REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_REMOVE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_EVENT_MODE_UPDATE)
				}
			);

			pChaiScript->add(m);


			pChaiScript->add(chaiscript::fun([](const E_EVENT_MODE& val) -> std::string
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_NULL);
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_ADD);
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_REMOVE);
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_UPDATE);
				default:
					break;
				}
				return str;
			}), "to_string");

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_EVENT_MODE& val) -> void
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_NULL);
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_ADD);
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_REMOVE);
					GET_ENUM_TYPE_STRING_EX(E_EVENT_MODE_UPDATE);
				default:
					break;
				}
				AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
			}), "print");
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


		{
			chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

			chaiscript::utility::add_class<E_FMD_WKMD>(*m,
				"E_FMD_WKMD",
				{
					REGISTER_ENUM_TO_SCRIPT_EX(E_FMD_WKMD____SLEEP___),
					REGISTER_ENUM_TO_SCRIPT_EX(E_FMD_WKMD___SEARCH___),
					REGISTER_ENUM_TO_SCRIPT_EX(E_FMD_WKMD_COARSETRACK),
					REGISTER_ENUM_TO_SCRIPT_EX(E_FMD_WKMD__FINETRACK_),
					REGISTER_ENUM_TO_SCRIPT_EX(E_FMD_WKMD___LOSTPRC__),
					REGISTER_ENUM_TO_SCRIPT_EX(E_FMD_WKMD_REFLECTION_)
				}
			);

			pChaiScript->add(m);


			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_FMD_WKMD& val) -> std::string
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD____SLEEP___);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD___SEARCH___);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD_COARSETRACK);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD__FINETRACK_);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD___LOSTPRC__);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD_REFLECTION_);
				default:
					break;
				}
				return str;
			}), "to_string");

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_FMD_WKMD& val) -> void
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD____SLEEP___);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD___SEARCH___);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD_COARSETRACK);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD__FINETRACK_);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD___LOSTPRC__);
					GET_ENUM_TYPE_STRING_EX(E_FMD_WKMD_REFLECTION_);
				default:
					break;
				}
				AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
			}), "print");
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


		{
			chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

			chaiscript::utility::add_class<E_SMD_CTRL_OPTION>(*m,
				"E_SMD_CTRL_OPTION",
				{
					REGISTER_ENUM_TO_SCRIPT_EX(E_SMD_CTRL_OPTION_UNKNOWN),
					REGISTER_ENUM_TO_SCRIPT_EX(E_SMD_CTRL_OPTION_RECYCLE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_SMD_CTRL_OPTION_PAUSE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_SMD_CTRL_OPTION_RESUME),
					REGISTER_ENUM_TO_SCRIPT_EX(E_SMD_CTRL_OPTION_OPEN),
					REGISTER_ENUM_TO_SCRIPT_EX(E_SMD_CTRL_OPTION_CLOSE)
				}
			);

			pChaiScript->add(m);


			pChaiScript->add(chaiscript::fun([](const E_SMD_CTRL_OPTION& val) -> std::string
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_UNKNOWN);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_RECYCLE);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_PAUSE);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_RESUME);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_OPEN);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_CLOSE);
				default:
					break;
				}
				return str;
			}), "to_string");

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_SMD_CTRL_OPTION& val) -> void
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_UNKNOWN);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_RECYCLE);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_PAUSE);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_RESUME);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_OPEN);
					GET_ENUM_TYPE_STRING_EX(E_SMD_CTRL_OPTION_CLOSE);
				default:
					break;
				}
				AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
			}), "print");
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		{
			chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

			chaiscript::utility::add_class<E_ULID_TYPE>(*m,
				"E_ULID_TYPE",
				{
					REGISTER_ENUM_TO_SCRIPT_EX(E_ULID_TYPE_AGENT),
					REGISTER_ENUM_TO_SCRIPT_EX(E_ULID_TYPE_SENSINGMEDIA),
					REGISTER_ENUM_TO_SCRIPT_EX(E_ULID_TYPE_POI_SCENE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_ULID_TYPE_POI_AGENT),
					REGISTER_ENUM_TO_SCRIPT_EX(E_ULID_TYPE_POI_SCENE_RES),
					REGISTER_ENUM_TO_SCRIPT_EX(E_ULID_TYPE_POI_AGENT_RES)
				}
			);

			pChaiScript->add(m);


			pChaiScript->add(chaiscript::fun([](const E_ULID_TYPE& val) -> std::string
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_AGENT);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_SENSINGMEDIA);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_SCENE);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_AGENT);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_SCENE_RES);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_AGENT_RES);
				default:
					break;
				}
				return str;
			}), "to_string");

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_ULID_TYPE& val) -> void
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_AGENT);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_SENSINGMEDIA);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_SCENE);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_AGENT);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_SCENE_RES);
					GET_ENUM_TYPE_STRING_EX(E_ULID_TYPE_POI_AGENT_RES);
				default:
					break;
				}
				AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
			}), "print");
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		{
			chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

			chaiscript::utility::add_class<E_WAVE_PTY_USAGE_TYPE>(*m,
				"E_WAVE_PTY_USAGE_TYPE",
				{
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_UNDEFINED),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_ECHOSENSE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_INTFERNCE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_SUPRESSOR),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_LASERBURN),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_VIBRATION),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_MCRWVBURN),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_SHOCKWAVE),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_DETECTION),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_EXPLOSION),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE_SPACEOVLP),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE___COMM___),
					REGISTER_ENUM_TO_SCRIPT_EX(E_WAVE_PTY_USAGE__INFRARED)
				}
			);

			pChaiScript->add(m);


			pChaiScript->add(chaiscript::fun([](const E_WAVE_PTY_USAGE_TYPE& val) -> std::string
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_UNDEFINED);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_ECHOSENSE);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_INTFERNCE);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SUPRESSOR);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_LASERBURN);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_VIBRATION);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_MCRWVBURN);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SHOCKWAVE);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_DETECTION);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_EXPLOSION);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SPACEOVLP);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE___COMM___);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE__INFRARED)
				default:
					break;
				}
				return str;
			}), "to_string");

			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_WAVE_PTY_USAGE_TYPE& val) -> void
			{
				std::string str;
				switch (val)
				{
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_UNDEFINED);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_ECHOSENSE);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_INTFERNCE);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SUPRESSOR);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_LASERBURN);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_VIBRATION);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_MCRWVBURN);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SHOCKWAVE);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_DETECTION);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_EXPLOSION);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE_SPACEOVLP);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE___COMM___);
					GET_ENUM_TYPE_STRING_EX(E_WAVE_PTY_USAGE__INFRARED)
				default:
					break;
				}
				AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
			}), "print");
		}
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	}

#define PARSE_STR_TO_OBJ_TO_AXNVARIABLES(DATATYPE_MAP_TYPE,DATATYPE,FUNCNAME,STRING)\
	case DATATYPE_MAP_TYPE:\
	{\
		DATATYPE val;\
		if (!STRING.isEmpty())\
		{\
			parse_string_to_object((STRING), val); \
		}\
		m_AgentSpaceManager.FUNCNAME(paxn->axnKeyword().toStdString(),varkeyword.toStdString(), val, m_pAgent->instagent_id());\
	}break;


#define PARSE_STR_TO_OBJ_TO_POIVARIABLES(DATATYPE_MAP_TYPE,DATATYPE,FUNCNAME,STRING)\
	case DATATYPE_MAP_TYPE:\
	{\
		DATATYPE val;\
		if (!STRING.isEmpty())\
		{\
			parse_string_to_object((STRING), val); \
		}\
		m_AgentSpaceManager.FUNCNAME(poi->poiKeyword().toStdString(),varkeyword.toStdString(), val, m_pAgent->instagent_id());\
	}break;


#define PARSE_STR_TO_OBJ_TO_CUSVARIABLES(DATATYPE_MAP_TYPE,DATATYPE,FUNCNAME,STRING)\
	case DATATYPE_MAP_TYPE:\
	{\
		DATATYPE val;\
		if (!STRING.isEmpty())\
		{\
			parse_string_to_object((STRING), val); \
		}\
		m_AgentSpaceManager.FUNCNAME(varkeyword.toStdString(), val,m_pAgent->instagent_id(), pInstagentVariable);\
	}break;


	void AgentHandle::init_axn_variables()
	{
		auto axnids = m_pAgent->axn_ids_ordered();
		for (int i = 0; i < axnids.size(); i++)
		{
			auto scriptid = axnids.at(i);
			auto paxn = m_pAgent->axn_or_null(scriptid);
			if (nullptr == paxn)
			{
				continue;
			}
			paxn->set_agent_handle(this);
			for (auto varkeyword : paxn->vardefs_->varkeywords())
			{
				auto vardef = paxn->vardefs_->vardef_or_null(varkeyword);
				if (vardef)
				{
					QJsonArray _varData = vardef->varDefaultRawRef();
					QString varDefault = "";
					switch (vardef->varType())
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
					case iagnt::AGENT_VARDEF_INTEGER:
					case iagnt::AGENT_VARDEF_UINTEGER_8:
					case iagnt::AGENT_VARDEF_UINTEGER_16:
					case iagnt::AGENT_VARDEF_UINTEGER_32:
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
					{
						switch (vardef->varType())
						{
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_BOOL, DATATYPE_BOOL, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_CHAR, DATATYPE_CHAR, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_INTEGER_8, DATATYPE_INTEGER_8, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_INTEGER_16, DATATYPE_INTEGER_16, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_INTEGER_32, DATATYPE_INTEGER_32, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_8, DATATYPE_UINTEGER_8, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_16, DATATYPE_UINTEGER_16, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_32, DATATYPE_UINTEGER_32, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_INTEGER, DATATYPE_INTEGER, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_ID, DATATYPE_ID, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_NUMBER, DATATYPE_NUMERICAL, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_STRING, DATATYPE_STRING, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_POSITION, DATATYPE_POSITION, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_LOCATION, DATATYPE_LOCATION, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_ATTITUDE, DATATYPE_ATTITUDE, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_WAYPOINT, DATATYPE_WAYPOINT, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_BOOLS, DATATYPE_BOOLS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_CHARS, DATATYPE_CHARS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_BYTES, DATATYPE_BYTES, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_NUMERICALS, DATATYPE_NUMERICALS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_INTEGERS, DATATYPE_INTEGERS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_IDS, DATATYPE_IDS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_STRINGS, DATATYPE_STRINGS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_POSITIONS, DATATYPE_POSITIONS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_LOCATIONS, DATATYPE_LOCATIONS, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_ATTITUDES, DATATYPE_ATTITUDES, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_WAYPOINTS, DATATYPE_WAYPOINTS, createActionsVariable, varDefault);

							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2b, DATATYPE_MAP_S2b, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2C, DATATYPE_MAP_S2C, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2S, DATATYPE_MAP_S2S, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I8, DATATYPE_MAP_S2I8, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I16, DATATYPE_MAP_S2I16, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I32, DATATYPE_MAP_S2I32, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I64, DATATYPE_MAP_S2I64, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U8, DATATYPE_MAP_S2U8, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U16, DATATYPE_MAP_S2U16, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U32, DATATYPE_MAP_S2U32, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2ID, DATATYPE_MAP_S2ID, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2N, DATATYPE_MAP_S2N, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2P, DATATYPE_MAP_S2P, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2L, DATATYPE_MAP_S2L, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2A, DATATYPE_MAP_S2A, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_S2W, DATATYPE_MAP_S2W, createActionsVariable, varDefault);

							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2b, DATATYPE_MAP_I2b, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2C, DATATYPE_MAP_I2C, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2S, DATATYPE_MAP_I2S, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I8, DATATYPE_MAP_I2I8, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I16, DATATYPE_MAP_I2I16, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I32, DATATYPE_MAP_I2I32, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I64, DATATYPE_MAP_I2I64, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U8, DATATYPE_MAP_I2U8, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U16, DATATYPE_MAP_I2U16, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U32, DATATYPE_MAP_I2U32, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2ID, DATATYPE_MAP_I2ID, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2N, DATATYPE_MAP_I2N, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2P, DATATYPE_MAP_I2P, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2L, DATATYPE_MAP_I2L, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2A, DATATYPE_MAP_I2A, createActionsVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_AXNVARIABLES(iagnt::AGENT_VARDEF_MAP_I2W, DATATYPE_MAP_I2W, createActionsVariable, varDefault);
						default:break;
						}
					}
				}
			}
		}
	}

	void AgentHandle::init_custom_variables()
	{
		m_AgentSpaceManager.set_var_update_callback_func(std::bind(&AgentHandle::trigger_var_update_callback, this, std::placeholders::_1));
		for (auto varkeyword : m_pAgent->vardefs_->varkeywords())
		{
			//auto vardef = m_pAgent->vardefs_->vardef_or_null(varkeyword);

			iagnt::InstagentVariable* pInstagentVariable = nullptr;
			if (m_pAgent->varpool_->data_pool_.contains(varkeyword))
			{
				pInstagentVariable = m_pAgent->varpool_->data_pool_.value(varkeyword);
			}

			if (pInstagentVariable)
			{
				auto vardef = pInstagentVariable->vardef();
				if (vardef)
				{
					//auto varDefault = aos::AosKernelCommon::json_array_to_string(vardef->varDefaultRawRef());
					QJsonArray _varData = pInstagentVariable->m_varData;
					QString varDefault = "";
					switch (vardef->varType())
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
					{
						pInstagentVariable->set_agent_handle(this);
						switch (vardef->varType())
						{
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_BOOL, DATATYPE_BOOL, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_CHAR, DATATYPE_CHAR, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER_8, DATATYPE_INTEGER_8, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER_16, DATATYPE_INTEGER_16, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER_32, DATATYPE_INTEGER_32, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_8, DATATYPE_UINTEGER_8, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_16, DATATYPE_UINTEGER_16, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_32, DATATYPE_UINTEGER_32, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGER, DATATYPE_INTEGER, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_ID, DATATYPE_ID, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_NUMBER, DATATYPE_NUMERICAL, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_STRING, DATATYPE_STRING, createVariable, varDefault);

							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_POSITION, DATATYPE_POSITION, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_LOCATION, DATATYPE_LOCATION, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_ATTITUDE, DATATYPE_ATTITUDE, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_WAYPOINT, DATATYPE_WAYPOINT, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_BOOLS, DATATYPE_BOOLS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_CHARS, DATATYPE_CHARS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_BYTES, DATATYPE_BYTES, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_NUMERICALS, DATATYPE_NUMERICALS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_INTEGERS, DATATYPE_INTEGERS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_IDS, DATATYPE_IDS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_STRINGS, DATATYPE_STRINGS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_POSITIONS, DATATYPE_POSITIONS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_LOCATIONS, DATATYPE_LOCATIONS, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_ATTITUDES, DATATYPE_ATTITUDES, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_WAYPOINTS, DATATYPE_WAYPOINTS, createVariable, varDefault);

							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2b, DATATYPE_MAP_S2b, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2C, DATATYPE_MAP_S2C, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2S, DATATYPE_MAP_S2S, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I8, DATATYPE_MAP_S2I8, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I16, DATATYPE_MAP_S2I16, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I32, DATATYPE_MAP_S2I32, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I64, DATATYPE_MAP_S2I64, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U8, DATATYPE_MAP_S2U8, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U16, DATATYPE_MAP_S2U16, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U32, DATATYPE_MAP_S2U32, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2ID, DATATYPE_MAP_S2ID, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2N, DATATYPE_MAP_S2N, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2P, DATATYPE_MAP_S2P, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2L, DATATYPE_MAP_S2L, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2A, DATATYPE_MAP_S2A, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_S2W, DATATYPE_MAP_S2W, createVariable, varDefault);

							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2b, DATATYPE_MAP_I2b, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2C, DATATYPE_MAP_I2C, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2S, DATATYPE_MAP_I2S, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I8, DATATYPE_MAP_I2I8, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I16, DATATYPE_MAP_I2I16, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I32, DATATYPE_MAP_I2I32, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I64, DATATYPE_MAP_I2I64, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U8, DATATYPE_MAP_I2U8, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U16, DATATYPE_MAP_I2U16, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U32, DATATYPE_MAP_I2U32, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2ID, DATATYPE_MAP_I2ID, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2N, DATATYPE_MAP_I2N, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2P, DATATYPE_MAP_I2P, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2L, DATATYPE_MAP_I2L, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2A, DATATYPE_MAP_I2A, createVariable, varDefault);
							PARSE_STR_TO_OBJ_TO_CUSVARIABLES(iagnt::AGENT_VARDEF_MAP_I2W, DATATYPE_MAP_I2W, createVariable, varDefault);
						default:break;
						}

#if 0
						std::optional<std::reference_wrapper<StateSpace>>  StateSpace_ = m_AgentSpaceManager.getVariable(varkeyword.toStdString());
						if (StateSpace_.has_value())
						{
							pInstagentVariable->set_agent_handle(this);
							pInstagentVariable->set_statespace(&StateSpace_.value().get());
						}
#endif
					}
				}
			}
		}
	}

	void AgentHandle::init_waypointpackes()
	{
		auto wpkkeys_ordered = m_pAgent->wpkkeys_ordered();
		for (auto wpkkey : wpkkeys_ordered)
		{
			auto wpk = m_pAgent->wpk_or_null(wpkkey);
			if (wpk)
			{
				auto wpsKeyword = wpk->wpsKeyword();
				DATATYPE_WAYPOINTS datawps;
				auto wps = wpk->wps();
				datawps.reserve(wps.size());
				for (auto wp : wps)
				{
					QJsonObject jsonval;
					wp->to_json_object(jsonval);
					auto jsonvalstr = aos::AosKernelCommon::json_object_to_string(jsonval);
					DATATYPE_WAYPOINT obj;
					parse_string_to_object(jsonvalstr, obj);
					datawps.push_back(std::move(obj));
				}
				m_AgentSpaceManager.createWps(wpsKeyword.toStdString(), datawps, m_pAgent->instagent_id());
			}
		}
	}

	void AgentHandle::init_poi_variables()
	{
		auto poi_keys_ordered = m_pAgent->poi_keys_ordered();
		for (auto poikey : poi_keys_ordered)
		{
			auto poi = m_pAgent->poi_or_null(poikey);
			if (poi)
			{
				
				auto pool = poi->varpool();
				auto vardefs = poi->vardefs();

				for (auto varkeyword : vardefs->varkeywords())
				{
					auto vardef = vardefs->vardef_or_null(varkeyword);
					if (vardef)
					{
						QJsonArray _varData = vardef->varDefaultRawRef();
						QString varDefault = "";
						switch (vardef->varType())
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
						case iagnt::AGENT_VARDEF_INTEGER:
						case iagnt::AGENT_VARDEF_UINTEGER_8:
						case iagnt::AGENT_VARDEF_UINTEGER_16:
						case iagnt::AGENT_VARDEF_UINTEGER_32:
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
						{
							switch (vardef->varType())
							{
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_BOOL, DATATYPE_BOOL, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_CHAR, DATATYPE_CHAR, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_INTEGER_8, DATATYPE_INTEGER_8, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_INTEGER_16, DATATYPE_INTEGER_16, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_INTEGER_32, DATATYPE_INTEGER_32, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_8, DATATYPE_UINTEGER_8, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_16, DATATYPE_UINTEGER_16, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_UINTEGER_32, DATATYPE_UINTEGER_32, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_INTEGER, DATATYPE_INTEGER, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_ID, DATATYPE_ID, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_NUMBER, DATATYPE_NUMERICAL, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_STRING, DATATYPE_STRING, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_POSITION, DATATYPE_POSITION, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_LOCATION, DATATYPE_LOCATION, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_ATTITUDE, DATATYPE_ATTITUDE, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_WAYPOINT, DATATYPE_WAYPOINT, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_BOOLS, DATATYPE_BOOLS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_CHARS, DATATYPE_CHARS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_BYTES, DATATYPE_BYTES, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_NUMERICALS, DATATYPE_NUMERICALS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_INTEGERS, DATATYPE_INTEGERS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_IDS, DATATYPE_IDS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_STRINGS, DATATYPE_STRINGS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_POSITIONS, DATATYPE_POSITIONS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_LOCATIONS, DATATYPE_LOCATIONS, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_ATTITUDES, DATATYPE_ATTITUDES, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_WAYPOINTS, DATATYPE_WAYPOINTS, createPoisVariable, varDefault);

								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2b, DATATYPE_MAP_S2b, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2C, DATATYPE_MAP_S2C, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2S, DATATYPE_MAP_S2S, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I8, DATATYPE_MAP_S2I8, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I16, DATATYPE_MAP_S2I16, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I32, DATATYPE_MAP_S2I32, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2I64, DATATYPE_MAP_S2I64, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U8, DATATYPE_MAP_S2U8, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U16, DATATYPE_MAP_S2U16, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2U32, DATATYPE_MAP_S2U32, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2ID, DATATYPE_MAP_S2ID, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2N, DATATYPE_MAP_S2N, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2P, DATATYPE_MAP_S2P, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2L, DATATYPE_MAP_S2L, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2A, DATATYPE_MAP_S2A, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_S2W, DATATYPE_MAP_S2W, createPoisVariable, varDefault);

								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2b, DATATYPE_MAP_I2b, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2C, DATATYPE_MAP_I2C, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2S, DATATYPE_MAP_I2S, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I8, DATATYPE_MAP_I2I8, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I16, DATATYPE_MAP_I2I16, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I32, DATATYPE_MAP_I2I32, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2I64, DATATYPE_MAP_I2I64, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U8, DATATYPE_MAP_I2U8, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U16, DATATYPE_MAP_I2U16, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2U32, DATATYPE_MAP_I2U32, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2ID, DATATYPE_MAP_I2ID, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2N, DATATYPE_MAP_I2N, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2P, DATATYPE_MAP_I2P, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2L, DATATYPE_MAP_I2L, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2A, DATATYPE_MAP_I2A, createPoisVariable, varDefault);
								PARSE_STR_TO_OBJ_TO_POIVARIABLES(iagnt::AGENT_VARDEF_MAP_I2W, DATATYPE_MAP_I2W, createPoisVariable, varDefault);
							default:break;
							}
						}
					}
				}
			}
		}
	}

	void AgentHandle::initAgent(iagnt::Instagent* pAgent)
	{
		m_pAgent = pAgent;

		init_axn_variables();
		init_custom_variables();
		init_waypointpackes();
		init_poi_variables();
	}


	void AgentHandle::append_var_update_callback_func_list(StateSpace::variables_update_trigger_callback _var_update_trigger_callback)
	{
		QWriteLocker locker(&m_var_update_callback_func_list_mutex);
		auto itor = std::find_if(m_var_update_callback_func_list.begin(),
			m_var_update_callback_func_list.end(), [&](const std::list<StateSpace::variables_update_trigger_callback>::value_type& vt)
		{
			return vt.target<void(*)(const QString&)>() == _var_update_trigger_callback.target<void(*)(const QString&)>();
		});
		if (itor == m_var_update_callback_func_list.end())
		{
			m_var_update_callback_func_list.push_back(std::move(_var_update_trigger_callback));
		}
	}

	void AgentHandle::remove_var_update_callback_func_list(StateSpace::variables_update_trigger_callback _var_update_trigger_callback)
	{
		QWriteLocker locker(&m_var_update_callback_func_list_mutex);
		auto itor = std::find_if(m_var_update_callback_func_list.begin(),
			m_var_update_callback_func_list.end(), [&](const std::list<StateSpace::variables_update_trigger_callback>::value_type& vt)
		{
			return vt.target<void(*)(const QString&)>() == _var_update_trigger_callback.target<void(*)(const QString&)>();
		});
		if (itor != m_var_update_callback_func_list.end())
		{
			m_var_update_callback_func_list.erase(itor);
		}
	}

	void AgentHandle::trigger_var_update_callback(const QString& var_name)
	{
		QReadLocker locker(&m_var_update_callback_func_list_mutex);
		auto itor = m_var_update_callback_func_list.begin();
		while (itor != m_var_update_callback_func_list.end())
		{
			const StateSpace::variables_update_trigger_callback& _var_update_trigger_callback = *itor;
			if (_var_update_trigger_callback)
			{
				_var_update_trigger_callback(var_name);
			}
			itor++;
		}
		trigger_ui_access_update(var_name);
	}

	AgentHandleProcessor::AgentHandleProcessor()
	{
		m_AgentScript = std::make_shared<VariablesSpace::AgentScript>();
		m_pAgentHandle = std::make_shared<VariablesSpace::AgentHandle>();
	}
	AgentHandleProcessor::~AgentHandleProcessor()
	{
	}

	std::shared_ptr<VariablesSpace::AgentScript> AgentHandleProcessor::get_pAgentScript()
	{
		return m_AgentScript;
	}

	std::shared_ptr<VariablesSpace::AgentHandle> AgentHandleProcessor::get_pAgentHandle()
	{
		return m_pAgentHandle;
	}

	VariablesSpace::AgentSpaceManager* AgentHandleProcessor::get_AgentSpaceManager()
	{
		return &m_pAgentHandle->m_AgentSpaceManager;
	}


	DATATYPE_ID AgentHandleProcessor::get_agent_id()
	{
		return m_pAgentHandle->m_pAgent->agentId();
	}

	void AgentHandleProcessor::initScenariolife()
	{
		auto allscript = m_AgentScript->getChais(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE);
		if (allscript)
		{
			auto itor = allscript->begin();
			while (itor != allscript->end())
			{
				if (itor->second)
				{
					itor->second->m_pChaiScript.add_global(chaiscript::var(m_pAgentHandle), "Root");
					itor->second->m_pChaiScript.add_global(chaiscript::var(itor->second->m_script_id), "script_id");
					itor->second->m_pChaiScript.add_global(chaiscript::var(itor->second->m_script_name), "script_name");
					itor->second->m_pChaiScript.add_global(chaiscript::var(itor->second->m_script_Expression), "script_expression");
					//m_pAgentHandle->registerChaiScript(itor->second);
					m_pAgentHandle->registerVariablesChaiScript(itor->second);
					m_pAgentHandle->registerVariablesToChaiScript(itor->second);
					m_AgentScript->engage(itor->second);
#if 1
					itor->second->m_pInstagentScriptBase->set_well_engaged(true);
#else
					bool p = m_AgentScript->Evaluate(itor->second);
					itor->second->m_pInstagentScriptBase->set_well_engaged(p);
					if (!p)
					{
						std::ostringstream ss;
						ss << "**********************************************scenariolife error********************************************** \n";
						ss << "scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " expression:\n" << itor->second->m_script_Expression << "\n";
						ss << "**********************************************scenariolife**********************************************";
						AgentHandleProcessorPool::instance().script_trace_print(ss.str());

					}
					else
					{
						std::ostringstream ss;
						ss << "scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " ok ";
						AgentHandleProcessorPool::instance().script_trace_print(ss.str());
					}
				}
#endif
			}
				itor++;
		}
		}

		//printfScriptInfo();
	}

	//void AgentHandleProcessor::initEvaluate()
	//{
	//	auto allscript = m_AgentScript->getChais(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_EVALUATE);
	//	if (allscript)
	//	{
	//		auto itor = allscript->begin();
	//		while (itor != allscript->end())
	//		{
	//			if (itor->second)
	//			{
	//				itor->second->m_pChaiScript.add_global(chaiscript::var(m_pAgentHandle), "Root");
	//				m_pAgentHandle->registerEvaluateChaiScript(itor->second);
	//				m_AgentScript->engage(itor->second);
	//				itor->second->m_pInstagentScriptBase->set_well_engaged(true);
	//			}
	//			itor++;
	//		}
	//	}

	//	//printfScriptInfo();
	//}

	void AgentHandleProcessor::initAgent(iagnt::Instagent* pAgent)
	{
		m_AgentScript->initAgent(pAgent);
		m_pAgentHandle->initAgent(pAgent);

		{
			auto allscript = m_AgentScript->getChais(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_ACTION);
			if (allscript)
			{
				auto itor = allscript->begin();
				while (itor != allscript->end())
				{
					if (itor->second)
					{
						itor->second->m_pChaiScript.add_global(chaiscript::var(m_pAgentHandle), "Agent");

						itor->second->m_pChaiScript.add_global(chaiscript::var(itor->second->m_script_id), "script_id");
						itor->second->m_pChaiScript.add_global(chaiscript::var(itor->second->m_script_name), "script_name");
						itor->second->m_pChaiScript.add_global(chaiscript::var(itor->second->m_script_Expression), "script_expression");

						m_pAgentHandle->registerChaiScript(itor->second);
						m_AgentScript->engage(itor->second);
#if 1
						itor->second->m_pInstagentScriptBase->set_well_engaged(true);
#else
						auto ast = itor->second->m_pChaiScript.parse(itor->second->m_script_Expression); // 先解析为AST

						//if (ast.empty()) {
						//	std::cout << "解析失败" << std::endl;
						//}
						//else 
						//{
						//}
						//itor->second->m_pChaiScript.parse()
						bool p = m_AgentScript->Evaluate(itor->second);
						itor->second->m_pInstagentScriptBase->set_well_engaged(p);
						std::ostringstream ss;
						if (!p)
						{
							ss << "**********************************************action error********************************************** \n";
							ss << pAgent->instagent_id() << " scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " expression:\n" << itor->second->m_script_Expression << "\n";
							ss << "**********************************************action**********************************************";
						}
						else
						{
							ss << pAgent->instagent_id() << " scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " ok ";
						}
						AgentHandleProcessorPool::instance().script_trace_print(ss.str());
#endif
					}
					itor++;
				}
			}
		}

		{
			auto allscript = m_AgentScript->getChais(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_OODA);
			if (allscript)
			{
				auto itor = allscript->begin();
				while (itor != allscript->end())
				{
					if (itor->second)
					{
						itor->second->m_pChaiScript.add_global(chaiscript::var(m_pAgentHandle), "Agent");
						m_pAgentHandle->registerChaiScript(itor->second);
						m_AgentScript->engage(itor->second);
#if 1
						itor->second->m_pInstagentScriptBase->set_well_engaged(true);
#else
						bool p = m_AgentScript->Evaluate(itor->second);
						itor->second->m_pInstagentScriptBase->set_well_engaged(p);
						std::ostringstream ss;
						if (!p)
						{
							ss << "**********************************************ooda error********************************************** \n";
							ss << pAgent->instagent_id() << "scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " expression:\n" << itor->second->m_script_Expression << "\n";
							ss << "**********************************************ooda**********************************************";
						}
						else
						{
							ss << pAgent->instagent_id() << " scriptid:" << itor->second->m_script_id << " script_name:" << itor->second->m_script_name << " ok \n";
						}
						AgentHandleProcessorPool::instance().script_trace_print(ss.str());
					}
#endif
				}
					itor++;
			}
			}
		}

		m_pAgentHandle->m_prepared = true;
		//printfScriptInfo();

		//{
		//	auto allscript = m_AgentScript->getAllScripts(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_ACTION);
		//	auto itor = allscript.begin();
		//	while (itor != allscript.end())
		//	{
		//		if (itor->second)
		//		{
		//			m_AgentScript->engage(itor->second);
		//		}
		//		itor++;
		//	}
		//}

		//{
		//	auto allscript = m_AgentScript->getAllScripts(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_OODA);
		//	auto itor = allscript.begin();
		//	while (itor != allscript.end())
		//	{
		//		if (itor->second)
		//		{
		//			m_AgentScript->engage(itor->second);
		//		}
		//		itor++;
		//	}
		//}
	}



	void AgentHandleProcessor::printfScriptInfo(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		auto printf_objects = [](std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
		{
			if (nullptr == pChaiScriptInstance)
			{
				return;
			}

			chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
			if (nullptr == pChaiScript)
			{
				return;
			}
			// 打印所有全局变量和函数
			std::stringstream buffer;
			buffer << "===== Global Objects =====\n";
			for (const auto& obj : pChaiScript->get_state().engine_state.m_global_objects) {
				buffer << "Object: " << obj.first /*<< " | Type: " << pChaiScript->eval<std::string>("type(" + obj.first + ").name()")*/ <<"\n";
			}
			AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
		};

		auto printf_funcs = [](std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
		{
			if (nullptr == pChaiScriptInstance)
			{
				return;
			}

			chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
			if (nullptr == pChaiScript)
			{
				return;
			}
			// 打印所有全局函数
			std::stringstream buffer;
			buffer << "===== Global Functions =====\n";
			for (const auto& func : pChaiScript->get_state().engine_state.m_functions) {
				buffer << "Function: " << func.first << "\n";
			}
			AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
		};

		auto printf_all = [](std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
		{
			if (nullptr == pChaiScriptInstance)
			{
				return;
			}

			chaiscript::ChaiScript* pChaiScript = &pChaiScriptInstance->m_pChaiScript;
			if (nullptr == pChaiScript)
			{
				return;
			}
			// 打印所有全局函数
			std::stringstream buffer;
			buffer << "===== Script all =====\n";
			buffer << pChaiScript->eval<std::string>("dump_system()") <<"\n";
			AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
		};

		{
			auto allscript = m_AgentScript->getChais(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_ACTION);
			if (allscript)
			{
				auto itor = allscript->begin();
				while (itor != allscript->end())
				{
					if (itor->second)
					{
						//printf_funcs(&itor->second->m_pChaiScript);
						//printf_objects(&itor->second->m_pChaiScript));
						printf_all(itor->second);
					}
					itor++;
				}
			}
		}

		{
			auto allscript = m_AgentScript->getChais(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_OODA);
			if (allscript)
			{
				auto itor = allscript->begin();
				while (itor != allscript->end())
				{
					if (itor->second)
					{
						//printf_funcs(&itor->second->m_pChaiScript);
						//printf_objects(&itor->second->m_pChaiScript);
						printf_all(itor->second);
					}
					itor++;
				}
			}
		}
	}

	AgentHandleProcessorPool& AgentHandleProcessorPool::instance()
	{
		static AgentHandleProcessorPool agentHandleProcessorPool;
		return agentHandleProcessorPool;
	}
	AgentHandleProcessorPool::~AgentHandleProcessorPool()
	{
	}

	void AgentHandleProcessorPool::appendAgentHandleProcessor(std::shared_ptr<VariablesSpace::AgentHandleProcessor> agentHandleProcessor)
	{
		QWriteLocker locker(&m_AgentHandleProcessors_mutex);
		auto agentid = agentHandleProcessor->get_agent_id();
		auto itor = m_AgentHandleProcessors.find(agentid);
		if (itor == m_AgentHandleProcessors.end())
		{
			m_AgentHandleProcessors.insert(std::make_pair(agentid, agentHandleProcessor));
		}
	}
	void AgentHandleProcessorPool::removeAgentHandleProcessor(DATATYPE_ID agentid)
	{
		QWriteLocker locker(&m_AgentHandleProcessors_mutex);
		auto itor = m_AgentHandleProcessors.find(agentid);
		if (itor != m_AgentHandleProcessors.end())
		{
			m_AgentHandleProcessors.erase(itor);
		}
	}


	std::shared_ptr<VariablesSpace::AgentHandle> AgentHandleProcessorPool::get_pAgentHandle(DATATYPE_ID agentid)
	{
		QReadLocker locker(&m_AgentHandleProcessors_mutex);
		auto itor = m_AgentHandleProcessors.find(agentid);
		if (itor != m_AgentHandleProcessors.end())
		{
			return itor->second->get_pAgentHandle();
		}
		return nullptr;
	}

	void AgentHandleProcessorPool::script_trace_print(const std::string& str, const tagChaiInstance* ptagChaiInstance,bool bNewLine/* = true*/)
	{
		int32_t _until_forward_custom_msgframe_mode = get_until_forward_custom_msgframe();
		if(!scriptTraceStdoutEnabled())
		{
			_until_forward_custom_msgframe_mode &= ~0x01;
		}
		if (_until_forward_custom_msgframe_mode == 0)
		{
			return;
		}
		const iagnt::AgentIdType agent_id = ptagChaiInstance ? ptagChaiInstance->m_agent_id : 0;
		const auto throttle_result = throttleScriptTrace(ptagChaiInstance, agent_id, false, str);
		auto emit_print = [&](const std::string& content, bool newLine) {
			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			if (_until_forward_custom_msgframe_mode & 0x01)
			{
				const std::string tracestr = buildScriptTraceConsoleText(content, ptagChaiInstance);
				if (newLine)
				{
					std::cout << tracestr << std::endl;
				}
				else
				{
					std::cout << tracestr;
				}
			}
			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			if ((_until_forward_custom_msgframe_mode & 0x02) && m_until_forward_custom_msgframe_callback && ptagChaiInstance != nullptr)
			{
				const std::string scripttype = scriptTraceTypeName(ptagChaiInstance);
				std::vector<std::tuple<UINT32, std::string, std::string> > vals;
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "agentid", to_string_value(ptagChaiInstance->m_agent_id))));
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "type", scripttype)));
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "scriptid", to_string_value(ptagChaiInstance->m_script_id))));
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "scriptname", ptagChaiInstance->m_script_name)));
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "content", content)));
				{
					INT32 messagecode = 0xFFFF + 1;
					m_until_forward_custom_msgframe_callback(messagecode, ptagChaiInstance->m_agent_id, std::move(vals));
				}
			}
			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		};

		if(!throttle_result.suppressed_summary.empty())
		{
			emit_print(throttle_result.suppressed_summary, true);
		}
		if(throttle_result.should_emit)
		{
			emit_print(str, bNewLine);
		}
	}

	void AgentHandleProcessorPool::script_trace_error(const tagChaiInstance* ptagChaiInstance, iagnt::AgentIdType _agent_id,const std::string& str, bool bOk/*=true*/)
	{
		int32_t _until_forward_custom_msgframe_mode = get_until_forward_custom_msgframe();
		if(!scriptTraceStdoutEnabled())
		{
			_until_forward_custom_msgframe_mode &= ~0x01;
		}
		if (_until_forward_custom_msgframe_mode == 0)
		{
			return;
		}
		std::string status = bOk ? "Ok" : "Error";
		const auto throttle_result = throttleScriptTrace(ptagChaiInstance, _agent_id, true, str);
		auto emit_error = [&](const std::string& content) {
			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
			if (_until_forward_custom_msgframe_mode & 0x01)
			{
				std::stringstream buffer;
				buffer << "**************************************************[" << status << "]**************************************************\n";
				if (ptagChaiInstance != nullptr)
				{
					buffer << ptagChaiInstance->m_script_info<<"\n";
				}
				buffer << content << "\n";
				buffer << "**********************************************************************************************************************";
				std::cout << buffer.str() << std::endl;
			}
			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

			if ((_until_forward_custom_msgframe_mode & 0x02) && m_until_forward_custom_msgframe_callback && ptagChaiInstance != nullptr)
			{
				std::vector<std::tuple<UINT32, std::string, std::string> > vals;
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "status", status)));
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "agentid", to_string_value(_agent_id))));
				if (ptagChaiInstance)
				{
					const std::string scripttype = scriptTraceTypeName(ptagChaiInstance);
					vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "type", scripttype)));
					vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "scriptid", to_string_value(ptagChaiInstance->m_script_id))));
					vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "scriptname", ptagChaiInstance->m_script_name)));
				}
				vals.push_back(std::move(std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "content", content)));

				{
					INT32 messagecode = 0xFFFF + 2;
					m_until_forward_custom_msgframe_callback(messagecode, _agent_id, std::move(vals));
				}
			}
			//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		};

		if(!throttle_result.suppressed_summary.empty())
		{
			emit_error(throttle_result.suppressed_summary);
		}
		if(throttle_result.should_emit)
		{
			emit_error(str);
		}
	}

	void AgentHandleProcessorPool::set_dispatch_custom_msgframe_callback(until_forward_custom_msgframe_callback _until_forward_custom_msgframe_callback)
	{
		if (m_until_forward_custom_msgframe_callback == nullptr)
		{
			m_until_forward_custom_msgframe_callback = std::move(_until_forward_custom_msgframe_callback);
		}
	}

	void AgentHandleProcessorPool::set_until_forward_custom_msgframe(int32_t mode)
	{
		m_until_forward_custom_msgframe_mode = mode;
	}
	int32_t AgentHandleProcessorPool::get_until_forward_custom_msgframe()
	{
		return m_until_forward_custom_msgframe_mode;
	}

}
