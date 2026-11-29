#include "AgentHandle.h"

#include <list>
#include <sstream>
#include <iomanip>
#include "include/chaiscript/chaiscript.hpp"
#include "include/chaiscript/chaiscript_stdlib.hpp"

#include "ScriptHelper.h"

#include "Instagent.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstagentPool.h"
#include "InstagentScript/InstagentAxnScript.h"
#include "InstagentScript/InstagentOODAScript.h"
#include "AosKernelCommon.h"

namespace VariablesSpace {
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_BOOL& obj)
	{
		obj = (valstr == "true") ? true : false;
	}
	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_BOOL& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_BOOL& obj)
	{
		return obj ? "true" : "false";
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_CHAR& obj)
	{
		obj = valstr.toLocal8Bit().at(0);
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_CHAR& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_CHAR& obj)
	{
		return QString(obj).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_INTEGER_8& obj)
	{
		obj = valstr.toShort();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_INTEGER_8& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_INTEGER_8& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_INTEGER_16& obj)
	{
		obj = valstr.toShort();
	}
	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_INTEGER_16& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_INTEGER_16& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_INTEGER_32& obj)
	{
		obj = valstr.toInt();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_INTEGER_32& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_INTEGER_32& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_INTEGER& obj)
	{
		obj = valstr.toLongLong();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_INTEGER& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_INTEGER& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_UINTEGER_8& obj)
	{
		obj = valstr.toUShort();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_UINTEGER_8& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_UINTEGER_8& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_UINTEGER_16& obj)
	{
		obj = valstr.toUShort();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_UINTEGER_16& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_UINTEGER_16& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_UINTEGER_32& obj)
	{
		obj = valstr.toUInt();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_UINTEGER_32& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_UINTEGER_32& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_ID& obj)
	{
		obj = valstr.toULongLong();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_ID& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_ID& obj)
	{
		return QString::number(obj).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_NUMERICAL& obj)
	{
		obj = valstr.toDouble();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_NUMERICAL& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_NUMERICAL& obj)
	{
		return QString::number(obj, 'g', 10).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_STRING& obj)
	{
		obj = valstr.toStdString();
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_STRING& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_STRING& obj)
	{
		return obj;
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& str, DATATYPE_POSITION& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(str);
		if (!varDefault.empty() && varDefault.size() >= POSITION_ELEMENT_SIZE)
		{
			obj.x = varDefault.at(0).toString().toDouble();
			obj.y = varDefault.at(1).toString().toDouble();
			obj.z = varDefault.at(2).toString().toDouble();
			obj.sim_timestamp = varDefault.at(3).toString().toDouble();
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& varDefault, DATATYPE_POSITION& obj)
	{
		QString str = QString::fromStdString(varDefault);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_POSITION& obj)
	{
		QJsonArray jsonArray;
		jsonArray.append(QString::number(obj.x));
		jsonArray.append(QString::number(obj.y));
		jsonArray.append(QString::number(obj.z));
		jsonArray.append(QString::number(obj.sim_timestamp));
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& str, DATATYPE_LOCATION& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(str);
		if (!varDefault.empty() && varDefault.size() >= LOCATION_ELEMENT_SIZE)
		{
			obj.lon = varDefault.at(0).toString().toDouble();
			obj.lat = varDefault.at(1).toString().toDouble();
			obj.hgt = varDefault.at(2).toString().toDouble();
			obj.ref = (DATATYPE_INTEGER_32)(varDefault.at(3).toString().toDouble());
			obj.sim_timestamp = varDefault.at(4).toString().toDouble();
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& varDefault, DATATYPE_LOCATION& obj)
	{
		QString str = QString::fromStdString(varDefault);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_LOCATION& obj)
	{
		QJsonArray jsonArray;
		jsonArray.append(QString::number(obj.lon));
		jsonArray.append(QString::number(obj.lat));
		jsonArray.append(QString::number(obj.hgt));
		jsonArray.append(QString::number((DATATYPE_NUMERICAL)(obj.ref)));
		jsonArray.append(QString::number(obj.sim_timestamp));
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& str, DATATYPE_ATTITUDE& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(str);
		if (!varDefault.empty() && varDefault.size() >= ATTITUDE_ELEMENT_SIZE)
		{
			obj.roll = varDefault.at(0).toString().toDouble();
			obj.pitch = varDefault.at(1).toString().toDouble();
			obj.azimuth = varDefault.at(2).toString().toDouble();
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& varDefault, DATATYPE_ATTITUDE& obj)
	{
		QString str = QString::fromStdString(varDefault);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_ATTITUDE& obj)
	{
		QJsonArray jsonArray;
		jsonArray.append(QString::number(obj.roll));
		jsonArray.append(QString::number(obj.pitch));
		jsonArray.append(QString::number(obj.azimuth));
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& varDefault, DATATYPE_WAYPOINT& obj)
	{
		if (!varDefault.isEmpty())
		{
			QJsonObject waypointsobj = aos::AosKernelCommon::string_to_json_object(varDefault);
			QJsonArray wpscore = waypointsobj.value("wpsCore").toArray();
			obj.lon = wpscore.at(0).toDouble();
			obj.lat = wpscore.at(1).toDouble();
			obj.hgt = wpscore.at(2).toDouble();
			obj.ref = wpscore.at(3).toDouble();
			obj.t = (DATATYPE_INTEGER_32)(wpscore.at(4).toDouble());

			obj.useExt = waypointsobj.value("useExt").toDouble();
			obj.speed = waypointsobj.value("speed").toDouble();
			obj.roll = waypointsobj.value("roll").toDouble();
			obj.pitch = waypointsobj.value("pitch").toDouble();
			obj.yaw = waypointsobj.value("yaw").toDouble();
			obj.yawEx = waypointsobj.value("yawEx").toDouble();
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_WAYPOINT& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_WAYPOINT& obj)
	{
		QJsonObject jsonObject;
		QJsonArray wpsCore;
		wpsCore.append(obj.lon);
		wpsCore.append(obj.lat);
		wpsCore.append(obj.hgt);
		wpsCore.append(obj.ref);
		wpsCore.append(DATATYPE_NUMERICAL(obj.t));

		jsonObject["wpsCore"] = wpsCore;
		jsonObject["useExt"] = obj.useExt;
		jsonObject["speed"] = obj.speed;
		jsonObject["roll"] = obj.roll;
		jsonObject["pitch"] = obj.pitch;
		jsonObject["yaw"] = obj.yaw;
		jsonObject["yawEx"] = obj.yawEx;

		return aos::AosKernelCommon::json_object_to_string(jsonObject).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_BOOLS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		//for (int i = 0; i < varDefault.size(); i++)
		//{
		//	DATATYPE_BOOL val;
		//	parse_string_to_object(varDefault.at(i).toString(), val);
		//	obj[i] = val;
		//}
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			DATATYPE_BOOL val;
			parse_string_to_object((*srcitor).toString(), val);
			(*itor) = val;
			itor++;
			srcitor++;
		}

	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_BOOLS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_BOOLS& obj)
	{
		QJsonArray jsonArray; 
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString(); 
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_CHARS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_CHARS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_CHARS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_BYTES& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_BYTES& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_BYTES& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_NUMERICALS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_NUMERICALS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_NUMERICALS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_INTEGERS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_INTEGERS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_INTEGERS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_IDS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_IDS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_IDS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_STRINGS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_STRINGS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_STRINGS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_POSITIONS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_POSITIONS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_POSITIONS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_LOCATIONS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_LOCATIONS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_LOCATIONS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_ATTITUDES& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_ATTITUDES& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_ATTITUDES& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while(itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	void AgentHandle::parse_string_to_object(const QString& valstr, DATATYPE_WAYPOINTS& obj)
	{
		QJsonArray varDefault = aos::AosKernelCommon::string_to_json_array(valstr);
		obj.resize(varDefault.size());
		auto srcitor = varDefault.begin();
		auto itor = obj.begin();
		while (itor != obj.end() && srcitor != varDefault.end())
		{
			parse_string_to_object((*srcitor).toString(), (*itor));
			itor++;
			srcitor++;
		}
	}

	void AgentHandle::parse_string_to_object_ex(const std::string& valstr, DATATYPE_WAYPOINTS& obj)
	{
		QString str = QString::fromStdString(valstr);
		parse_string_to_object(str, obj);
	}

	std::string AgentHandle::parse_object_to_string(const DATATYPE_WAYPOINTS& obj)
	{
		QJsonArray jsonArray;
		auto itor = obj.begin();
		while (itor != obj.end())
		{
			jsonArray.append(QString::fromStdString(parse_object_to_string(*itor)));
			itor++;
		}
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();
	}
	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAP_PARSE_FUNC(DATATYPE_MAP_TYPE,KEYTYPE,VALUETYPE)\
	void AgentHandle::parse_string_to_object(const QString& str, DATATYPE_MAP_TYPE& map)\
	{\
		auto varDefault = aos::AosKernelCommon::string_to_json_array(str);\
		for (int i = 0; i < varDefault.size(); i++)\
		{\
			QJsonObject waypointsobj = aos::AosKernelCommon::string_to_json_object(varDefault.at(i).toString()); \
			KEYTYPE key; \
			parse_string_to_object(waypointsobj.value("key").toString(), key); \
			VALUETYPE value; \
			parse_string_to_object(waypointsobj.value("value").toString(), value); \
			map.insert(std::make_pair(std::move(key), std::move(value))); \
		}\
	}\
	void AgentHandle::parse_string_to_object_ex(const std::string& str, DATATYPE_MAP_TYPE& map)\
	{\
		auto qstr = QString::fromStdString(str);\
		parse_string_to_object(qstr,map);\
	}\
	std::string AgentHandle::parse_object_to_string(const DATATYPE_MAP_TYPE& map)\
	{\
		QJsonArray jsonArray; \
		for (const auto& pair : map)\
		{\
			QJsonObject jsonObj; \
			jsonObj["key"] = QString::fromStdString(parse_object_to_string(pair.first)); \
			jsonObj["value"] = QString::fromStdString(parse_object_to_string(pair.second)); \
			jsonArray.append(aos::AosKernelCommon::json_object_to_string(jsonObj)); \
		}\
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();\
	}

#define MAP_PARSE_FUNC_EX(DATATYPE_MAP_TYPE,KEYTYPE,VALUETYPE)\
	void AgentHandle::parse_string_to_object(const QString& str, DATATYPE_MAP_TYPE& map)\
	{\
		auto varDefault = aos::AosKernelCommon::string_to_json_array(str);\
		for (int i = 0; i < varDefault.size(); i++)\
		{\
			QJsonObject waypointsobj = aos::AosKernelCommon::string_to_json_object(varDefault.at(i).toString()); \
			KEYTYPE key; \
			parse_string_to_object(waypointsobj.value("key").toString(), key); \
			VALUETYPE value; \
			parse_string_to_object(aos::AosKernelCommon::json_array_to_string(waypointsobj.value("value").toArray()), value); \
			map.insert(std::make_pair(std::move(key), std::move(value))); \
		}\
	}\
	void AgentHandle::parse_string_to_object_ex(const std::string& str, DATATYPE_MAP_TYPE& map)\
	{\
		auto qstr = QString::fromStdString(str); \
		parse_string_to_object(qstr, map); \
	}\
	std::string AgentHandle::parse_object_to_string(const DATATYPE_MAP_TYPE& map)\
	{\
		QJsonArray jsonArray; \
		for (const auto& pair : map)\
		{\
			QJsonObject jsonObj;\
			jsonObj["key"] = QString::fromStdString(parse_object_to_string(pair.first));\
			QJsonArray valueArray = aos::AosKernelCommon::string_to_json_array(QString::fromStdString(parse_object_to_string(pair.second)));\
			jsonObj["value"] = valueArray;\
			jsonArray.append(aos::AosKernelCommon::json_object_to_string(jsonObj));\
		}\
		return aos::AosKernelCommon::json_array_to_string(jsonArray).toStdString();\
	}

	MAP_PARSE_FUNC(DATATYPE_MAP_S2b, DATATYPE_STRING, DATATYPE_BOOL);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2C, DATATYPE_STRING, DATATYPE_CHAR);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2S, DATATYPE_STRING, DATATYPE_STRING);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2I8, DATATYPE_STRING, DATATYPE_INTEGER_8);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2I16, DATATYPE_STRING, DATATYPE_INTEGER_16);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2I32, DATATYPE_STRING, DATATYPE_INTEGER_32);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2I64, DATATYPE_STRING, DATATYPE_INTEGER);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2U8, DATATYPE_STRING, DATATYPE_UINTEGER_8);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2U16, DATATYPE_STRING, DATATYPE_UINTEGER_16);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2U32, DATATYPE_STRING, DATATYPE_UINTEGER_32);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2ID, DATATYPE_STRING, DATATYPE_ID);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2N, DATATYPE_STRING, DATATYPE_NUMERICAL);
	MAP_PARSE_FUNC_EX(DATATYPE_MAP_S2P, DATATYPE_STRING, DATATYPE_POSITION);
	MAP_PARSE_FUNC_EX(DATATYPE_MAP_S2L, DATATYPE_STRING, DATATYPE_LOCATION);
	MAP_PARSE_FUNC_EX(DATATYPE_MAP_S2A, DATATYPE_STRING, DATATYPE_ATTITUDE);
	MAP_PARSE_FUNC(DATATYPE_MAP_S2W, DATATYPE_STRING, DATATYPE_WAYPOINT);

	MAP_PARSE_FUNC(DATATYPE_MAP_I2b, DATATYPE_ID, DATATYPE_BOOL);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2C, DATATYPE_ID, DATATYPE_CHAR);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2S, DATATYPE_ID, DATATYPE_STRING);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2I8, DATATYPE_ID, DATATYPE_INTEGER_8);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2I16, DATATYPE_ID, DATATYPE_INTEGER_16);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2I32, DATATYPE_ID, DATATYPE_INTEGER_32);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2I64, DATATYPE_ID, DATATYPE_INTEGER);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2U8, DATATYPE_ID, DATATYPE_UINTEGER_8);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2U16, DATATYPE_ID, DATATYPE_UINTEGER_16);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2U32, DATATYPE_ID, DATATYPE_UINTEGER_32);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2ID, DATATYPE_ID, DATATYPE_ID);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2N, DATATYPE_ID, DATATYPE_NUMERICAL);
	MAP_PARSE_FUNC_EX(DATATYPE_MAP_I2P, DATATYPE_ID, DATATYPE_POSITION);
	MAP_PARSE_FUNC_EX(DATATYPE_MAP_I2L, DATATYPE_ID, DATATYPE_LOCATION);
	MAP_PARSE_FUNC_EX(DATATYPE_MAP_I2A, DATATYPE_ID, DATATYPE_ATTITUDE);
	MAP_PARSE_FUNC(DATATYPE_MAP_I2W, DATATYPE_ID, DATATYPE_WAYPOINT);
}


