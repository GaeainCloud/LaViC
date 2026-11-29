#ifndef STATESPACE_H
#define STATESPACE_H


#include <string>
#include <optional>
#include <sstream>   // For std::ostringstream
#include <list>
#include <unordered_map>
#include <atomic>
#include <QString>
#include <functional>
#include <QReadWriteLock>


#include "include/chaiscript/chaiscript.hpp"
#include "include/chaiscript/chaiscript_stdlib.hpp"
#include "include/chaiscript/dispatchkit/boxed_value.hpp"
//#include "include/chaiscript/chaiscript_stdlib.hpp"
#include "instagent_export_globals.h"
#include "InstagentGlobals.h"
namespace iagnt {
	class InstagentScriptBase;
};
namespace chaiscript {
    class  ChaiScript;
};
namespace VariablesSpace {

#define USING_ONE_SAPCE

	typedef int8_t          DATATYPE_INTEGER_8;
	typedef int16_t         DATATYPE_INTEGER_16;
	typedef int32_t         DATATYPE_INTEGER_32;
	//typedef int64_t         DATATYPE_INTEGER_64;

	typedef uint8_t         DATATYPE_UINTEGER_8;
	typedef uint16_t        DATATYPE_UINTEGER_16;
	typedef uint32_t        DATATYPE_UINTEGER_32;
	//typedef uint64_t        DATATYPE_UINTEGER_64;



	typedef bool            DATATYPE_BOOL;
	typedef char			DATATYPE_CHAR;
	//typedef unsigned char   DATATYPE_BYTE;
	typedef int64_t			DATATYPE_INTEGER;
	typedef uint64_t        DATATYPE_ID;
	//typedef DATATYPE_ID        DATATYPE_UINTEGER;
	typedef double          DATATYPE_NUMERICAL;
	typedef std::string     DATATYPE_STRING;
	typedef void*			EVALUATOR_SPACE_PTR;


#define DECLARE_IMPLEMENT_GET_VARIABLE(vartype)\
public:\
    	chaiscript::Boxed_Value get_variable_##vartype() const\
		{\
			vartype* pdstptr = reinterpret_cast<vartype*>(m_pEvaluatorSpacePtr);\
			if (pdstptr)\
			{\
				return chaiscript::var(std::ref(*pdstptr));\
			}\
			return chaiscript::var(0);\
		};\
		vartype* get_variable_##vartype##_ex() const\
		{\
			vartype* pdstptr = reinterpret_cast<vartype*>(m_pEvaluatorSpacePtr); \
			return pdstptr; \
		};


#define REGISTER_ENUM_TO_SCRIPT(VALUE_TYPE)\
	{ VALUE_TYPE, #VALUE_TYPE }

#define GET_ENUM_TYPE_STRING(VALUE_TYPE)\
    case VALUE_TYPE:\
    {\
		str = #VALUE_TYPE;\
    }break;


#define GET_VALUE_TYPE_STRING(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
		str = #VALUE_TYPE;\
    }break;



#define REGISTER_ENUM_TO_SCRIPT_EX(VALUE_TYPE)\
	{ VALUE_TYPE, #VALUE_TYPE }

#define GET_ENUM_TYPE_STRING_EX(VALUE_TYPE)\
    case VALUE_TYPE:\
    {\
		str = #VALUE_TYPE;\
    }break;


#define GET_VALUE_TYPE_STRING_EX(VALUE_TYPE)\
    case E_##VALUE_TYPE:\
    {\
		str = #VALUE_TYPE;\
    }break;




	struct INSTAGENT_EXPORT tagChaiInstance
	{
		enum E_SCRIPT_TYPE
		{
			E_SCRIPT_TYPE_ACTION,        // 动作脚本
			E_SCRIPT_TYPE_OODA,          // OODA（观察-定向-决策-行动）循环脚本
			E_SCRIPT_TYPE_SCENARIOLIFE,   // 场景生命周期脚本
			E_SCRIPT_TYPE_EVALUATE   // 场景生命周期脚本
		};
		iagnt::AgentIdType m_agent_id;
		E_SCRIPT_TYPE m_eScriptType;
		iagnt::ScriptEngineIdType m_script_id;
		std::string m_script_name;
		iagnt::InstagentScriptBase* m_pInstagentScriptBase;
		//std::shared_ptr<chaiscript::ChaiScript> m_pChaiScript;
		chaiscript::ChaiScript m_pChaiScript;
		bool m_bLoadFile = false;
	public:
		void updateExpression(const std::string& script_Expression);
		void updateExpression(std::string&& script_Expression);

		const std::string& expression();
		bool EvaluateFile();
		bool Evaluate();

		bool script_activated();
		void update_script_activated(bool _script_activated);
		void get_script_info();
	private:
		bool Eval(const std::string & preprocessed_script_expression);
	public:

		QReadWriteLock m_script_Expression_mutex;
		std::string m_script_Expression;

		QReadWriteLock m_script_activated_mutex;
		bool m_activated;

		std::string m_script_info;
	};

#pragma pack(1)
	/////////////////////////////////////////////////////////////////////
#define POSITION_ELEMENT_SIZE (4)
	typedef struct INSTAGENT_EXPORT tagSpacePosition
	{
		DATATYPE_NUMERICAL x = 0.0;
		DATATYPE_NUMERICAL y = 0.0;
		DATATYPE_NUMERICAL z = 0.0;
		DATATYPE_NUMERICAL sim_timestamp = 0.0;
		tagSpacePosition();
		tagSpacePosition(DATATYPE_NUMERICAL _x,
			DATATYPE_NUMERICAL _y,
			DATATYPE_NUMERICAL _z,
			DATATYPE_NUMERICAL _sim_timestamp);

		// 添加拷贝构造函数
		tagSpacePosition(const tagSpacePosition& other);
		// 添加赋值运算符
		tagSpacePosition& operator=(const tagSpacePosition& other);

		bool operator==(const tagSpacePosition& other) const;
		bool operator != (const tagSpacePosition& other) const;

		// 添加小于运算符
		bool operator<(const tagSpacePosition& other) const;

		size_t hash() const;
		std::string to_string() const;
		void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
		static void registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
	}DATATYPE_POSITION;

	/////////////////////////////////////////////////////////////////////
#define LOCATION_ELEMENT_SIZE (5)
	typedef struct INSTAGENT_EXPORT tagSpaceLocation
	{
		DATATYPE_NUMERICAL lon = 0.0;
		DATATYPE_NUMERICAL lat = 0.0;
		DATATYPE_NUMERICAL hgt = 0.0;
		DATATYPE_INTEGER_32 ref = 0.0;
		DATATYPE_NUMERICAL sim_timestamp = 0.0;
		tagSpaceLocation();
		tagSpaceLocation(DATATYPE_NUMERICAL _lon,
			DATATYPE_NUMERICAL _lat,
			DATATYPE_NUMERICAL _hgt,
			DATATYPE_INTEGER_32 _ref,
			DATATYPE_NUMERICAL _sim_timestamp);

		// 添加拷贝构造函数
		tagSpaceLocation(const tagSpaceLocation& other);
		// 添加赋值运算符
		tagSpaceLocation& operator=(const tagSpaceLocation& other);
		bool operator==(const tagSpaceLocation& other) const;
		bool operator != (const tagSpaceLocation& other) const;

		// 添加小于运算符
		bool operator<(const tagSpaceLocation& other) const;

		size_t hash() const;
		std::string to_string() const;
		void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
		static void registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);

	}DATATYPE_LOCATION;
	/////////////////////////////////////////////////////////////////////
#define ATTITUDE_ELEMENT_SIZE (3)
	typedef struct INSTAGENT_EXPORT tagSpaceAttitude
	{
		DATATYPE_NUMERICAL roll = 0.0;
		DATATYPE_NUMERICAL pitch = 0.0;
		DATATYPE_NUMERICAL azimuth = 0.0;
		tagSpaceAttitude();
		tagSpaceAttitude(DATATYPE_NUMERICAL _roll,
			DATATYPE_NUMERICAL _pitch,
			DATATYPE_NUMERICAL _azimuth);

		// 添加拷贝构造函数
		tagSpaceAttitude(const tagSpaceAttitude& other);
		// 添加赋值运算符
		tagSpaceAttitude& operator=(const tagSpaceAttitude& other);
		bool operator==(const tagSpaceAttitude& other) const;
		bool operator != (const tagSpaceAttitude& other) const;

		// 添加小于运算符
		bool operator<(const tagSpaceAttitude& other) const;

		size_t hash() const;
		std::string to_string() const;
		void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
		static void registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);

	}DATATYPE_ATTITUDE;
	/////////////////////////////////////////////////////////////////////
#define WAYPOINT_ELEMENT_SIZE (11)
	typedef struct INSTAGENT_EXPORT tagSpaceWaypoint
	{
		DATATYPE_NUMERICAL lon = 0.0;
		DATATYPE_NUMERICAL lat = 0.0;
		DATATYPE_NUMERICAL hgt = 0.0;
		DATATYPE_INTEGER_32 ref = 0.0;
		DATATYPE_NUMERICAL t = 0.0;
		DATATYPE_NUMERICAL useExt = 0.0;
		DATATYPE_NUMERICAL speed = 0.0;
		DATATYPE_NUMERICAL roll = 0.0;
		DATATYPE_NUMERICAL pitch = 0.0;
		DATATYPE_NUMERICAL yaw = 0.0;
		DATATYPE_NUMERICAL yawEx = 0.0;
		tagSpaceWaypoint();
		tagSpaceWaypoint(DATATYPE_NUMERICAL _lon,
			DATATYPE_NUMERICAL _lat,
			DATATYPE_NUMERICAL _hgt,
			DATATYPE_INTEGER_32 _ref,
			DATATYPE_NUMERICAL _sim_timestamp,
			DATATYPE_NUMERICAL _useExt,
			DATATYPE_NUMERICAL _speed,
			DATATYPE_NUMERICAL _roll,
			DATATYPE_NUMERICAL _pitch,
			DATATYPE_NUMERICAL _yaw,
			DATATYPE_NUMERICAL _yawEx);

		// 添加拷贝构造函数
		tagSpaceWaypoint(const tagSpaceWaypoint& other);
		// 添加赋值运算符
		tagSpaceWaypoint& operator=(const tagSpaceWaypoint& other);
		bool operator==(const tagSpaceWaypoint& other) const;
		bool operator != (const tagSpaceWaypoint& other) const;

		// 添加小于运算符
		bool operator<(const tagSpaceWaypoint& other) const;


		size_t hash() const;
		std::string to_string() const;
		void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
		static void registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);

	}DATATYPE_WAYPOINT;

#pragma pack()

//#define USING_LIST_TYPE

#ifdef  USING_LIST_TYPE
	typedef std::list<DATATYPE_BOOL>									DATATYPE_BOOLS;
	typedef std::list<DATATYPE_CHAR>									DATATYPE_CHARS;
	typedef std::list<DATATYPE_BYTE>									DATATYPE_BYTES;
	typedef std::list<DATATYPE_NUMERICAL>								DATATYPE_NUMERICALS;
	typedef std::list<DATATYPE_INTEGER>									DATATYPE_INTEGERS;
	typedef std::list<DATATYPE_UINTEGER>								DATATYPE_UINTEGERS;
	typedef std::list<DATATYPE_ID>										DATATYPE_IDS;
	typedef std::list<DATATYPE_STRING>									DATATYPE_STRINGS;
	typedef std::list<DATATYPE_POSITION>								DATATYPE_POSITIONS;
	typedef std::list<DATATYPE_LOCATION>								DATATYPE_LOCATIONS;
	typedef std::list<DATATYPE_ATTITUDE>								DATATYPE_ATTITUDES;
	typedef std::list<DATATYPE_WAYPOINT>								DATATYPE_WAYPOINTS;
#else
	typedef std::vector<DATATYPE_BOOL>									DATATYPE_BOOLS;
	typedef std::vector<DATATYPE_CHAR>									DATATYPE_CHARS;
	typedef std::vector<DATATYPE_UINTEGER_8>									DATATYPE_BYTES;
	typedef std::vector<DATATYPE_NUMERICAL>								DATATYPE_NUMERICALS;
	typedef std::vector<DATATYPE_INTEGER>								DATATYPE_INTEGERS;
	typedef std::vector<DATATYPE_ID>									DATATYPE_IDS;
	typedef std::vector<DATATYPE_STRING>								DATATYPE_STRINGS;
	typedef std::vector<DATATYPE_POSITION>								DATATYPE_POSITIONS;
	typedef std::vector<DATATYPE_LOCATION>								DATATYPE_LOCATIONS;
	typedef std::vector<DATATYPE_ATTITUDE>								DATATYPE_ATTITUDES;
	typedef std::vector<DATATYPE_WAYPOINT>								DATATYPE_WAYPOINTS;
#endif //  USING_LIST_TYPE


	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_BOOL>				DATATYPE_MAP_S2b;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_CHAR>				DATATYPE_MAP_S2C;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_STRING>			DATATYPE_MAP_S2S;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_INTEGER_8>			DATATYPE_MAP_S2I8;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_INTEGER_16>		DATATYPE_MAP_S2I16;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_INTEGER_32>		DATATYPE_MAP_S2I32;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_INTEGER>		DATATYPE_MAP_S2I64;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_UINTEGER_8>		DATATYPE_MAP_S2U8;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_UINTEGER_16>       DATATYPE_MAP_S2U16;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_UINTEGER_32>       DATATYPE_MAP_S2U32;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_ID>				DATATYPE_MAP_S2ID;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_NUMERICAL>			DATATYPE_MAP_S2N;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_POSITION>			DATATYPE_MAP_S2P;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_LOCATION>			DATATYPE_MAP_S2L;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_ATTITUDE>			DATATYPE_MAP_S2A;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_WAYPOINT>			DATATYPE_MAP_S2W;

	typedef std::unordered_map<DATATYPE_ID, DATATYPE_BOOL>			DATATYPE_MAP_I2b;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_CHAR>			DATATYPE_MAP_I2C;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_STRING>			DATATYPE_MAP_I2S;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_INTEGER_8>       DATATYPE_MAP_I2I8;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_INTEGER_16>      DATATYPE_MAP_I2I16;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_INTEGER_32>      DATATYPE_MAP_I2I32;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_INTEGER>      DATATYPE_MAP_I2I64;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_UINTEGER_8>      DATATYPE_MAP_I2U8;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_UINTEGER_16>     DATATYPE_MAP_I2U16;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_UINTEGER_32>     DATATYPE_MAP_I2U32;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_ID>				DATATYPE_MAP_I2ID;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_NUMERICAL>		DATATYPE_MAP_I2N;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_POSITION>		DATATYPE_MAP_I2P;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_LOCATION>		DATATYPE_MAP_I2L;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_ATTITUDE>		DATATYPE_MAP_I2A;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_WAYPOINT>		DATATYPE_MAP_I2W;



	enum E_DATATYPE : DATATYPE_UINTEGER_8
	{
		E_DATATYPE_NULL = 0,
		E_DATATYPE_BOOL,
		E_DATATYPE_CHAR,

		E_DATATYPE_INTEGER_8,
		E_DATATYPE_INTEGER_16,
		E_DATATYPE_INTEGER_32,

		E_DATATYPE_UINTEGER_8,
		E_DATATYPE_UINTEGER_16,
		E_DATATYPE_UINTEGER_32,

		E_DATATYPE_INTEGER,
		E_DATATYPE_ID,

		E_DATATYPE_NUMERICAL,
		E_DATATYPE_STRING,
		E_DATATYPE_POSITION,
		E_DATATYPE_LOCATION,
		E_DATATYPE_ATTITUDE,
		E_DATATYPE_WAYPOINT,
		//List

		E_DATATYPE_BOOLS,
		E_DATATYPE_CHARS,
		E_DATATYPE_BYTES,
		E_DATATYPE_NUMERICALS,
		E_DATATYPE_INTEGERS,
		E_DATATYPE_IDS,
		E_DATATYPE_STRINGS,
		E_DATATYPE_POSITIONS,
		E_DATATYPE_LOCATIONS,
		E_DATATYPE_ATTITUDES,
		E_DATATYPE_WAYPOINTS,
		//Map
		E_DATATYPE_MAP_S2b,
		E_DATATYPE_MAP_S2C,
		E_DATATYPE_MAP_S2S,
		E_DATATYPE_MAP_S2I8,
		E_DATATYPE_MAP_S2I16, 
		E_DATATYPE_MAP_S2I32, 
		E_DATATYPE_MAP_S2I64, 
		E_DATATYPE_MAP_S2U8, 
		E_DATATYPE_MAP_S2U16,
		E_DATATYPE_MAP_S2U32,
		E_DATATYPE_MAP_S2ID,
		E_DATATYPE_MAP_S2N,
		E_DATATYPE_MAP_S2P,
		E_DATATYPE_MAP_S2L,
		E_DATATYPE_MAP_S2A,
		E_DATATYPE_MAP_S2W,

		E_DATATYPE_MAP_I2b,
		E_DATATYPE_MAP_I2C,
		E_DATATYPE_MAP_I2S,
		E_DATATYPE_MAP_I2I8,
		E_DATATYPE_MAP_I2I16,
		E_DATATYPE_MAP_I2I32,
		E_DATATYPE_MAP_I2I64,
		E_DATATYPE_MAP_I2U8,
		E_DATATYPE_MAP_I2U16,
		E_DATATYPE_MAP_I2U32,
		E_DATATYPE_MAP_I2ID,
		E_DATATYPE_MAP_I2N,
		E_DATATYPE_MAP_I2P,
		E_DATATYPE_MAP_I2L,
		E_DATATYPE_MAP_I2A,
		E_DATATYPE_MAP_I2W
	};


	class INSTAGENT_EXPORT StateSpace
	{
	public:
		typedef std::function<void(const QString& var_name)> variables_update_trigger_callback;
		StateSpace();
		~StateSpace();

		void set_agent_id(iagnt::AgentIdType _agent_id);

		void set_var_update_callback_func(variables_update_trigger_callback _var_update_trigger_callback);
#if 1
		StateSpace(const StateSpace& other);
		StateSpace(StateSpace&& other);
		StateSpace& operator=(const StateSpace& other);
#endif
		bool operator==(const StateSpace& other) const;
		bool operator != (const StateSpace& other) const;

		bool operator<(const StateSpace& other) const;

		static void registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		E_DATATYPE getParamDataType() const;
		std::string getParamDataTypeStr() const;
		void setParamDataType(const std::string& statename, const E_DATATYPE& _ParamDataType);

		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		std::string getStatename() const;
		EVALUATOR_SPACE_PTR getSpacePtr();

		std::string to_string() const;

		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		template<class T>
		bool update_variable(const T& val)
		{
			bool bUpdateNewValue = false;
			T* pdstptr = reinterpret_cast<T*>(m_pEvaluatorSpacePtr);
			if (pdstptr)
			{
				if (*pdstptr != val)
				{
					setUpdateStatus(true);
					*pdstptr = val;
					bUpdateNewValue = true;
				}
				else
				{
					if (!m_bInit)
					{
						m_bInit = true;
						setUpdateStatus(true);
						bUpdateNewValue = true;
					}
				}
				setValid(true);
			}
			if (bUpdateNewValue && m_var_update_callback_func)
			{
				m_var_update_callback_func(m_statename_ex);
			}
			return bUpdateNewValue;
		}

		template<class T>
		std::optional<std::reference_wrapper<T>> get_variable()
		{
			T* pdstptr = reinterpret_cast<T*>(m_pEvaluatorSpacePtr);
			if (pdstptr)
			{
				return std::ref(*pdstptr);
			}
			return std::nullopt;
		};
		
		chaiscript::Boxed_Value& get();

		template<class T>
		bool set(const T& val)
		{
			//using ItemType = std::decay_t<decltype(val)>;
			//std::cout << m_statename << " val type " << get_type_name<ItemType>() << " " << get_type_name<T>() << std::endl;
			return update_variable<T>(val);
		};

		bool set_ex(const chaiscript::Boxed_Value& bv);

		void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;

		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_BOOL);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_CHAR);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER_8);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_UINTEGER_8);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER_16);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_UINTEGER_16);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER_32);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_UINTEGER_32);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGER);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_ID);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_NUMERICAL);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_STRING);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_POSITION);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_LOCATION);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_ATTITUDE);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_WAYPOINT);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_BOOLS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_CHARS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_BYTES);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_NUMERICALS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_INTEGERS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_IDS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_STRINGS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_POSITIONS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_LOCATIONS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_ATTITUDES);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_WAYPOINTS);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2b);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2C);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2S);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I8);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I16);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I32);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2I64);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2U8);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2U16)
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2U32);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2ID);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2N);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2P);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2L);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2A);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_S2W);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2b);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2C);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2S);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I8);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I16);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I32);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2I64);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2U8);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2U16);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2U32);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2ID);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2N);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2P);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2L);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2A);
		DECLARE_IMPLEMENT_GET_VARIABLE(DATATYPE_MAP_I2W);
		

		void registerChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);

		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		bool getValid() const;
		void setValid(bool bValid);
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		bool getUpdateStatus() const;
		void setUpdateStatus(bool bUpdate);
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		void set_data_updatestatus_new();
		void set_data_updatestatus_old();
		///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	private:
		bool malloc(bool reCreate = false);
	public:
		void release();
	private:
		E_DATATYPE m_ParamDataType;
		iagnt::AgentIdType m_agent_id;
		QString m_statename_ex;
		std::string m_statename;
		EVALUATOR_SPACE_PTR m_pEvaluatorSpacePtr;

		chaiscript::Boxed_Value m_data;
		bool m_bValid;

		std::atomic_bool m_bUpdateStatus;
		std::atomic_bool m_bInit;

		variables_update_trigger_callback m_var_update_callback_func;
	};



	typedef std::list<DATATYPE_BYTES>		DATATYPE_BYTES_LIST;
	typedef std::vector<DATATYPE_BYTES>		DATATYPE_BYTES_VECTOR;
	typedef std::list<StateSpace>			DATATYPE_STATES_LIST;
	typedef std::vector<StateSpace>			DATATYPE_STATES_VECTOR;
	typedef std::unordered_map<DATATYPE_STRING, StateSpace> DATATYPE_MAP_S2STATE;
	typedef std::unordered_map<DATATYPE_STRING, DATATYPE_MAP_S2STATE> DATATYPE_MAP_S2MSTATE;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_MAP_I2ID> DATATYPE_MAP_ID2I2ID;
	typedef std::unordered_map<DATATYPE_ID, DATATYPE_MAP_I2S> DATATYPE_MAP_ID2I2S;
}
#endif // STATEEVALUATORSPACE_H
