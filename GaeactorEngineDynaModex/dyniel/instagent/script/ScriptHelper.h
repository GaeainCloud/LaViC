#include "include/chaiscript/chaiscript.hpp"
#include "include/chaiscript/chaiscript_stdlib.hpp"
#include <sstream>   // For std::ostringstream
#include <iomanip>   // For std::setprecision

#include "StateSpace.h"
#include "AgentHandle.h"
#include "DataBaseEvaluateManager.h"

#define PARSE_DATATYPE_TO_STRING(VARTYPE,TYPENAME)\
		else if constexpr (std::is_same<T, VARTYPE>::value) return #TYPENAME;

namespace VariablesSpace {
	// Helper function to get type name for common data types
	template<typename T>
	std::string get_type_name() {
		if constexpr (std::is_same<T, float>::value) return "float";
		PARSE_DATATYPE_TO_STRING(DATATYPE_BOOL, Bool)
		PARSE_DATATYPE_TO_STRING(DATATYPE_CHAR, Char)
		PARSE_DATATYPE_TO_STRING(DATATYPE_INTEGER_8, Int8)
		PARSE_DATATYPE_TO_STRING(DATATYPE_UINTEGER_8, Uint8)
		PARSE_DATATYPE_TO_STRING(DATATYPE_INTEGER_16, Int16)
		PARSE_DATATYPE_TO_STRING(DATATYPE_UINTEGER_16, Uint16)
		PARSE_DATATYPE_TO_STRING(DATATYPE_INTEGER_32, Int32)
		PARSE_DATATYPE_TO_STRING(DATATYPE_UINTEGER_32, Uint32)
		PARSE_DATATYPE_TO_STRING(DATATYPE_INTEGER, Integer)
		PARSE_DATATYPE_TO_STRING(DATATYPE_ID, Id)
		PARSE_DATATYPE_TO_STRING(DATATYPE_NUMERICAL, Real)
		PARSE_DATATYPE_TO_STRING(DATATYPE_STRING, String)
		PARSE_DATATYPE_TO_STRING(DATATYPE_POSITION, Position)
		PARSE_DATATYPE_TO_STRING(DATATYPE_LOCATION, Location)
		PARSE_DATATYPE_TO_STRING(DATATYPE_ATTITUDE, Attitude)
		PARSE_DATATYPE_TO_STRING(DATATYPE_WAYPOINT, Waypoint)
		PARSE_DATATYPE_TO_STRING(DATATYPE_BOOLS, Bools)
		PARSE_DATATYPE_TO_STRING(DATATYPE_CHARS, Chars)
		PARSE_DATATYPE_TO_STRING(DATATYPE_BYTES, Bytes)
		PARSE_DATATYPE_TO_STRING(DATATYPE_NUMERICALS, Numbers)
		PARSE_DATATYPE_TO_STRING(DATATYPE_INTEGERS, Int64s)
		PARSE_DATATYPE_TO_STRING(DATATYPE_IDS, Ids)
		PARSE_DATATYPE_TO_STRING(DATATYPE_STRINGS, Strings)
		PARSE_DATATYPE_TO_STRING(DATATYPE_POSITIONS, Positions)
		PARSE_DATATYPE_TO_STRING(DATATYPE_LOCATIONS, Locations)
		PARSE_DATATYPE_TO_STRING(DATATYPE_ATTITUDES, Attitudes)
		PARSE_DATATYPE_TO_STRING(DATATYPE_WAYPOINTS, Waypoints)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2b, StringBool)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2C, StringChar)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2S, StringString)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2I8, StringInt8)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2I16, StringInt16)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2I32, StringInt32)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2I64, StringInt64)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2U8, StringUint8)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2U16, StringUint16)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2U32, StringUint32)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2ID, StringId)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2N, StringNumber)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2P, StringPosition)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2L, StringLocation)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2A, StringAttitude)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2W, StringWaypoint)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2b, Uint64Bool)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2C, Uint64Char)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2S, Uint64String)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2I8, Uint64Int8)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2I16, Uint64Int16)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2I32, Uint64Int32)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2I64, Uint64Int64)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2U8, Uint64Uint8)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2U16, Uint64Uint16)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2U32, Uint64Uint32)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2ID, Uint64Id)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2N, Uint64Number)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2P, Uint64Position)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2L, Uint64Location)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2A, Uint64Attitude)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_I2W, Uint64Waypoint)
		PARSE_DATATYPE_TO_STRING(StateSpace, StateSpace)
		PARSE_DATATYPE_TO_STRING(DATATYPE_STATES_LIST, StatesList)
		PARSE_DATATYPE_TO_STRING(DATATYPE_STATES_VECTOR, StatesVector)
		PARSE_DATATYPE_TO_STRING(DATATYPE_BYTES_LIST, BytesList)
		PARSE_DATATYPE_TO_STRING(DATATYPE_BYTES_VECTOR, BytesVector)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2STATE, StringState)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_S2MSTATE, StringStringState)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_ID2I2ID, IdIdState)
		PARSE_DATATYPE_TO_STRING(DATATYPE_MAP_ID2I2S, IdIdString)
		PARSE_DATATYPE_TO_STRING(tagSqlResultItem, SqlResultItem)
		PARSE_DATATYPE_TO_STRING(std::list<tagSqlResultItem>, DATATYPE_SQLRESULTITEM_LIST)
		PARSE_DATATYPE_TO_STRING(std::list<tagSqlResultItem>, DATATYPE_SQLRESULTITEM_VECTOR)
		else return "unknown_type";
	}

	template<typename Container>
	std::string container_to_string(const Container& container);

	template<typename MapContainer>
	std::string map_to_string(const MapContainer& container);

	// Enhanced general template for converting any type to string with type information
	template<typename T>
	std::string to_string_value(const T& value) {
		// Handle basic numeric types
		if constexpr (std::is_floating_point<T>::value) {
			// Format floating point with appropriate precision
			std::ostringstream ss;
			ss << std::fixed << std::setprecision(10) << value;
			return ss.str();
		}
		//else if constexpr(std::is_integral<T>::value) {
		//    return type_name + std::to_string(value) + closing;
		//}
		else if constexpr (std::is_same<T, DATATYPE_BOOL>::value) {
			return (value ? "true" : "false");
		}
		else if constexpr (std::is_same<T, StateSpace>::value) {
			return value.to_string();
		}
		else if constexpr ((std::is_same<T, DATATYPE_STATES_LIST>::value)||
			(std::is_same<T, DATATYPE_STATES_VECTOR>::value) ||
			(std::is_same<T, DATATYPE_BYTES_VECTOR>::value) ||
			(std::is_same<T, DATATYPE_BYTES_VECTOR>::value) ||
			(std::is_same<T, DATATYPE_BYTES>::value) ||
			(std::is_same<T, std::list<tagSqlResultItem>>::value) ||
				(std::is_same<T, std::vector<tagSqlResultItem>>::value))
		{
			return container_to_string(value);
		}
		else if constexpr ((std::is_same<T, DATATYPE_MAP_S2S>::value)||
			(std::is_same<T, DATATYPE_MAP_S2STATE>::value)||
			(std::is_same<T, DATATYPE_MAP_S2MSTATE>::value)||
			(std::is_same<T, DATATYPE_MAP_I2ID>::value) ||
			(std::is_same<T, DATATYPE_MAP_ID2I2ID>::value) ||
			(std::is_same<T, DATATYPE_MAP_I2S>::value) ||
			(std::is_same<T, DATATYPE_MAP_ID2I2S>::value))
		{
			return map_to_string(value);
		}
		// Handle string types
		else if constexpr (std::is_same<T, std::string>::value ||
			std::is_same<T, DATATYPE_STRING>::value) {
			return  "\"" + value + "\""; // Add quotes for strings
		}
		// Handle special types with to_string method
		else if constexpr (std::is_same<T, DATATYPE_POSITION>::value ||
			std::is_same<T, DATATYPE_LOCATION>::value ||
			std::is_same<T, DATATYPE_ATTITUDE>::value ||
			std::is_same<T, DATATYPE_WAYPOINT>::value ||
			std::is_same<T, tagSqlResultItem>::value) {
			return value.to_string();
		}
		// Handle integer types with specific bit sizes
		else if constexpr (std::is_same<T, DATATYPE_INTEGER_8>::value ||
			std::is_same<T, DATATYPE_UINTEGER_8>::value ||
			std::is_same<T, DATATYPE_INTEGER_16>::value ||
			std::is_same<T, DATATYPE_UINTEGER_16>::value ||
			std::is_same<T, DATATYPE_INTEGER_32>::value ||
			std::is_same<T, DATATYPE_UINTEGER_32>::value ||
			std::is_same<T, DATATYPE_INTEGER>::value ||
			std::is_same<T, DATATYPE_ID>::value) {
			return std::to_string(value);
		}
		else {
			// Fallback for other types
			try {
				// Try toString method if available via ADL
				using std::to_string;
				return to_string(value);
			}
			catch (...) {
				return "[Object]";
			}
		}
	}

	// Enhanced specialization for containers (vector, list) with type information
	template<typename Container>
	std::string container_to_string(const Container& container) {
		try {
			// Get container type name
			std::string containerType = get_type_name<Container>();

			std::string result = containerType + " " + std::to_string(container.size()) + " [";
			bool first = true;

			for (const auto& item : container) {
				if (!first) {
					result += ", ";
				}

				// Handle different types of items in the container
				using ItemType = std::decay_t<decltype(item)>;
				if constexpr (std::is_arithmetic<ItemType>::value ||
					std::is_same<ItemType, DATATYPE_STRING>::value) {
					// Only add type info for simple types
					result += get_type_name<ItemType>() + "(" + to_string_value(item) + ")";
				}
				else {
					// For complex types, the to_string_value likely already includes type info
					result += "\n\t\t\t" + to_string_value(item);
				}

				first = false;
			}

			result += "]";
			return result;
		}
		catch (const std::exception& e) {
			return "[Error converting container: " + std::string(e.what()) + "]";
		}
		catch (...) {
			return "[Error converting container]";
		}
	}

	// Enhanced specialization for map-like containers with type information
	template<typename MapContainer>
	std::string map_to_string(const MapContainer& container) {
		try {
			// Get container type name
			std::string containerType = get_type_name<MapContainer>();

			std::string result = containerType + " " + std::to_string(container.size()) + " {";
			bool first = true;
			for (const auto& pair : container) {
				if (!first) {
					result += ", ";
				}

				// Get types for key and value
				using KeyType = std::decay_t<decltype(pair.first)>;
				using ValueType = std::decay_t<decltype(pair.second)>;

				// Format key: value pairs with proper handling of different types
				std::string keyType = get_type_name<KeyType>();
				std::string valueType;
				if constexpr (std::is_same<ValueType, StateSpace>::value)
				{
					valueType = pair.second.getParamDataTypeStr();
				}
				else
				{
					valueType = get_type_name<ValueType>();
				}
				std::string key = to_string_value(pair.first);
				std::string value = to_string_value(pair.second);

				// Display as key_type(key): value_type(value)
				result += "\n" + keyType + "[" + key + "]: " + valueType + "[" + value + "]";

				first = false;
			}

			result += "}";
			return result;
		}
		catch (const std::exception& e) {
			return "{Error converting map: " + std::string(e.what()) + "}";
		}
		catch (...) {
			return "{Error converting map}";
		}
	}



	template<typename T>
	void register_normal_func(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const T& val) -> void { std::stringstream buffer; buffer << val; AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get(), false); }), "print_no_newline");
		pChaiScript->add(chaiscript::fun(static_cast<std::string(*)(T)>(std::to_string)), "to_string");
	}


#define PARSE_DATA(VAL0,TARTYPE,VARTYPE,VAL)\
    else if (type == typeid(VARTYPE)) {\
        VAL0 =((TARTYPE)(chaiscript::boxed_cast<VARTYPE>(VAL)));\
    }

	template<class T>
	void register_list(std::shared_ptr<tagChaiInstance> pChaiScriptInstance, const std::string& t_name)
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

		using Vector = std::vector<T>;
		using List = std::list<T>;
		//pChaiScript->add(chaiscript::bootstrap::standard_library::list_type<List>("DATATYPE_List"));

		// 类型注册 - 向ChaiScript注册List类型
		pChaiScript->add(chaiscript::user_type<List>(), t_name);

		// 构造函数 - 注册默认构造函数
		pChaiScript->add(chaiscript::constructor<List()>(), t_name);
		// 注册拷贝构造函数
		pChaiScript->add(chaiscript::constructor<List(const List&)>(), t_name);
		// 注册带初始大小和默认值的构造函数
		pChaiScript->add(chaiscript::constructor<List(size_t, const T&)>(), t_name);

		// 支持初始化列表构造
		// 允许从ChaiScript数组构造list - 将ChaiScript的数组转换为C++ list
		pChaiScript->add(chaiscript::fun([](const chaiscript::Boxed_Value& bv) {
			const std::vector<chaiscript::Boxed_Value>& list = chaiscript::boxed_cast<const std::vector<chaiscript::Boxed_Value>&>(bv);
			List result;
			for (const auto& item : list)
			{
				if constexpr ((std::is_same<T, DATATYPE_BOOL>::value) ||
					(std::is_same<T, DATATYPE_CHAR>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_8>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_8>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_16>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_16>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_32>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_32>::value) ||
					(std::is_same<T, DATATYPE_INTEGER>::value) ||
					(std::is_same<T, DATATYPE_ID>::value) ||
					(std::is_same<T, DATATYPE_NUMERICAL>::value))
				{
					T val_;
					const chaiscript::Type_Info& type = item.get_type_info();
					if (type == typeid(DATATYPE_BOOL)) {
						val_ = ((T)(chaiscript::boxed_cast<DATATYPE_BOOL>(item)));
					}
					PARSE_DATA(val_, T, DATATYPE_CHAR, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_8, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_16, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_32, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_8, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_16, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_32, item)
						PARSE_DATA(val_, T, DATATYPE_ID, item)
						PARSE_DATA(val_, T, DATATYPE_NUMERICAL, item)
						result.push_back(val_);
				}
				else if constexpr ((std::is_same<T, DATATYPE_STRING>::value) ||
					(std::is_same<T, DATATYPE_POSITION>::value) ||
					(std::is_same<T, DATATYPE_LOCATION>::value) ||
					(std::is_same<T, DATATYPE_ATTITUDE>::value) ||
					(std::is_same<T, DATATYPE_WAYPOINT>::value))
				{
					result.push_back(chaiscript::boxed_cast<T>(item));
				}
			}
			return result;
		}), t_name);

		// 迭代器类型别名 - 定义迭代器相关类型，便于后续使用
		using iterator = typename List::iterator;
		using const_iterator = typename List::const_iterator;
		using reference = typename List::reference;
		using const_reference = typename List::const_reference;

		// 注册非常量迭代器
		pChaiScript->add(chaiscript::user_type<iterator>(), t_name + "_ListIterator");

		// 注册常量迭代器（如果需要）
		pChaiScript->add(chaiscript::user_type<const_iterator>(), t_name + "_ListConstIterator");


		// 注册非常量迭代器
		pChaiScript->add(chaiscript::user_type<reference>(), t_name + "_ListReference");

		// 注册常量迭代器（如果需要）
		pChaiScript->add(chaiscript::user_type<const_reference>(), t_name + "_ListConstReference");
		// 基础操作
	  // 1. 注册<<运算符（右值添加）- 在list末尾添加元素并返回list自身，支持链式操作
		pChaiScript->add(chaiscript::fun([](List& lst, const T& value) -> List& {lst.push_back(value); return lst; }), "<<");

		// 2. 注册>>运算符（左值添加）- 在list末尾添加元素并返回list自身，支持链式操作，顺序与<<相反
		pChaiScript->add(chaiscript::fun([](const T& value, List& lst) -> List& {lst.push_back(value); return lst; }), ">>");

		// 3. 注册+=运算符（批量添加）- 从vector批量添加元素到list末尾
		pChaiScript->add(chaiscript::fun([](List& lst, const Vector& values) -> List& {lst.insert(lst.end(), values.begin(), values.end()); return lst; }), "+=");

		// 注册=运算符（整体赋值）- 将一个list完全赋值给另一个list
		pChaiScript->add(chaiscript::fun([](List& lst, const List& other) -> List& {lst = other; return lst; }), "=");

		// 注册=运算符（从vector赋值）- 将vector的内容赋值给list
		pChaiScript->add(chaiscript::fun([](List& lst, const Vector& values) -> List& {lst.clear(); lst.insert(lst.end(), values.begin(), values.end()); return lst; }), "=");

		// 加法运算符（连接两个list）- 创建一个新list，包含两个list的所有元素
		pChaiScript->add(chaiscript::fun([](const List& a, const List& b) {List result = a; result.insert(result.end(), b.begin(), b.end()); return result; }), "+");

		// 比较运算符 - 判断两个list是否完全相等
		pChaiScript->add(chaiscript::fun([](const List& a, const List& b) {return a == b; }), "==");

		// 添加通过索引访问元素的能力（类似于vector）- 让list支持下标访问，虽然性能不如vector
		pChaiScript->add(chaiscript::fun([](List& l, size_t i) -> T& {
			if (i >= l.size()) throw std::out_of_range("List index out of range");
			auto it = l.begin();
			std::advance(it, i);
			return *it;
		}), "[]");
		// 添加支持修改指定索引元素的功能 - 通过下标设置元素值
		pChaiScript->add(chaiscript::fun([](List& l, size_t i, const T& val) {
			if (i >= l.size()) throw std::out_of_range("List index out of range");
			auto it = l.begin();
			std::advance(it, i);
			*it = val;
		}), "[]=");

		// 通过索引访问元素 - 实现at方法，与[]类似，但更符合C++标准库的命名
		pChaiScript->add(chaiscript::fun([](List& l, size_t i) -> T& {
			if (i >= l.size()) throw std::out_of_range("List index out of range");
			auto it = l.begin();
			std::advance(it, i);
			return *it;
		}), "at");

		// 通过索引访问元素（常量版本）- 获取元素但不允许修改
		pChaiScript->add(chaiscript::fun([](List& l, size_t i) ->const T& {
			if (i >= l.size()) throw std::out_of_range("List index out of range");
			auto it = l.begin();
			std::advance(it, i);
			return *it;
		}), "at_const");

		// 通过索引获取元素值 - 功能与at_const相同，不同名称方便脚本调用
		pChaiScript->add(chaiscript::fun([](List& l, size_t i) ->const T& {
			if (i >= l.size()) throw std::out_of_range("List index out of range");
			auto it = l.begin();
			std::advance(it, i);
			return *it;
		}), "value");

		// 从vector转换为list - 创建一个包含vector所有元素的新list
		pChaiScript->add(chaiscript::fun([](const Vector& vec) {return List(vec.begin(), vec.end()); }), "ToList");

		// 注册常量引用版本的push_back - 在list末尾添加元素
		pChaiScript->add(chaiscript::fun(static_cast<void(List::*)(const T&)>(&List::push_back)), "push_back");
		// 注册常量引用版本的push_front - 在list开头添加元素
		pChaiScript->add(chaiscript::fun(static_cast<void(List::*)(const T&)>(&List::push_front)), "push_front");
		//// 如果需要右值引用版本（通常脚本中不需要）
		//pChaiScript->add(chaiscript::fun(static_cast<void(List::*)(T&&)>(&List::push_back)),"push_back_move");
		//pChaiScript->add(chaiscript::fun(static_cast<void(List::*)(T&&)>(&List::push_front)), "push_front_move");

		// 删除末尾元素 - 移除并丢弃list最后一个元素
		pChaiScript->add(chaiscript::fun(&List::pop_back), "pop_back");
		// 删除首元素 - 移除并丢弃list第一个元素
		pChaiScript->add(chaiscript::fun(&List::pop_front), "pop_front");
		// 清空list - 移除list中的所有元素
		pChaiScript->add(chaiscript::fun(&List::clear), "clear");

		//// 特殊插入删除
		// 在指定位置插入单个元素 - 返回指向新插入元素的迭代器
		pChaiScript->add(chaiscript::fun(static_cast<iterator(List::*)(const_iterator, const T&)>(&List::insert)), "insert");
		// 在指定位置插入多个相同的元素 - 返回指向第一个新插入元素的迭代器
		pChaiScript->add(chaiscript::fun(static_cast<iterator(List::*)(const_iterator, size_t, const T&)>(&List::insert)), "insert_multi");

		// 插入ChaiScript数组 - 在指定位置插入vector中的所有元素
		pChaiScript->add(chaiscript::fun([](List& lst, typename List::const_iterator pos, const Vector& values) { return lst.insert(pos, values.begin(), values.end()); }), "insert_range");

		// 插入初始化列表（在脚本中使用[1,2,3]语法）- 支持ChaiScript的数组字面量语法
		pChaiScript->add(chaiscript::fun([](List& lst, typename List::const_iterator pos, std::initializer_list<T> ilist) { return lst.insert(pos, ilist); }), "insert_ilist");

		// 删除指定位置的单个元素 - 返回指向被删元素后一个元素的迭代器
		pChaiScript->add(chaiscript::fun(static_cast<iterator(List::*)(const const_iterator)>(&List::erase)), "erase");
		// 删除指定范围的元素 - 返回指向最后被删元素后一个元素的迭代器
		pChaiScript->add(chaiscript::fun(static_cast<iterator(List::*)(const const_iterator, const const_iterator)>(&List::erase)), "erase_first_last");
		// 删除所有值等于指定值的元素 - 移除list中所有与给定值相等的元素
		pChaiScript->add(chaiscript::fun(&List::remove), "remove");
		// 无参版本的unique - 移除连续的重复元素，只保留每组重复元素的第一个
		pChaiScript->add(chaiscript::fun([](List& lst) { lst.unique(); }), "unique");
		// 带谓词版本的unique - 根据自定义比较函数移除连续的"相等"元素
		pChaiScript->add(chaiscript::fun([](List& lst, std::function<bool(T, T)> pred) {lst.unique(pred); }), "unique_with");

		//// 容量相关
		// 获取元素数量 - 返回list中的元素个数
		pChaiScript->add(chaiscript::fun([](List& l) {return (int)l.size(); }), "size");
		// 判断是否为空 - 检查list是否没有元素
		pChaiScript->add(chaiscript::fun([](List& l) {return l.empty(); }), "empty");
		// 获取可能的最大元素数量 - 返回list理论上可存储的最大元素数
		pChaiScript->add(chaiscript::fun([](List& l) {return (int)l.max_size(); }), "max_size");


		//// 元素访问
		// 获取首元素引用 - 访问list的第一个元素(可修改版本)
		pChaiScript->add(chaiscript::fun(static_cast<reference(List::*)()>(&List::front)), "front");
		// 获取首元素常量引用 - 访问list的第一个元素(只读版本)
		pChaiScript->add(chaiscript::fun(static_cast<const_reference(List::*)() const>(&List::front)), "front_const");
		// 获取尾元素引用 - 访问list的最后一个元素(可修改版本)
		pChaiScript->add(chaiscript::fun(static_cast<reference(List::*)()>(&List::back)), "back");
		// 获取尾元素常量引用 - 访问list的最后一个元素(只读版本)
		pChaiScript->add(chaiscript::fun(static_cast<const_reference(List::*)() const>(&List::back)), "back_const");



		// 添加安全的访问方法（不抛出异常，越界返回默认值）- 越界时返回指定的默认值
		pChaiScript->add(chaiscript::fun([](const List& l, size_t i, const T& default_value) -> T {
			if (i >= l.size()) return default_value;
			auto it = l.begin();
			std::advance(it, i);
			return *it;
		}), "get_or_default");

		// 添加安全的访问方法（不抛出异常，越界返回null）- 越界时返回默认构造的T对象
		pChaiScript->add(chaiscript::fun([](const List& l, size_t i) -> chaiscript::Boxed_Value {
			if (i >= l.size()) return chaiscript::var(T());
			auto it = l.begin();
			std::advance(it, i);
			return chaiscript::var(*it);
		}), "safe_get");

		// 迭代器操作
		// 解引用迭代器 - 获取迭代器指向的元素
		pChaiScript->add(chaiscript::fun([](iterator& it) -> T& { return *it; }), "deref");
		// 解引用迭代器的另一个名称 - 与C++的*操作符对应
		pChaiScript->add(chaiscript::fun([](iterator& it) -> T& { return *it; }), "*");
		// 迭代器向后移动一位 - 指向下一个元素
		pChaiScript->add(chaiscript::fun([](iterator& it) { ++it; }), "next");
		// 迭代器向前移动一位 - 指向前一个元素
		pChaiScript->add(chaiscript::fun([](iterator& it) { --it; }), "prev");
		// 迭代器自增运算符 - 将迭代器移到下一个元素并返回
		pChaiScript->add(chaiscript::fun([](iterator& it) -> iterator& { ++it; return it; }), "++");
		// 迭代器自减运算符 - 将迭代器移到前一个元素并返回
		pChaiScript->add(chaiscript::fun([](iterator& it) -> iterator& { --it; return it; }), "--");
		// 迭代器相等比较 - 检查两个迭代器是否指向同一位置
		pChaiScript->add(chaiscript::fun([](iterator& it1, iterator& it2) -> bool { return it1 == it2; }), "==");
		// 迭代器不等比较 - 检查两个迭代器是否指向不同位置
		pChaiScript->add(chaiscript::fun([](const iterator& it1, const iterator& it2) -> bool { return it1 != it2; }), "!=");


		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const T& { return *it; }), "deref");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const T& { return *it; }), "*");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) { ++it; }), "next");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) { --it; }), "prev");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const_iterator& { ++it; return it; }), "++");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const_iterator& { --it; return it; }), "--");
		pChaiScript->add(chaiscript::fun([](const_iterator& it1, const_iterator& it2) -> bool { return it1 == it2; }), "==");
		pChaiScript->add(chaiscript::fun([](const const_iterator& it1, const const_iterator& it2) -> bool { return it1 != it2; }), "!=");

		// 获取迭代器
		// 返回指向list开始位置的迭代器
		pChaiScript->add(chaiscript::fun([](List& l) { return l.begin(); }), "begin");
		// 返回指向list结束位置后一个位置的迭代器
		pChaiScript->add(chaiscript::fun([](List& l) { return l.end(); }), "end");
		// 返回指向list反向开始位置的反向迭代器(指向最后一个元素)
		pChaiScript->add(chaiscript::fun([](List& l) { return l.rbegin(); }), "rbegin");
		// 返回指向list反向结束位置的反向迭代器(指向第一个元素之前的位置)
		pChaiScript->add(chaiscript::fun([](List& l) { return l.rend(); }), "rend");

		// const迭代器
		// 返回指向list开始位置的常量迭代器(不可修改元素)
		pChaiScript->add(chaiscript::fun([](const List& l) { return l.cbegin(); }), "cbegin");
		// 返回指向list结束位置后一个位置的常量迭代器(不可修改元素)
		pChaiScript->add(chaiscript::fun([](const List& l) { return l.cend(); }), "cend");

		// 合并和拼接    
		// 合并两个已排序的list - 将另一个list合并到当前list中，保持排序
		pChaiScript->add(chaiscript::fun(static_cast<void(List::*)(List&)>(&List::merge)), "merge");
		// 将另一个list的内容转移到当前list的指定位置 - 高效地移动元素
		pChaiScript->add(chaiscript::fun(static_cast<void(List::*)(const const_iterator, List&)>(&List::splice)), "splice");


		//// 排序
		// 对list进行排序(使用默认的<比较) - 排序整个list
		pChaiScript->add(chaiscript::fun([](List& l) { l.sort(); }), "sort");
		// 使用自定义比较函数对list排序 - 允许自定义排序规则
		pChaiScript->add(chaiscript::fun([](List& l, const std::function<bool(T, T)>& comp) {l.sort(comp); }), "sort");

		//// 反转
		// 反转list中元素的顺序 - 第一个变成最后一个，最后一个变成第一个，以此类推
		pChaiScript->add(chaiscript::fun(&List::reverse), "reverse");

		// 查找算法
		// 检查list是否包含指定值的元素 - 返回布尔值
		pChaiScript->add(chaiscript::fun([](List& l, const T& val) {return std::find(l.begin(), l.end(), val) != l.end(); }), "contains");

		// 计数算法
		// 计算list中等于指定值的元素个数 - 返回出现次数
		pChaiScript->add(chaiscript::fun([](List& l, const T& val) {return std::count(l.begin(), l.end(), val); }), "count");

		// for_each算法
		// 对list中的每个元素应用指定函数 - 便于批量处理元素
		pChaiScript->add(chaiscript::fun([](List& l, const std::function<void(T)>& func) {std::for_each(l.begin(), l.end(), func); }), "for_each");


		// 注册_range函数支持范围for
		// 支持ChaiScript的for循环语法 - 允许在脚本中使用for循环遍历list
		pChaiScript->add(chaiscript::fun([](List& l) { return std::make_pair(l.begin(), l.end()); }), "_range");

		// 注册toString函数
		// 将list转换为字符串 - 便于调试和输出
		pChaiScript->add(chaiscript::fun([](const List& l) {return container_to_string(l); }), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const List& l) {AgentHandleProcessorPool::instance().script_trace_print(container_to_string(l), pChaiScriptInstance.get()); }), "print");

		// 注册remove_if操作
		// 根据谓词函数删除元素 - 移除所有满足条件的元素
		pChaiScript->add(chaiscript::fun([](List& l, const std::function<bool(T)>& pred) {l.remove_if(pred); }), "remove_if");

		// 注册性能监控函数// list的size()是O(1)操作
		// 获取list大小的另一种方式 - 主要用于性能测试或监控
		pChaiScript->add(chaiscript::fun([](const List& l) {return l.size(); }), "get_size");
	}

	template<class T>
	void register_vector(std::shared_ptr<tagChaiInstance> pChaiScriptInstance, const std::string& t_name)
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

		using Vector = std::vector<T>;
		using List = std::list<T>;
		//typedef std::vector<std::pair<int, std::string>> data_list;
		//data_list my_list{ make_pair(0, "Hello"), make_pair(1, "World") };
		//pChaiScript->add(chaiscript::bootstrap::standard_library::pair_type<data_list::value_type>("DataElement"));
		//pChaiScript->add(chaiscript::bootstrap::standard_library::vector_type<Vector>("DATATYPE_Vector"));
		// 类型注册 - 向ChaiScript注册Vector类型
		pChaiScript->add(chaiscript::user_type<Vector>(), t_name);

		// 构造函数 - 注册默认构造函数
		pChaiScript->add(chaiscript::constructor<Vector()>(), t_name);
		// 注册拷贝构造函数
		pChaiScript->add(chaiscript::constructor<Vector(const Vector&)>(), t_name);
		// 注册带初始大小和默认值的构造函数
		pChaiScript->add(chaiscript::constructor<Vector(size_t, const T&)>(), t_name);


		// 支持初始化列表构造 - 从ChaiScript数组构造vector
		pChaiScript->add(chaiscript::fun([](const chaiscript::Boxed_Value& bv) {
			const std::vector<chaiscript::Boxed_Value>& list = chaiscript::boxed_cast<const std::vector<chaiscript::Boxed_Value>&>(bv);
			Vector result;
			for (const auto& item : list)
			{
				if constexpr ((std::is_same<T, DATATYPE_BOOL>::value) ||
					(std::is_same<T, DATATYPE_CHAR>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_8>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_8>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_16>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_16>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_32>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_32>::value) ||
					(std::is_same<T, DATATYPE_INTEGER>::value) ||
					(std::is_same<T, DATATYPE_ID>::value) ||
					(std::is_same<T, DATATYPE_NUMERICAL>::value))
				{
					T val_;
					const chaiscript::Type_Info& type = item.get_type_info();
					if (type == typeid(DATATYPE_BOOL)) {
						val_ = ((T)(chaiscript::boxed_cast<DATATYPE_BOOL>(item)));
					}
					PARSE_DATA(val_, T, DATATYPE_CHAR, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_8, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_16, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_32, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_8, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_16, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_32, item)
						PARSE_DATA(val_, T, DATATYPE_ID, item)
						PARSE_DATA(val_, T, DATATYPE_NUMERICAL, item)
						result.push_back(val_);
				}
				else if constexpr ((std::is_same<T, DATATYPE_STRING>::value) ||
					(std::is_same<T, DATATYPE_POSITION>::value) ||
					(std::is_same<T, DATATYPE_LOCATION>::value) ||
					(std::is_same<T, DATATYPE_ATTITUDE>::value) ||
					(std::is_same<T, DATATYPE_WAYPOINT>::value))
				{
					result.push_back(chaiscript::boxed_cast<T>(item));
				}
			}
			return result;
		}), t_name);
		// 注册初始化列表支持 - 允许Vector([1,2,3])语法在脚本中创建vector
		pChaiScript->add(chaiscript::fun([](const Vector& vec) {return vec; }), "ToVector");
		// 从ChaiScript数组转换 - 将ChaiScript的数组类型转换为C++的vector
		pChaiScript->add(
			chaiscript::fun([](const std::vector<chaiscript::Boxed_Value>& boxedVec) {
			Vector result;
			for (const auto& item : boxedVec)
			{
				if constexpr ((std::is_same<T, DATATYPE_BOOL>::value) ||
					(std::is_same<T, DATATYPE_CHAR>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_8>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_8>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_16>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_16>::value) ||
					(std::is_same<T, DATATYPE_INTEGER_32>::value) ||
					(std::is_same<T, DATATYPE_UINTEGER_32>::value) ||
					(std::is_same<T, DATATYPE_INTEGER>::value) ||
					(std::is_same<T, DATATYPE_ID>::value) ||
					(std::is_same<T, DATATYPE_NUMERICAL>::value))
				{
					T val_;
					const chaiscript::Type_Info& type = item.get_type_info();
					if (type == typeid(DATATYPE_BOOL)) {
						val_ = ((T)(chaiscript::boxed_cast<DATATYPE_BOOL>(item)));
					}
					PARSE_DATA(val_, T, DATATYPE_CHAR, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_8, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_16, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER_32, item)
						PARSE_DATA(val_, T, DATATYPE_INTEGER, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_8, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_16, item)
						PARSE_DATA(val_, T, DATATYPE_UINTEGER_32, item)
						PARSE_DATA(val_, T, DATATYPE_ID, item)
						PARSE_DATA(val_, T, DATATYPE_NUMERICAL, item)
						result.push_back(val_);
				}
				else if constexpr ((std::is_same<T, DATATYPE_STRING>::value) ||
					(std::is_same<T, DATATYPE_POSITION>::value) ||
					(std::is_same<T, DATATYPE_LOCATION>::value) ||
					(std::is_same<T, DATATYPE_ATTITUDE>::value) ||
					(std::is_same<T, DATATYPE_WAYPOINT>::value))
				{
					result.push_back(chaiscript::boxed_cast<T>(item));
				}
			}
			return result;
		}), "to_vector");

		// 转换为ChaiScript数组 - 将C++的vector转换为ChaiScript的数组类型
		pChaiScript->add(
			chaiscript::fun([](const Vector& vec) {
			std::vector<chaiscript::Boxed_Value> result;
			for (const auto& item : vec) {
				result.push_back(chaiscript::var(item));
			}
			return result;
		}), "to_array");


		// 迭代器类型别名 - 定义迭代器相关类型，便于后续使用
		using iterator = typename Vector::iterator;
		using const_iterator = typename Vector::const_iterator;
		using reference = typename Vector::reference;
		using const_reference = typename Vector::const_reference;


		// 注册非常量迭代器
		pChaiScript->add(chaiscript::user_type<iterator>(), t_name + "_VectorIterator");

		// 注册常量迭代器（如果需要）
		pChaiScript->add(chaiscript::user_type<const_iterator>(), t_name + "_VectorConstIterator");


		// 注册非常量迭代器
		pChaiScript->add(chaiscript::user_type<reference>(), t_name + "_VectorReference");

		// 注册常量迭代器（如果需要）
		pChaiScript->add(chaiscript::user_type<const_reference>(), t_name + "_VectorConstReference");

		// 注册<<运算符（追加元素）- 在vector末尾添加元素并返回vector自身，支持链式操作
		pChaiScript->add(chaiscript::fun([](Vector& vec, const T& value) -> Vector& {vec.push_back(value); return vec; }), "<<");

		// 注册>>运算符（反向追加）- 在vector末尾添加元素并返回vector自身，支持链式操作，顺序与<<相反
		pChaiScript->add(chaiscript::fun([](const T& value, Vector& vec) -> Vector& {vec.push_back(value); return vec; }), ">>");

		// 注册+=运算符（批量追加）- 将另一个vector的所有元素添加到当前vector末尾
		pChaiScript->add(chaiscript::fun([](Vector& vec, const Vector& values) -> Vector& {vec.insert(vec.end(), values.begin(), values.end()); return vec; }), "+=");

		// 注册+运算符（连接两个vector）- 创建一个新vector，包含两个vector的所有元素
		pChaiScript->add(chaiscript::fun([](const Vector& vec1, const Vector& vec2) {Vector result = vec1; result.insert(result.end(), vec2.begin(), vec2.end()); return result; }), "+");

		// 注册=运算符（整体赋值）- 将一个vector完全赋值给另一个vector
		pChaiScript->add(chaiscript::fun([](Vector& vec, const Vector& other) -> Vector& {
			vec = other;
			return vec;
		}), "=");

		// 注册=运算符（从list赋值）- 将list的内容复制到vector中
		pChaiScript->add(chaiscript::fun([](Vector& vec, const List& values) -> Vector& {
			vec.clear();
			vec.insert(vec.end(), values.begin(), values.end());
			return vec;
		}), "=");

		// 元素访问 - 下标操作符[]，用于通过索引访问vector元素
		pChaiScript->add(chaiscript::fun([](Vector& v, size_t i) -> T& { return v[i]; }), "[]");
		// at方法 - 带边界检查的元素访问，越界会抛出异常
		pChaiScript->add(chaiscript::fun([](Vector& v, size_t i) -> T& { return v.at(i); }), "at");
		// 常量版本的at方法 - 返回const引用，不允许修改元素
		pChaiScript->add(chaiscript::fun([](Vector& v, size_t i) -> const T& { return v.at(i); }), "at_const");
		// value方法 - 与at_const功能相同，返回元素值但不允许修改
		pChaiScript->add(chaiscript::fun([](Vector& v, size_t i) -> const T& { return v.at(i); }), "value");


		// 注册+运算符（连接两个vector）- 创建一个新vector，包含两个vector的所有元素
		pChaiScript->add(chaiscript::fun([](const Vector& vec1, const Vector& vec2) {Vector result = vec1; result.insert(result.end(), vec2.begin(), vec2.end()); return result; }), "+");

		// 基础操作
		// 添加元素到vector末尾
		pChaiScript->add(chaiscript::fun(static_cast<void(Vector::*)(const T&)>(&Vector::push_back)), "push_back");
		// 移除vector末尾的元素
		pChaiScript->add(chaiscript::fun(&Vector::pop_back), "pop_back");
		// 在指定位置插入单个元素
		pChaiScript->add(chaiscript::fun(static_cast<iterator(Vector::*)(const_iterator, const T&)>(&Vector::insert)), "insert");
		// 在指定位置插入多个相同的元素
		pChaiScript->add(chaiscript::fun(static_cast<iterator(Vector::*)(const_iterator, size_t, const T&)>(&Vector::insert)), "insert_multi");

		// 删除指定位置的单个元素
		pChaiScript->add(chaiscript::fun(static_cast<iterator(Vector::*)(const const_iterator)>(&Vector::erase)), "erase");
		// 删除指定范围内的元素
		pChaiScript->add(chaiscript::fun(static_cast<iterator(Vector::*)(const const_iterator, const const_iterator)>(&Vector::erase)), "erase_first_last");
		// 删除所有值等于指定值的元素 - 移除list中所有与给定值相等的元素
		pChaiScript->add(chaiscript::fun([](Vector& vec, const T& value) -> Vector& {vec.erase(std::remove(vec.begin(), vec.end(), value), vec.end()); return vec; }), "remove");

		// 清空vector中的所有元素
		pChaiScript->add(chaiscript::fun(&Vector::clear), "clear");

		// 重新设置vector大小，如果扩大会用默认值填充新元素
		pChaiScript->add(chaiscript::fun(static_cast<void(Vector::*)(const size_t)>(&Vector::resize)), "resize");
		// 重新设置vector大小并指定填充值
		pChaiScript->add(chaiscript::fun(static_cast<void(Vector::*)(const size_t, const T&)>(&Vector::resize)), "resize_val");

		//pChaiScript->add(chaiscript::fun([](Vector& vec, const size_t new_size) { vec.resize(new_size); }), "resize");
		//pChaiScript->add(chaiscript::fun([](Vector& vec, const size_t new_size, const T& val){vec.resize(new_size, val); }), "resize_val");

		// 预分配内存空间但不改变大小，用于优化性能
		pChaiScript->add(chaiscript::fun(&Vector::reserve), "reserve");

		// 容量相关
		// 获取vector中元素的数量
		pChaiScript->add(chaiscript::fun([](Vector& v) {return (int)v.size(); }), "size");
		// 获取当前分配的存储空间可容纳的元素数量
		pChaiScript->add(chaiscript::fun([](Vector& v) {return (int)v.capacity(); }), "capacity");
		// 检查vector是否为空
		pChaiScript->add(chaiscript::fun([](Vector& v) {return v.empty(); }), "empty");



		// 安全访问版本（返回Boxed_Value，越界返回null）- 索引超出范围时返回默认构造的T对象
		pChaiScript->add(chaiscript::fun([](const Vector& vec, size_t index) -> chaiscript::Boxed_Value { return index < vec.size() ? chaiscript::var(vec[index]) : chaiscript::var(T()); }), "safe_get");

		// 带异常处理的at方法 - 捕获并重新抛出更友好的异常信息
		pChaiScript->add(chaiscript::fun([](Vector& vec, size_t index) -> chaiscript::Boxed_Value {
			try {
				return chaiscript::var(vec.at(index));
			}
			catch (const std::out_of_range&) {
				throw std::out_of_range("Vector index out of range");
			}
		}), "safe_at");

		// 边界检查赋值 - 设置指定索引位置的值，返回操作是否成功
		pChaiScript->add(chaiscript::fun([](Vector& vec, size_t index, const T& value) -> bool {
			if (index >= vec.size()) return false;
			vec[index] = value;
			return true;
		}), "safe_set");

		// 带默认值的访问 - 索引超出范围时返回指定的默认值
		pChaiScript->add(chaiscript::fun([](const Vector& vec, size_t index, const T& default_value) -> T {return index < vec.size() ? vec[index] : default_value; }), "get_or_default");

		// 获取第一个元素的引用
		pChaiScript->add(chaiscript::fun(static_cast<reference(Vector::*)()>(&Vector::front)), "front");
		// 获取第一个元素的常量引用
		pChaiScript->add(chaiscript::fun(static_cast<const_reference(Vector::*)() const>(&Vector::front)), "front_const");
		// 获取最后一个元素的引用
		pChaiScript->add(chaiscript::fun(static_cast<reference(Vector::*)()>(&Vector::back)), "back");
		// 获取最后一个元素的常量引用
		pChaiScript->add(chaiscript::fun(static_cast<const_reference(Vector::*)() const>(&Vector::back)), "back_const");

		// 获取指向底层数组的指针
		pChaiScript->add(chaiscript::fun(static_cast<T * (Vector::*)()>(&Vector::data)), "data");
		// 获取指向底层数组的常量指针
		pChaiScript->add(chaiscript::fun(static_cast<const T * (Vector::*)() const>(&Vector::data)), "data_const");

		//pChaiScript->add(chaiscript::fun([](Vector& vec)->T* { return vec.data(); }), "data");
		//pChaiScript->add(chaiscript::fun([](Vector& vec)->const T* { return vec.data(); }), "data_const");

		// 迭代器操作
		// 解引用迭代器 - 获取迭代器指向的元素
		pChaiScript->add(chaiscript::fun([](iterator& it) -> T& { return *it; }), "deref");
		// 解引用迭代器的另一种方式 - 与C++的*操作符对应
		pChaiScript->add(chaiscript::fun([](iterator& it) -> T& { return *it; }), "*");
		// 将迭代器移动到下一个元素
		pChaiScript->add(chaiscript::fun([](iterator& it) { ++it; }), "next");
		// 将迭代器移动到前一个元素
		pChaiScript->add(chaiscript::fun([](iterator& it) { --it; }), "prev");
		// 迭代器自增运算符 - 指向下一个元素并返回
		pChaiScript->add(chaiscript::fun([](iterator& it) -> iterator& { ++it; return it; }), "++");
		// 迭代器自减运算符 - 指向前一个元素并返回
		pChaiScript->add(chaiscript::fun([](iterator& it) -> iterator& { --it; return it; }), "--");
		// 迭代器相等比较 - 检查两个迭代器是否指向同一位置
		pChaiScript->add(chaiscript::fun([](iterator& it1, iterator& it2) -> bool { return it1 == it2; }), "==");
		// 迭代器不等比较 - 检查两个迭代器是否指向不同位置
		pChaiScript->add(chaiscript::fun([](const iterator& it1, const iterator& it2) -> bool { return it1 != it2; }), "!=");
		// 比较运算符 - 判断两个vector是否完全相等
		pChaiScript->add(chaiscript::fun([](const Vector& a, const Vector& b) -> bool {return a == b; }), "==");

		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const T& { return *it; }), "deref");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const T& { return *it; }), "*");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) { ++it; }), "next");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) { --it; }), "prev");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const_iterator& { ++it; return it; }), "++");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const_iterator& { --it; return it; }), "--");
		pChaiScript->add(chaiscript::fun([](const_iterator& it1, const_iterator& it2) -> bool { return it1 == it2; }), "==");
		pChaiScript->add(chaiscript::fun([](const const_iterator& it1, const const_iterator& it2) -> bool { return it1 != it2; }), "!=");

		// 获取迭代器
		// 返回指向vector开始位置的迭代器
		pChaiScript->add(chaiscript::fun([](Vector& v) { return v.begin(); }), "begin");
		// 返回指向vector结束位置后一个位置的迭代器
		pChaiScript->add(chaiscript::fun([](Vector& v) { return v.end(); }), "end");
		// 返回指向vector反向开始位置的反向迭代器(指向最后一个元素)
		pChaiScript->add(chaiscript::fun([](Vector& v) { return v.rbegin(); }), "rbegin");
		// 返回指向vector反向结束位置的反向迭代器(指向第一个元素之前的位置)
		pChaiScript->add(chaiscript::fun([](Vector& v) { return v.rend(); }), "rend");

		// 常用算法
		// 对vector中的元素进行排序
		pChaiScript->add(chaiscript::fun([](Vector& v) {std::sort(v.begin(), v.end()); }), "sort");
		// 检查vector是否包含指定值的元素
		pChaiScript->add(chaiscript::fun([](Vector& v, const T& val) {return std::find(v.begin(), v.end(), val) != v.end(); }), "contains");
		// 计算vector中等于指定值的元素个数
		pChaiScript->add(chaiscript::fun([](Vector& v, const T& val) {return std::count(v.begin(), v.end(), val); }), "count");


		// 注册范围检查访问 - 安全地获取指定索引位置的元素，越界返回默认值
		pChaiScript->add(chaiscript::fun([](const Vector& vec, size_t index) -> chaiscript::Boxed_Value {
			return index < vec.size() ? chaiscript::var(vec[index]) : chaiscript::var(T());
		}), "safe_get");

		// 注册切片操作 - 返回vector的指定范围子集
		pChaiScript->add(chaiscript::fun([](const Vector& vec, size_t start, size_t end) {
			Vector slice;
			if (start < vec.size() && end <= vec.size() && start < end) {
				slice.assign(vec.begin() + start, vec.begin() + end);
			}
			return slice;
		}), "slice");

		// 注册map函数 - 对vector中的每个元素应用转换函数并返回新vector
		pChaiScript->add(chaiscript::fun([](const Vector& vec, const std::function<T(const T&)>& mapper) {
			Vector result;
			result.reserve(vec.size());
			for (const auto& item : vec) {
				result.push_back(mapper(item));
			}
			return result;
		}), "map");

		// 下标赋值 - 设置指定索引位置的元素值
		pChaiScript->add(chaiscript::fun([](Vector& v, size_t i, const T& val) {v[i] = val; }), "[]=");


		// 注册_range函数支持范围for - 支持ChaiScript的for循环语法
		pChaiScript->add(chaiscript::fun([](Vector& v) {return std::make_pair(v.begin(), v.end()); }), "_range");

		// 注册toString函数 - 将vector转换为字符串表示
		pChaiScript->add(chaiscript::fun([](const Vector& v) {return container_to_string(v); }), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const Vector& v) {AgentHandleProcessorPool::instance().script_trace_print(container_to_string(v), pChaiScriptInstance.get()); }), "print");

		// 注册forEach函数 - 对vector中的每个元素应用指定函数
		pChaiScript->add(chaiscript::fun([](Vector& m,
			const std::function<void(const T&)>& func) {
			for (const auto& item : m) {
				func(item);
			}
		}), "forEach");
	}


	template<typename Key, typename Value>
	void register_unordered_map(std::shared_ptr<tagChaiInstance> pChaiScriptInstance, const std::string& t_name)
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
		std::string maptypename = "Map" + t_name;
		std::string maptype_iteratorname = maptypename + "_Iterator";
		std::string maptype_constiteratorname = maptypename + "_ConstIterator";
		std::string pairtypename = "Pair" + t_name;
		std::string constpairtypename = "ConstPair" + t_name;

		using KVMap = std::unordered_map<Key, Value>;
		using KVPair = std::pair<Key, Value>;
		using KVCPair = std::pair<const Key, Value>;
		// 类型注册 - 向ChaiScript注册std::unordered_map<Key, Value>类型
		pChaiScript->add(chaiscript::user_type<KVMap>(), maptypename);

		// 构造函数 - 注册默认构造函数
		pChaiScript->add(chaiscript::constructor<KVMap()>(), maptypename);
		// 注册拷贝构造函数
		pChaiScript->add(chaiscript::constructor<KVMap(const KVMap&)>(), maptypename);

		// 支持初始化列表构造 - 从ChaiScript数组构造map
		pChaiScript->add(chaiscript::fun([](const chaiscript::Boxed_Value& bv) {
			const auto& script_map = chaiscript::boxed_cast<const std::map<Key, chaiscript::Boxed_Value>&>(bv);
			KVMap result;
			for (const auto& pair : script_map)
			{
				if constexpr ((std::is_same<Value, DATATYPE_CHAR>::value) ||
					(std::is_same<Value, DATATYPE_INTEGER_8>::value) ||
					(std::is_same<Value, DATATYPE_UINTEGER_8>::value) ||
					(std::is_same<Value, DATATYPE_INTEGER_16>::value) ||
					(std::is_same<Value, DATATYPE_UINTEGER_16>::value) ||
					(std::is_same<Value, DATATYPE_INTEGER_32>::value) ||
					(std::is_same<Value, DATATYPE_UINTEGER_32>::value) ||
					(std::is_same<Value, DATATYPE_INTEGER>::value) ||
					(std::is_same<Value, DATATYPE_ID>::value) ||
					(std::is_same<Value, DATATYPE_NUMERICAL>::value))
				{
					Value val_;
					const chaiscript::Type_Info& type = pair.second.get_type_info();
					if (type == typeid(DATATYPE_CHAR)) {
						val_ = ((Value)(chaiscript::boxed_cast<DATATYPE_CHAR>(pair.second)));
					}
						PARSE_DATA(val_, Value, DATATYPE_INTEGER_8, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_INTEGER_16, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_INTEGER_32, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_INTEGER, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_UINTEGER_8, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_UINTEGER_16, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_UINTEGER_32, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_ID, pair.second)
						PARSE_DATA(val_, Value, DATATYPE_NUMERICAL, pair.second)
						result[pair.first] = val_;
				}
				else if constexpr ((std::is_same<Value, DATATYPE_BOOL>::value) ||
					(std::is_same<Value, DATATYPE_STRING>::value) ||
					(std::is_same<Value, DATATYPE_POSITION>::value) ||
					(std::is_same<Value, DATATYPE_LOCATION>::value) ||
					(std::is_same<Value, DATATYPE_ATTITUDE>::value) ||
					(std::is_same<Value, DATATYPE_WAYPOINT>::value))
				{
					result[pair.first] = chaiscript::boxed_cast<Value>(pair.second);
				}
			}
			return result;
		}), maptypename);


		// 反向转换（可选）
		pChaiScript->add(chaiscript::fun([](const KVMap& umap) {
			std::map<Key, chaiscript::Boxed_Value> result;
			for (const auto& pair : umap) {
				result[pair.first] = chaiscript::var(pair.second);
			}
			return result;
		}), "to_script_map");
		// 支持初始化列表构造 - 从ChaiScript数组构造map
		pChaiScript->add(chaiscript::fun([](const chaiscript::Boxed_Value& bv) {
			const auto& pairs = chaiscript::boxed_cast<const std::vector<chaiscript::Boxed_Value>&>(bv);

			KVMap result;
			for (const auto& pair : pairs)
			{
				const auto& p = chaiscript::boxed_cast<const KVPair&>(pair);
				result.insert(p);
			}
			return result;
		}), maptypename);

		pChaiScript->add(chaiscript::fun([](const chaiscript::Boxed_Value& bv) {
			const auto& pairs = chaiscript::boxed_cast<const std::vector<chaiscript::Boxed_Value>&>(bv);
			KVMap result;
			for (const auto& pair : pairs)
			{
				const auto& p = chaiscript::boxed_cast<const std::vector<chaiscript::Boxed_Value>&>(pair);
				if (p.size() == 2)
				{

					Key key_val_;
					{

						if constexpr ((std::is_same<Key, DATATYPE_CHAR>::value) ||
							(std::is_same<Key, DATATYPE_INTEGER_8>::value) ||
							(std::is_same<Key, DATATYPE_UINTEGER_8>::value) ||
							(std::is_same<Key, DATATYPE_INTEGER_16>::value) ||
							(std::is_same<Key, DATATYPE_UINTEGER_16>::value) ||
							(std::is_same<Key, DATATYPE_INTEGER_32>::value) ||
							(std::is_same<Key, DATATYPE_UINTEGER_32>::value) ||
							(std::is_same<Key, DATATYPE_INTEGER>::value) ||
							(std::is_same<Key, DATATYPE_ID>::value) ||
							(std::is_same<Key, DATATYPE_NUMERICAL>::value))
						{
							const chaiscript::Type_Info& type = p.at(0).get_type_info();
							if (type == typeid(DATATYPE_CHAR)) {
								key_val_ = ((Key)(chaiscript::boxed_cast<DATATYPE_CHAR>(p.at(0))));
							}
								PARSE_DATA(key_val_, Key, DATATYPE_INTEGER_8, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_INTEGER_16, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_INTEGER_32, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_INTEGER, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_UINTEGER_8, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_UINTEGER_16, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_UINTEGER_32, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_ID, p.at(0))
								PARSE_DATA(key_val_, Key, DATATYPE_NUMERICAL, p.at(0))
						}
						else if constexpr ((std::is_same<Key, DATATYPE_BOOL>::value) ||
							(std::is_same<Key, DATATYPE_STRING>::value) ||
							(std::is_same<Key, DATATYPE_POSITION>::value) ||
							(std::is_same<Key, DATATYPE_LOCATION>::value) ||
							(std::is_same<Key, DATATYPE_ATTITUDE>::value) ||
							(std::is_same<Key, DATATYPE_WAYPOINT>::value))
						{
							key_val_ = chaiscript::boxed_cast<Key>(p.at(0));
						}
					}

					Value val_;
					{
						if constexpr ((std::is_same<Value, DATATYPE_CHAR>::value) ||
							(std::is_same<Value, DATATYPE_INTEGER_8>::value) ||
							(std::is_same<Value, DATATYPE_UINTEGER_8>::value) ||
							(std::is_same<Value, DATATYPE_INTEGER_16>::value) ||
							(std::is_same<Value, DATATYPE_UINTEGER_16>::value) ||
							(std::is_same<Value, DATATYPE_INTEGER_32>::value) ||
							(std::is_same<Value, DATATYPE_UINTEGER_32>::value) ||
							(std::is_same<Value, DATATYPE_INTEGER>::value) ||
							(std::is_same<Value, DATATYPE_ID>::value) ||
							(std::is_same<Value, DATATYPE_NUMERICAL>::value))
						{
							const chaiscript::Type_Info& type = p.at(1).get_type_info();
							if (type == typeid(DATATYPE_CHAR)) {
								val_ = ((Value)(chaiscript::boxed_cast<DATATYPE_CHAR>(p.at(1))));
							}
								PARSE_DATA(val_, Value, DATATYPE_INTEGER_8, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_INTEGER_16, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_INTEGER_32, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_INTEGER, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_UINTEGER_8, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_UINTEGER_16, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_UINTEGER_32, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_ID, p.at(1))
								PARSE_DATA(val_, Value, DATATYPE_NUMERICAL, p.at(1))
						}
						else if constexpr ((std::is_same<Value, DATATYPE_BOOL>::value) ||
							(std::is_same<Value, DATATYPE_STRING>::value) ||
							(std::is_same<Value, DATATYPE_POSITION>::value) ||
							(std::is_same<Value, DATATYPE_LOCATION>::value) ||
							(std::is_same<Value, DATATYPE_ATTITUDE>::value) ||
							(std::is_same<Value, DATATYPE_WAYPOINT>::value))
						{
							val_ = chaiscript::boxed_cast<Value>(p.at(1));
						}
					}

					result.insert(std::pair(key_val_, val_));
				}
			}
			return result;
		}), maptypename);

		// 迭代器类型别名 - 定义迭代器相关类型，便于后续使用
		using iterator = typename KVMap::iterator;
		using const_iterator = typename KVMap::const_iterator;

		// 注册非常量迭代器
		pChaiScript->add(chaiscript::user_type<iterator>(), maptype_iteratorname);

		// 注册常量迭代器（如果需要）
		pChaiScript->add(chaiscript::user_type<const_iterator>(), maptype_constiteratorname);

		pChaiScript->add(chaiscript::user_type<KVPair>(), pairtypename);

		pChaiScript->add(chaiscript::constructor<KVPair()>(), pairtypename);
		pChaiScript->add(chaiscript::constructor<KVPair(const KVPair&)>(), pairtypename);
		pChaiScript->add(chaiscript::constructor<KVPair(const Key& _Val1, const Value& _Val2)>(), pairtypename);

		// 访问pair中的键值
		pChaiScript->add(chaiscript::fun([](KVPair& p) -> Key& { return p.first; }), "first");
		pChaiScript->add(chaiscript::fun([](KVPair& p) -> Value& { return p.second; }), "second");

		pChaiScript->add(chaiscript::fun([](const KVPair& p) -> const Key& { return p.first; }), "first_const");
		pChaiScript->add(chaiscript::fun([](const KVPair& p) -> const Value& { return p.second; }), "second_const");
		pChaiScript->add(chaiscript::fun([](const KVPair& a, const KVPair& b) { return a == b; }), "==");
		pChaiScript->add(chaiscript::fun([](const KVPair& p) {return "<" + to_string_value(p.first) + ":" + to_string_value(p.second) + ">"; }), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const KVPair& p) -> void {std::stringstream buffer; buffer << "<" << to_string_value(p.first) << ":" << to_string_value(p.second) << ">"; AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get()); }), "print");


		pChaiScript->add(chaiscript::user_type<KVCPair>(), constpairtypename);

		pChaiScript->add(chaiscript::constructor<KVCPair()>(), constpairtypename);
		pChaiScript->add(chaiscript::constructor<KVCPair(const KVCPair&)>(), constpairtypename);
		pChaiScript->add(chaiscript::constructor<KVCPair(const Key& _Val1, const Value& _Val2)>(), constpairtypename);

		// 访问pair中的键值
		pChaiScript->add(chaiscript::fun([](KVCPair& p) ->const Key& { return p.first; }), "first");
		pChaiScript->add(chaiscript::fun([](KVCPair& p) -> Value& { return p.second; }), "second");

		pChaiScript->add(chaiscript::fun([](const KVCPair& p) -> const Key& { return p.first; }), "first_const");
		pChaiScript->add(chaiscript::fun([](const KVCPair& p) -> const Value& { return p.second; }), "second_const");
		pChaiScript->add(chaiscript::fun([](const KVCPair& a, const KVCPair& b) { return a == b; }), "==");
		pChaiScript->add(chaiscript::fun([](const KVCPair& p) {return "<" + to_string_value(p.first) + ":" + to_string_value(p.second) + ">"; }), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const KVCPair& p) -> void {std::stringstream buffer; buffer << "<" << to_string_value(p.first) << ":" << to_string_value(p.second) << ">"; AgentHandleProcessorPool::instance().script_trace_print(buffer.str(), pChaiScriptInstance.get()); }), "print");

		// 基础操作
		// 注册最常用的插入单个元素版本 - 插入键值对并返回插入结果
		pChaiScript->add(chaiscript::fun([](KVMap& map, const KVPair& pair) {return map.insert(pair); }), "insert");
		pChaiScript->add(chaiscript::fun([](KVMap& map, const KVCPair& pair) {return map.insert(pair); }), "insert");
		//// 注册初始化列表版本 - 一次性插入多个键值对
		//pChaiScript->add(chaiscript::fun([](KVMap& map, const std::initializer_list<KVMap>& list) ->std::pair<typename KVMap::iterator, bool> {return map.insert(list);}),"insert_range");
		// 插入多个键值对（使用vector）- 从vector中批量插入键值对
		pChaiScript->add(chaiscript::fun([](KVMap& map, const std::vector<KVPair>& pairs) {return map.insert(pairs.begin(), pairs.end()); }), "insert_multi");
		pChaiScript->add(chaiscript::fun([](KVMap& map, const std::vector<KVCPair>& pairs) {return map.insert(pairs.begin(), pairs.end()); }), "insert_multi");
		// Register erase overloads
		// 1. Erase by key - 根据键删除元素，返回删除的元素数量
		pChaiScript->add(chaiscript::fun(static_cast<size_t(KVMap::*)(const Key&)>(&KVMap::erase)), "erase_key");

		// 2. Erase by iterator position - 删除迭代器指向的元素
		pChaiScript->add(chaiscript::fun(static_cast<iterator(KVMap::*)(iterator)>(&KVMap::erase)), "erase");
		pChaiScript->add(chaiscript::fun(static_cast<iterator(KVMap::*)(const_iterator)>(&KVMap::erase)), "erase");

		// 3. Erase range of elements - 删除指定范围内的所有元素
		pChaiScript->add(chaiscript::fun(static_cast<iterator(KVMap::*)(const_iterator, const_iterator)>(&KVMap::erase)), "erase_range");

		// Clear function - 清空map中的所有元素
		pChaiScript->add(chaiscript::fun(&KVMap::clear), "clear");

		//// 容量相关
		// 获取map中元素的数量
		pChaiScript->add(chaiscript::fun([](KVMap& map) {return (int)map.size(); }), "size");
		// 检查map是否为空
		pChaiScript->add(chaiscript::fun([](KVMap& map) {return map.empty(); }), "empty");
		// 获取map可能的最大元素数量
		pChaiScript->add(chaiscript::fun([](KVMap& map) {return (int)map.max_size(); }), "max_size");

		// 元素访问
		// 下标操作符[] - 访问指定键的元素，如果不存在则创建
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k) -> Value& {return m[k]; }), "[]");
		// at方法 - 访问指定键的元素，如果不存在则抛出异常
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k) -> Value& {return m.at(k); }), "at");
		// 常量版本的at方法 - 返回const引用，不允许修改元素
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k) -> const Value& {return m.at(k); }), "at_const");
		// value方法 - 与at_const功能相同，返回元素值但不允许修改
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k) -> const Value& {return m.at(k); }), "value");

		//// 桶接口
		// 获取哈希表中桶的数量
		pChaiScript->add(chaiscript::fun(&KVMap::bucket_count), "bucket_count");
		// 获取哈希表的当前负载因子
		pChaiScript->add(chaiscript::fun(&KVMap::load_factor), "load_factor");


		//// 迭代器操作
		// 解引用迭代器 - 获取迭代器指向的键值对
		pChaiScript->add(chaiscript::fun([](iterator& it) -> KVCPair& {return *it; }), "deref");
		// 解引用迭代器的另一种方式 - 与C++的*操作符对应
		pChaiScript->add(chaiscript::fun([](iterator& it) -> KVCPair& {return *it; }), "*");
		// 将迭代器移动到下一个元素
		pChaiScript->add(chaiscript::fun([](iterator& it) { ++it; return it; }), "next");
		// 迭代器自增运算符 - 指向下一个元素并返回
		pChaiScript->add(chaiscript::fun([](iterator& it) { ++it; return it; }), "++");
		// 迭代器相等比较 - 检查两个迭代器是否指向同一位置
		pChaiScript->add(chaiscript::fun([](iterator& it1, iterator& it2) -> bool { return it1 == it2; }), "==");
		// 迭代器不等比较 - 检查两个迭代器是否指向不同位置
		pChaiScript->add(chaiscript::fun([](const iterator& it1, const iterator& it2) -> bool { return it1 != it2; }), "!=");

		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const KVCPair& {return *it; }), "deref");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) -> const KVCPair& {return *it; }), "*");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) { ++it; return it; }), "next");
		pChaiScript->add(chaiscript::fun([](const_iterator& it) { ++it; return it; }), "++");
		pChaiScript->add(chaiscript::fun([](const_iterator& it1, const_iterator& it2) -> bool { return it1 == it2; }), "==");
		pChaiScript->add(chaiscript::fun([](const const_iterator& it1, const const_iterator& it2) -> bool { return it1 != it2; }), "!=");

		// 获取迭代器
		// 返回指向map开始位置的迭代器
		pChaiScript->add(chaiscript::fun([](KVMap& m) { return m.begin(); }), "begin");
		// 返回指向map结束位置后一个位置的迭代器
		pChaiScript->add(chaiscript::fun([](KVMap& m) { return m.end(); }), "end");

		// const迭代器
		// 返回指向map开始位置的常量迭代器(不可修改元素)
		pChaiScript->add(chaiscript::fun([](const KVMap& m) { return m.cbegin(); }), "cbegin");
		// 返回指向map结束位置后一个位置的常量迭代器(不可修改元素)
		pChaiScript->add(chaiscript::fun([](const KVMap& m) { return m.cend(); }), "cend");

		// 查找操作
		// 检查map是否包含指定键的元素
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k) {return m.find(k) != m.end(); }), "contains");

		// 注册非常量版本（允许修改）- 查找指定键的元素并返回迭代器
		pChaiScript->add(chaiscript::fun(static_cast<typename KVMap::iterator(KVMap::*)(const Key&)>(&KVMap::find)), "find");

		// 注册常量版本（只读访问）- 查找指定键的元素并返回常量迭代器
		pChaiScript->add(chaiscript::fun(static_cast<typename KVMap::const_iterator(KVMap::*)(const Key&) const>(&KVMap::find)), "find_const");
		// 计算指定键在map中出现的次数(对unordered_map通常为0或1)
		pChaiScript->add(chaiscript::fun([](const KVMap& map, const Key& key) {return map.count(key); }), "count");


		// 统计满足条件的元素数量 - 对map中的每个键值对应用谓词函数，返回满足条件的元素数量
		pChaiScript->add(
			chaiscript::fun([](const KVMap& map,
				const std::function<bool(const Key&, const Value&)>& pred) {
			size_t cnt = 0;
			for (const auto& pair : map) {
				if (pred(pair.first, pair.second)) cnt++;
			}
			return cnt;
		}),
			"count_if"
			);

		// 修改操作
		// 设置指定键的值 - 便捷的键值设置方式
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k, const Value& v) {m[k] = v; }), "set");
		// 获取指定键的值，如果不存在则返回默认值 - 安全的访问方式
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k) {return m.count(k) > 0 ? chaiscript::var(m.at(k)) : chaiscript::var(Value()); }), "get_or_null");


		// 下标赋值 - 设置指定键的元素值
		pChaiScript->add(chaiscript::fun([](KVMap& m, const Key& k, const Value& v) {
			m[k] = v;
		}), "[]=");

		// 合并两个map - 创建一个包含两个map所有键值对的新map
		pChaiScript->add(chaiscript::fun([](const KVMap& a,
			const KVMap& b) {
			KVMap result = a;
			result.insert(b.begin(), b.end());
			return result;
		}), "+");

		// 注册_range函数支持范围for - 支持ChaiScript的for循环语法
		pChaiScript->add(chaiscript::fun([](KVMap& m) {
			return std::make_pair(m.begin(), m.end());
		}), "_range");


		// 注册keys函数 - 获取map中所有键的列表
		pChaiScript->add(chaiscript::fun([](const KVMap& m) {
			std::vector<Key> keys;
			keys.reserve(m.size()); // 预分配空间提高效率
			for (const auto& pair : m) {
				keys.push_back(pair.first);
			}
			return keys;
		}), "keys");

		// 注册values函数 - 获取map中所有值的列表
		pChaiScript->add(chaiscript::fun([](const KVMap& m) {
			std::vector<Value> values;
			values.reserve(m.size()); // 预分配空间提高效率
			for (const auto& pair : m) {
				values.push_back(pair.second);
			}
			return values;
		}), "values");


		// 注册toString函数 - 将map转换为字符串表示
		pChaiScript->add(chaiscript::fun([](const KVMap& m) {return map_to_string(m); }), "to_string");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const KVMap& m) -> void {AgentHandleProcessorPool::instance().script_trace_print(map_to_string(m), pChaiScriptInstance.get()); }), "print");

		// 注册forEach函数 - 对map中的每个键值对应用指定函数
		pChaiScript->add(chaiscript::fun([](KVMap& m,
			const std::function<void(const Key&, Value&)>& func) {
			for (auto& pair : m) {
				func(pair.first, pair.second);
			}
		}), "for_each");

		// 注册赋值运算符（整体赋值）- 将一个map完全赋值给另一个map
		pChaiScript->add(chaiscript::fun([](KVMap& map, const KVMap& other) -> KVMap& {
			map = other;
			return map;
		}), "=");

		// 注册赋值运算符（从键值对向量赋值）- 从键值对向量构建map
		pChaiScript->add(chaiscript::fun([](KVMap& map, const std::vector<KVPair>& pairs) -> KVMap& {
			map.clear();
			for (const auto& pair : pairs) {
				map[pair.first] = pair.second;
			}
			return map;
		}), "=");
	}

}


