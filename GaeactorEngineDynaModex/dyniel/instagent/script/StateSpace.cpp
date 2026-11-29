#include "StateSpace.h"

#include <functional> // 需要包含此头文件
#include "ScriptHelper.h"
#include "AgentHandle.h"


#include "include/chaiscript/chaiscript.hpp"
#include "include/chaiscript/chaiscript_stdlib.hpp"
namespace VariablesSpace {




	bool tagChaiInstance::EvaluateFile()
	{
		bool ret = false;
		if (this->m_script_Expression.empty())
		{
			return ret;
		}

		// 使用前检查

		std::string preprocessed_script;
		{
			auto file_exists = [](const std::string& filename) {
				std::ifstream infile(filename);
				return infile.good();
			};
			QReadLocker locer(&m_script_Expression_mutex);
			if (file_exists(this->m_script_Expression))
			{
#if 0				
				{
					std::stringstream buffer;
					buffer << "Starting script file execution..." << this->m_script_Expression;
					AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str());
				}
				this->m_pChaiScript.eval_file(this->m_script_Expression);
				{
					std::stringstream buffer;
					buffer << "Script execution file completed";
					AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str());
				}
#else
				auto readFileToString = [](const std::string& filename)->std::string {
					std::ifstream file(filename);
					if (!file) {
						throw std::runtime_error("无法打开文件: " + filename);
					}

					std::stringstream buffer;
					buffer << file.rdbuf();
					return buffer.str();
				};
				preprocessed_script = readFileToString(this->m_script_Expression);

				//{
				//	std::stringstream buffer;
				//	buffer << "Starting script file execution..." << this->m_script_Expression;
				//	AgentHandleProcessorPool::instance().script_trace_error(buffer.str());
				//}
			}
			else
			{
				AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, " Script file not found! " + this->m_script_Expression, false);
				return ret;
			}
		}

		if (!preprocessed_script.empty())
		{
			return Eval(preprocessed_script);
		}
#endif
		return ret;
	}

	void tagChaiInstance::updateExpression(const std::string& script_Expression)
	{
		QWriteLocker locer(&m_script_Expression_mutex);
		m_script_Expression = script_Expression;
	}

	void tagChaiInstance::updateExpression(std::string&& script_Expression)
	{
		QWriteLocker locer(&m_script_Expression_mutex);
		m_script_Expression = script_Expression;
	}

	bool tagChaiInstance::script_activated()
	{
		QReadLocker locer(&m_script_activated_mutex);
		return m_activated;
	}


	void tagChaiInstance::get_script_info()
	{
		m_script_info = to_string_value(this->m_agent_id);
		switch (this->m_eScriptType)
		{
		case E_SCRIPT_TYPE_ACTION:m_script_info += " action"; break;
		case E_SCRIPT_TYPE_OODA:m_script_info += " ooda"; break;
		case E_SCRIPT_TYPE_SCENARIOLIFE:m_script_info += " scenariolife"; break;
		case E_SCRIPT_TYPE_EVALUATE:m_script_info += " evaluate"; break;
		default:
			break;
		}
		m_script_info += " " + to_string_value(this->m_script_id) + " " + this->m_script_name + " ";
	};

	void tagChaiInstance::update_script_activated(bool _script_activated)
	{
		QWriteLocker locer(&m_script_activated_mutex);
		m_activated = _script_activated;
	}

	const std::string& tagChaiInstance::expression()
	{
		return m_script_Expression;
	}

	bool tagChaiInstance::Evaluate()
	{
		bool ret = false;
		if (this->m_script_Expression.empty())
		{
			return ret;
		}

		std::string preprocessed_script;
		{
			// 创建预处理脚本，包装在 try-catch 块中
			if (!this->m_bLoadFile)
			{
				preprocessed_script = this->m_script_Expression;
			}
			else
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
				auto file_exists = [](const std::string& filename) {
					std::ifstream infile(filename);
					return infile.good();
				};
				{
					QReadLocker locer(&m_script_Expression_mutex);
					if (file_exists(this->m_script_Expression))
					{
						preprocessed_script = readFileToString(this->m_script_Expression);
					}
					else
					{
						AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, " Script file not found! " + this->m_script_Expression, false);
						return ret;
					}
				}
				//std::cout << "Starting script file execution..." << this->m_script_Expression << std::endl;
			}
		}

		if (!preprocessed_script.empty())
		{
			//std::cout << "Starting script file execution..." << this->m_script_info << std::endl;
			return Eval(preprocessed_script);
		}

		return ret;
	}


	bool tagChaiInstance::Eval(const std::string& preprocessed_script_expression_ex)
	{
#if 0
		//std::string preprocessed_script_expression = "try {\n" +
		//	preprocessed_script_expression_ex +
		//	"\n} catch (e) { print(\"Script internal exception: \" + to_string(e)); }";

		std::string preprocessed_script_expression = "try {\n" +
			preprocessed_script_expression_ex +
			"\n} catch (e) { }";
#else
		//const std::string& preprocessed_script_expression = preprocessed_script_expression_ex;

		std::string preprocessed_script_expression = "{" + preprocessed_script_expression_ex + "}";
		//std::string preprocessed_script_expression = R"({)" + preprocessed_script_expression_ex + R"(})";
#endif
		bool ret = false;
		if (preprocessed_script_expression.empty())
		{
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, "Script expression is empty!", false);
			return ret;
		}
		//		EASY_FUNCTION(profiler::colors::BlueGrey);

		try
		{
			this->m_pChaiScript.eval(preprocessed_script_expression, chaiscript::Exception_Handler(), this->m_script_info);
		}
		catch (const chaiscript::exception::eval_error& e)
		{
			std::stringstream buffer;
			buffer << "Error with script execution:\n";
			buffer << "1.Errors generated during parsing or evaluation.\n";
			buffer << e.pretty_print();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::load_module_error& e)
		{
			std::stringstream buffer;
			buffer << "Error with loading module:\n";
			buffer << "1.Thrown if an error occurs while attempting to load a binary module.\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::dispatch_error& e)
		{
			std::stringstream buffer;
			buffer << "Error with function dispatch:\n";
			buffer << "1.Exception thrown in the case that a method dispatch fails because no matching function was found.\n";
			buffer << "2.May be thrown due to an arity_error, a guard_error or a bad_boxed_cast exception.\n";
			buffer << "3.This usually means that a matching function or operator was not found.\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::guard_error& e)
		{
			std::stringstream buffer;
			buffer << " Error with guard error:\n";			
			buffer << " 1.Exception thrown if a function's guard fails.\n";
			buffer << " 2.This usually means that type conversion failed or type constraints don't match.\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::bad_boxed_cast& e)
		{
			std::stringstream buffer;
			buffer << "Error with type conversion error:\n";
			buffer << "1.Thrown in the event that a Boxed_Value cannot be cast to the desired type.\n";
			buffer << "2.It is used internally during function dispatch and may be used by the end user.\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::file_not_found_error& e)
		{
			std::stringstream buffer;
			buffer << "Error with file not found error:\n";
			buffer << "1.Errors generated when loading a file.\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::global_non_const& e)
		{
			std::stringstream buffer;
			buffer << "Errors with global non const:\n";
			buffer << "1.Exception thrown in the case that a non-const object was added as a shared object.\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::name_conflict_error& e)
		{
			std::stringstream buffer;
			buffer << "Errors with name conflict error:\n";
			buffer << "1.Exception thrown in the case that an object name is invalid because it already exists in current context.\n";
			buffer << e.name() << "\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::illegal_name_error& e)
		{
			std::stringstream buffer;
			buffer << "Errors with illegal name error:\n";
			buffer << "1.Exception thrown in the case that an object name is invalid because it contains illegal characters.\n";
			buffer << e.name()<<"\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::reserved_word_error& e)
		{
			std::stringstream buffer;
			buffer << "Errors with reserved word error:\n";
			buffer << "1.Exception thrown in the case that an object name is invalid because it is a reserved word.\n";
			buffer << e.word() << "\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::exception::arithmetic_error& e)
		{
			std::stringstream buffer;
			buffer << "Errors with arithmetic error:\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const chaiscript::dispatch::option_explicit_set& e)
		{
			std::stringstream buffer;
			buffer << "Error with option explicit set error:\n";
			buffer << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (const std::exception& e)
		{
			std::stringstream buffer;
			buffer << "Error with Execution exception: " << e.what();
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, buffer.str(), false);
		}
		catch (...)
		{
			AgentHandleProcessorPool::instance().script_trace_error(this, this->m_agent_id, "Unknown exception occurred", false);
		}
		return ret;
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	tagSpacePosition::tagSpacePosition()
		:x(0.0),
		y(0.0),
		z(0.0),
		sim_timestamp(0.0) {}
	tagSpacePosition::tagSpacePosition(DATATYPE_NUMERICAL _x,
		DATATYPE_NUMERICAL _y,
		DATATYPE_NUMERICAL _z,
		DATATYPE_NUMERICAL _sim_timestamp)
		: x(_x),
		y(_y),
		z(_z),
		sim_timestamp(_sim_timestamp)
	{
	}

	// 添加拷贝构造函数
	tagSpacePosition::tagSpacePosition(const tagSpacePosition& other)
		:x(other.x),
		y(other.y),
		z(other.z),
		sim_timestamp(other.sim_timestamp)
	{
	}

	// 添加赋值运算符
	tagSpacePosition& tagSpacePosition::operator=(const tagSpacePosition& other)
	{
		if (this != &other) // 自赋值检查
		{
			x = other.x;
			y = other.y;
			z = other.z;
			sim_timestamp = other.sim_timestamp;
		}
		return *this;
	}

	bool tagSpacePosition::operator==(const tagSpacePosition& other) const
	{
		return x == other.x &&
			y == other.y &&
			z == other.z &&
			sim_timestamp == other.sim_timestamp;
	}
	bool tagSpacePosition::operator != (const tagSpacePosition& other) const
	{
		return !(*this == other);
	}

	// 添加小于运算符
	bool tagSpacePosition::operator<(const tagSpacePosition& other) const {
		if (sim_timestamp != other.sim_timestamp)
			return sim_timestamp < other.sim_timestamp;
		if (x != other.x)
			return x < other.x;
		if (y != other.y)
			return y < other.y;
		return z < other.z;
	}

	size_t tagSpacePosition::hash() const {
		size_t h1 = std::hash<DATATYPE_NUMERICAL>()(x);
		size_t h2 = std::hash<DATATYPE_NUMERICAL>()(y);
		size_t h3 = std::hash<DATATYPE_NUMERICAL>()(z);
		size_t h4 = std::hash<DATATYPE_NUMERICAL>()(sim_timestamp);
		return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3);
	}
	std::string tagSpacePosition::to_string() const
	{
		std::stringstream ss;
		ss << "Position[" << "x:" << to_string_value(x) << " y:" << to_string_value(y) << " z:" << to_string_value(z) << " sim_timestamp:" << to_string_value(sim_timestamp) << "]";
		return ss.str();
	}

	void tagSpacePosition::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
	}
	void tagSpacePosition::registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		std::string t_name = "Position";
		pChaiScript->add(chaiscript::user_type<DATATYPE_POSITION>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_POSITION()>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_POSITION(DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL)>(), t_name);
		// 注册拷贝构造函数
		pChaiScript->add(chaiscript::constructor<DATATYPE_POSITION(const DATATYPE_POSITION&)>(), t_name);
		// 注册赋值运算符
		pChaiScript->add(chaiscript::fun(static_cast<DATATYPE_POSITION & (DATATYPE_POSITION::*)(const DATATYPE_POSITION&)>(&DATATYPE_POSITION::operator=)), "=");

		// 属性访问
		pChaiScript->add(chaiscript::fun(&DATATYPE_POSITION::x), "x");
		pChaiScript->add(chaiscript::fun(&DATATYPE_POSITION::y), "y");
		pChaiScript->add(chaiscript::fun(&DATATYPE_POSITION::z), "z");
		pChaiScript->add(chaiscript::fun(&DATATYPE_POSITION::sim_timestamp), "sim_timestamp");
		// 修正4：正确注册比较运算符
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_POSITION::*)(const DATATYPE_POSITION&) const>(&DATATYPE_POSITION::operator==)), "==");
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_POSITION::*)(const DATATYPE_POSITION&) const>(&DATATYPE_POSITION::operator!=)), "!=");

		pChaiScript->add(chaiscript::fun(static_cast<std::string(DATATYPE_POSITION::*)() const>(&DATATYPE_POSITION::to_string)), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](DATATYPE_POSITION& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
		pChaiScript->add(chaiscript::fun([](DATATYPE_NUMERICAL x, DATATYPE_NUMERICAL y, DATATYPE_NUMERICAL z, DATATYPE_NUMERICAL t) {return DATATYPE_POSITION(x, y, z, t); }), "create_position");
	}
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	tagSpaceLocation::tagSpaceLocation()
		:lon(0.0),
		lat(0.0),
		hgt(0.0),
		ref(0.0),
		sim_timestamp(0.0) {
	}
	tagSpaceLocation::tagSpaceLocation(DATATYPE_NUMERICAL _lon,
		DATATYPE_NUMERICAL _lat,
		DATATYPE_NUMERICAL _hgt,
		DATATYPE_INTEGER_32 _ref,
		DATATYPE_NUMERICAL _sim_timestamp)
		:lon(_lon),
		lat(_lat),
		hgt(_hgt),
		ref(_ref),
		sim_timestamp(_sim_timestamp)
	{
	}

	// 添加拷贝构造函数
	tagSpaceLocation::tagSpaceLocation(const tagSpaceLocation& other)
		:lon(other.lon),
		lat(other.lat),
		hgt(other.hgt),
		ref(other.ref),
		sim_timestamp(other.sim_timestamp)
	{
	}

	// 添加赋值运算符
	tagSpaceLocation& tagSpaceLocation::operator=(const tagSpaceLocation& other)
	{
		if (this != &other) // 自赋值检查
		{
			lon = other.lon;
			lat = other.lat;
			hgt = other.hgt;
			ref = other.ref;
			sim_timestamp = other.sim_timestamp;
		}
		return *this;
	}
	bool tagSpaceLocation::operator==(const tagSpaceLocation& other) const
	{
		return lon == other.lon &&
			lat == other.lat &&
			hgt == other.hgt &&
			ref == other.ref &&
			sim_timestamp == other.sim_timestamp;
	}
	bool tagSpaceLocation::operator != (const tagSpaceLocation& other) const
	{
		return !(*this == other);
	}

	// 添加小于运算符
	bool tagSpaceLocation::operator<(const tagSpaceLocation& other) const {
		if (sim_timestamp != other.sim_timestamp)
			return sim_timestamp < other.sim_timestamp;
		if (lon != other.lon)
			return lon < other.lon;
		if (lat != other.lat)
			return lat < other.lat;
		return hgt < other.hgt;
	}

	size_t tagSpaceLocation::hash() const {
		size_t h1 = std::hash<DATATYPE_NUMERICAL>()(lon);
		size_t h2 = std::hash<DATATYPE_NUMERICAL>()(lat);
		size_t h3 = std::hash<DATATYPE_NUMERICAL>()(hgt);
		size_t h4 = std::hash<DATATYPE_INTEGER_32>()(ref);
		size_t h5 = std::hash<DATATYPE_NUMERICAL>()(sim_timestamp);
		return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3) ^ (h5 << 4);
	}

	std::string tagSpaceLocation::to_string() const
	{
		std::stringstream ss;
		ss << "Location[" << "lon:" << to_string_value(lon) << " lat:" << to_string_value(lat) << " hgt:" << to_string_value(hgt) << " ref:" << to_string_value(ref) << " sim_timestamp:" << to_string_value(sim_timestamp) << "]";
		return ss.str();
	}
	void tagSpaceLocation::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
	}

	void tagSpaceLocation::registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		std::string t_name = "Location";
		pChaiScript->add(chaiscript::user_type<DATATYPE_LOCATION>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_LOCATION()>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_LOCATION(DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_INTEGER_32, DATATYPE_NUMERICAL)>(), t_name);
		// 注册拷贝构造函数
		pChaiScript->add(chaiscript::constructor<DATATYPE_LOCATION(const DATATYPE_LOCATION&)>(), t_name);
		// 注册赋值运算符
		pChaiScript->add(chaiscript::fun(static_cast<DATATYPE_LOCATION & (DATATYPE_LOCATION::*)(const DATATYPE_LOCATION&)>(&DATATYPE_LOCATION::operator=)), "=");

		// 属性访问
		pChaiScript->add(chaiscript::fun(&DATATYPE_LOCATION::lon), "lon");
		pChaiScript->add(chaiscript::fun(&DATATYPE_LOCATION::lat), "lat");
		pChaiScript->add(chaiscript::fun(&DATATYPE_LOCATION::hgt), "hgt");
		pChaiScript->add(chaiscript::fun(&DATATYPE_LOCATION::ref), "ref");
		pChaiScript->add(chaiscript::fun(&DATATYPE_LOCATION::sim_timestamp), "sim_timestamp");

		// 比较运算符
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_LOCATION::*)(const DATATYPE_LOCATION&) const>(&DATATYPE_LOCATION::operator==)), "==");
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_LOCATION::*)(const DATATYPE_LOCATION&) const>(&DATATYPE_LOCATION::operator!=)), "!=");

		// 转换为字符串
		pChaiScript->add(chaiscript::fun(static_cast<std::string(DATATYPE_LOCATION::*)() const>(&DATATYPE_LOCATION::to_string)), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](DATATYPE_LOCATION& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
		pChaiScript->add(chaiscript::fun([](DATATYPE_NUMERICAL lon, DATATYPE_NUMERICAL lat, DATATYPE_NUMERICAL hgt, DATATYPE_INTEGER_32 ref, DATATYPE_NUMERICAL t) {return DATATYPE_LOCATION(lon, lat, hgt, ref, t); }), "create_location");
	}
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	tagSpaceAttitude::tagSpaceAttitude()
		:roll(0.0),
		pitch(0.0),
		azimuth(0.0) {
	}
	tagSpaceAttitude::tagSpaceAttitude(DATATYPE_NUMERICAL _roll,
		DATATYPE_NUMERICAL _pitch,
		DATATYPE_NUMERICAL _azimuth)
		: roll(_roll),
		pitch(_pitch),
		azimuth(_azimuth)
	{
	}

	// 添加拷贝构造函数
	tagSpaceAttitude::tagSpaceAttitude(const tagSpaceAttitude& other)
		: roll(other.roll),
		pitch(other.pitch),
		azimuth(other.azimuth)
	{
	}

	// 添加赋值运算符
	tagSpaceAttitude& tagSpaceAttitude::operator=(const tagSpaceAttitude& other)
	{
		if (this != &other) // 自赋值检查
		{
			roll = other.roll;
			pitch = other.pitch;
			azimuth = other.azimuth;
		}
		return *this;
	}
	bool tagSpaceAttitude::operator==(const tagSpaceAttitude& other) const
	{
		return roll == other.roll &&
			pitch == other.pitch &&
			azimuth == other.azimuth;
	}
	bool tagSpaceAttitude::operator != (const tagSpaceAttitude& other) const
	{
		return !(*this == other);
	}

	// 添加小于运算符
	bool tagSpaceAttitude::operator<(const tagSpaceAttitude& other) const {
		if (roll != other.roll)
			return roll < other.roll;
		if (pitch != other.pitch)
			return pitch < other.pitch;
		return azimuth < other.azimuth;
	}

	size_t tagSpaceAttitude::hash() const {
		size_t h1 = std::hash<DATATYPE_NUMERICAL>()(roll);
		size_t h2 = std::hash<DATATYPE_NUMERICAL>()(pitch);
		size_t h3 = std::hash<DATATYPE_NUMERICAL>()(azimuth);
		return h1 ^ (h2 << 1) ^ (h3 << 2);
	}

	std::string tagSpaceAttitude::to_string() const
	{
		std::stringstream ss;
		ss << "Attitude[" << "roll:" << to_string_value(roll) << " pitch:" << to_string_value(pitch) << " azimuth:" << to_string_value(azimuth) << "]";
		return ss.str();
	}
	void tagSpaceAttitude::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
	}

	void tagSpaceAttitude::registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		std::string t_name = "Attitude";
		pChaiScript->add(chaiscript::user_type<DATATYPE_ATTITUDE>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_ATTITUDE()>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_ATTITUDE(DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL)>(), t_name);
		// 注册拷贝构造函数
		pChaiScript->add(chaiscript::constructor<DATATYPE_ATTITUDE(const DATATYPE_ATTITUDE&)>(), t_name);
		// 注册赋值运算符
		pChaiScript->add(chaiscript::fun(static_cast<DATATYPE_ATTITUDE & (DATATYPE_ATTITUDE::*)(const DATATYPE_ATTITUDE&)>(&DATATYPE_ATTITUDE::operator=)), "=");

		// 属性访问
		pChaiScript->add(chaiscript::fun(&DATATYPE_ATTITUDE::roll), "roll");
		pChaiScript->add(chaiscript::fun(&DATATYPE_ATTITUDE::pitch), "pitch");
		pChaiScript->add(chaiscript::fun(&DATATYPE_ATTITUDE::azimuth), "azimuth");

		// 比较运算符
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_ATTITUDE::*)(const DATATYPE_ATTITUDE&) const>(&DATATYPE_ATTITUDE::operator==)), "==");
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_ATTITUDE::*)(const DATATYPE_ATTITUDE&) const>(&DATATYPE_ATTITUDE::operator!=)), "!=");

		// 转换为字符串
		pChaiScript->add(chaiscript::fun(static_cast<std::string(DATATYPE_ATTITUDE::*)() const>(&DATATYPE_ATTITUDE::to_string)), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](DATATYPE_ATTITUDE& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
		pChaiScript->add(chaiscript::fun([](DATATYPE_NUMERICAL roll, DATATYPE_NUMERICAL pitch, DATATYPE_NUMERICAL azimuth) {return DATATYPE_ATTITUDE(roll, pitch, azimuth); }), "create_attitude");
	}
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	tagSpaceWaypoint::tagSpaceWaypoint()
		:lon(0.0),
		lat(0.0),
		hgt(0.0),
		ref(0.0),
		t(0.0),
		useExt(0.0),
		speed(0.0),
		roll(0.0),
		pitch(0.0),
		yaw(0.0),
		yawEx(0.0) {}
	tagSpaceWaypoint::tagSpaceWaypoint(DATATYPE_NUMERICAL _lon,
		DATATYPE_NUMERICAL _lat,
		DATATYPE_NUMERICAL _hgt,
		DATATYPE_INTEGER_32 _ref,
		DATATYPE_NUMERICAL _sim_timestamp,
		DATATYPE_NUMERICAL _useExt,
		DATATYPE_NUMERICAL _speed,
		DATATYPE_NUMERICAL _roll,
		DATATYPE_NUMERICAL _pitch,
		DATATYPE_NUMERICAL _yaw,
		DATATYPE_NUMERICAL _yawEx)
		:lon(_lon),
		lat(_lat),
		hgt(_hgt),
		ref(_ref),
		t(_sim_timestamp),
		useExt(_useExt),
		speed(_speed),
		roll(_roll),
		pitch(_pitch),
		yaw(_yaw),
		yawEx(_yawEx)
	{
	}

	// 添加拷贝构造函数
	tagSpaceWaypoint::tagSpaceWaypoint(const tagSpaceWaypoint& other)
		:lon(other.lon),
		lat(other.lat),
		hgt(other.hgt),
		ref(other.ref),
		t(other.t),
		useExt(other.useExt),
		speed(other.speed),
		roll(other.roll),
		pitch(other.pitch),
		yaw(other.yaw),
		yawEx(other.yawEx)
	{
	}

	// 添加赋值运算符
	tagSpaceWaypoint& tagSpaceWaypoint::operator=(const tagSpaceWaypoint& other)
	{
		if (this != &other) // 自赋值检查
		{
			lon = other.lon;
			lat = other.lat;
			hgt = other.hgt;
			ref = other.ref;
			t = other.t;
			useExt = other.useExt;
			speed = other.speed;
			roll = other.roll;
			pitch = other.pitch;
			yaw = other.yaw;
			yawEx = other.yawEx;
		}
		return *this;
	}
	bool tagSpaceWaypoint::operator==(const tagSpaceWaypoint& other) const
	{
		return lon == other.lon &&
			lat == other.lat &&
			hgt == other.hgt &&
			ref == other.ref &&
			t == other.t &&
			useExt == other.useExt &&
			speed == other.speed &&
			roll == other.roll &&
			pitch == other.pitch &&
			yaw == other.yaw &&
			yawEx == other.yawEx;
	}
	bool tagSpaceWaypoint::operator != (const tagSpaceWaypoint& other) const
	{
		return !(*this == other);
	}

	// 添加小于运算符
	bool tagSpaceWaypoint::operator<(const tagSpaceWaypoint& other) const {
		if (t != other.t)
			return t < other.t;
		if (lon != other.lon)
			return lon < other.lon;
		if (lat != other.lat)
			return lat < other.lat;
		if (hgt != other.hgt)
			return hgt < other.hgt;
		if (speed != other.speed)
			return speed < other.speed;
		if (roll != other.roll)
			return roll < other.roll;
		if (pitch != other.pitch)
			return pitch < other.pitch;
		return yaw < other.yaw;
	}


	size_t tagSpaceWaypoint::hash() const {
		size_t h1 = std::hash<DATATYPE_NUMERICAL>()(lon);
		size_t h2 = std::hash<DATATYPE_NUMERICAL>()(lat);
		size_t h3 = std::hash<DATATYPE_NUMERICAL>()(hgt);
		size_t h4 = std::hash<DATATYPE_INTEGER_32>()(ref);
		size_t h5 = std::hash<DATATYPE_NUMERICAL>()(t);
		size_t h6 = std::hash<DATATYPE_NUMERICAL>()(useExt);
		size_t h7 = std::hash<DATATYPE_NUMERICAL>()(speed);
		size_t h8 = std::hash<DATATYPE_NUMERICAL>()(roll);
		size_t h9 = std::hash<DATATYPE_NUMERICAL>()(pitch);
		size_t h10 = std::hash<DATATYPE_NUMERICAL>()(yaw);
		size_t h11 = std::hash<DATATYPE_NUMERICAL>()(yawEx);
		return h1 ^ (h2 << 1) ^ (h3 << 2) ^ (h4 << 3) ^ (h5 << 4) ^ (h6 << 5) ^ (h7 << 6) ^ (h8 << 7) ^ (h9 << 8) ^ (h10 << 9) ^ (h11 << 10);
	}
	std::string tagSpaceWaypoint::to_string() const
	{
		std::stringstream ss;
		ss << "Waypoint[" << "lon:" << to_string_value(lon) << " lat:" << to_string_value(lat) << " hgt:" << to_string_value(hgt) << " ref:" << to_string_value(ref) << " t:" << to_string_value(t)
			<< " useExt:" << to_string_value(useExt) << " speed:" << to_string_value(speed) << " roll:" << to_string_value(roll) << " pitch:" << to_string_value(pitch) << " yaw:" << to_string_value(yaw) << " yawEx:" << to_string_value(yawEx) << "]";
		return ss.str();
	}
	void tagSpaceWaypoint::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
	}
	void tagSpaceWaypoint::registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		std::string t_name = "Waypoint";
		pChaiScript->add(chaiscript::user_type<DATATYPE_WAYPOINT>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_WAYPOINT()>(), t_name);
		pChaiScript->add(chaiscript::constructor<DATATYPE_WAYPOINT(DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_INTEGER_32, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL, DATATYPE_NUMERICAL)>(), t_name);

		// 注册拷贝构造函数
		pChaiScript->add(chaiscript::constructor<DATATYPE_WAYPOINT(const DATATYPE_WAYPOINT&)>(), t_name);

		// 注册赋值运算符
		pChaiScript->add(chaiscript::fun(static_cast<DATATYPE_WAYPOINT & (DATATYPE_WAYPOINT::*)(const DATATYPE_WAYPOINT&)>(&DATATYPE_WAYPOINT::operator=)), "=");

		// 属性访问
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::lon), "lon");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::lat), "lat");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::hgt), "hgt");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::ref), "ref");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::t), "t");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::useExt), "useExt");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::speed), "speed");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::roll), "roll");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::pitch), "pitch");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::yaw), "yaw");
		pChaiScript->add(chaiscript::fun(&DATATYPE_WAYPOINT::yawEx), "yawEx");

		// 修正4：正确注册比较运算符
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_WAYPOINT::*)(const DATATYPE_WAYPOINT&) const>(&DATATYPE_WAYPOINT::operator==)), "==");
		pChaiScript->add(chaiscript::fun(static_cast<bool (DATATYPE_WAYPOINT::*)(const DATATYPE_WAYPOINT&) const>(&DATATYPE_WAYPOINT::operator!=)), "!=");

		// 转换为字符串
		pChaiScript->add(chaiscript::fun(static_cast<std::string(DATATYPE_WAYPOINT::*)() const>(&DATATYPE_WAYPOINT::to_string)), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](DATATYPE_WAYPOINT& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
		pChaiScript->add(chaiscript::fun([](DATATYPE_NUMERICAL lon, DATATYPE_NUMERICAL lat, DATATYPE_NUMERICAL hgt, DATATYPE_INTEGER_32 ref, DATATYPE_NUMERICAL t, DATATYPE_NUMERICAL useExt, DATATYPE_NUMERICAL speed, DATATYPE_NUMERICAL roll, DATATYPE_NUMERICAL pitch, DATATYPE_NUMERICAL yaw, DATATYPE_NUMERICAL yawEx) {return DATATYPE_WAYPOINT(lon, lat, hgt, ref, t, useExt, speed, roll, pitch, yaw, yawEx); }), "create_waypoint");
	}
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	StateSpace::StateSpace()
		: m_ParamDataType(VariablesSpace::E_DATATYPE_NULL)
		, m_agent_id(0)
		, m_pEvaluatorSpacePtr(nullptr)
		, m_bValid(false)
		, m_bUpdateStatus(true)
		, m_bInit(false)
		, m_var_update_callback_func(nullptr)
	{
	}

	StateSpace::~StateSpace()
	{
#ifndef USING_ONE_SAPCE
		release();
#endif
	}

	void StateSpace::set_agent_id(iagnt::AgentIdType _agent_id)
	{
		m_agent_id =_agent_id;
	}


#if 1

#define SET_VALUE_TYPE(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            this->update_variable(*pdstptr); \
        }\
    }break;


	StateSpace::StateSpace(const StateSpace& other)
		: m_ParamDataType(VariablesSpace::E_DATATYPE_NULL)
		, m_pEvaluatorSpacePtr(nullptr)
		, m_bValid(false)
		, m_bUpdateStatus(true)
		, m_bInit(false)
		, m_var_update_callback_func(nullptr)
	{
		if (this != &other) // 自赋值检查
		{
#ifndef USING_ONE_SAPCE 
			setKernelStateDataType(other.m_statename, other.m_ParamDataType);
			switch (other.m_ParamDataType)
			{
				SET_VALUE_TYPE(DATATYPE_BOOL);
				SET_VALUE_TYPE(DATATYPE_CHAR);
				SET_VALUE_TYPE(DATATYPE_BYTE);
				SET_VALUE_TYPE(DATATYPE_INTEGER_8);
				SET_VALUE_TYPE(DATATYPE_INTEGER_16);
				SET_VALUE_TYPE(DATATYPE_INTEGER_32);
				SET_VALUE_TYPE(DATATYPE_INTEGER_64);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_8);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_16);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_32);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_64);
				SET_VALUE_TYPE(E_DATATYPE_INTEGER);
				SET_VALUE_TYPE(E_DATATYPE_UINTEGER);
				SET_VALUE_TYPE(E_DATATYPE_ID);
				SET_VALUE_TYPE(DATATYPE_NUMERICAL);
				SET_VALUE_TYPE(DATATYPE_STRING);
				SET_VALUE_TYPE(DATATYPE_POSITION);
				SET_VALUE_TYPE(DATATYPE_LOCATION);
				SET_VALUE_TYPE(DATATYPE_ATTITUDE);
				SET_VALUE_TYPE(DATATYPE_WAYPOINT);
				SET_VALUE_TYPE(DATATYPE_BOOLS);
				SET_VALUE_TYPE(DATATYPE_CHARS);
				SET_VALUE_TYPE(DATATYPE_BYTES);
				SET_VALUE_TYPE(DATATYPE_NUMERICALS);
				SET_VALUE_TYPE(DATATYPE_INTEGERS);
				SET_VALUE_TYPE(DATATYPE_UINTEGERS);
				SET_VALUE_TYPE(DATATYPE_IDS);
				SET_VALUE_TYPE(DATATYPE_STRINGS);
				SET_VALUE_TYPE(DATATYPE_POSITIONS);
				SET_VALUE_TYPE(DATATYPE_LOCATIONS);
				SET_VALUE_TYPE(DATATYPE_ATTITUDES);
				SET_VALUE_TYPE(DATATYPE_WAYPOINTS);
				SET_VALUE_TYPE(DATATYPE_MAP_S2b);
				SET_VALUE_TYPE(DATATYPE_MAP_S2C);
				SET_VALUE_TYPE(DATATYPE_MAP_S2B);
				SET_VALUE_TYPE(DATATYPE_MAP_S2S);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I8);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I16);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I32);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I64);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U8);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U16);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U32);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U64);
				SET_VALUE_TYPE(DATATYPE_MAP_S2ID);
				SET_VALUE_TYPE(DATATYPE_MAP_S2N);
				SET_VALUE_TYPE(DATATYPE_MAP_S2P);
				SET_VALUE_TYPE(DATATYPE_MAP_S2L);
				SET_VALUE_TYPE(DATATYPE_MAP_S2A);
				SET_VALUE_TYPE(DATATYPE_MAP_S2W);
				SET_VALUE_TYPE(DATATYPE_MAP_I2b);
				SET_VALUE_TYPE(DATATYPE_MAP_I2C);
				SET_VALUE_TYPE(DATATYPE_MAP_I2B);
				SET_VALUE_TYPE(DATATYPE_MAP_I2S);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I8);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I16);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I32);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I64);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U8);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U16);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U32);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U64);
				SET_VALUE_TYPE(DATATYPE_MAP_I2ID);
				SET_VALUE_TYPE(DATATYPE_MAP_I2N);
				SET_VALUE_TYPE(DATATYPE_MAP_I2P);
				SET_VALUE_TYPE(DATATYPE_MAP_I2L);
				SET_VALUE_TYPE(DATATYPE_MAP_I2A);
				SET_VALUE_TYPE(DATATYPE_MAP_I2W);
			default:
				break;
			}
#else
			m_ParamDataType = other.m_ParamDataType;
			m_statename = other.m_statename;
			m_statename_ex = other.m_statename_ex;
			m_pEvaluatorSpacePtr = other.m_pEvaluatorSpacePtr;
			m_bValid = other.m_bValid;
			m_bUpdateStatus.store(other.m_bUpdateStatus);
			m_bInit.store(other.m_bInit);
			m_var_update_callback_func = other.m_var_update_callback_func;
#endif
		}
	}


	StateSpace::StateSpace(StateSpace&& other)
		: m_ParamDataType(VariablesSpace::E_DATATYPE_NULL)
		, m_pEvaluatorSpacePtr(nullptr)
		, m_bValid(false)
		, m_bUpdateStatus(true)
		, m_bInit(false)
		, m_var_update_callback_func(nullptr)
	{
		if (this != &other) // 自赋值检查
		{
			m_ParamDataType = other.m_ParamDataType;
			m_statename = std::move(other.m_statename);
			m_statename_ex = std::move(other.m_statename_ex);
			m_pEvaluatorSpacePtr = std::move(other.m_pEvaluatorSpacePtr);
			other.m_pEvaluatorSpacePtr = nullptr;
			m_bValid = other.m_bValid;

			m_bUpdateStatus.store(other.m_bUpdateStatus);
			m_bInit.store(other.m_bInit);
			m_var_update_callback_func = std::move(other.m_var_update_callback_func);
			other.m_var_update_callback_func = nullptr;
		}
	}

	StateSpace& StateSpace::operator=(const StateSpace& other)
	{
		if (this != &other) // 自赋值检查
		{
#ifndef USING_ONE_SAPCE
			setKernelStateDataType(other.m_statename, other.m_ParamDataType);
			switch (other.m_ParamDataType)
			{
				SET_VALUE_TYPE(DATATYPE_BOOL);
				SET_VALUE_TYPE(DATATYPE_CHAR);
				SET_VALUE_TYPE(DATATYPE_BYTE);
				SET_VALUE_TYPE(DATATYPE_INTEGER_8);
				SET_VALUE_TYPE(DATATYPE_INTEGER_16);
				SET_VALUE_TYPE(DATATYPE_INTEGER_32);
				SET_VALUE_TYPE(DATATYPE_INTEGER_64);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_8);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_16);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_32);
				SET_VALUE_TYPE(DATATYPE_UINTEGER_64);
				SET_VALUE_TYPE(E_DATATYPE_INTEGER);
				SET_VALUE_TYPE(E_DATATYPE_UINTEGER);
				SET_VALUE_TYPE(E_DATATYPE_ID);
				SET_VALUE_TYPE(DATATYPE_NUMERICAL);
				SET_VALUE_TYPE(DATATYPE_STRING);
				SET_VALUE_TYPE(DATATYPE_POSITION);
				SET_VALUE_TYPE(DATATYPE_LOCATION);
				SET_VALUE_TYPE(DATATYPE_ATTITUDE);
				SET_VALUE_TYPE(DATATYPE_WAYPOINT);
				SET_VALUE_TYPE(DATATYPE_BOOLS);
				SET_VALUE_TYPE(DATATYPE_CHARS);
				SET_VALUE_TYPE(DATATYPE_BYTES);
				SET_VALUE_TYPE(DATATYPE_NUMERICALS);
				SET_VALUE_TYPE(DATATYPE_INTEGERS);
				SET_VALUE_TYPE(DATATYPE_UINTEGERS);
				SET_VALUE_TYPE(DATATYPE_IDS);
				SET_VALUE_TYPE(DATATYPE_STRINGS);
				SET_VALUE_TYPE(DATATYPE_POSITIONS);
				SET_VALUE_TYPE(DATATYPE_LOCATIONS);
				SET_VALUE_TYPE(DATATYPE_ATTITUDES);
				SET_VALUE_TYPE(DATATYPE_WAYPOINTS);
				SET_VALUE_TYPE(DATATYPE_MAP_S2b);
				SET_VALUE_TYPE(DATATYPE_MAP_S2C);
				SET_VALUE_TYPE(DATATYPE_MAP_S2B);
				SET_VALUE_TYPE(DATATYPE_MAP_S2S);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I8);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I16);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I32);
				SET_VALUE_TYPE(DATATYPE_MAP_S2I64);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U8);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U16);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U32);
				SET_VALUE_TYPE(DATATYPE_MAP_S2U64);
				SET_VALUE_TYPE(DATATYPE_MAP_S2ID);
				SET_VALUE_TYPE(DATATYPE_MAP_S2N);
				SET_VALUE_TYPE(DATATYPE_MAP_S2P);
				SET_VALUE_TYPE(DATATYPE_MAP_S2L);
				SET_VALUE_TYPE(DATATYPE_MAP_S2A);
				SET_VALUE_TYPE(DATATYPE_MAP_S2W);
				SET_VALUE_TYPE(DATATYPE_MAP_I2b);
				SET_VALUE_TYPE(DATATYPE_MAP_I2C);
				SET_VALUE_TYPE(DATATYPE_MAP_I2B);
				SET_VALUE_TYPE(DATATYPE_MAP_I2S);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I8);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I16);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I32);
				SET_VALUE_TYPE(DATATYPE_MAP_I2I64);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U8);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U16);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U32);
				SET_VALUE_TYPE(DATATYPE_MAP_I2U64);
				SET_VALUE_TYPE(DATATYPE_MAP_I2ID);
				SET_VALUE_TYPE(DATATYPE_MAP_I2N);
				SET_VALUE_TYPE(DATATYPE_MAP_I2P);
				SET_VALUE_TYPE(DATATYPE_MAP_I2L);
				SET_VALUE_TYPE(DATATYPE_MAP_I2A);
				SET_VALUE_TYPE(DATATYPE_MAP_I2W);
			default:
				break;
			}
#else
			m_ParamDataType = other.m_ParamDataType;
			m_statename = other.m_statename;
			m_statename_ex = other.m_statename_ex;
			m_pEvaluatorSpacePtr = other.m_pEvaluatorSpacePtr;
			m_bValid = other.m_bValid;
			m_bUpdateStatus.store(other.m_bUpdateStatus);
			m_bInit.store(other.m_bInit);
			m_var_update_callback_func = other.m_var_update_callback_func;
#endif

		}
		return *this;
	}
#endif

	bool StateSpace::operator==(const StateSpace& other) const
	{
		return m_ParamDataType == other.m_ParamDataType &&
			m_statename == other.m_statename &&
			m_pEvaluatorSpacePtr == other.m_pEvaluatorSpacePtr &&
			m_bValid == other.m_bValid &&
			m_bUpdateStatus == other.m_bUpdateStatus &&
			m_bInit == other.m_bInit &&
			m_var_update_callback_func.target<void(*)(const QString&)>() == other.m_var_update_callback_func.target<void(*)(const QString&)>();
	}

	void StateSpace::set_var_update_callback_func(StateSpace::variables_update_trigger_callback _var_update_trigger_callback)
	{
		m_var_update_callback_func = std::move(_var_update_trigger_callback);
	}

	bool StateSpace::operator != (const StateSpace& other) const
	{
		return !(*this == other);
	}

	bool StateSpace::operator<(const StateSpace& other) const
	{
		if (m_ParamDataType != other.m_ParamDataType)
			return m_ParamDataType < other.m_ParamDataType;
		if (m_statename != other.m_statename)
			return m_statename < other.m_statename;
		if (m_pEvaluatorSpacePtr != other.m_pEvaluatorSpacePtr)
			return m_pEvaluatorSpacePtr < other.m_pEvaluatorSpacePtr;
		return m_bValid < other.m_bValid;
	}

#define ADD_IMPLEMENT_GET_VARIABLE(VARTYPE,TYPENAME)\
    pChaiScript->add(chaiscript::fun(static_cast<chaiscript::Boxed_Value (StateSpace::*)() const>(&StateSpace::get_variable_##VARTYPE)), "get_variable_"#TYPENAME);


#define REGISTER_MAP_TO_SCRIPT(VARTYPE,TYPENAME)\
    register_unordered_map<VARTYPE::key_type, VARTYPE::mapped_type>(pChaiScriptInstance, #TYPENAME);

#define REGISTER_DATATYPE_TO_SCRIPT(VARTYPE,TYPENAME)\
	{\
		pChaiScript->add(chaiscript::user_type<VARTYPE>(), #TYPENAME);\
		pChaiScript->add(chaiscript::constructor<VARTYPE()>(), #TYPENAME);\
		pChaiScript->add(chaiscript::constructor<VARTYPE(VARTYPE)>(),  #TYPENAME);\
		pChaiScript->add(chaiscript::constructor<VARTYPE(const VARTYPE&)>(), #TYPENAME);\
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const VARTYPE& val) -> void {std::stringstream buffer;buffer <<" "<< #TYPENAME <<":"<< val;AgentHandleProcessorPool::instance().script_trace_print(buffer.str(),pChaiScriptInstance.get()); }), "print");\
	}


	void StateSpace::registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		pChaiScript->add(chaiscript::user_type<StateSpace>(), "StateSpace");
		pChaiScript->add(chaiscript::constructor<StateSpace()>(), "StateSpace");
		pChaiScript->add(chaiscript::constructor<StateSpace(const StateSpace&)>(), "StateSpace");
		pChaiScript->add(chaiscript::fun(static_cast<StateSpace & (StateSpace::*)(const StateSpace&)>(&StateSpace::operator=)), "=");
		pChaiScript->add(chaiscript::fun(static_cast<bool (StateSpace::*)(const StateSpace&) const>(&StateSpace::operator==)), "==");
		pChaiScript->add(chaiscript::fun(static_cast<bool (StateSpace::*)(const StateSpace&) const>(&StateSpace::operator!=)), "!=");
		pChaiScript->add(chaiscript::fun(static_cast<std::string(StateSpace::*)() const>(&StateSpace::to_string)), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](StateSpace& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](StateSpace& handle) ->void {handle.printf(pChaiScriptInstance); }), "print");

		pChaiScript->add(chaiscript::fun([](StateSpace& space) -> E_DATATYPE {return space.getParamDataType(); }), "get_param_type");
		pChaiScript->add(chaiscript::fun(static_cast<chaiscript::Boxed_Value&(StateSpace::*)()>(&StateSpace::get)), "get");



#if 0
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_BOOL& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_CHAR& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER_8& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_UINTEGER_8& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER_16& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_UINTEGER_16& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER_32& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_UINTEGER_32& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_ID& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_NUMERICAL& val) ->bool { return handle.set(val); }), "set");

		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_STRING& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_POSITION& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_LOCATION& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_ATTITUDE& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_WAYPOINT& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_BOOLS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_CHARS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_BYTES& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_NUMERICALS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGERS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_IDS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_STRINGS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_POSITIONS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_LOCATIONS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_ATTITUDES& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_WAYPOINTS& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2b& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2C& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2S& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I8& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I16& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I32& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I64& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2U8& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2U16& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2U32& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2ID& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2N& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2P& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2L& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2A& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2W& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2b& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2C& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2S& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I8& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I16& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I32& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I64& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2U8& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2U16& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2U32& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2ID& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2N& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2P& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2L& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2A& val) ->bool { return handle.set(val); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2W& val) ->bool { return handle.set(val); }), "set");

		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_BOOL& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_CHAR& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER_8& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_UINTEGER_8& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER_16& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_UINTEGER_16& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER_32& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_UINTEGER_32& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGER& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_ID& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_NUMERICAL& val) ->bool { return handle.set(val); }), "=");

		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_STRING& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_POSITION& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_LOCATION& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_ATTITUDE& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_WAYPOINT& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_BOOLS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_CHARS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_BYTES& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_NUMERICALS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_INTEGERS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_IDS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_STRINGS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_POSITIONS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_LOCATIONS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_ATTITUDES& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_WAYPOINTS& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2b& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2C& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2S& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I8& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I16& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I32& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2I64& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2U8& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2U16& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2U32& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2ID& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2N& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2P& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2L& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2A& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_S2W& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2b& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2C& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2S& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I8& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I16& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I32& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2I64& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2U8& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2U16& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2U32& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2ID& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2N& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2P& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2L& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2A& val) ->bool { return handle.set(val); }), "=");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const DATATYPE_MAP_I2W& val) ->bool { return handle.set(val); }), "=");
#else
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const chaiscript::Boxed_Value& bv) ->bool { return handle.set_ex(bv); }), "set");
		pChaiScript->add(chaiscript::fun([](StateSpace& handle, const chaiscript::Boxed_Value& bv) ->bool { return handle.set_ex(bv);}), "=");
#endif
		chaiscript::ModulePtr m = chaiscript::ModulePtr(new chaiscript::Module());

		chaiscript::utility::add_class<E_DATATYPE>(*m,
			"E_DATATYPE",
			{
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_BOOL),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_CHAR),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_INTEGER_8),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_UINTEGER_8),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_INTEGER_16),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_UINTEGER_16),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_INTEGER_32),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_UINTEGER_32),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_INTEGER),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_ID),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_NUMERICAL),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_STRING),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_POSITION),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_LOCATION),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_ATTITUDE),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_WAYPOINT),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_BOOLS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_CHARS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_BYTES),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_NUMERICALS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_INTEGERS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_IDS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_STRINGS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_POSITIONS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_LOCATIONS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_ATTITUDES),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_WAYPOINTS),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2b),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2C),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2S),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2I8),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2I16),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2I32),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2I64),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2U8),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2U16),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2U32),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2ID),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2N),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2P),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2L),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2A),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_S2W),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2b),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2C),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2S),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2I8),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2I16),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2I32),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2I64),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2U8),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2U16),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2U32),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2ID),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2N),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2P),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2L),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2A),
				REGISTER_ENUM_TO_SCRIPT(E_DATATYPE_MAP_I2W)
			}
		);

		pChaiScript->add(m);


		pChaiScript->add(chaiscript::fun([](const E_DATATYPE& val) -> std::string
		{
			std::string str;
			switch (val)
			{
				GET_ENUM_TYPE_STRING(E_DATATYPE_BOOL);
				GET_ENUM_TYPE_STRING(E_DATATYPE_CHAR);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER_8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_UINTEGER_8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER_16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_UINTEGER_16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER_32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_UINTEGER_32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER);
				GET_ENUM_TYPE_STRING(E_DATATYPE_ID);
				GET_ENUM_TYPE_STRING(E_DATATYPE_NUMERICAL);
				GET_ENUM_TYPE_STRING(E_DATATYPE_STRING);
				GET_ENUM_TYPE_STRING(E_DATATYPE_POSITION);
				GET_ENUM_TYPE_STRING(E_DATATYPE_LOCATION);
				GET_ENUM_TYPE_STRING(E_DATATYPE_ATTITUDE);
				GET_ENUM_TYPE_STRING(E_DATATYPE_WAYPOINT);
				GET_ENUM_TYPE_STRING(E_DATATYPE_BOOLS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_CHARS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_BYTES);
				GET_ENUM_TYPE_STRING(E_DATATYPE_NUMERICALS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGERS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_IDS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_STRINGS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_POSITIONS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_LOCATIONS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_ATTITUDES);
				GET_ENUM_TYPE_STRING(E_DATATYPE_WAYPOINTS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2b);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2C);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2S);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I64);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2U8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2U16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2U32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2ID);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2N);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2P);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2L);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2A);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2W);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2b);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2C);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2S);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I64);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2U8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2U16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2U32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2ID);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2N);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2P);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2L);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2A);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2W);

			default:
				break;
			}
			return str;
		}), "to_string");

		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const E_DATATYPE& val) -> void
		{
			std::string str;
			switch (val)
			{
				GET_ENUM_TYPE_STRING(E_DATATYPE_BOOL);
				GET_ENUM_TYPE_STRING(E_DATATYPE_CHAR);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER_8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_UINTEGER_8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER_16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_UINTEGER_16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER_32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_UINTEGER_32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGER);
				GET_ENUM_TYPE_STRING(E_DATATYPE_ID);
				GET_ENUM_TYPE_STRING(E_DATATYPE_NUMERICAL);
				GET_ENUM_TYPE_STRING(E_DATATYPE_STRING);
				GET_ENUM_TYPE_STRING(E_DATATYPE_POSITION);
				GET_ENUM_TYPE_STRING(E_DATATYPE_LOCATION);
				GET_ENUM_TYPE_STRING(E_DATATYPE_ATTITUDE);
				GET_ENUM_TYPE_STRING(E_DATATYPE_WAYPOINT);
				GET_ENUM_TYPE_STRING(E_DATATYPE_BOOLS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_CHARS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_BYTES);
				GET_ENUM_TYPE_STRING(E_DATATYPE_NUMERICALS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_INTEGERS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_IDS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_STRINGS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_POSITIONS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_LOCATIONS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_ATTITUDES);
				GET_ENUM_TYPE_STRING(E_DATATYPE_WAYPOINTS);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2b);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2C);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2S);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2I64);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2U8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2U16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2U32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2ID);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2N);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2P);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2L);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2A);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_S2W);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2b);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2C);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2S);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2I64);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2U8);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2U16);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2U32);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2ID);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2N);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2P);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2L);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2A);
				GET_ENUM_TYPE_STRING(E_DATATYPE_MAP_I2W);
			default:
				break;
			}
			AgentHandleProcessorPool::instance().script_trace_print(str, pChaiScriptInstance.get());
		}), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_POSITION& val) -> void {AgentHandleProcessorPool::instance().script_trace_print(val.to_string(), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_LOCATION& val) -> void {AgentHandleProcessorPool::instance().script_trace_print(val.to_string(), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_ATTITUDE& val) -> void {AgentHandleProcessorPool::instance().script_trace_print(val.to_string(), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_WAYPOINT& val) -> void {AgentHandleProcessorPool::instance().script_trace_print(val.to_string(), pChaiScriptInstance.get()); }), "print");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_BOOL, Bool);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_CHAR, Char);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER_8, Int8);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_UINTEGER_8, Uint8);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER_16, Int16);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_UINTEGER_16, Uint16);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER_32, Int32);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_UINTEGER_32, Uint32);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER, Integer);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_ID, Id);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_NUMERICAL, Real);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_STRING, String);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_POSITION, Position);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_LOCATION, Location);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_ATTITUDE, Attitude);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_WAYPOINT, Waypoint);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_BOOLS, Bools);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_CHARS, Chars);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_BYTES, Bytes);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_NUMERICALS, Numbers);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGERS, Int64s);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_IDS, Ids);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_STRINGS, Strings);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_POSITIONS, Positions);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_LOCATIONS, Locations);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_ATTITUDES, Attitudes);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_WAYPOINTS, Waypoints);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2b, StringBool);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2C, StringChar);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2S, StringString);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I8, StringInt8);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I16, StringInt16);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I32, StringInt32);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I64, StringInt64);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2U8, StringUint8);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2U16, StringUint16);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2U32, StringUint32);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2ID, StringId);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2N, StringNumber);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2P, StringPosition);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2L, StringLocation);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2A, StringAttitude);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2W, StringWaypoint);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2b, Uint64Bool);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2C, Uint64Char);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2S, Uint64String);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I8, Uint64Int8);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I16, Uint64Int16);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I32, Uint64Int32);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I64, Uint64Int64);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2U8, Uint64Uint8);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2U16, Uint64Uint16);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2U32, Uint64Uint32);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2ID, Uint64Id);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2N, Uint64Number);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2P, Uint64Position);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2L, Uint64Location);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2A, Uint64Attitude);
		ADD_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2W, Uint64Waypoint);
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_BOOL, Bool);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_CHAR, Char);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_INTEGER_8, Int8);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_UINTEGER_8, Uint8);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_INTEGER_16, Int16);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_UINTEGER_16, Uint16);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_INTEGER_32, Int32);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_UINTEGER_32, Uint32);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_INTEGER, Integer);
		REGISTER_DATATYPE_TO_SCRIPT(DATATYPE_ID, Id);
		{
			pChaiScript->add(chaiscript::user_type<DATATYPE_NUMERICAL>(), "Real");
			pChaiScript->add(chaiscript::constructor<DATATYPE_NUMERICAL()>(), "Real");
			pChaiScript->add(chaiscript::constructor<DATATYPE_NUMERICAL(const DATATYPE_NUMERICAL&)>(), "Real");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_NUMERICAL& val) -> void {
				std::stringstream buffer; buffer << "Real: " << std::fixed << std::setprecision(10) << val; AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get());
			}), "print");
		}
		{
			pChaiScript->add(chaiscript::user_type<DATATYPE_STRING>(), "String");
			pChaiScript->add(chaiscript::constructor<DATATYPE_STRING()>(), "String");
			pChaiScript->add(chaiscript::constructor<DATATYPE_STRING(const DATATYPE_STRING&)>(), "String");
			pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_STRING& val) -> void {
				std::stringstream buffer; buffer << "String: " << "\"" << val << "\""; AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get()); }), "print");
		}
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](DATATYPE_BOOL b) { return b ? "true" : "false"; }), "to_string");



		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& parentstr, const DATATYPE_STRING& substr) {
			return QString::fromStdString(parentstr).startsWith(QString::fromStdString(substr));
		}), "startwith");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& parentstr, const DATATYPE_STRING& substr) {
			return QString::fromStdString(parentstr).endsWith(QString::fromStdString(substr));
		}), "endwith");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& parentstr, const DATATYPE_STRING& substr) {
			return QString::fromStdString(parentstr).contains(QString::fromStdString(substr));
		}), "contains");


		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& parentstr)->DATATYPE_ID {
			return QString::fromStdString(parentstr).toULongLong();
		}), "to_uint64");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& parentstr)->DATATYPE_NUMERICAL {
			return QString::fromStdString(parentstr).toDouble();
		}), "to_double");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////



#if 1
#ifdef  USING_LIST_TYPE
		register_list<DATATYPE_BOOL>(pChaiScriptInstance, "Bools");
		register_list<DATATYPE_CHAR>(pChaiScriptInstance, "Chars");
		register_list<DATATYPE_BYTE>(pChaiScriptInstance, "Bytes");
		register_list<DATATYPE_NUMERICAL>(pChaiScriptInstance, "Numbers");
		register_list<DATATYPE_INTEGER>(pChaiScriptInstance, "Int64s");
		register_list<DATATYPE_ID>(pChaiScriptInstance, "Ids");
		register_list<DATATYPE_STRING>(pChaiScriptInstance, "Strings");
		register_list<DATATYPE_POSITION>(pChaiScriptInstance, "Positions");
		register_list<DATATYPE_LOCATION>(pChaiScriptInstance, "Locations");
		register_list<DATATYPE_ATTITUDE>(pChaiScriptInstance, "Attitudes");
		register_list<DATATYPE_WAYPOINT>(pChaiScriptInstance, "Waypoints");

#else
	//register_vector<DATATYPE_BOOL>(pChaiScript, "Bools");
		register_vector<DATATYPE_CHAR>(pChaiScriptInstance, "Chars");
		register_vector<DATATYPE_UINTEGER_8>(pChaiScriptInstance, "Bytes");
		register_vector<DATATYPE_NUMERICAL>(pChaiScriptInstance, "Numbers");
		register_vector<DATATYPE_INTEGER>(pChaiScriptInstance, "Int64s");
		register_vector<DATATYPE_ID>(pChaiScriptInstance, "Ids");
		register_vector<DATATYPE_STRING>(pChaiScriptInstance, "Strings");
		register_vector<DATATYPE_POSITION>(pChaiScriptInstance, "Positions");
		register_vector<DATATYPE_LOCATION>(pChaiScriptInstance, "Locations");
		register_vector<DATATYPE_ATTITUDE>(pChaiScriptInstance, "Attitudes");
		register_vector<DATATYPE_WAYPOINT>(pChaiScriptInstance, "Waypoints");

#endif //  USING_LIST_TYPE
#else
#ifdef  USING_LIST_TYPE
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_BOOL>>("Bools"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_CHAR>>("Chars"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_BYTE>>("Bytes"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_NUMERICAL>>("Numbers"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_INTEGER>>("Int64s"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_UINTEGER>>("Uint64s"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_ID>>("Ids"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_STRING>>("Strings"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_POSITION>>("Positions"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_LOCATION>>("Locations"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_ATTITUDE>>("Attitudes"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<std::list<DATATYPE_WAYPOINT>>("Waypoints"));
#else
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_BOOL>>("Bools"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_CHAR>>("Chars"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_BYTE>>("Bytes"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_NUMERICAL>>("Numbers"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_INTEGER>>("Int64s"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_UINTEGER>>("Uint64s"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_ID>>("Ids"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_STRING>>("Strings"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_POSITION>>("Positions"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_LOCATION>>("Locations"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_ATTITUDE>>("Attitudes"));
		pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<std::vector<DATATYPE_WAYPOINT>>("Waypoints"));
#endif //  USING_LIST_TYPE

#endif

		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2b, StringBool);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2C, StringChar);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2S, StringString);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2I8, StringInt8);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2I16, StringInt16);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2I32, StringInt32);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2I64, StringInt64);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2U8, StringUint8);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2U16, StringUint16);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2U32, StringUint32);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2ID, StringId);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2N, StringNumber);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2P, StringPosition);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2L, StringLocation);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2A, StringAttitude);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2W, StringWaypoint);

		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2b, Uint64Bool);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2C, Uint64Char);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2S, Uint64String);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2I8, Uint64Int8);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2I16, Uint64Int16);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2I32, Uint64Int32);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2I64, Uint64Int64);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2U8, Uint64Uint8);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2U16, Uint64Uint16);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2U32, Uint64Uint32);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2ID, Uint64Id);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2N, Uint64Number);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2P, Uint64Position);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2L, Uint64Location);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2A, Uint64Attitude);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_I2W, Uint64Waypoint);


		register_list<StateSpace>(pChaiScriptInstance, "StatesList");
		register_vector<StateSpace>(pChaiScriptInstance, "StatesVector");
		register_list<DATATYPE_BYTES>(pChaiScriptInstance, "BytesList");
		register_vector<DATATYPE_BYTES>(pChaiScriptInstance, "BytesVector");
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2STATE, StringState);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_S2MSTATE, StringStringState);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_ID2I2ID, IdIdState);
		REGISTER_MAP_TO_SCRIPT(DATATYPE_MAP_ID2I2S, IdIdString);
		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_STATES_LIST& val) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf StatesList variables **********************************************\n" + container_to_string(val), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_STATES_VECTOR& val) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf StatesVector variables **********************************************\n" + container_to_string(val), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_STATES_LIST& val) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf BytesList variables **********************************************\n" + container_to_string(val), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_STATES_VECTOR& val) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf BytesVector variables **********************************************\n" + container_to_string(val), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_MAP_S2STATE& var) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf StringState variables **********************************************\n" + map_to_string(var), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_MAP_S2MSTATE& var) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf StringStringState variables **********************************************\n" + map_to_string(var), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_MAP_ID2I2ID& var) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf IdIdState variables **********************************************\n" + map_to_string(var), pChaiScriptInstance.get()); }), "print");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const DATATYPE_MAP_ID2I2S& var) -> void {AgentHandleProcessorPool::instance().script_trace_print("********************************************** printf IdIdState variables **********************************************\n" + map_to_string(var), pChaiScriptInstance.get()); }), "print");
	}

	E_DATATYPE StateSpace::getParamDataType() const
	{
		return m_ParamDataType;
	}


	std::string StateSpace::getParamDataTypeStr() const
	{
		std::string str;
		switch (m_ParamDataType)
		{
			GET_VALUE_TYPE_STRING(DATATYPE_BOOL);
			GET_VALUE_TYPE_STRING(DATATYPE_CHAR);
			GET_VALUE_TYPE_STRING(DATATYPE_INTEGER_8);
			GET_VALUE_TYPE_STRING(DATATYPE_UINTEGER_8);
			GET_VALUE_TYPE_STRING(DATATYPE_INTEGER_16);
			GET_VALUE_TYPE_STRING(DATATYPE_UINTEGER_16);
			GET_VALUE_TYPE_STRING(DATATYPE_INTEGER_32);
			GET_VALUE_TYPE_STRING(DATATYPE_UINTEGER_32);
			GET_VALUE_TYPE_STRING(DATATYPE_INTEGER);
			GET_VALUE_TYPE_STRING(DATATYPE_ID);
			GET_VALUE_TYPE_STRING(DATATYPE_NUMERICAL);
			GET_VALUE_TYPE_STRING(DATATYPE_STRING);
			GET_VALUE_TYPE_STRING(DATATYPE_POSITION);
			GET_VALUE_TYPE_STRING(DATATYPE_LOCATION);
			GET_VALUE_TYPE_STRING(DATATYPE_ATTITUDE);
			GET_VALUE_TYPE_STRING(DATATYPE_WAYPOINT);
			GET_VALUE_TYPE_STRING(DATATYPE_BOOLS);
			GET_VALUE_TYPE_STRING(DATATYPE_CHARS);
			GET_VALUE_TYPE_STRING(DATATYPE_BYTES);
			GET_VALUE_TYPE_STRING(DATATYPE_NUMERICALS);
			GET_VALUE_TYPE_STRING(DATATYPE_INTEGERS);
			GET_VALUE_TYPE_STRING(DATATYPE_IDS);
			GET_VALUE_TYPE_STRING(DATATYPE_STRINGS);
			GET_VALUE_TYPE_STRING(DATATYPE_POSITIONS);
			GET_VALUE_TYPE_STRING(DATATYPE_LOCATIONS);
			GET_VALUE_TYPE_STRING(DATATYPE_ATTITUDES);
			GET_VALUE_TYPE_STRING(DATATYPE_WAYPOINTS);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2b);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2C);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2S);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2I8);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2I16);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2I32);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2I64);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2U8);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2U16);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2U32);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2ID);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2N);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2P);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2L);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2A);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_S2W);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2b);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2C);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2S);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2I8);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2I16);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2I32);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2I64);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2U8);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2U16);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2U32);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2ID);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2N);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2P);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2L);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2A);
			GET_VALUE_TYPE_STRING(DATATYPE_MAP_I2W);

		default:
			break;
		}
		return str;
	}

	void StateSpace::setParamDataType(const std::string& statename, const E_DATATYPE& _ParamDataType)
	{
		m_statename = statename;
		m_statename_ex = QString::fromStdString(m_statename);
		m_ParamDataType = _ParamDataType;
		E_DATATYPE old_ParamDataType = _ParamDataType;

		malloc((old_ParamDataType == _ParamDataType) ? false : true);
	}

#define CREATE_VALUE_TYPE(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        m_pEvaluatorSpacePtr = new VALUE_TYPE();\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            m_data = chaiscript::var(std::ref(*pdstptr));\
        }\
    }break;


	bool StateSpace::malloc(bool reCreate /*= false*/)
	{
		if (reCreate)
		{
			release();
		}
		if (nullptr != m_pEvaluatorSpacePtr)
		{
			return false;
		}
		try {
			switch (m_ParamDataType)
			{
				CREATE_VALUE_TYPE(DATATYPE_BOOL);
				CREATE_VALUE_TYPE(DATATYPE_CHAR);
				CREATE_VALUE_TYPE(DATATYPE_INTEGER_8);
				CREATE_VALUE_TYPE(DATATYPE_UINTEGER_8);
				CREATE_VALUE_TYPE(DATATYPE_INTEGER_16);
				CREATE_VALUE_TYPE(DATATYPE_UINTEGER_16);
				CREATE_VALUE_TYPE(DATATYPE_INTEGER_32);
				CREATE_VALUE_TYPE(DATATYPE_UINTEGER_32);
				CREATE_VALUE_TYPE(DATATYPE_INTEGER);
				CREATE_VALUE_TYPE(DATATYPE_ID);
				CREATE_VALUE_TYPE(DATATYPE_NUMERICAL);
				CREATE_VALUE_TYPE(DATATYPE_STRING);
				CREATE_VALUE_TYPE(DATATYPE_POSITION);
				CREATE_VALUE_TYPE(DATATYPE_LOCATION);
				CREATE_VALUE_TYPE(DATATYPE_ATTITUDE);
				CREATE_VALUE_TYPE(DATATYPE_WAYPOINT);
				CREATE_VALUE_TYPE(DATATYPE_BOOLS);
				CREATE_VALUE_TYPE(DATATYPE_CHARS);
				CREATE_VALUE_TYPE(DATATYPE_BYTES);
				CREATE_VALUE_TYPE(DATATYPE_NUMERICALS);
				CREATE_VALUE_TYPE(DATATYPE_INTEGERS);
				CREATE_VALUE_TYPE(DATATYPE_IDS);
				CREATE_VALUE_TYPE(DATATYPE_STRINGS);
				CREATE_VALUE_TYPE(DATATYPE_POSITIONS);
				CREATE_VALUE_TYPE(DATATYPE_LOCATIONS);
				CREATE_VALUE_TYPE(DATATYPE_ATTITUDES);
				CREATE_VALUE_TYPE(DATATYPE_WAYPOINTS);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2b);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2C);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2S);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2I8);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2I16);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2I32);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2I64);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2U8);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2U16);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2U32);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2ID);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2N);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2P);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2L);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2A);
				CREATE_VALUE_TYPE(DATATYPE_MAP_S2W);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2b);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2C);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2S);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2I8);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2I16);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2I32);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2I64);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2U8);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2U16);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2U32);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2ID);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2N);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2P);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2L);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2A);
				CREATE_VALUE_TYPE(DATATYPE_MAP_I2W);
			default:return false;
				break;
			}
		}
		catch (...)
		{
			return false;
		}
		return (m_pEvaluatorSpacePtr == nullptr) ? false : true;
	}

#define RELEASE_VALUE_TYPE(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            delete pdstptr;\
        }\
    }break;

	void StateSpace::release()
	{
		if (nullptr == m_pEvaluatorSpacePtr)
		{
			return;
		}
		switch (m_ParamDataType)
		{
			RELEASE_VALUE_TYPE(DATATYPE_BOOL);
			RELEASE_VALUE_TYPE(DATATYPE_CHAR);
			RELEASE_VALUE_TYPE(DATATYPE_INTEGER_8);
			RELEASE_VALUE_TYPE(DATATYPE_UINTEGER_8);
			RELEASE_VALUE_TYPE(DATATYPE_INTEGER_16);
			RELEASE_VALUE_TYPE(DATATYPE_UINTEGER_16);
			RELEASE_VALUE_TYPE(DATATYPE_INTEGER_32);
			RELEASE_VALUE_TYPE(DATATYPE_UINTEGER_32);
			RELEASE_VALUE_TYPE(DATATYPE_INTEGER);
			RELEASE_VALUE_TYPE(DATATYPE_ID);
			RELEASE_VALUE_TYPE(DATATYPE_NUMERICAL);
			RELEASE_VALUE_TYPE(DATATYPE_STRING);
			RELEASE_VALUE_TYPE(DATATYPE_POSITION);
			RELEASE_VALUE_TYPE(DATATYPE_LOCATION);
			RELEASE_VALUE_TYPE(DATATYPE_ATTITUDE);
			RELEASE_VALUE_TYPE(DATATYPE_WAYPOINT);
			RELEASE_VALUE_TYPE(DATATYPE_BOOLS);
			RELEASE_VALUE_TYPE(DATATYPE_CHARS);
			RELEASE_VALUE_TYPE(DATATYPE_BYTES);
			RELEASE_VALUE_TYPE(DATATYPE_NUMERICALS);
			RELEASE_VALUE_TYPE(DATATYPE_INTEGERS);
			RELEASE_VALUE_TYPE(DATATYPE_IDS);
			RELEASE_VALUE_TYPE(DATATYPE_STRINGS);
			RELEASE_VALUE_TYPE(DATATYPE_POSITIONS);
			RELEASE_VALUE_TYPE(DATATYPE_LOCATIONS);
			RELEASE_VALUE_TYPE(DATATYPE_ATTITUDES);
			RELEASE_VALUE_TYPE(DATATYPE_WAYPOINTS);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2b);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2C);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2S);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2I8);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2I16);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2I32);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2I64);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2U8);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2U16);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2U32);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2ID);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2N);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2P);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2L);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2A);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_S2W);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2b);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2C);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2S);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2I8);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2I16);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2I32);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2I64);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2U8);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2U16);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2U32);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2ID);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2N);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2P);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2L);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2A);
			RELEASE_VALUE_TYPE(DATATYPE_MAP_I2W);
		default:
			break;
		}
		m_pEvaluatorSpacePtr = nullptr;
	}

#define GET_VALUE_TO_SCRIPT(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            return chaiscript::var(std::ref(*pdstptr));\
        }\
        return chaiscript::var(VALUE_TYPE());\
    }break;

	chaiscript::Boxed_Value& StateSpace::get()
	{
#if 0
		switch (m_ParamDataType)
		{
			GET_VALUE_TO_SCRIPT(DATATYPE_BOOL);
			GET_VALUE_TO_SCRIPT(DATATYPE_CHAR);
			GET_VALUE_TO_SCRIPT(DATATYPE_INTEGER_8);
			GET_VALUE_TO_SCRIPT(DATATYPE_UINTEGER_8);
			GET_VALUE_TO_SCRIPT(DATATYPE_INTEGER_16);
			GET_VALUE_TO_SCRIPT(DATATYPE_UINTEGER_16);
			GET_VALUE_TO_SCRIPT(DATATYPE_INTEGER_32);
			GET_VALUE_TO_SCRIPT(DATATYPE_UINTEGER_32);
			GET_VALUE_TO_SCRIPT(DATATYPE_INTEGER);
			GET_VALUE_TO_SCRIPT(DATATYPE_ID);
			GET_VALUE_TO_SCRIPT(DATATYPE_NUMERICAL);
			GET_VALUE_TO_SCRIPT(DATATYPE_STRING);
			GET_VALUE_TO_SCRIPT(DATATYPE_POSITION);
			GET_VALUE_TO_SCRIPT(DATATYPE_LOCATION);
			GET_VALUE_TO_SCRIPT(DATATYPE_ATTITUDE);
			GET_VALUE_TO_SCRIPT(DATATYPE_WAYPOINT);
			GET_VALUE_TO_SCRIPT(DATATYPE_BOOLS);
			GET_VALUE_TO_SCRIPT(DATATYPE_CHARS);
			GET_VALUE_TO_SCRIPT(DATATYPE_BYTES);
			GET_VALUE_TO_SCRIPT(DATATYPE_NUMERICALS);
			GET_VALUE_TO_SCRIPT(DATATYPE_INTEGERS);
			GET_VALUE_TO_SCRIPT(DATATYPE_IDS);
			GET_VALUE_TO_SCRIPT(DATATYPE_STRINGS);
			GET_VALUE_TO_SCRIPT(DATATYPE_POSITIONS);
			GET_VALUE_TO_SCRIPT(DATATYPE_LOCATIONS);
			GET_VALUE_TO_SCRIPT(DATATYPE_ATTITUDES);
			GET_VALUE_TO_SCRIPT(DATATYPE_WAYPOINTS);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2b);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2C);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2S);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2I8);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2I16);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2I32);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2I64);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2U8);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2U16);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2U32);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2ID);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2N);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2P);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2L);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2A);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_S2W);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2b);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2C);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2S);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2I8);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2I16);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2I32);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2I64);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2U8);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2U16);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2U32);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2ID);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2N);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2P);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2L);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2A);
			GET_VALUE_TO_SCRIPT(DATATYPE_MAP_I2W);
		default:
			break;
		}
		return chaiscript::var(false);
#else
		return m_data;
#endif
	}



#define PARSE_SET_DATA(TARTYPE)\
	case VariablesSpace::E_##TARTYPE:\
	{\
		const chaiscript::Type_Info& type = bv.get_type_info(); \
			if (type == typeid(DATATYPE_BOOL))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_BOOL>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_CHAR))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_CHAR>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_INTEGER_8))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_INTEGER_8>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_INTEGER_16))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_INTEGER_16>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_INTEGER_32))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_INTEGER_32>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_UINTEGER_8))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_UINTEGER_8>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_UINTEGER_16))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_UINTEGER_16>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_UINTEGER_32))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_UINTEGER_32>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_INTEGER))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_INTEGER>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_ID))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_ID>(bv))); \
				bRet = set(val_); \
			}\
			else if (type == typeid(DATATYPE_NUMERICAL))\
			{\
				TARTYPE val_ = ((TARTYPE)(chaiscript::boxed_cast<DATATYPE_NUMERICAL>(bv))); \
				bRet = set(val_); \
			}\
			else\
			{\
				std::stringstream buffer;\
				buffer << m_statename << " val_type is " << get_type_name<TARTYPE>() << " set val_type is " << type.name();\
				AgentHandleProcessorPool::instance().script_trace_error(nullptr, m_agent_id, buffer.str(), false);\
			}\
	}break;


#define NEED_PARSE_SET_DATA(TARTYPE)\
	case VariablesSpace::E_##TARTYPE:\
	{\
		const chaiscript::Type_Info& type = bv.get_type_info();\
		if (type == typeid(TARTYPE))\
		{\
			TARTYPE val_ = chaiscript::boxed_cast<TARTYPE>(bv);\
			bRet = set(val_);\
		}\
		else\
		{\
			std::stringstream buffer;\
			buffer << m_statename << " val_type is " << get_type_name<TARTYPE>() << " set val_type is " << type.name();\
			AgentHandleProcessorPool::instance().script_trace_error(nullptr, m_agent_id, buffer.str(), false);\
		}\
	}\
	break;

	bool StateSpace::set_ex(const chaiscript::Boxed_Value& bv)
	{
		bool bRet = false;
		switch (m_ParamDataType)
		{
		case VariablesSpace::E_DATATYPE_NULL:
			break;
			PARSE_SET_DATA(DATATYPE_BOOL)
			PARSE_SET_DATA(DATATYPE_CHAR);
			PARSE_SET_DATA(DATATYPE_INTEGER_8);
			PARSE_SET_DATA(DATATYPE_INTEGER_16);
			PARSE_SET_DATA(DATATYPE_INTEGER_32);
			PARSE_SET_DATA(DATATYPE_UINTEGER_8);
			PARSE_SET_DATA(DATATYPE_UINTEGER_16);
			PARSE_SET_DATA(DATATYPE_UINTEGER_32);
			PARSE_SET_DATA(DATATYPE_INTEGER);
			PARSE_SET_DATA(DATATYPE_ID);
			PARSE_SET_DATA(DATATYPE_NUMERICAL);
			NEED_PARSE_SET_DATA(DATATYPE_STRING);
			NEED_PARSE_SET_DATA(DATATYPE_POSITION);
			NEED_PARSE_SET_DATA(DATATYPE_LOCATION);
			NEED_PARSE_SET_DATA(DATATYPE_ATTITUDE);
			NEED_PARSE_SET_DATA(DATATYPE_WAYPOINT);
			NEED_PARSE_SET_DATA(DATATYPE_BOOLS);
			NEED_PARSE_SET_DATA(DATATYPE_CHARS);
			NEED_PARSE_SET_DATA(DATATYPE_BYTES);
			NEED_PARSE_SET_DATA(DATATYPE_NUMERICALS);
			NEED_PARSE_SET_DATA(DATATYPE_INTEGERS);
			NEED_PARSE_SET_DATA(DATATYPE_IDS);
			NEED_PARSE_SET_DATA(DATATYPE_STRINGS);
			NEED_PARSE_SET_DATA(DATATYPE_POSITIONS);
			NEED_PARSE_SET_DATA(DATATYPE_LOCATIONS);
			NEED_PARSE_SET_DATA(DATATYPE_ATTITUDES);
			NEED_PARSE_SET_DATA(DATATYPE_WAYPOINTS);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2b);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2C);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2S);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2I8);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2I16);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2I32);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2I64);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2U8);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2U16);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2U32);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2ID);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2N);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2P);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2L);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2A);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_S2W);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2b);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2C);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2S);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2I8);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2I16);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2I32);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2I64);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2U8);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2U16);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2U32);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2ID);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2N);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2P);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2L);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2A);
			NEED_PARSE_SET_DATA(DATATYPE_MAP_I2W);
		default:
			break;
		}

		return bRet;
	}
	void StateSpace::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
	}

#define ADD_VALUE_TYPE_TO_SCRIPT(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            pChaiScript->add_global(chaiscript::var(std::ref(*pdstptr)), m_statename);\
        }\
    }break;

	void StateSpace::registerChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		switch (m_ParamDataType)
		{
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_BOOL);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_CHAR);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_INTEGER_8);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_UINTEGER_8);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_INTEGER_16);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_UINTEGER_16);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_INTEGER_32);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_UINTEGER_32);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_INTEGER);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_ID);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_NUMERICAL);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_STRING);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_POSITION);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_LOCATION);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_ATTITUDE);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_WAYPOINT);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_BOOLS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_CHARS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_BYTES);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_NUMERICALS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_INTEGERS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_IDS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_STRINGS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_POSITIONS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_LOCATIONS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_ATTITUDES);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_WAYPOINTS);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2b);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2C);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2S);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2I8);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2I16);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2I32);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2I64);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2U8);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2U16);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2U32);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2ID);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2N);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2P);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2L);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2A);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_S2W);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2b);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2C);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2S);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2I8);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2I16);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2I32);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2I64);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2U8);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2U16);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2U32);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2ID);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2N);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2P);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2L);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2A);
			ADD_VALUE_TYPE_TO_SCRIPT(DATATYPE_MAP_I2W);
		default:
			break;
		}
	}

	bool StateSpace::getValid() const
	{
		return m_bValid;
	}

	void StateSpace::setValid(bool bValid)
	{
		m_bValid = bValid;
	}

	bool StateSpace::getUpdateStatus() const
	{
		return m_bUpdateStatus;
	}

	void StateSpace::setUpdateStatus(bool bUpdate)
	{
		m_bUpdateStatus = bUpdate;
	}

	void StateSpace::set_data_updatestatus_new()
	{
		setUpdateStatus(true);
	}

	void StateSpace::set_data_updatestatus_old()
	{
		setUpdateStatus(false);
	}

	std::string StateSpace::getStatename() const
	{
		return m_statename;
	}


	EVALUATOR_SPACE_PTR StateSpace::getSpacePtr()
	{
		return m_pEvaluatorSpacePtr;
	}


#define NORMAL_TYPE_TO_STRING(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            using ItemType = std::decay_t<decltype(*pdstptr)>;\
            content = m_statename+":"+ get_type_name<ItemType>() +"("+ to_string_value(*pdstptr)+")"; \
        }\
    }break;

#define LIST_TYPE_TO_STRING(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            content = m_statename+":"+container_to_string(*pdstptr);\
        }\
    }break;


#define MAP_TYPE_TO_STRING(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
        VALUE_TYPE* pdstptr  = reinterpret_cast<VALUE_TYPE*>(m_pEvaluatorSpacePtr);\
        if (pdstptr)\
        {\
            content = m_statename+":"+map_to_string(*pdstptr);\
        }\
    }break;


	std::string StateSpace::to_string() const
	{
		std::string content = "null";
		switch (m_ParamDataType)
		{
			NORMAL_TYPE_TO_STRING(DATATYPE_BOOL);
			NORMAL_TYPE_TO_STRING(DATATYPE_CHAR);
			NORMAL_TYPE_TO_STRING(DATATYPE_INTEGER_8);
			NORMAL_TYPE_TO_STRING(DATATYPE_INTEGER_16);
			NORMAL_TYPE_TO_STRING(DATATYPE_INTEGER_32);
			NORMAL_TYPE_TO_STRING(DATATYPE_UINTEGER_8);
			NORMAL_TYPE_TO_STRING(DATATYPE_UINTEGER_16);
			NORMAL_TYPE_TO_STRING(DATATYPE_UINTEGER_32);
			NORMAL_TYPE_TO_STRING(DATATYPE_INTEGER);
			NORMAL_TYPE_TO_STRING(DATATYPE_ID);
			NORMAL_TYPE_TO_STRING(DATATYPE_NUMERICAL);
			NORMAL_TYPE_TO_STRING(DATATYPE_STRING);
			NORMAL_TYPE_TO_STRING(DATATYPE_POSITION);
			NORMAL_TYPE_TO_STRING(DATATYPE_LOCATION);
			NORMAL_TYPE_TO_STRING(DATATYPE_ATTITUDE);
			NORMAL_TYPE_TO_STRING(DATATYPE_WAYPOINT);
			LIST_TYPE_TO_STRING(DATATYPE_BOOLS);
			LIST_TYPE_TO_STRING(DATATYPE_CHARS);
			LIST_TYPE_TO_STRING(DATATYPE_BYTES);
			LIST_TYPE_TO_STRING(DATATYPE_NUMERICALS);
			LIST_TYPE_TO_STRING(DATATYPE_INTEGERS);
			LIST_TYPE_TO_STRING(DATATYPE_IDS);
			LIST_TYPE_TO_STRING(DATATYPE_STRINGS);
			LIST_TYPE_TO_STRING(DATATYPE_POSITIONS);
			LIST_TYPE_TO_STRING(DATATYPE_LOCATIONS);
			LIST_TYPE_TO_STRING(DATATYPE_ATTITUDES);
			LIST_TYPE_TO_STRING(DATATYPE_WAYPOINTS);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2b);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2C);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2S);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2I8);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2I16);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2I32);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2I64);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2U8);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2U16);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2U32);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2ID);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2N);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2P);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2L);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2A);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_S2W);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2b);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2C);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2S);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2I8);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2I16);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2I32);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2I64);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2U8);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2U16);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2U32);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2ID);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2N);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2P);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2L);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2A);
			MAP_TYPE_TO_STRING(DATATYPE_MAP_I2W);
		default:
			break;
		}
		return content;
	}

}
