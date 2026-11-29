#include "AgentHandle.h"

#include <list>
#include <sstream>
#include <iomanip>
#include <cmath>
#include "include/chaiscript/chaiscript.hpp"
#include "include/chaiscript/chaiscript_stdlib.hpp"

#include "ScriptHelper.h"

#include "Instagent.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstagentWaypointPack.h"
#include "InstagentPool.h"
#include "InstagentScript/InstagentAxnScript.h"
#include "InstagentScript/InstagentOODAScript.h"
#include "AosKernelCommon.h"
#include "DynamicsBase.h"
#include "GengineCommon.h"
#include "InstagentUtilities.h"
#include "GaeaComm.h"
#include "AgentContacts.h"

#include "RouteGraph.h"
#include "CommStackGlobals.h"
#include "CommClusterCommon.h"
#include "proto/protoc/CustomTransInfo.pb.h"

#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"

#include "PointOfInterest.h"
#include "InstagentVariablePoolwrtPOI.h"


#include "kernel/KernelEnginePool.h"
#include "ParamValuePack.h"
#include "ParameterDef.h"
#include "InstagentPool.h"
#include "../InstagentOodaChainLog.h"
#include "runningmodeconfig.h"
#include "../../runtime-control/RuntimeControl.h"

namespace {
bool lavic_is_usable_ooda_location(double lon, double lat, double hgt)
{
	return std::isfinite(lon)
		&& std::isfinite(lat)
		&& std::isfinite(hgt)
		&& lon >= -180.0 && lon <= 180.0
		&& lat >= -90.0 && lat <= 90.0
		&& !(std::fabs(lon) <= 1e-12 && std::fabs(lat) <= 1e-12);
}
}

namespace VariablesSpace {

	DATATYPE_LOCATION AgentHandle::position(const E_GET_MODE& getmode /*= E_MODE_CUR*/)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		DATATYPE_LOCATION ret;
		if (!m_pAgent || !m_prepared)
		{
			return ret;
		}
		switch (getmode)
		{
		case E_MODE_CUR:m_pAgent->position(ret.lon, ret.lat, ret.hgt, ret.ref); break;
		case E_MODE_PREV:m_pAgent->prev_position(ret.lon, ret.lat, ret.hgt, ret.ref); break;
		default:
			break;
		}
		return ret;
	}
	DATATYPE_ATTITUDE AgentHandle::attitude(const E_GET_MODE& getmode /*= E_MODE_CUR*/)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		DATATYPE_ATTITUDE ret;
		if (!m_pAgent || !m_prepared)
		{
			return ret;
		}
		switch (getmode)
		{
		case E_MODE_CUR:m_pAgent->attitude(ret.roll, ret.pitch, ret.azimuth); break;
		case E_MODE_PREV:m_pAgent->prev_attitude(ret.roll, ret.pitch, ret.azimuth); break;
		default:
			break;
		}
		return ret;
	}

	DATATYPE_NUMERICAL AgentHandle::speed(const E_GET_MODE& getmode/* = E_MODE_CUR*/)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		DATATYPE_NUMERICAL ret(0.0);
		if (!m_pAgent || !m_prepared || m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
			return ret;
		}
		switch (getmode)
		{
		case E_MODE_CUR: ret = m_pAgent->speed(); break;
		case E_MODE_PREV:ret = m_pAgent->speed_last_nonzero(); break;
		default:
			break;
		}
		return ret;
	}

	DATATYPE_BOOL AgentHandle::collision_warning_valid()
	{
		if (!m_pAgent || !m_prepared) {
			return false;
		}
		return m_pAgent->collision_warning_valid();
	}

	DATATYPE_NUMERICAL AgentHandle::collision_warning_distance()
	{
		if (!m_pAgent || !m_prepared) {
			return -1.0;
		}
		return m_pAgent->collision_warning_distance();
	}

	DATATYPE_NUMERICAL AgentHandle::collision_warning_azimuth()
	{
		if (!m_pAgent || !m_prepared) {
			return 0.0;
		}
		return m_pAgent->collision_warning_azimuth();
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	DATATYPE_ID AgentHandle::parent(const E_GET_MODE& getmode /*= E_MODE_CUR*/)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		DATATYPE_ID parentAgentid(0);
		if (!m_pAgent || !m_prepared)
		{
			return parentAgentid;
		}
		iagnt::Instagent* parent = nullptr;
		switch (getmode) {
		case E_MODE_CUR:
		{
			parent = m_pAgent->mounting_parent();
		}
		break;
		case E_MODE_PREV:
		{
			parent = m_pAgent->prev_valid_mounting_parent();
		}
		break;
		default:
			break;
		}

		if (parent != nullptr)
		{
			parentAgentid = parent->instagent_id();
		}
		return parentAgentid;
	}
	DATATYPE_IDS AgentHandle::children()
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		DATATYPE_IDS children;
		if (!m_pAgent || !m_prepared)
		{
			return children;
		}
		auto mountchildren = m_pAgent->get_mounting_childs();
		for (auto childitem : mountchildren)
		{
			children.push_back(childitem);
		}
		return children;
	}

	E_AGENT_LIFESPAN AgentHandle::lifespan_status()
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		E_AGENT_LIFESPAN ret = E_AGENT_LIFESPAN_UNKNOWN;
		if (!m_pAgent || !m_prepared)
		{
			return ret;
		}
		iagnt::Instagent::E_LIFESPAN_STATUS lifestatus = m_pAgent->get_lifespan_status();

		switch (lifestatus)
		{
		case iagnt::Instagent::E_LIFESPAN_STATUS_VALID:ret = E_AGENT_LIFESPAN_VALID;break;
		case iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP:ret = E_AGENT_LIFESPAN_INVALID_STOP_STEP; break;
		case iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES:ret = E_AGENT_LIFESPAN_INVALID_STOP_STEP_CLEAR_RES; break;
		case iagnt::Instagent::E_LIFESPAN_STATUS_INVALID:ret = E_AGENT_LIFESPAN_INVALID; break;
		case iagnt::Instagent::E_LIFESPAN_STATUS_CLEAR_RES:ret = E_AGENT_LIFESPAN_CLEAR_RES; break;
		default:
			break;
		}
		return ret;
	}

	bool AgentHandle::set_lifespan_status(E_AGENT_LIFESPAN e_lifespan)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		iagnt::Instagent::E_LIFESPAN_STATUS lifestatus = iagnt::Instagent::E_LIFESPAN_STATUS_INVALID;
		switch (e_lifespan)
		{
		case VariablesSpace::E_AGENT_LIFESPAN_UNKNOWN: return false; break;
		case VariablesSpace::E_AGENT_LIFESPAN_VALID:lifestatus = iagnt::Instagent::E_LIFESPAN_STATUS_VALID;break;
		case VariablesSpace::E_AGENT_LIFESPAN_INVALID_STOP_STEP:lifestatus = iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP;break;
		case VariablesSpace::E_AGENT_LIFESPAN_INVALID_STOP_STEP_CLEAR_RES:lifestatus = iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES;break;
		case VariablesSpace::E_AGENT_LIFESPAN_INVALID:lifestatus = iagnt::Instagent::E_LIFESPAN_STATUS_INVALID;break;
		case VariablesSpace::E_AGENT_LIFESPAN_CLEAR_RES:lifestatus = iagnt::Instagent::E_LIFESPAN_STATUS_CLEAR_RES;break;
		default: return false;break;
		}
		m_pAgent->set_lifespan_status(lifestatus);
		return true;
	}

	bool AgentHandle::destroy_by_physical_hit(const DATATYPE_ID& sourceAgentId)
	{
        if (runtimecontrol::protectedBattle()) return false;
		if (!m_pAgent || !m_prepared || sourceAgentId == 0)
		{
			return false;
		}
		m_pAgent->mark_destroyed_by_physical_hit(sourceAgentId);
		m_pAgent->set_lifespan_status(iagnt::Instagent::E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES);
		return true;
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	bool AgentHandle::attach(const DATATYPE_ID& otherAgentId, bool isAsParent)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto other_agent = iagnt::InstagentPool::instance()->instagnt_or_null(otherAgentId);		
		if (!other_agent)
		{
			return false;
		}
		if (isAsParent)
		{
			//当前作为父，其他agent挂载到本agent上
			iagnt::Instagent::attach(m_pAgent->instagent_id(), otherAgentId);
		}
		else
		{
			//当前作为子,本agent挂载到其他agent上
			iagnt::Instagent::attach(otherAgentId, m_pAgent->instagent_id());
		}
		return true;
	}

	bool AgentHandle::detach(const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_ID& otherAgentId /*= 0xFF*/, bool bAppendTargetToWaypoint /*= false*/)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		QString dynKeyword = QString::fromStdString(dyn_keyword);
		QString wpkKeyword = QString::fromStdString(wpk_keyword);
		auto wpk = m_pAgent->wpk_by_keyword_or_null(wpkKeyword);
		if (!wpk)
		{
			return false;
		}
		auto dyn = m_pAgent->dynamics_or_null(dynKeyword);
		if (!dyn)
		{
			return false;
		}
		iagnt::AgentIdType parent_agent_id = 0;
		iagnt::AgentIdType child_agent_id = 0;
		if (otherAgentId != 0xFF)
		{
			//当前作为父，从本agent脱离指定的agent
			auto other_agent = iagnt::InstagentPool::instance()->instagnt_or_null(otherAgentId);
			if (!other_agent)
			{
				return false;
			}

			parent_agent_id = m_pAgent->instagent_id();
			child_agent_id = other_agent->instagent_id();
		}
		else
		{
			//当前作为子，从其父agent脱离本agent
			auto parent_agent = m_pAgent->mounting_parent();
			if (!parent_agent)
			{
				return false;
			}

			parent_agent_id = parent_agent->instagent_id();
			child_agent_id = m_pAgent->instagent_id();
		}

		if (parent_agent_id == 0 || child_agent_id == 0)
		{
			return false;
		}
		iagnt::Instagent::detach(parent_agent_id, child_agent_id, dynKeyword, wpkKeyword, bAppendTargetToWaypoint);
		return true;
	}

	bool AgentHandle::move_children_attach_to_other(const DATATYPE_ID& otherAgentId)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto other_agent = iagnt::InstagentPool::instance()->instagnt_or_null(otherAgentId);

		if (nullptr == other_agent)
		{
			return false;
		}
		auto children = m_pAgent->get_mounting_childs();
		for (auto child_item : children)
		{
			//【后续的set_mounting_parent 函数调用中存在】移除旧的关系，建立新的关系
			iagnt::Instagent::attach(otherAgentId, child_item);
		}
		return true;
	}

	bool AgentHandle::detach_to_location(const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_LOCATION& location, const DATATYPE_ID& otherAgentId /*= 0xFF*/)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		QString dynKeyword = QString::fromStdString(dyn_keyword);
		QString wpkKeyword = QString::fromStdString(wpk_keyword);
		#if 0
		auto wpk = m_pAgent->wpk_by_keyword_or_null(wpkKeyword);
		if (!wpk)
		{
			return false;
		}
		#endif
		auto dyn = m_pAgent->dynamics_or_null(dynKeyword);
		if (!dyn)
		{
			return false;
		}
		iagnt::AgentIdType parent_agent_id = 0;
		iagnt::AgentIdType child_agent_id = 0;
		if (otherAgentId != 0xFF)
		{
			//当前作为父，从本agent脱离指定的agent
			auto other_agent = iagnt::InstagentPool::instance()->instagnt_or_null(otherAgentId);
			if (!other_agent)
			{
				return false;
			}

			parent_agent_id = m_pAgent->instagent_id();
			child_agent_id = other_agent->instagent_id();
		}
		else
		{
			//当前作为子，从其父agent脱离本agent
			auto parent_agent = m_pAgent->mounting_parent();
			if (!parent_agent)
			{
				return false;
			}

			parent_agent_id = parent_agent->instagent_id();
			child_agent_id = m_pAgent->instagent_id();
		}

		if (parent_agent_id == 0 || child_agent_id == 0)
		{
			return false;
		}

		iagnt::LOCATION_TYPE_REF_EX plocation;
		plocation.location_ref.lon = location.lon;
		plocation.location_ref.lat = location.lat;
		plocation.location_ref.hgt = location.hgt;
		plocation.location_ref.ref = location.ref;
		plocation.location_ref.sim_timestamp = location.sim_timestamp;
		iagnt::Instagent::detach_to_location(parent_agent_id, child_agent_id, dynKeyword, wpkKeyword,&plocation.location);
		return true;

	}

	bool AgentHandle::dyn_shift(const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const E_DYN_SHIFT_OPTION& dyn_shift_option /*= E_DYN_SHIFT_OPTION_WPK_DIRECT*/)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		auto cur_dyn = m_pAgent->current_dynamics_or_null();
		if (!cur_dyn) 
		{
			return false;
		}

		QString tgtdynname = QString::fromStdString(dyn_keyword);
		QString wpkeyword = QString::fromStdString(wpk_keyword);

		cur_dyn->load_handover_position_and_attitude();
		auto hpos = cur_dyn->handover_position();
		auto hatt = cur_dyn->handover_attitude();

		auto make_shift = [&](const QJsonObject& wpkjo) 
		{
			m_pAgent->shift_dynamics(tgtdynname);

			auto shift_dyn = m_pAgent->current_dynamics_or_null();
			if (shift_dyn) 
			{
				shift_dyn->set_handover_position(hpos);
				shift_dyn->set_handover_attitude(hatt);
				shift_dyn->update_runtime_major_waypoints(wpkjo);
				QStringList errors;
				shift_dyn->prepare(errors);
				if (!errors.isEmpty()) 
				{
					// bad dynamics prepare
					return false;
				}
			}
			else {
				// bad dynamics shift
				return false;
			}
			return true;
		};

		auto make_prepare_shift = [&](const QJsonObject& wpkjo) {

			// shift dynamics
			m_pAgent->shift_dynamics(tgtdynname);

			auto shift_dyn = m_pAgent->current_dynamics_or_null();
			if (shift_dyn) {
				shift_dyn->set_handover_position(hpos);
				shift_dyn->set_handover_attitude(hatt);
				shift_dyn->prepare_and_shift_mode(shift_dyn->get_mode_default() + 1, wpkjo);
				QStringList errors;
				shift_dyn->prepare(errors);
				if (!errors.isEmpty()) {
					// bad dynamics prepare
					return false;
				}
			}
			else {
				// bad dynamics shift
				return false;
			}
			return true;
		};

		switch (dyn_shift_option)
		{
		case E_DYN_SHIFT_OPTION_WPK_DIRECT: 
		{
			// shift wpk directly
			auto wpk = m_pAgent->wpk_by_keyword_or_null(wpkeyword);
			if (wpk) 
			{
				QJsonObject wpkjo;
				wpk->to_json(wpkjo);
				return make_shift(wpkjo);
			}
		}
		break;
		case E_DYN_SHIFT_OPTION_WPK_WITH_PREPARE_MODE: 
		{
			// shift wpk with prepare_mode
			auto wpk = m_pAgent->wpk_by_keyword_or_null(wpkeyword);
			if (wpk) {
				QJsonObject wpkjo;
				wpk->to_json(wpkjo);
				return make_prepare_shift(wpkjo);
			}
		}
		break;
		case E_DYN_SHIFT_OPTION_TAGENT_WPS:
		{
			// shift with tangent wps
			auto wpsjo = cur_dyn->build_runtime_last_tangent_waypoints();
			//        std::cout<< aos::AosKernelCommon::json_object_to_string(wpsjo).toStdString()<<"\n";
			return make_shift(wpsjo);
		}
		break;
		case E_DYN_SHIFT_OPTION_TARGET_WPS:
		{
			// shift with target wps
			auto varlocation = m_AgentSpaceManager.getVariable(wpk_keyword);
			if (varlocation.has_value())
			{
				auto location = varlocation.value().get().get_variable<DATATYPE_LOCATION>();
				if (location.has_value())
				{
					auto wpsjo = cur_dyn->build_runtime_last_targeting_waypoints(location.value().get().lon, location.value().get().lat, location.value().get().hgt, location.value().get().ref);
					return make_shift(wpsjo);
				}
			}
		}
		break;
		case E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_PREPARE_MODE: 
		{
			// shift with target wps
			auto varlocation = m_AgentSpaceManager.getVariable(wpk_keyword);
			if (varlocation.has_value())
			{
				auto location = varlocation.value().get().get_variable<DATATYPE_LOCATION>();
				if (location.has_value())
				{
					auto wpsjo = cur_dyn->build_runtime_last_targeting_waypoints(location.value().get().lon, location.value().get().lat, location.value().get().hgt, location.value().get().ref);
					return make_prepare_shift(wpsjo);
				}
			}
		}
		break;
		case E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS:
		{
			// shift with target wps
			iagnt::InstagentWaypointPack* wpk = new iagnt::InstagentWaypointPack(m_pAgent, nullptr);
			QList<iagnt::InstagentWaypointEx*> newWps;
			auto wp = new iagnt::InstagentWaypointEx(nullptr);
			wp->lon_ = hpos.handover_lon_;
			wp->lat_ = hpos.handover_lat_;
			wp->hgt_ = hpos.handover_hgt_;
			wp->ref_ = hpos.handover_ref_;
			wp->virt_t_ = 0;

			wp->speed_ = m_pAgent->speed();
			wp->roll_ = hatt.handover_roll_;
			wp->pitch_ = hatt.handover_pitch_;
			wp->yaw_ = hatt.handover_azimuth_;
			wp->yawex_ = hatt.handover_azimuth_;

			newWps.push_back(wp);
			wpk->appendWps(newWps);

			if (!wpkeyword.isEmpty())
			{
				auto varlocation = m_AgentSpaceManager.getVariable(wpk_keyword);
				if (varlocation.has_value())
				{
					auto location = varlocation.value().get().get_variable<DATATYPE_LOCATION>();
					if (location.has_value())
					{
						QList<iagnt::InstagentWaypointEx*> newWps2;
						auto wp2 = new iagnt::InstagentWaypointEx(nullptr);
						wp2->lon_ = location.value().get().lon;
						wp2->lat_ = location.value().get().lat;
						wp2->hgt_ = location.value().get().hgt;
						wp2->ref_ = location.value().get().ref;

						QList<iagnt::InstagentWaypointEx*>  wpslist = wpk->wps();
						wp2->virt_t_ = wpslist.last()->virt_t_ + 10;
						wp2->speed_ = wpslist.last()->speed_;
						wp2->roll_ = wpslist.last()->roll_;
						wp2->pitch_ = wpslist.last()->pitch_;
						wp2->yaw_ = wpslist.last()->yaw_;
						wp2->yawex_ = wpslist.last()->yawex_;

						newWps2.push_back(wp2);
						wpk->appendWps(newWps2);
					}
				}
			}

			//////////////////////////////////////////////////////////
			wpk->setWpsFrame(iagnt::POSITION_FRAME_ABS_LLA);
			wpk->setWpsKeyword("tmpwps");
			QJsonObject wpsjo;
			wpk->to_json(wpsjo);

			wpk->deleteLater();
			return make_shift(wpsjo);
		}
		break;

		case E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE: 
		{
			// shift with target wps
			iagnt::InstagentWaypointPack* wpk = new iagnt::InstagentWaypointPack(m_pAgent, nullptr);
			QList<iagnt::InstagentWaypointEx*> newWps;
			auto wp = new iagnt::InstagentWaypointEx(nullptr);
			wp->lon_ = hpos.handover_lon_;
			wp->lat_ = hpos.handover_lat_;
			wp->hgt_ = hpos.handover_hgt_;
			wp->ref_ = hpos.handover_ref_;
			wp->virt_t_ = 0;

			wp->speed_ = m_pAgent->speed();
			wp->roll_ = hatt.handover_roll_;
			wp->pitch_ = hatt.handover_pitch_;
			wp->yaw_ = hatt.handover_azimuth_;
			wp->yawex_ = hatt.handover_azimuth_;

			newWps.push_back(wp);
			wpk->appendWps(newWps);

			if (!wpkeyword.isEmpty())
			{
				auto varlocation = m_AgentSpaceManager.getVariable(wpk_keyword);
				if (varlocation.has_value())
				{
					auto location = varlocation.value().get().get_variable<DATATYPE_LOCATION>();
					if (location.has_value())
					{
						QList<iagnt::InstagentWaypointEx*> newWps2;
						auto wp2 = new iagnt::InstagentWaypointEx(nullptr);
						wp2->lon_ = location.value().get().lon;
						wp2->lat_ = location.value().get().lat;
						wp2->hgt_ = location.value().get().hgt;
						wp2->ref_ = location.value().get().ref;

						QList<iagnt::InstagentWaypointEx*>  wpslist = wpk->wps();
						wp2->virt_t_ = wpslist.last()->virt_t_ + 10;
						wp2->speed_ = wpslist.last()->speed_;
						wp2->roll_ = wpslist.last()->roll_;
						wp2->pitch_ = wpslist.last()->pitch_;
						wp2->yaw_ = wpslist.last()->yaw_;
						wp2->yawex_ = wpslist.last()->yawex_;

						newWps2.push_back(wp2);
						wpk->appendWps(newWps2);
					}
				}
			}

			//////////////////////////////////////////////////////////
			//////////////////////////////////////////////////////////
			wpk->setWpsFrame(iagnt::POSITION_FRAME_ABS_LLA);
			wpk->setWpsKeyword("tmpwps");
			QJsonObject wpsjo;
			wpk->to_json(wpsjo);

			wpk->deleteLater();
			return make_prepare_shift(wpsjo);
			break;
		}
		default:break;
		}
		return false;
	}

	bool AgentHandle::shift_mode(const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_NUMERICALS& params /*= DATATYPE_NUMERICALS()*/, bool immediately)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		QString tgtdynname = QString::fromStdString(dyn_keyword);

		auto tft_dyn = m_pAgent->dynamics_or_null(tgtdynname);
		if (nullptr == tft_dyn)
		{
			// bad dynamics shift
			return false;
		}

		QJsonArray paramsjsa;
		// params.resize(param_values.size());
		auto itor = params.begin();
		while (itor != params.end())
		{
			paramsjsa.append(*itor);
			itor++;
		}

		QJsonObject paramobj;
		paramobj.insert("params", paramsjsa);
		paramobj.insert("immediately", immediately);
#if 0
		if (params.empty())
		{
			return tft_dyn->shift_mode(dyn_mode);
		}
		else
#endif
		{
			return tft_dyn->prepare_and_shift_mode(dyn_mode, paramobj);
		}
		return false;
	}

	bool AgentHandle::shift_mode(const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_STRING& params)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		QString tgtdynname = QString::fromStdString(dyn_keyword);

		auto tft_dyn = m_pAgent->dynamics_or_null(tgtdynname);
		if (nullptr == tft_dyn)
		{
			// bad dynamics shift
			return false;
		}
		if (!params.empty())
		{
			QJsonObject paramobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(params));
			return tft_dyn->prepare_and_shift_mode(dyn_mode, paramobj);
		}
		return false;
	}

	DATATYPE_INTEGER AgentHandle::dyn_mode(const DATATYPE_STRING& dyn_keyword)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return -1;
		}
		if (dyn_keyword.empty())
		{
			auto cur_dyn = m_pAgent->current_dynamics_or_null();
			if (nullptr != cur_dyn)
			{
				return cur_dyn->get_current_mode();
			}
		}
		else
		{
			auto tgtdynname = QString::fromStdString(dyn_keyword);
			auto tft_dyn = m_pAgent->dynamics_or_null(tgtdynname);
			if (nullptr != tft_dyn)
			{
				// bad dynamics shift
				return tft_dyn->get_current_mode();
			}
		}
		return -1;
	}

	bool AgentHandle::trigger_action(const DATATYPE_STRING& action_keyword, const DATATYPE_ID& delay_time_out_ms/*= 0*/)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << "[" << action_keyword << ":" << delay_time_out_ms << "] "<< std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		if (delay_time_out_ms == 0)
		{
			m_pAgent->set_delay_trigger_action(QString::fromStdString(action_keyword), 5);
		}
		else
		{
			m_pAgent->set_delay_trigger_action(QString::fromStdString(action_keyword), delay_time_out_ms);
		}
		return true;
	}

	bool AgentHandle::trigger_speed(const DATATYPE_NUMERICAL& speed, const DATATYPE_ID& delay_time_out_ms /*= 0*/)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		if (delay_time_out_ms == 0)
		{
			m_pAgent->set_speed(speed);
		}
		else
		{
			m_pAgent->set_delay_trigger_speed(speed, delay_time_out_ms);
		}
		return true;
	}

	bool AgentHandle::trigger_speed(const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_NUMERICAL& speed, const E_EVENT_MODE& eventmode, const DATATYPE_ID& delay_time_out_ms /*= 0*/)
	{
        if (runtimecontrol::protectedBattle()) return false;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		if (!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
		{
			if (delay_time_out_ms >= 0.0)
			{
				m_pAgent->set_delay_trigger_speed(speed, delay_time_out_ms);
			}
			else
			{
				m_pAgent->set_speed(speed);
			}
		}
		else 
		{
			switch (eventmode)
			{
			case E_EVENT_MODE_ADD:
			{
				if (!m_pAgent->is_effect_contains(agentid, sensingmediaid))
				{
					m_pAgent->add_effects(agentid, sensingmediaid);
					//            m_pAgent->set_delay_trigger_speed(speed,delay_time_out_ms);
					m_pAgent->set_speed(speed);
				}
			}
			break;
			case E_EVENT_MODE_REMOVE:
			{
				m_pAgent->remove_effects(agentid, sensingmediaid);
				if (m_pAgent->is_effects_empty())
				{
					//            m_pAgent->set_speed(speed);
					//            m_pAgent->set_delay_trigger_speed(speed,delay_time_out_ms);
					m_pAgent->resume();
				}
			}break;
			case E_EVENT_MODE_UPDATE:
			{
				if (!m_pAgent->is_effects_empty())
				{
					//            m_pAgent->set_delay_trigger_speed(speed,delay_time_out_ms);
					m_pAgent->set_speed(speed);
				}
			}break;
			}
		}
		return true;
	}

	bool AgentHandle::navigating(const DATATYPE_LOCATION& location)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		return m_pAgent->navigate(location.lon,
			location.lat,
			location.hgt,
			location.ref,
			location.sim_timestamp);
	}

	bool AgentHandle::is_navigating()
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		auto dynamics = m_pAgent->current_dynamics_or_null();
		if (dynamics)
		{
			return dynamics->is_navigating();
		}
		return false;
	}

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	DATATYPE_ID AgentHandle::smd_create_by(const DATATYPE_STRING& _fldkey, const DATATYPE_ID& _modsig, const E_FMD_WKMD& _newworkingmode)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return 0;
		}
		auto fldkey = QString::fromStdString(_fldkey);
		auto modsigll = _modsig;
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(_newworkingmode);
		auto newwkmd = wkmd;

		auto smd = m_pAgent->sensingmedia_or_null(modsigll);

		auto update_smd_workingmode = [&](ifldmd::InstSensingMedia* smdnew)
		{
			if (smdnew && smdnew->workingmode() != newwkmd)
			{
				smdnew->set_valid(true);
				smdnew->set_workingmode(newwkmd);
				smdnew->workingmode_update_immediately();
			}
		};
		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}
		//检查指定工作模式的smd是否存在
		if (smd && (bfiled_key ? (smd->fieldmedia()->key() == fldkey): (smd->fieldmedia()->keyword() == fldkey)))
		{   //存在
			//无效
			if (!smd->is_valid())
			{
				//如果是休眠状态，则启动复用
				if (smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
				{
					smd->reuse(wkmd, newwkmd, "");
					modsigll = smd->modulation_sig();
				}
				else
				{
					//更新新的工作模式
					update_smd_workingmode(smd);
					modsigll = smd->modulation_sig();
				}
			}
			else
			{
				//有效
				//更新新的工作模式
				update_smd_workingmode(smd);
				modsigll = smd->modulation_sig();
			}
		}
		else
		{
			ifldmd::InstFieldMedia* fldmd = bfiled_key ? m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey) : m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
			if (!fldmd)
			{
				return 0;
			}

			bool ok = false;
			ifldmd::SensingMediaIdType smdid_alloc = (m_pAgent->sensingmedia_or_null(modsigll) != nullptr) ? gng::GengineCommon::generate_random_positive_uint64() : modsigll;
			auto smdid = fldmd->create_sensingmedia(wkmd,
				"",
				modsigll,
				0,
				ok);

			if (!ok)
			{
				return 0;
			}


			//更新新的工作模式
			auto smdnew = m_pAgent->sensingmedia_or_null(smdid);
			if (smdnew)
			{
				if (smdid_alloc != modsigll)
				{
					smdnew->append_modsig_association(0, modsigll);
					modsigll = smdid_alloc;
				}
				update_smd_workingmode(smdnew);
			}
			else
			{
				return 0;
			}
		}
		return modsigll;
	}

	DATATYPE_ID AgentHandle::smd_create_by_tmpl(const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& newworkingmode_)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return 0;
		}
		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode_);
		auto newwkmd = wkmd;

		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd) 
		{
			return 0;
		}

		auto modsigll = gng::GengineCommon::generate_random_positive_uint64();
		auto update_smd_workingmode = [&](ifldmd::InstSensingMedia* smdnew)
		{
			if (smdnew && smdnew->workingmode() != newwkmd)
			{
				smdnew->set_valid(true);
				smdnew->set_workingmode(newwkmd);
				smdnew->workingmode_update_immediately();
			}
		};
		auto smd = fldmd->sensingmedia_or_null_by_workingmode(tmplmodsigstr, wkmd);
		//检查指定工作模式的smd是否存在
		if (smd && smd->tmpl_modulation_sig() == tmplmodsig)
		{   //存在
			//无效
			if (!smd->is_valid())
			{
				//如果是休眠状态，则启动复用
				if (smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
				{
					smd->reuse(wkmd, newwkmd, "");
					modsigll = smd->modulation_sig();
				}
				else
				{
					//更新新的工作模式
					update_smd_workingmode(smd);
					modsigll = smd->modulation_sig();
				}
			}
			else
			{
				//有效
				//更新新的工作模式
				update_smd_workingmode(smd);
				modsigll = smd->modulation_sig();
			}
		}
		else
		{
			//不存在
			//新创建
			bool ok = false;
			ifldmd::SensingMediaIdType smdid_alloc = (m_pAgent->sensingmedia_or_null(modsigll) != nullptr) ? gng::GengineCommon::generate_random_positive_uint64() : modsigll;
			ifldmd::SensingMediaIdType smdid = fldmd->create_sensingmedia(wkmd,
				"",
				smdid_alloc,
				0,
				ok);

			if (!ok) 
			{
				return 0;
			}

			//更新新的工作模式
			auto smdnew = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldmd->key(), tmplmodsigstr, smdid);
			if (smdnew)
			{
				if (smdid_alloc != modsigll)
				{
					smdnew->append_modsig_association(0, modsigll);
					modsigll = smdid_alloc;
				}
				update_smd_workingmode(smdnew);
			}
			else
			{
				return 0;
			}
		}
		return modsigll;
	}

	DATATYPE_ID AgentHandle::smd_create_by_tmpl_set_mode(const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& oldworkingmode_, const E_FMD_WKMD& newworkingmode_)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return 0xFF;
		}
		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(oldworkingmode_);
		auto newwkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode_);

		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd) 
		{
			return 0xFF;
		}

		auto modsigll = gng::GengineCommon::generate_random_positive_uint64();
		auto update_smd_workingmode = [&](ifldmd::InstSensingMedia* smdnew)
		{
			if (smdnew && smdnew->workingmode() != newwkmd)
			{
				smdnew->set_valid(true);
				smdnew->set_workingmode(newwkmd);
				smdnew->workingmode_update_immediately();
			}
		};
		auto smd = fldmd->sensingmedia_or_null_by_workingmode(tmplmodsigstr, wkmd);
		//检查指定工作模式的smd是否存在
		if (smd)
		{   //存在
			//无效
			if (!smd->is_valid())
			{
				//如果是休眠状态，则启动复用
				if (smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
				{
					smd->reuse(wkmd, newwkmd, "");
					modsigll = smd->modulation_sig();
				}
				else
				{
					//更新新的工作模式
					update_smd_workingmode(smd);
					modsigll = smd->modulation_sig();
				}
			}
			else
			{
				//有效
				//更新新的工作模式
				update_smd_workingmode(smd);
				modsigll = smd->modulation_sig();
			}
		}
		else
		{
			//不存在
			//新创建
			bool ok = false;
			ifldmd::SensingMediaIdType smdid_alloc = (m_pAgent->sensingmedia_or_null(modsigll) != nullptr) ? gng::GengineCommon::generate_random_positive_uint64() : modsigll;
			ifldmd::SensingMediaIdType smdid = fldmd->create_sensingmedia(wkmd,
				"",
				smdid_alloc,
				0,
				ok);

			if (!ok) {
				return 0xFF;
			}

			//更新新的工作模式
			auto smdnew = m_pAgent->sensingmedia_or_null(smdid);
			if (smdnew)
			{
				if (smdid_alloc != modsigll)
				{
					smdnew->append_modsig_association(0, modsigll);
					modsigll = smdid_alloc;
				}
				update_smd_workingmode(smdnew);
			}
			else
			{
				return 0xFF;
			}
		}
		return modsigll;
	}

	DATATYPE_ID AgentHandle::smd_create_by_tmpl_set_mode_ex(const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& oldworkingmode_, const E_FMD_WKMD& newworkingmode_)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return 0xFF;
		}
		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(oldworkingmode_);
		auto newwkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode_);

		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd)
		{
			return 0xFF;
		}

		auto modsigll = gng::GengineCommon::generate_random_positive_uint64();
		auto update_smd_workingmode = [&](ifldmd::InstSensingMedia* smdnew)
		{
			if (smdnew && smdnew->workingmode() != newwkmd)
			{
				smdnew->set_valid(true);
				smdnew->set_workingmode(newwkmd);
				smdnew->workingmode_update_immediately();
			}
		};
		auto smd = fldmd->sensingmedia_or_null_by_workingmode(tmplmodsigstr, wkmd);
		//检查指定工作模式的smd是否存在
		if (smd)
		{   //存在
			//无效
			if (!smd->is_valid())
			{
				//如果是休眠状态，则启动复用
				if (smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
				{
					smd->reuse(newwkmd, newwkmd, "");
					modsigll = smd->modulation_sig();
				}
				else
				{
					//更新新的工作模式
					update_smd_workingmode(smd);
					modsigll = smd->modulation_sig();
				}
			}
			else
			{
				//有效
				//更新新的工作模式
				update_smd_workingmode(smd);
				modsigll = smd->modulation_sig();
			}
		}
		else
		{
			//不存在
			//新创建
			bool ok = false;
			ifldmd::SensingMediaIdType smdid_alloc = (m_pAgent->sensingmedia_or_null(modsigll) != nullptr) ? gng::GengineCommon::generate_random_positive_uint64() : modsigll;
			ifldmd::SensingMediaIdType smdid = fldmd->create_sensingmedia(wkmd,
				"",
				smdid_alloc,
				0,
				ok);

			if (!ok) 
			{
				return 0xFF;
			}

			//更新新的工作模式
			auto smdnew = m_pAgent->sensingmedia_or_null(smdid);
			if (smdnew)
			{
				if (smdid_alloc != modsigll)
				{
					smdnew->append_modsig_association(0, modsigll);
					modsigll = smdid_alloc;
				}
				update_smd_workingmode(smdnew);
			}
			else
			{
				return 0xFF;
			}
		}
		return modsigll;
	}

	bool AgentHandle::is_contain_smd_create_by_tmpl(const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& newworkingmode_)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode_);

		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd)
		{
			return false;
		}

		auto smd = fldmd->sensingmedia_or_null_by_workingmode(tmplmodsigstr, wkmd);
		//    if(smd && smd->workingmode() == ifldmd::FMD_WKMD___SEARCH___)
		//    {
		//        return 1.0;
		//    }
		//    if (dbgcode == 2) {
		//        std::cout << "scriptfunx_is_contain_smd_create_by_tmpl" <<" fldmd id "<< fldidx<<" fldkwd "<<fldkwd.toStdString()<<" no cotain "<<tmplmodsig.toStdString()<<" wkmd  "<< wkmd<<"\n";
		//    }

			//检查指定工作模式的smd是否存在
		if (smd && smd->is_valid() && smd->workingmode() == wkmd)
		{
			//存在 有效 工作模式一致
			return true;
		}
		return false;
	}

	bool AgentHandle::smd_operate_position(const DATATYPE_ID& modsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis_, const E_FMD_WKMD& newworkingmode)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared || m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
		{
			return false;
		}
		if (!lavic_is_usable_ooda_location(location.lon, location.lat, location.hgt))
		{
			iagnt::debug::append_lavic_ooda_chain_log(
				QStringLiteral("agenthandle_smd_orient_skip"),
				QStringLiteral("agent=%1 reason=invalid_target_location lon=%2 lat=%3 hgt=%4 modsig=%5")
					.arg(m_pAgent->instagent_id())
					.arg(location.lon, 0, 'g', 16)
					.arg(location.lat, 0, 'g', 16)
					.arg(location.hgt, 0, 'g', 16)
					.arg(modsig));
			return false;
		}

		auto& tgtlon = location.lon;
		auto& tgtlat = location.lat;
		auto& tgthgt = location.hgt;
		auto& tgtref = location.ref;
		auto distance = dis_;
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode);

		auto smd = m_pAgent->sensingmedia_or_null(modsig);
		if (nullptr == smd)
		{
			return false;
		}
		if (smd->workingmode() != wkmd)
		{
			return false;
		}
		double agtlon = 0.0;
		double agtlat = 0.0;
		double agthgt = 0.0;
		int agtref = 0;

		//double offsetx = 0.0;
		//double offsety = 0.0;
		//double offsetz = 0.0;

		//double offsetrll = 0.0;
		//double offsetpch = 0.0;
		//double offsetyaw = 0.0;

		m_pAgent->position(agtlon, agtlat, agthgt, agtref);
		smd->set_workingmode(wkmd);
		double pitch = smd->settings()->pch();
		double azimuth = smd->settings()->azm();
		double dis = smd->settings()->radius();
		pitch = iagnt::InstagentUtilities::lonlat_pitch(agtlon, agtlat, agthgt, tgtlon, tgtlat, tgthgt);
		azimuth = iagnt::InstagentUtilities::lonlat_azimuth(agtlon, agtlat, tgtlon, tgtlat);
		if (distance > 0.0)
		{
			dis = distance;
		}
		smd->set_custom_radius(dis + 500);
		smd->set_orientation_target(tgtlon, tgtlat, tgthgt);

		//if (m_pAgent->mounting_parent() != nullptr)
		//{
		//	if (m_pAgent->mounting_parent()->lifespan_status() != iagnt::AgentLifeSpanInValid)
		//	{
		//		m_pAgent->getOffsetRuntime(offsetx, offsety, offsetz, offsetrll, offsetpch, offsetyaw);
		//	}
		//}
		smd->sense(agtlon, agtlat, agthgt, agtref, pitch, azimuth);
		smd->sense_update_immediately();
		return true;
	}

	bool AgentHandle::smd_set_radius(const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_NUMERICAL& radius)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared || m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
		{
			return false;
		}

		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		//auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode);
		//auto newwkmd = wkmd;
		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd)
		{
			return false;
		}
		auto smd_operate_position = [&](ifldmd::InstSensingMedia* smd, const DATATYPE_NUMERICAL& radius)
		{
			if (smd == nullptr)
			{
				return;
			}

			double agtlon = 0.0;
			double agtlat = 0.0;
			double agthgt = 0.0;
			int agtref = 0;

			//double offsetx = 0.0;
			//double offsety = 0.0;
			//double offsetz = 0.0;

			//double offsetrll = 0.0;
			//double offsetpch = 0.0;
			//double offsetyaw = 0.0;

			m_pAgent->position(agtlon, agtlat, agthgt, agtref);
			//smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
			double pitch = smd->settings()->pch();
			double azimuth = smd->settings()->azm();
			
			smd->set_custom_radius(radius);

			smd->sense(agtlon, agtlat, agthgt, agtref, pitch, azimuth);

			smd->sense_update_immediately();
		};


		//if (modsig == 0)
		{
			ifldmd::InstSensingMediaTmpl* targetsensingmediaTmpl = fldmd->sensingmediaTmpl_or_null(tmplmodsigstr);
			if (nullptr == targetsensingmediaTmpl)
			{
				return false;
			}

			QList<ifldmd::SensingMediaIdType> smd_modsiglist = targetsensingmediaTmpl->sensing_media_modsigs_ordered();

			if (smd_modsiglist.empty())
			{
				return false;
			}
			else
			{
				auto some_true = false;
				for (int i = 0; i < smd_modsiglist.size(); i++)
				{
					auto smd = targetsensingmediaTmpl->sensing_media_or_null(smd_modsiglist.at(i));
					if (smd)
					{
						//smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
						smd_operate_position(smd, radius);
						some_true = true;
					}
				}
				return some_true;
			}
		}
		//else
		//{
		//	auto smdid = modsig;
		//	auto smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldmd->key(), tmplmodsigstr, modsig);
		//	if (nullptr == smd)
		//	{
		//		smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldmd->key(), tmplmodsigstr, otherAgentId, modsig);
		//	}
		//	if (nullptr == smd)
		//	{
		//		return false;
		//	}
		//	smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
		//	smd_operate_position(smd);
		//	return true;
		//}
		return false;
	}

	bool AgentHandle::smd_ctrl(const DATATYPE_ID& modsig, E_SMD_CTRL_OPTION option)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto smd = m_pAgent->sensingmedia_or_null(modsig);
		if (!smd)
		{
			return false;
		}
		switch (option)
		{
		case VariablesSpace::E_SMD_CTRL_OPTION_UNKNOWN:return false;break;
		case VariablesSpace::E_SMD_CTRL_OPTION_RECYCLE:smd->recycle();break;
		case VariablesSpace::E_SMD_CTRL_OPTION_PAUSE:smd->smd_ctrl(false);break;
		case VariablesSpace::E_SMD_CTRL_OPTION_RESUME:smd->smd_ctrl(true);break;
		case VariablesSpace::E_SMD_CTRL_OPTION_OPEN:return false;break;
		case VariablesSpace::E_SMD_CTRL_OPTION_CLOSE:return false;break;
		default:return false;break;
		}
		return true;
	}

	bool AgentHandle::is_smd_exist(const DATATYPE_ID& modsig)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		return m_pAgent->sensingmedia_or_null(modsig) != nullptr ? true : false;
	}

	bool AgentHandle::smd_operate_orient(const DATATYPE_ID& modsig, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared || m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
		{
			return false;
		}
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode);
		//to do  get smd by tmplkey
		auto smd = m_pAgent->sensingmedia_or_null(modsig);
		if (!smd)
		{
			return false;
		}
		double agtlon = 0.0;
		double agtlat = 0.0;
		double agthgt = 0.0;
		int agtref = 0;
		m_pAgent->position(agtlon, agtlat, agthgt, agtref);
		smd->set_workingmode(wkmd);
		smd->set_orientation_override(attitude.pitch, attitude.azimuth);
		smd->sense(agtlon, agtlat, agthgt, agtref, attitude.pitch, attitude.azimuth);

		return true;
	}

	bool AgentHandle::smd_field_tmpl_operate_orient(const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode)
	{
		if (!m_pAgent || !m_prepared || m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
		{
			return false;
		}

		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsigstr = QString::number(tmplmodsig_);
		ifldmd::InstFieldMedia* fldmd = fldkey.startsWith("field_")
			? m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey)
			: m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		if (!fldmd)
		{
			return false;
		}

		bool oriented = false;
		auto smdlist = m_pAgent->sensingmedia_indexes();
		for (auto it = smdlist.begin(); it != smdlist.end(); ++it)
		{
			auto smd = m_pAgent->sensingmedia_or_null(it->first);
			if (smd && smd->fieldmedia() == fldmd && smd->smdtmpl()->smdtmpl_key() == tmplmodsigstr)
			{
				const auto oldworkingmode = smd->workingmode();
				smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode));
				smd->set_orientation_override(attitude.pitch, attitude.azimuth);
				if (oldworkingmode != smd->workingmode())
				{
					// Register or unregister the media once when a script wakes or sleeps it.
					// Orientation-only updates keep using the normal passive refresh path.
					smd->workingmode_update_immediately();
				}
				oriented = true;
			}
		}
		return oriented;
	}

	bool AgentHandle::smd_update_workingmode(const DATATYPE_ID& modsig, const E_FMD_WKMD& newworkingmode)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared || m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
		{
			return false;
		}

		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode);
		auto smd = m_pAgent->sensingmedia_or_null(modsig);
		if (!smd) 
		{
			return false;
		}
		auto oldworkingmode = smd->workingmode();
		if (oldworkingmode != wkmd)
		{
			smd->set_workingmode(wkmd);
			smd->workingmode_update_immediately();
		}
		return true;		
	}

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////    
	DATATYPE_ID AgentHandle::smd_field_tmpl_create(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ID& modsig_, const E_FMD_WKMD& newworkingmode_)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return 0;
		}
		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		auto modsigll = modsig_;
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode_);
		auto newwkmd = wkmd;

		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd)
		{
			return 0;
		}

		auto smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldmd->key(), tmplmodsigstr, modsigll);
		if (nullptr == smd)
		{
			smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldmd->key(), tmplmodsigstr, otherAgentId, modsigll);
		}

		auto update_smd_workingmode = [&](ifldmd::InstSensingMedia* smdnew)
		{
			if (smdnew && smdnew->workingmode() != newwkmd)
			{
				smdnew->set_valid(true);
				smdnew->set_workingmode(newwkmd);
				smdnew->workingmode_update_immediately();
			}
		};
		//检查指定工作模式的smd是否存在
		if (smd && smd->fieldmedia()->key() == fldmd->key() && smd->tmpl_modulation_sig() == tmplmodsig)
		{   //存在
			//无效
			if (!smd->is_valid())
			{
				//如果是休眠状态，则启动复用
				if (smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
				{
					smd->reuse(wkmd, newwkmd, "");
					modsigll = smd->modulation_sig();
				}
				else
				{
					//更新新的工作模式
					update_smd_workingmode(smd);
					modsigll = smd->modulation_sig();
				}
			}
			else
			{
				//有效
				//更新新的工作模式
				update_smd_workingmode(smd);
				modsigll = smd->modulation_sig();
			}
		}
		else
		{
			if (!fldmd)
			{
				return 0;
			}

			bool ok = false;
			ifldmd::SensingMediaIdType smdid_alloc = (m_pAgent->sensingmedia_or_null(modsigll) != nullptr) ? gng::GengineCommon::generate_random_positive_uint64() : modsigll;
			auto smdid = fldmd->create_sensingmedia(wkmd,
				"",
				smdid_alloc,
				0,
				ok);



			if (!ok)
			{
				return 0;
			}
			//更新新的工作模式
			auto smdnew = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldmd->key(), tmplmodsigstr, smdid);
			if (smdnew)
			{
				if (smdid_alloc != modsigll)
				{
					smdnew->append_modsig_association(otherAgentId, modsigll);
					modsigll = smdid_alloc;
				}
				update_smd_workingmode(smdnew);
			}
			else
			{
				return 0;
			}
		}
		return modsigll;
	}

	bool AgentHandle::smd_field_tmpl_operate_position(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis_, const E_FMD_WKMD& newworkingmode, const DATATYPE_ID& modsig /*= 0*/)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared || m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
		{
			return false;
		}
		const bool clear_orientation = (otherAgentId == 0);
		if (!clear_orientation && !lavic_is_usable_ooda_location(location.lon, location.lat, location.hgt))
		{
			iagnt::debug::append_lavic_ooda_chain_log(
				QStringLiteral("agenthandle_smd_orient_skip"),
				QStringLiteral("agent=%1 reason=invalid_target_location lon=%2 lat=%3 hgt=%4 other_agent=%5 tmpl=%6 modsig=%7")
					.arg(m_pAgent->instagent_id())
					.arg(location.lon, 0, 'g', 16)
					.arg(location.lat, 0, 'g', 16)
					.arg(location.hgt, 0, 'g', 16)
					.arg(otherAgentId)
					.arg(tmplmodsig_)
					.arg(modsig));
			return false;
		}

		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode);
		auto newwkmd = wkmd;
		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd)
		{
			return false;
		}
		auto smd_operate_position = [&](ifldmd::InstSensingMedia* smd)
		{
			if (smd == nullptr)
			{
				return;
			}

			double agtlon = 0.0;
			double agtlat = 0.0;
			double agthgt = 0.0;
			int agtref = 0;

			//double offsetx = 0.0;
			//double offsety = 0.0;
			//double offsetz = 0.0;

			//double offsetrll = 0.0;
			//double offsetpch = 0.0;
			//double offsetyaw = 0.0;

			m_pAgent->position(agtlon, agtlat, agthgt, agtref);
			const auto oldworkingmode = smd->workingmode();
			smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
			double dis = smd->settings()->radius();
			if (dis_ > 0.0)
			{
				dis = dis_ + 500;
			}
			// A negative distance means orientation-only. Keep the template radius so
			// sensing ADD/UPDATE/REMOVE remains authoritative for range transitions.
			smd->set_custom_radius(dis);
			if (clear_orientation)
			{
				smd->clear_orientation_override();
			}
			else
			{
				smd->set_orientation_target(location.lon, location.lat, location.hgt);
			}
			if (oldworkingmode != smd->workingmode())
			{
				// A SLEEP/active transition changes whether the frontend should expose
				// this media. Refresh once on the transition, not on every target update.
				smd->workingmode_update_immediately();
			}
			// Passive-media refresh consumes the latest target and rebuilds the
			// sector once on its normal schedule. An immediate H3 rebuild here
			// blocks this periodic tracking action long enough for the target
			// coordinate to become stale.
		};
		if (modsig == 0)
		{
			ifldmd::InstSensingMediaTmpl* targetsensingmediaTmpl = fldmd->sensingmediaTmpl_or_null(tmplmodsigstr);
			if (nullptr == targetsensingmediaTmpl)
			{
				return false;
			}

			QList<ifldmd::SensingMediaIdType> smd_modsiglist = targetsensingmediaTmpl->sensing_media_modsigs_ordered();

			if (smd_modsiglist.empty())
			{
				return false;
			}
			else
			{
				for (int i = 0; i < smd_modsiglist.size(); i++)
				{
					auto smd = targetsensingmediaTmpl->sensing_media_or_null(smd_modsiglist.at(i));
					if (smd)
					{
						smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
						smd_operate_position(smd);
						return true;
					}
				}
			}
		}
		else
		{
			auto smdid = modsig;
			auto smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldmd->key(), tmplmodsigstr, modsig);
			if (nullptr == smd)
			{
				smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldmd->key(), tmplmodsigstr, otherAgentId, modsig);
			}
			if (nullptr == smd)
			{
				return false;
			}
			smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
			smd_operate_position(smd);
			return true;
		}
		return false;
	}

	bool AgentHandle::smd_field_tmpl_recycle(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ID& modsig)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("agenthandle_smd_recycle_skip"),
			                                          QStringLiteral("agent=%1 prepared=%2 reason=not_ready other_agent=%3 fldkey=%4 tmpl=%5 modsig=%6")
			                                              .arg(m_pAgent ? m_pAgent->instagent_id() : 0)
			                                              .arg(m_prepared ? 1 : 0)
			                                              .arg(otherAgentId)
			                                              .arg(QString::fromStdString(fldkey_))
			                                              .arg(tmplmodsig_)
			                                              .arg(modsig));
			return false;
		}
		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);
		iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("agenthandle_smd_recycle_begin"),
		                                          QStringLiteral("agent=%1 other_agent=%2 fldkey=%3 tmpl=%4 modsig=%5")
		                                              .arg(m_pAgent->instagent_id())
		                                              .arg(otherAgentId)
		                                              .arg(fldkey)
		                                              .arg(tmplmodsig)
		                                              .arg(modsig));

		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd)
		{
			iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("agenthandle_smd_recycle_skip"),
			                                          QStringLiteral("agent=%1 other_agent=%2 fldkey=%3 tmpl=%4 modsig=%5 reason=no_field")
			                                              .arg(m_pAgent->instagent_id())
			                                              .arg(otherAgentId)
			                                              .arg(fldkey)
			                                              .arg(tmplmodsig)
			                                              .arg(modsig));
			return false;
		}

		auto smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldmd->key(), tmplmodsigstr, modsig);
		if (nullptr == smd)
		{
			smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldmd->key(), tmplmodsigstr, otherAgentId, modsig);
			if (nullptr != smd)
			{
				smd->remove_modsig_association(otherAgentId, modsig);
				iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("agenthandle_smd_recycle_assoc_hit"),
				                                          QStringLiteral("agent=%1 other_agent=%2 smd=%3 modsig=%4 assoc_empty=%5")
				                                              .arg(m_pAgent->instagent_id())
				                                              .arg(otherAgentId)
				                                              .arg(smd->sensingmedia_ulid())
				                                              .arg(smd->modulation_sig())
				                                              .arg(smd->is_modsig_association_empty() ? 1 : 0));
			}
		}
		if (nullptr == smd)
		{
			iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("agenthandle_smd_recycle_skip"),
			                                          QStringLiteral("agent=%1 other_agent=%2 fldkey=%3 field=%4 tmpl=%5 modsig=%6 reason=no_smd")
			                                              .arg(m_pAgent->instagent_id())
			                                              .arg(otherAgentId)
			                                              .arg(fldkey)
			                                              .arg(fldmd->key())
			                                              .arg(tmplmodsig)
			                                              .arg(modsig));
			return false;
		}
		if (!smd->is_modsig_association_empty())
		{
			iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("agenthandle_smd_recycle_skip"),
			                                          QStringLiteral("agent=%1 other_agent=%2 smd=%3 modsig=%4 usage=%5 valid=%6 workingmode=%7 reason=assoc_not_empty")
			                                              .arg(m_pAgent->instagent_id())
			                                              .arg(otherAgentId)
			                                              .arg(smd->sensingmedia_ulid())
			                                              .arg(smd->modulation_sig())
			                                              .arg(static_cast<int>(smd->usage_type()))
			                                              .arg(smd->is_valid() ? 1 : 0)
			                                              .arg(static_cast<int>(smd->workingmode())));
			return false;
		}
		// update working mode to recycle
		const auto workingmode_before = smd->workingmode();
		const bool valid_before = smd->is_valid();
		smd->recycle();
		iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("agenthandle_smd_recycle_done"),
		                                          QStringLiteral("agent=%1 smd=%2 modsig=%3 usage=%4 workingmode_before=%5 workingmode_after=%6 valid_before=%7 valid_after=%8")
		                                              .arg(m_pAgent->instagent_id())
		                                              .arg(smd->sensingmedia_ulid())
		                                              .arg(smd->modulation_sig())
		                                              .arg(static_cast<int>(smd->usage_type()))
		                                              .arg(static_cast<int>(workingmode_before))
		                                              .arg(static_cast<int>(smd->workingmode()))
		                                              .arg(valid_before ? 1 : 0)
		                                              .arg(smd->is_valid() ? 1 : 0));
		return true;
	}

	bool AgentHandle::is_smd_field_tmpl_exist(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ID& modsig)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		auto fldkey = QString::fromStdString(fldkey_);
		auto tmplmodsig = tmplmodsig_;
		auto tmplmodsigstr = QString::number(tmplmodsig);

		bool bfiled_key = false;
		if (fldkey.startsWith("field_"))
		{
			bfiled_key = true;
		}

		ifldmd::InstFieldMedia* fldmd = nullptr;
		if (bfiled_key)
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
		}
		else
		{
			fldmd = m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
		}

		if (!fldmd)
		{
			return false;
		}

		auto smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldmd->key(), tmplmodsigstr, modsig);
		if (nullptr == smd)
		{
			smd = m_pAgent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldmd->key(), tmplmodsigstr, otherAgentId, modsig);
		}
		return smd != nullptr ? true : false;
	}


#define  COMM_SEND_WAYPOINTS ("waypoints")
#define  COMM_SEND_VARIABLES ("variables")
#define  COMM_SEND_DYNAMICS ("dynamics")
#define  COMM_SEND_ACTIONS ("actions")

	bool AgentHandle::comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_STRING& param)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentSndId = QString::number(m_pAgent->agentId());
		auto agentRcvId = QString::number(otherAgentId);
		auto topic = QString::fromStdString(topic_);
		auto subtopic = QString::fromStdString(subtopic_);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentSndId,agentRcvId);

		if (!connected || topic.isEmpty() || subtopic.isEmpty())
		{
			return false;
		}

		if (topic == COMM_SEND_WAYPOINTS)
		{
			auto rscKey = subtopic;
			auto wpk = m_pAgent->wpk_or_null(rscKey);
			if (!wpk)
			{
				// update error code
				return false;
			}
			else
			{
				// update the wps source agentId
				wpk->setWpsSourceAgentId(QString::number(m_pAgent->agentId()));

				// serialize the json data to a string
				QJsonObject json;
				wpk->to_json(json);
				auto jsonstr = aos::AosKernelCommon::json_object_to_string(json);

				// send the string to target
				comm.commSend(agentSndId,
					agentRcvId,
					topic,
					QString::fromStdString(param),  // new waypoint key
					jsonstr);
				return true;
			}
		}
		else if (topic == COMM_SEND_VARIABLES) 
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, QString::fromStdString(param));
			return true;
		}
		else if (topic == COMM_SEND_DYNAMICS) 
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, QString::fromStdString(param));
			return true;
		}
		else if (topic == COMM_SEND_ACTIONS) 
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, QString::fromStdString(param));
			return true;
		}
		return false;
	}

	bool AgentHandle::comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_ID& param)
	{

		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentSndId = QString::number(m_pAgent->agentId());
		auto agentRcvId = QString::number(otherAgentId);
		auto topic = QString::fromStdString(topic_);
		auto subtopic = QString::fromStdString(subtopic_);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentSndId, agentRcvId);

		if (!connected || topic.isEmpty() || subtopic.isEmpty())
		{
			return false;
		}
		if (topic == COMM_SEND_VARIABLES)
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, param);
			return true;
		}
		else if (topic == COMM_SEND_DYNAMICS)
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, param);
			return true;
		}
		else if (topic == COMM_SEND_ACTIONS)
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, param);
			return true;
		}
		return false;
	}
	bool AgentHandle::comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_NUMERICAL& param)
	{

		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentSndId = QString::number(m_pAgent->agentId());
		auto agentRcvId = QString::number(otherAgentId);
		auto topic = QString::fromStdString(topic_);
		auto subtopic = QString::fromStdString(subtopic_);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentSndId, agentRcvId);

		if (!connected || topic.isEmpty() || subtopic.isEmpty())
		{
			return false;
		}
		if (topic == COMM_SEND_VARIABLES)
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, param);
			return true;
		}
		else if (topic == COMM_SEND_DYNAMICS)
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, param);
			return true;
		}
		else if (topic == COMM_SEND_ACTIONS)
		{
			comm.commSend(agentSndId, agentRcvId, topic, subtopic, param);
			return true;
		}
		return false;
	}
	bool AgentHandle::comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_POSITION& param)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentSndId = QString::number(m_pAgent->agentId());
		auto agentRcvId = QString::number(otherAgentId);
		auto topic = QString::fromStdString(topic_);
		auto subtopic = QString::fromStdString(subtopic_);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentSndId, agentRcvId);

		if (!connected || topic.isEmpty() || subtopic.isEmpty())
		{
			return false;
		}
		if (topic == COMM_SEND_VARIABLES)
		{
			comm.commSendPosition(agentSndId, agentRcvId, topic, subtopic, param.x, param.y, param.z, param.sim_timestamp);
			return true;
		}
		else if (topic == COMM_SEND_DYNAMICS)
		{
			comm.commSendPosition(agentSndId, agentRcvId, topic, subtopic, param.x, param.y, param.z, param.sim_timestamp);
			return true;
		}
		else if (topic == COMM_SEND_ACTIONS)
		{
			comm.commSendPosition(agentSndId, agentRcvId, topic, subtopic, param.x, param.y, param.z, param.sim_timestamp);
			return true;
		}
		return false;
	}
	bool AgentHandle::comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_LOCATION& param)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentSndId = QString::number(m_pAgent->agentId());
		auto agentRcvId = QString::number(otherAgentId);
		auto topic = QString::fromStdString(topic_);
		auto subtopic = QString::fromStdString(subtopic_);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentSndId, agentRcvId);

		if (!connected || topic.isEmpty() || subtopic.isEmpty())
		{
			return false;
		}

		if (topic == COMM_SEND_VARIABLES)
		{
			comm.commSendLocation(agentSndId, agentRcvId, topic, subtopic, param.lon, param.lat , param.hgt, param.ref, param.sim_timestamp);
			return true;
		}
		else if (topic == COMM_SEND_DYNAMICS)
		{
			comm.commSendLocation(agentSndId, agentRcvId, topic, subtopic, param.lon, param.lat, param.hgt, param.ref, param.sim_timestamp);
			return true;
		}
		else if (topic == COMM_SEND_ACTIONS)
		{
			comm.commSendLocation(agentSndId, agentRcvId, topic, subtopic, param.lon, param.lat, param.hgt, param.ref, param.sim_timestamp);
			return true;
		}
		return false;
	}
	bool AgentHandle::comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_WAYPOINT& param)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentSndId = QString::number(m_pAgent->agentId());
		auto agentRcvId = QString::number(otherAgentId);
		auto topic = QString::fromStdString(topic_);
		auto subtopic = QString::fromStdString(subtopic_);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentSndId, agentRcvId);

		if (!connected || topic.isEmpty() || subtopic.isEmpty())
		{
			return false;
		}
		return false;
	}
	bool AgentHandle::comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_WAYPOINTS& param)
	{

		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentSndId = QString::number(m_pAgent->agentId());
		auto agentRcvId = QString::number(otherAgentId);
		auto topic = QString::fromStdString(topic_);
		auto subtopic = QString::fromStdString(subtopic_);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentSndId, agentRcvId);

		if (!connected || topic.isEmpty() || subtopic.isEmpty())
		{
			return false;
		}
		return false;
	}
	bool AgentHandle::comm_upsert_contact(const DATATYPE_ID& otherAgentId)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}

		auto& agntcnts = gaeacomm::AgentContacts::getInstance();
		auto agentIdStr = QString::number(m_pAgent->agentId());
		auto otheragentIdStr = QString::number(otherAgentId);
		agntcnts.addContactMutually(agentIdStr, otheragentIdStr);

		auto& comm = gaeacomm::GaeaComm::getInstance();
		auto connected = comm.isCommRoutingViable(agentIdStr, otheragentIdStr);

		return connected;
	}

	bool AgentHandle::commstack_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& commStackUsage_, const DATATYPE_STRING& engineKeyedName_, const DATATYPE_STRING& frameTxt_)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentTgtIdStr = QString::number(otherAgentId);
		auto commStackUsage = QString::fromStdString(commStackUsage_);
		auto engineKeyedName = QString::fromStdString(engineKeyedName_);
		auto frameHexTxt = QString::fromStdString(frameTxt_);

		const auto agentSndId = QString::number(m_pAgent->agentId());
		auto& comm = gaeacomm::GaeaComm::getInstance();

		// 通过协议栈通信时，不用判定链接关系，因为链接关系可以通过协议栈的网络层统一判断

		if (commStackUsage == "Iff_request" && engineKeyedName == "IFF_REQUEST")
		{
			bool bSendIff = true;
			//        std::optional<std::string> iffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_iffcode(agentSndId.toULongLong());
			//        if(iffcode.has_value())
			//        {
			//            std::optional<gaeacomm::iffcodeinfo> iffcodeinfo = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcodeinfo(iffcode.value());
			//            if(iffcodeinfo.has_value())
			//            {
			//                std::optional<gaeacomm::E_THREAT_STATUS> threatstatus = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetHandingThreadStatus(agentTgtIdStr.toULongLong(), iffcodeinfo.value().fusion_id);
			//                if(threatstatus == gaeacomm::E_THREAT_STATUS_NOTHREAT)
			//                {
			//                    bSendIff = false;
			//                }
			//            }
			//        }
			if (bSendIff)
			{
				QString frameHexTxt_tmp = m_pAgent->iffcode();
				comm.commStackSend(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt_tmp);
			}
		}
		else
		{

#if 0
			UINT64 aid = agentSndId.toULongLong();
			UINT64 bid = agentTgtIdStr.toULongLong();
			auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
			if (!_edgeinfo._edges.empty())
			{
				float snr = _edgeinfo._snr;
				float sinr = _edgeinfo._sinr;

				std::stringstream ss;
				ss << " ----commstatcksend-----  bid " << agentTgtIdStr.toStdString() << " path bid " << bid << " aid " << agentSndId.toStdString() << " path aid " << aid << " snr " << snr << " sinr " << sinr << "\n";
				TRACE_LOG_PRINT_EX2(ss)
					///////////////////////////////////////////////////////////////////////////////////////////////

					comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
			}
#else

			std::vector<QPair<UINT64, UINT64> > pairnodes;
			pairnodes.push_back(qMakePair(agentSndId.toULongLong(), agentTgtIdStr.toULongLong()));

			std::vector<CXXGraph::DijkstraResult> rets = iagnt::RouteGraph::getInstance().generate_graph_paths(pairnodes);

			if (!rets.size())
			{
				return false;
			}
#if 0
			for (auto item : rets)
			{
				for (int index = 0; index < item.path.size() - 1; index++)
				{
					UINT64 aid = QString::fromStdString(item.path.at(index)).toULongLong();
					UINT64 bid = QString::fromStdString(item.path.at(index + 1)).toULongLong();
					auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
					if (!_edgeinfo._edges.empty())
					{
						float snr = _edgeinfo._snr;
						float sinr = _edgeinfo._sinr;

						std::stringstream ss;
						ss << " ----commstatcksend-----  bid " << agentTgtIdStr.toStdString() << " path bid " << bid << " aid " << agentSndId.toStdString() << " path aid " << aid << " snr " << snr << " sinr " << sinr << "\n";
						TRACE_LOG_PRINT_EX2(ss)
							///////////////////////////////////////////////////////////////////////////////////////////////

							comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
					}
				}
			}
#else
			std::vector<double> snrs;
			std::vector<double> sinrs;
			for (auto item : rets)
			{
				for (int index = 0; index < item.path.size() - 1; index++)
				{
					UINT64 aid = QString::fromStdString(item.path.at(index)).toULongLong();
					UINT64 bid = QString::fromStdString(item.path.at(index + 1)).toULongLong();
					auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
					if (!_edgeinfo._edges.empty())
					{
						float snr = _edgeinfo._snr;
						float sinr = _edgeinfo._sinr;
						snrs.push_back(snr);
						sinrs.push_back(sinr);
					}
				}
			}

			float snr = cmmstk::CommClusterCommon::sum_snrs(snrs);
			float sinr = cmmstk::CommClusterCommon::sum_snrs(sinrs);
			if (!snrs.empty() && sinrs.size() == snrs.size())
			{
				comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
			}
#endif
#endif
		}
		return true;
	}


	bool AgentHandle::commstack_send(const DATATYPE_STRING& otherAgentId, const DATATYPE_STRING& commStackUsage_, const DATATYPE_STRING& engineKeyedName_, const DATATYPE_STRING& frameTxt_)
	{
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		auto agentTgtIdStr = QString::fromStdString(otherAgentId);
		auto commStackUsage = QString::fromStdString(commStackUsage_);
		auto engineKeyedName = QString::fromStdString(engineKeyedName_);
		auto frameHexTxt = QString::fromStdString(frameTxt_);

		const auto agentSndId = QString::number(m_pAgent->agentId());
		auto& comm = gaeacomm::GaeaComm::getInstance();

		// 通过协议栈通信时，不用判定链接关系，因为链接关系可以通过协议栈的网络层统一判断

		if (commStackUsage == "Iff_request" && engineKeyedName == "IFF_REQUEST")
		{
			bool bSendIff = true;
			//        std::optional<std::string> iffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_iffcode(agentSndId.toULongLong());
			//        if(iffcode.has_value())
			//        {
			//            std::optional<gaeacomm::iffcodeinfo> iffcodeinfo = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcodeinfo(iffcode.value());
			//            if(iffcodeinfo.has_value())
			//            {
			//                std::optional<gaeacomm::E_THREAT_STATUS> threatstatus = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetHandingThreadStatus(agentTgtIdStr.toULongLong(), iffcodeinfo.value().fusion_id);
			//                if(threatstatus == gaeacomm::E_THREAT_STATUS_NOTHREAT)
			//                {
			//                    bSendIff = false;
			//                }
			//            }
			//        }
			if (bSendIff)
			{
				QString frameHexTxt_tmp = m_pAgent->iffcode();
				comm.commStackSend(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt_tmp);
			}
		}
		else
		{

#if 0
			UINT64 aid = agentSndId.toULongLong();
			UINT64 bid = agentTgtIdStr.toULongLong();
			auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
			if (!_edgeinfo._edges.empty())
			{
				float snr = _edgeinfo._snr;
				float sinr = _edgeinfo._sinr;

				std::stringstream ss;
				ss << " ----commstatcksend-----  bid " << agentTgtIdStr.toStdString() << " path bid " << bid << " aid " << agentSndId.toStdString() << " path aid " << aid << " snr " << snr << " sinr " << sinr << "\n";
				TRACE_LOG_PRINT_EX2(ss)
					///////////////////////////////////////////////////////////////////////////////////////////////

					comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
			}
#else

			std::vector<QPair<UINT64, UINT64> > pairnodes;
			pairnodes.push_back(qMakePair(agentSndId.toULongLong(), agentTgtIdStr.toULongLong()));

			std::vector<CXXGraph::DijkstraResult> rets = iagnt::RouteGraph::getInstance().generate_graph_paths(pairnodes);

			if (!rets.size())
			{
				return false;
			}
#if 0
			for (auto item : rets)
			{
				for (int index = 0; index < item.path.size() - 1; index++)
				{
					UINT64 aid = QString::fromStdString(item.path.at(index)).toULongLong();
					UINT64 bid = QString::fromStdString(item.path.at(index + 1)).toULongLong();
					auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
					if (!_edgeinfo._edges.empty())
					{
						float snr = _edgeinfo._snr;
						float sinr = _edgeinfo._sinr;

						std::stringstream ss;
						ss << " ----commstatcksend-----  bid " << agentTgtIdStr.toStdString() << " path bid " << bid << " aid " << agentSndId.toStdString() << " path aid " << aid << " snr " << snr << " sinr " << sinr << "\n";
						TRACE_LOG_PRINT_EX2(ss)
							///////////////////////////////////////////////////////////////////////////////////////////////

							comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
					}
				}
			}
#else
			std::vector<double> snrs;
			std::vector<double> sinrs;
			for (auto item : rets)
			{
				for (int index = 0; index < item.path.size() - 1; index++)
				{
					UINT64 aid = QString::fromStdString(item.path.at(index)).toULongLong();
					UINT64 bid = QString::fromStdString(item.path.at(index + 1)).toULongLong();
					auto _edgeinfo = iagnt::RouteGraph::getInstance().get_edge_info(aid, bid);
					if (!_edgeinfo._edges.empty())
					{
						float snr = _edgeinfo._snr;
						float sinr = _edgeinfo._sinr;
						snrs.push_back(snr);
						sinrs.push_back(sinr);
					}
				}
			}

			float snr = cmmstk::CommClusterCommon::sum_snrs(snrs);
			float sinr = cmmstk::CommClusterCommon::sum_snrs(sinrs);
			if (!snrs.empty() && sinrs.size() == snrs.size())
			{
				comm.commStackSendSnr(agentSndId, agentTgtIdStr, commStackUsage, engineKeyedName, frameHexTxt, snr, sinr);
			}
#endif
#endif
		}
		return true;
	}



#define GET_DOUBLE_VARIABLE(VARIABLE_NAME)  \
{\
	if(param_name.endsWith(#VARIABLE_NAME))\
	{\
		auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, param_name_str, std::to_string(m_Event.m_##VARIABLE_NAME));\
		vals.push_back(std::move(element));\
		itor++;\
		continue;\
	}\
}

#define GET_STRING_VARIABLE(VARIABLE_NAME)  \
{\
	if(param_name.endsWith(#VARIABLE_NAME))\
    {\
        auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, param_name_str, m_Event.m_##VARIABLE_NAME);\
        vals.push_back(std::move(element));\
		itor++;\
        continue;\
    }\
}


#define GET_DOUBLE_VARIABLE_EX(VARIABLE_NAME)  \
{\
	if(param_name.endsWith(#VARIABLE_NAME))\
	{\
		auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, param_name_str, std::to_string(m_Event.m_##VARIABLE_NAME));\
		vals.push_back(std::move(element));\
		itor++;\
		valsitor++;\
		continue;\
	}\
}

#define GET_STRING_VARIABLE_EX(VARIABLE_NAME)  \
{\
	if(param_name.endsWith(#VARIABLE_NAME))\
    {\
        auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, param_name_str, m_Event.m_##VARIABLE_NAME);\
        vals.push_back(std::move(element));\
		itor++;\
		valsitor++;\
        continue;\
    }\
}


	bool AgentHandle::dispatch_custom_msg_frame(const DATATYPE_ID& messagecode, const DATATYPE_ID mode, const DATATYPE_STRINGS& param_names, const DATATYPE_NUMERICALS& param_values /*= DATATYPE_NUMERICALS()*/)
	{
        if (runtimecontrol::protectedBattle()) return false;
		//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
		if (!m_pAgent || !m_prepared)
		{
			return false;
		}
		//if (param_names.empty())
		//{
		//	return false;
		//}
		std::vector<std::tuple<UINT32, std::string, std::string> > vals;
		if (mode == 1)
		{
			vals.reserve(param_names.size());

			auto itor = param_names.begin();
			while (itor != param_names.end())
			{
				auto param_name_str = *itor;

				const auto& param_name = QString::fromStdString(param_name_str);
				if (param_name.startsWith("fbb_"))
				{
					{
						GET_DOUBLE_VARIABLE(alat);
						GET_DOUBLE_VARIABLE(ahgt);
						GET_DOUBLE_VARIABLE(abdist);
						GET_DOUBLE_VARIABLE(asimtime);

						GET_DOUBLE_VARIABLE(blon);
						GET_DOUBLE_VARIABLE(blat);
						GET_DOUBLE_VARIABLE(bhgt);
						GET_DOUBLE_VARIABLE(bsimtime);

						GET_DOUBLE_VARIABLE(event_type);
						GET_DOUBLE_VARIABLE(event_timestamp);

						GET_DOUBLE_VARIABLE(sensorulidType);
						GET_DOUBLE_VARIABLE(entityulidType);

						GET_DOUBLE_VARIABLE(bref);
						GET_DOUBLE_VARIABLE(a_sensingid);
						GET_DOUBLE_VARIABLE(aref);
						GET_DOUBLE_VARIABLE(aid);
						GET_DOUBLE_VARIABLE(usage);
						GET_DOUBLE_VARIABLE(modsig);
						GET_DOUBLE_VARIABLE(field);
						GET_DOUBLE_VARIABLE(bid);
						GET_DOUBLE_VARIABLE(self_id);
					}

					{
						GET_STRING_VARIABLE(poi_key);
						GET_STRING_VARIABLE(self_iffcode);
						GET_STRING_VARIABLE(a_iffcode);
						GET_STRING_VARIABLE(b_iffcode);
					}
				}
				else
				{

					auto vardef = m_pAgent->vardefs_->vardef_or_null(param_name);
					iagnt::InstagentVariable* pInstagentVariable = nullptr;
					if (m_pAgent->varpool_->data_pool_.contains(param_name))
					{
						pInstagentVariable = m_pAgent->varpool_->data_pool_.value(param_name);
						if (pInstagentVariable)
						{
							auto vardef = pInstagentVariable->vardef();
							if (vardef)
							{
								if (!append_utils_forward_val_from_varpool(vals, param_name_str, vardef->varName().toStdString(), vardef->varNameI18n().toStdString()))
								{
									return false;
								}
							}
							else
							{
								return false;
							}
						}
						else
						{
							return false;
						}
					}
					else
					{
						return false;
					}
				}
				itor++;
			}
		}
		else
		{
			if (param_names.size() != param_values.size()) 
			{
				return false;
			}
			vals.reserve(param_names.size());	
			auto valsitor = param_values.begin();
			auto itor = param_names.begin();
			while (itor != param_names.end() && valsitor != param_values.end())
			{
				auto param_name_str = *itor;
				const auto& param_name = QString::fromStdString(param_name_str);
				if (param_name.startsWith("fbb_"))
				{
					{
						GET_DOUBLE_VARIABLE_EX(alat);
						GET_DOUBLE_VARIABLE_EX(ahgt);
						GET_DOUBLE_VARIABLE_EX(abdist);
						GET_DOUBLE_VARIABLE_EX(asimtime);

						GET_DOUBLE_VARIABLE_EX(blon);
						GET_DOUBLE_VARIABLE_EX(blat);
						GET_DOUBLE_VARIABLE_EX(bhgt);
						GET_DOUBLE_VARIABLE_EX(bsimtime);

						GET_DOUBLE_VARIABLE_EX(event_type);
						GET_DOUBLE_VARIABLE_EX(event_timestamp);

						GET_DOUBLE_VARIABLE_EX(sensorulidType);
						GET_DOUBLE_VARIABLE_EX(entityulidType);

						GET_DOUBLE_VARIABLE_EX(bref);
						GET_DOUBLE_VARIABLE_EX(a_sensingid);
						GET_DOUBLE_VARIABLE_EX(aref);
						GET_DOUBLE_VARIABLE_EX(aid);
						GET_DOUBLE_VARIABLE_EX(usage);
						GET_DOUBLE_VARIABLE_EX(modsig);
						GET_DOUBLE_VARIABLE_EX(field);
						GET_DOUBLE_VARIABLE_EX(bid);
						GET_DOUBLE_VARIABLE_EX(self_id);
					}

					{
						GET_STRING_VARIABLE_EX(poi_key);
						GET_STRING_VARIABLE_EX(self_iffcode);
						GET_STRING_VARIABLE_EX(a_iffcode);
						GET_STRING_VARIABLE_EX(b_iffcode);
					}
				}
				else
				{
					auto element = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_NUMBER, param_name_str, std::to_string(*valsitor));
					vals.push_back(std::move(element));
				}
				itor++;
				valsitor++;
			}
		}

		//if (vals.empty())
		//{
		//	return false;
		//}
		m_pAgent->set_dispatch_custom_msgframe(messagecode, m_pAgent->agentId(), std::move(vals));
		return true;
	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	std::string AgentHandle::to_string() const
	{
		std::ostringstream ss;
		ss << "**********************************************variables**********************************************\n";
		ss << map_to_string(m_Variables);
		ss << "**********************************************actionvariables**********************************************\n";
		ss << map_to_string(m_ActionsVariables);
		ss << "**********************************************dynimcs**********************************************\n";
		ss << map_to_string(m_Dynimcs);
		ss << "**********************************************pois**********************************************\n";
		ss << map_to_string(m_Pois);
		ss << "**********************************************smds**********************************************\n";
		ss << map_to_string(m_Smds);
		ss << "**********************************************comms**********************************************\n";
		ss << map_to_string(m_Comms);
		ss << "**********************************************waypoints**********************************************\n";
		ss << map_to_string(m_Waypointpacks);
		ss << "**********************************************targets**********************************************\n";
		ss << map_to_string(m_Targets);
		ss << "**********************************************neighbors**********************************************\n";
		ss << map_to_string(m_Neighbors);
		ss << "**********************************************eventvariables**********************************************\n";
		ss << m_Event.to_string();
		ss << "\n";
		return ss.str();
	}


	void AgentHandle::printf_variables(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************variables**********************************************\n"+map_to_string(m_Variables), pChaiScriptInstance.get());
	}


	void AgentHandle::printf_actionvariables(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************actionvariables**********************************************\n"+ map_to_string(m_ActionsVariables), pChaiScriptInstance.get());
	}
	void AgentHandle::printf_dynimcs(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************dynimcs**********************************************\n"+map_to_string(m_Dynimcs), pChaiScriptInstance.get());
	}

	void AgentHandle::printf_pois(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************pois**********************************************\n"+map_to_string(m_Pois), pChaiScriptInstance.get());
	}

	void AgentHandle::printf_smds(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************smds**********************************************\n"+map_to_string(m_Smds), pChaiScriptInstance.get());
	}

	void AgentHandle::printf_comms(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************comms**********************************************\n"+ map_to_string(m_Comms), pChaiScriptInstance.get());
	}

	void AgentHandle::printf_waypoints(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************waypoints**********************************************\n"+ map_to_string(m_Waypointpacks), pChaiScriptInstance.get());
	}

	void AgentHandle::printf_targets(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************targets**********************************************\n"+map_to_string(m_Targets), pChaiScriptInstance.get());
	}

	void AgentHandle::printf_neighbors(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************neighbors**********************************************\n"+map_to_string(m_Neighbors), pChaiScriptInstance.get());
	}


	void AgentHandle::printf_eventvariables(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		AgentHandleProcessorPool::instance().script_trace_print("**********************************************eventvariables**********************************************\n"+m_Event.to_string(), pChaiScriptInstance.get());
	}

	void AgentHandle::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
	{
		printf_variables(pChaiScriptInstance);
		printf_actionvariables(pChaiScriptInstance);
		printf_dynimcs(pChaiScriptInstance);
		printf_pois(pChaiScriptInstance);
		printf_smds(pChaiScriptInstance);
		printf_comms(pChaiScriptInstance);
		printf_waypoints(pChaiScriptInstance);
		printf_targets(pChaiScriptInstance);
		printf_eventvariables(pChaiScriptInstance);
	}

	void AgentHandle::registerAgentVariablesChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Variables), "variables");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_ActionsVariables), "actions");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Event), "event");

		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Dynimcs), "dynimcs");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Pois), "pois");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Smds), "smds");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Comms), "comms");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Waypointpacks), "waypointpacks");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Targets), "targets");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_Neighbors), "neighbors");


		//pChaiScript->add(chaiscript::user_type<iagnt::Instagent>(), "Instagent");
		//pChaiScript->add(chaiscript::constructor<iagnt::Instagent()>(), "Instagent");
		pChaiScript->add(chaiscript::fun(&AgentHandle::m_pAgent), "instance");
		pChaiScript->add(chaiscript::fun(&iagnt::Instagent::freelanceable_), "freelanceable");
		pChaiScript->add(chaiscript::fun(&iagnt::Instagent::navigatable_), "navigatable");
		pChaiScript->add(chaiscript::fun(&iagnt::Instagent::missionable_), "missionable");
		pChaiScript->add(chaiscript::fun(&iagnt::Instagent::locatable_), "locatable");
		pChaiScript->add(chaiscript::fun(&iagnt::Instagent::operatable_), "operatable");
		pChaiScript->add(chaiscript::fun(&iagnt::Instagent::runtime_t_), "runtime_t");
		pChaiScript->add(chaiscript::fun(&iagnt::Instagent::m_rundistance), "runtime_d");
	}


	void AgentHandle::registerMathFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		// 批量注册数学函数
		auto add_math_func = [&](auto func, const std::string& name) {
			pChaiScript->add(chaiscript::fun(func), name);
		};

		add_math_func(static_cast<double (*)(double)>(&std::sin), "sin");
		add_math_func(static_cast<double (*)(double)>(&std::cos), "cos");
		add_math_func(static_cast<double (*)(double)>(&std::tan), "tan");
		add_math_func(static_cast<double (*)(double)>(&std::asin), "asin");
		add_math_func(static_cast<double (*)(double)>(&std::acos), "acos");
		add_math_func(static_cast<double (*)(double)>(&std::atan), "atan");
		add_math_func(static_cast<double (*)(double, double)>(&std::atan2), "atan2");
		add_math_func(static_cast<int (*)(int)>(&std::abs), "abs");
		add_math_func(static_cast<long (*)(long)>(&std::labs), "abs");
		add_math_func(static_cast<long long (*)(long long)>(&std::llabs), "abs");
		add_math_func(static_cast<double (*)(double)>(&std::fabs), "abs");

		pChaiScript->add(chaiscript::fun([](DATATYPE_NUMERICAL angle)->DATATYPE_NUMERICAL {return angle * M_PI / 180.0;}), "DegreesToRadians");
		pChaiScript->add(chaiscript::fun([](DATATYPE_NUMERICAL angle)->DATATYPE_NUMERICAL {return angle * 180.0 / M_PI;}), "RadiansToDegrees");

		pChaiScript->add(chaiscript::var(3.141592653589793), "M_PI");  // 手动添加 pi

	}

#define  FORMATION_SIG ("formationsig")
#define  FORMATION_CODE ("formationcode")
#define  FORMATION_NAME ("formationname")
#define  FORMATION_NAMEI18N ("formationnamei8n")
#define  FORMATION_PATTERN ("formationpattern")
#define  FORMATION_PATTERNPARAMS ("formationpatternparams")

#define  FORMATION_MAINROOT ("mainroot")
#define  FORMATION_ISMAINROOT ("ismainroot")
#define  FORMATION_MEMBERINFO_AGENTOFFSETX ("agentoffsetx")
#define  FORMATION_MEMBERINFO_AGENTOFFSETY ("agentoffsety")
#define  FORMATION_MEMBERINFO_AGENTOFFSETZ ("agentoffsetz")
#define  FORMATION_MEMBERINFO_MEMBERINDEX ("memberindex")
#define  FORMATION_MEMBERINFO_MEMBERLEVELPATH ("memberlevelpath")


#define  FORMATION_GET_SIZE ("formationssize")
#define  FORMATION_ELEMENT_SIG ("formationselement_sig")
#define  FORMATION_ELEMENT_CODE ("formationselement_code")

	void AgentHandle::registerProtocFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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

		pChaiScript->add_global_const(chaiscript::var(FORMATION_SIG), "FORMATION_SIG");

		pChaiScript->add_global_const(chaiscript::var(FORMATION_CODE), "FORMATION_CODE");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_NAME), "FORMATION_NAME");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_NAMEI18N), "FORMATION_NAMEI18N");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_PATTERN), "FORMATION_PATTERN");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_PATTERNPARAMS), "FORMATION_PATTERNPARAMS");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_MAINROOT), "FORMATION_MAINROOT");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_ISMAINROOT), "FORMATION_ISMAINROOT");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_MEMBERINFO_AGENTOFFSETX), "FORMATION_MEMBERINFO_AGENTOFFSETX");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_MEMBERINFO_AGENTOFFSETY), "FORMATION_MEMBERINFO_AGENTOFFSETY");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_MEMBERINFO_AGENTOFFSETZ), "FORMATION_MEMBERINFO_AGENTOFFSETZ");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_MEMBERINFO_MEMBERINDEX), "FORMATION_MEMBERINFO_MEMBERINDEX");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_MEMBERINFO_MEMBERLEVELPATH), "FORMATION_MEMBERINFO_MEMBERLEVELPATH");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_GET_SIZE), "FORMATION_GET_SIZE");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_ELEMENT_SIG), "FORMATION_ELEMENT_SIG");
		pChaiScript->add_global_const(chaiscript::var(FORMATION_ELEMENT_CODE), "FORMATION_ELEMENT_CODE");


		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& engine_name, const DATATYPE_STRING& msgkey)->DATATYPE_STRING {
			DATATYPE_STRING inframehetxtx;
			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine )
			{
				return inframehetxtx;
			}
			QString msgkey_ = QString::fromStdString(msgkey);
			auto msgkey_ex = QByteArray::fromHex(msgkey_.toUtf8());
			aos::ParamValuePack tmp_ppvp_(engine);
			engine->trial0(msgkey_ex, &tmp_ppvp_);
			tmp_ppvp_.post_process(msgkey_ex, engine);
			QByteArray framehex = tmp_ppvp_.tmp_frame_w_endianness();

			inframehetxtx.resize(framehex.size());
			memcpy(inframehetxtx.data(), framehex.data(), framehex.size());
			return inframehetxtx;
		}), "frame_init");

		pChaiScript->add(chaiscript::fun([](DATATYPE_STRING& inframehetxtx, const DATATYPE_STRING& engine_name, const DATATYPE_STRINGS& param_names, const DATATYPE_STRINGS& param_values)->bool {
			QString inframehetxtx0 = QString::fromStdString(inframehetxtx);
			auto inframehex = QByteArray::fromHex(inframehetxtx0.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine || param_names.size() != param_values.size())
			{
				return false;
			}

			QMap<QByteArray, QByteArray> updates;
			for (size_t iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate)
			{
				const auto& param_name = QString::fromStdString(param_names[iupdate]);
				auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
				if (!pdef) {
					continue;
				}
				updates.insert(param_name.toUtf8(), QString::fromStdString(param_values[iupdate]).toUtf8());
			}

			aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
			inframehex = inframehex.toHex();
			memcpy(inframehetxtx.data(), inframehex.data(), inframehex.size());
			return true;
		}), "frame_set");
#if 1
		pChaiScript->add(chaiscript::fun([](DATATYPE_STRING& inframehetxtx, const DATATYPE_STRING& engine_name, const DATATYPE_STRINGS& param_names, const DATATYPE_INTEGERS& param_values) {
			QString inframehetxtx0 = QString::fromStdString(inframehetxtx);
			auto inframehex = QByteArray::fromHex(inframehetxtx0.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine || param_names.size() != param_values.size())
			{
				return false;
			}

			QMap<QByteArray, QByteArray> updates;
			for (size_t iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate)
			{
				const auto& param_name = QString::fromStdString(param_names[iupdate]);
				auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
				if (!pdef)
				{
					continue;
				}
				switch (pdef->type())
				{
				default:
				case aos::ParamDataUINT8:
				case aos::ParamDataUINT16:
				case aos::ParamDataULONG32:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				case aos::ParamDataULONGLONG64:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint64_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				case aos::ParamDataINT8:
				case aos::ParamDataINT16:
				case aos::ParamDataLONG32:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				case aos::ParamDataLONGLONG64:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int64_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				}
			}

			aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
			inframehex = inframehex.toHex();
			memcpy(inframehetxtx.data(), inframehex.data(), inframehex.size());
			return true;
		}), "frame_set");
#endif

		pChaiScript->add(chaiscript::fun([](DATATYPE_STRING& inframehetxtx, const DATATYPE_STRING& engine_name, const DATATYPE_STRINGS& param_names, const DATATYPE_IDS& param_values) {
			QString inframehetxtx0 = QString::fromStdString(inframehetxtx);
			auto inframehex = QByteArray::fromHex(inframehetxtx0.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine || param_names.size() != param_values.size())
			{
				return false;
			}

			QMap<QByteArray, QByteArray> updates;
			for (size_t iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate)
			{
				const auto& param_name = QString::fromStdString(param_names[iupdate]);
				auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
				if (!pdef)
				{
					continue;
				}
				switch (pdef->type())
				{
				default:
				case aos::ParamDataUINT8:
				case aos::ParamDataUINT16:
				case aos::ParamDataULONG32:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				case aos::ParamDataULONGLONG64:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint64_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				case aos::ParamDataINT8:
				case aos::ParamDataINT16:
				case aos::ParamDataLONG32:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				case aos::ParamDataLONGLONG64:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int64_to_bytearray(param_values[iupdate], pdef->width()));
				}
				break;
				}
			}

			aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
			inframehex = inframehex.toHex();
			memcpy(inframehetxtx.data(), inframehex.data(), inframehex.size());
			return true;
		}), "frame_set");

		pChaiScript->add(chaiscript::fun([](DATATYPE_STRING& inframehetxtx, const DATATYPE_STRING& engine_name, const DATATYPE_STRINGS& param_names, const DATATYPE_NUMERICALS& param_values) {
			QString inframehetxtx0 = QString::fromStdString(inframehetxtx);
			auto inframehex = QByteArray::fromHex(inframehetxtx0.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine || param_names.size() != param_values.size())
			{
				return false;
			}

			QMap<QByteArray, QByteArray> updates;
			for (size_t iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate)
			{
				const auto& param_name = QString::fromStdString(param_names[iupdate]);
				auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
				if (!pdef)
				{
					continue;
				}
				switch (pdef->type())
				{
				default:
				case aos::ParamDataDOUBLE64:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::double_to_bytearray(param_values[iupdate]));
				}
				break;
				case aos::ParamDataFLOAT32:
				{
					updates.insert(param_name.toUtf8(), aos::AosKernelCommon::float_to_bytearray(param_values[iupdate]));
				}
				break;
				}
			}

			aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
			inframehex = inframehex.toHex();
			memcpy(inframehetxtx.data(), inframehex.data(), inframehex.size());
			return true;
		}), "frame_set");
		pChaiScript->add(chaiscript::fun([](DATATYPE_STRING& inframehetxtx, const DATATYPE_STRING& engine_name, const DATATYPE_STRINGS& param_names, const DATATYPE_BYTES_VECTOR& param_values) {
			QString inframehetxtx0 = QString::fromStdString(inframehetxtx);
			auto inframehex = QByteArray::fromHex(inframehetxtx0.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine || param_names.size() != param_values.size())
			{
				return false;
			}

			QMap<QByteArray, QByteArray> updates;
			for (size_t iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate)
			{
				const auto& param_name = QString::fromStdString(param_names[iupdate]);
				auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
				if (!pdef)
				{
					continue;
				}
				const DATATYPE_BYTES& pdatasrc = param_values[iupdate];
				//QByteArray param_value(pdatasrc.data(), param_values[iupdate].size());
				QByteArray param_value;
				param_value.reserve(pdatasrc.size());
				for (char c : pdatasrc) {
					param_value.append(c);
				}
				updates.insert(param_name.toUtf8(), param_value);
			}

			aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
			inframehex = inframehex.toHex();
			memcpy(inframehetxtx.data(), inframehex.data(), inframehex.size());
			return true;
		}), "frame_set");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& inframehetxtx_, const DATATYPE_STRING& engine_name, const DATATYPE_STRING& param_name, DATATYPE_STRING& param_value) {
			QString inframehetxtx = QString::fromStdString(inframehetxtx_);
			auto inframehex = QByteArray::fromHex(inframehetxtx.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine)
			{
				return false;
			}
			aos::ParamDataType t;
			const auto value = engine->reparse(inframehex, QString::fromStdString(param_name).toUtf8(), t);
			param_value = QString(value).toStdString();
			return true;
		}), "frame_get");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& inframehetxtx_, const DATATYPE_STRING& engine_name, const DATATYPE_STRING& param_name, DATATYPE_INTEGER& param_value) {
			QString inframehetxtx = QString::fromStdString(inframehetxtx_);
			auto inframehex = QByteArray::fromHex(inframehetxtx.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine)
			{
				return false;
			}
			aos::ParamDataType t;
			const auto value = engine->reparse(inframehex, QString::fromStdString(param_name).toUtf8(), t);
			if (aos::ParamDataTypeHelper::is_int_type(t))
			{
				memcpy(&param_value, value.data(), value.size());
			}
			else if (aos::ParamDataTypeHelper::is_float_type(t))
			{
				float i = 0;
				memcpy(&i, value.data(), value.size());
				param_value = static_cast<int>(i);
			}
			else if (aos::ParamDataTypeHelper::is_double_type(t))
			{
				double i = 0;
				memcpy(&i, value.data(), value.size());
				param_value = static_cast<int>(i);
			}
			else
			{
				return false;
			}

			return true;

		}), "frame_get");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& inframehetxtx_, const DATATYPE_STRING& engine_name, const DATATYPE_STRING& param_name, DATATYPE_ID& param_value) {
			QString inframehetxtx = QString::fromStdString(inframehetxtx_);
			auto inframehex = QByteArray::fromHex(inframehetxtx.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine)
			{
				return false;
			}
			aos::ParamDataType t;
			const auto value = engine->reparse(inframehex, QString::fromStdString(param_name).toUtf8(), t);
			if (aos::ParamDataTypeHelper::is_int_type(t))
			{
				memcpy(&param_value, value.data(), value.size());
			}
			else if (aos::ParamDataTypeHelper::is_float_type(t))
			{
				float i = 0;
				memcpy(&i, value.data(), value.size());
				param_value = static_cast<int>(i);
			}
			else if (aos::ParamDataTypeHelper::is_double_type(t))
			{
				double i = 0;
				memcpy(&i, value.data(), value.size());
				param_value = static_cast<int>(i);
			}
			else
			{
				return false;
			}

			return true;

		}), "frame_get");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& inframehetxtx_, const DATATYPE_STRING& engine_name, const DATATYPE_STRING& param_name, DATATYPE_NUMERICAL& param_value) {
			QString inframehetxtx = QString::fromStdString(inframehetxtx_);
			auto inframehex = QByteArray::fromHex(inframehetxtx.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine)
			{
				return false;
			}
			aos::ParamDataType t;
			const auto value = engine->reparse(inframehex, QString::fromStdString(param_name).toUtf8(), t);
			switch (t) {
			case aos::ParamDataFLOAT32: {
				float f = 0;
				memcpy(&f, value.data(), value.size());
				param_value = static_cast<double>(f);
			}
									  break;
			case aos::ParamDataDOUBLE64:
			default: {

				memcpy(&param_value, value.data(), value.size());
			}
				   break;
			}
			return true;

		}), "frame_get");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& inframehetxtx_, const DATATYPE_STRING& engine_name, const DATATYPE_STRING& param_name, DATATYPE_BYTES& param_value) {
			QString inframehetxtx = QString::fromStdString(inframehetxtx_);
			auto inframehex = QByteArray::fromHex(inframehetxtx.toUtf8());
			if (inframehex.isEmpty())
			{
				return false;
			}

			const auto kep = aos::KernelEnginePool::instance();
			const auto engine = kep->engine_or_null(QString::fromStdString(engine_name));

			if (!engine)
			{
				return false;
			}
			aos::ParamDataType t;
			const auto value = engine->reparse(inframehex, QString::fromStdString(param_name).toUtf8(), t);
			const auto valuehex = value.toHex();
			//param_value = DATATYPE_BYTES(valuehex.constData(), valuehex.constData() + valuehex.size());
			param_value = DATATYPE_BYTES(valuehex.begin(), valuehex.end());
			return true;
		}), "frame_get");

	}
	void AgentHandle::registerFormationFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& agentidstr_) {
			const auto formationCode = QString::fromStdString(formationCode_);
			const auto agentidstr = QString::fromStdString(agentidstr_);
			uint64_t agentid = agentidstr.toULongLong();
			bool iscontais = false;
			std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
			if (formationSig_opt.has_value())
			{
				QString formationSig = formationSig_opt.value();

				iscontais = iagnt::InstagentFormationsPool::instance().is_formation_contains_agent(formationSig, agentid);
			}
			return iscontais;
		}), "formation_contains");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_ID& agentid) {
			const auto formationCode = QString::fromStdString(formationCode_);
			bool iscontais = false;
			std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
			if (formationSig_opt.has_value())
			{
				QString formationSig = formationSig_opt.value();

				iscontais = iagnt::InstagentFormationsPool::instance().is_formation_contains_agent(formationSig, agentid);
			}
			return iscontais;
		}), "formation_contains");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& agentidstr_) {
			const auto agentidstr = QString::fromStdString(agentidstr_);
			uint64_t agentid = agentidstr.toULongLong();
			DATATYPE_INTEGER_32 _memberIndex = -1;
			auto formation_memberinfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info_memberIndex(agentid);
			if (formation_memberinfo.has_value())
			{
				_memberIndex = formation_memberinfo.value();
			}
			return _memberIndex;
		}), "formation_member_index");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_ID& agentid) {
			DATATYPE_INTEGER_32 _memberIndex = -1;
			auto formation_memberinfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info_memberIndex(agentid);
			if (formation_memberinfo.has_value())
			{
				_memberIndex = formation_memberinfo.value();
			}
			return _memberIndex;
		}), "formation_member_index");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& agentidstr_, const DATATYPE_STRING& elementname_, DATATYPE_STRING& result) {
			const auto agentidstr = QString::fromStdString(agentidstr_);
			auto elementname = QString::fromStdString(elementname_);
			uint64_t agentid = agentidstr.toULongLong();

			bool status_code = false;
			if (FORMATION_SIG == elementname ||
				(elementname == FORMATION_CODE) ||
				(elementname == FORMATION_NAME) ||
				(elementname == FORMATION_NAMEI18N) ||
				(elementname == FORMATION_PATTERNPARAMS) ||
				(elementname == FORMATION_MAINROOT))
			{
				if (FORMATION_SIG == elementname)
				{
					auto formationSig = iagnt::InstagentFormationsPool::instance().get_agent_formation_info_formationSig(agentid);
					if (formationSig.has_value())
					{
						result = formationSig.value().toStdString();
						status_code = true;
					}
				}
				else if (elementname == FORMATION_MAINROOT)
				{
					std::optional<uint64_t> mainroot_agent = iagnt::InstagentFormationsPool::instance().get_agent_formation_mainroot(agentid);
					if (mainroot_agent.has_value())
					{
						result = QString::number(mainroot_agent.value()).toStdString();
					}
				}
				else
				{
					auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
					if (_old_tagFormationInfo.has_value())
					{
						if (elementname == FORMATION_CODE)
						{
							result = _old_tagFormationInfo.value().m_formationCode.toStdString();
						}
						else if (elementname == FORMATION_NAME)
						{
							result = _old_tagFormationInfo.value().m_formationName.toStdString();
						}
						else if (elementname == FORMATION_NAMEI18N)
						{
							result = _old_tagFormationInfo.value().m_formationNameI18n.toStdString();
						}
						else if (elementname == FORMATION_PATTERNPARAMS)
						{
							result = _old_tagFormationInfo.value().m_formationPatternParams.toStdString();
						}
						status_code = true;
					}
				}
			}
			else if (FORMATION_MEMBERINFO_MEMBERLEVELPATH == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);

				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
					 if (elementname == FORMATION_MEMBERINFO_MEMBERLEVELPATH)
					{
						result = _tagFormationMemberInfo.memberLevelPath.toStdString();
						status_code = true;
					}
				}
			}
			return status_code;

		}), "formation_member_info");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& agentidstr_, const DATATYPE_STRING& elementname_, DATATYPE_NUMERICAL& resultd) {
			const auto agentidstr = QString::fromStdString(agentidstr_);
			auto elementname = QString::fromStdString(elementname_);
			uint64_t agentid = agentidstr.toULongLong();

			bool status_code = false;
			if ((elementname == FORMATION_PATTERN))
			{
				{
					auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
					if (_old_tagFormationInfo.has_value())
					{
						 if (elementname == FORMATION_PATTERN)
						{
							resultd = _old_tagFormationInfo.value().m_formationPattern;
						}
						status_code = true;
					}
				}
			}
			else if (FORMATION_MEMBERINFO_AGENTOFFSETX == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETY == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETZ == elementname ||
				FORMATION_ISMAINROOT == elementname ||
				FORMATION_MEMBERINFO_MEMBERINDEX == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);

				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
					if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETX)
					{
						resultd = _tagFormationMemberInfo.agentOffsetx;
						status_code = true;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETY)
					{
						resultd = _tagFormationMemberInfo.agentOffsety;
						status_code = true;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETZ)
					{
						resultd = _tagFormationMemberInfo.agentOffsetz;
						status_code = true;
					}
					else if (elementname == FORMATION_ISMAINROOT)
					{
						resultd = (_tagFormationMemberInfo.isMainRoot) ? 1 : 0;
						status_code = true;
					}
					else if (elementname == FORMATION_MEMBERINFO_MEMBERINDEX)
					{
						resultd = _tagFormationMemberInfo.memberIndex;
						status_code = true;
					}
				}
			}
			return status_code;

		}), "formation_member_info");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_ID& agentid, const DATATYPE_STRING& elementname_, DATATYPE_STRING& result) {
			auto elementname = QString::fromStdString(elementname_);

			bool status_code = false;
			if (FORMATION_SIG == elementname ||
				(elementname == FORMATION_CODE) ||
				(elementname == FORMATION_NAME) ||
				(elementname == FORMATION_NAMEI18N) ||
				(elementname == FORMATION_PATTERNPARAMS) ||
				(elementname == FORMATION_MAINROOT))
			{
				if (FORMATION_SIG == elementname)
				{
					auto formationSig = iagnt::InstagentFormationsPool::instance().get_agent_formation_info_formationSig(agentid);
					if (formationSig.has_value())
					{
						result = formationSig.value().toStdString();
						status_code = true;
					}
				}
				else if (elementname == FORMATION_MAINROOT)
				{
					std::optional<uint64_t> mainroot_agent = iagnt::InstagentFormationsPool::instance().get_agent_formation_mainroot(agentid);
					if (mainroot_agent.has_value())
					{
						result = QString::number(mainroot_agent.value()).toStdString();
					}
				}
				else
				{
					auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
					if (_old_tagFormationInfo.has_value())
					{
						if (elementname == FORMATION_CODE)
						{
							result = _old_tagFormationInfo.value().m_formationCode.toStdString();
						}
						else if (elementname == FORMATION_NAME)
						{
							result = _old_tagFormationInfo.value().m_formationName.toStdString();
						}
						else if (elementname == FORMATION_NAMEI18N)
						{
							result = _old_tagFormationInfo.value().m_formationNameI18n.toStdString();
						}
						else if (elementname == FORMATION_PATTERNPARAMS)
						{
							result = _old_tagFormationInfo.value().m_formationPatternParams.toStdString();
						}
						status_code = true;
					}
				}
			}
			else if (FORMATION_MEMBERINFO_MEMBERLEVELPATH == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);

				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
					if (elementname == FORMATION_MEMBERINFO_MEMBERLEVELPATH)
					{
						result = _tagFormationMemberInfo.memberLevelPath.toStdString();
						status_code = true;
					}
				}
			}
			return status_code;

		}), "formation_member_info");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_ID& agentid, const DATATYPE_STRING& elementname_, DATATYPE_NUMERICAL& resultd) {
			auto elementname = QString::fromStdString(elementname_);

			bool status_code = false;
			if ((elementname == FORMATION_PATTERN))
			{
				{
					auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
					if (_old_tagFormationInfo.has_value())
					{
						if (elementname == FORMATION_PATTERN)
						{
							resultd = _old_tagFormationInfo.value().m_formationPattern;
						}
						status_code = true;
					}
				}
			}
			else if (FORMATION_MEMBERINFO_AGENTOFFSETX == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETY == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETZ == elementname ||
				FORMATION_ISMAINROOT == elementname ||
				FORMATION_MEMBERINFO_MEMBERINDEX == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);

				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
					if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETX)
					{
						resultd = _tagFormationMemberInfo.agentOffsetx;
						status_code = true;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETY)
					{
						resultd = _tagFormationMemberInfo.agentOffsety;
						status_code = true;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETZ)
					{
						resultd = _tagFormationMemberInfo.agentOffsetz;
						status_code = true;
					}
					else if (elementname == FORMATION_ISMAINROOT)
					{
						resultd = (_tagFormationMemberInfo.isMainRoot) ? 1 : 0;
						status_code = true;
					}
					else if (elementname == FORMATION_MEMBERINFO_MEMBERINDEX)
					{
						resultd = _tagFormationMemberInfo.memberIndex;
						status_code = true;
					}
				}
			}
			return status_code;

		}), "formation_member_info");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& elementname_, DATATYPE_STRING& result) {
			const auto formationCode = QString::fromStdString(formationCode_);
			auto elementname = QString::fromStdString(elementname_);

			bool status_code = false;
			if ((elementname == FORMATION_CODE) ||
				(elementname == FORMATION_NAME) ||
				(elementname == FORMATION_NAMEI18N) ||
				(elementname == FORMATION_PATTERNPARAMS) ||
				(elementname == FORMATION_MAINROOT))
			{
				if (elementname == FORMATION_MAINROOT)
				{
					std::optional<uint64_t> mainroot_agent = iagnt::InstagentFormationsPool::instance().get_formation_mainroot_by_code(formationCode);
					if (mainroot_agent.has_value())
					{
						result = QString::number(mainroot_agent.value()).toStdString();
						status_code = true;
					}
				}
				else
				{
					std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
					if (formationSig_opt.has_value())
					{
						QString formationSig = formationSig_opt.value();
						auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formation_info(formationSig);
						if (_old_tagFormationInfo.has_value())
						{
							if (elementname == FORMATION_CODE)
							{
								result = _old_tagFormationInfo.value().m_formationCode.toStdString();
							}
							else if (elementname == FORMATION_NAME)
							{
								result = _old_tagFormationInfo.value().m_formationName.toStdString();
							}
							else if (elementname == FORMATION_NAMEI18N)
							{
								result = _old_tagFormationInfo.value().m_formationNameI18n.toStdString();
							}
							else if (elementname == FORMATION_PATTERNPARAMS)
							{
								result = _old_tagFormationInfo.value().m_formationPatternParams.toStdString();
							}
							status_code = true;
						}
					}
				}
			}
			return status_code;

		}), "formation_info");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& elementname_, DATATYPE_STRING& result,const DATATYPE_ID& index) {
			const auto formationCode = QString::fromStdString(formationCode_);
			auto elementname = QString::fromStdString(elementname_);

			bool status_code = false;
			if ((elementname == FORMATION_ELEMENT_SIG))
			{
				auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formations_info();
				auto target_formationsig = iagnt::InstagentFormationsPool::instance().get_formationsig_by_index(index);
				if (target_formationsig.has_value())
				{
					result = target_formationsig.value().toStdString();
					status_code = true;
				}
			}
			else if ((elementname == FORMATION_ELEMENT_CODE))
			{
				auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formations_info();
				auto target_formationsig = iagnt::InstagentFormationsPool::instance().get_formationcode_by_index(index);
				if (target_formationsig.has_value())
				{
					result = target_formationsig.value().toStdString();
					status_code = true;
				}
			}
			return status_code;

		}), "formation_info");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& elementname_, DATATYPE_NUMERICAL& resultd) {
			const auto formationCode = QString::fromStdString(formationCode_);
			auto elementname = QString::fromStdString(elementname_);

			bool status_code = false;
			if ((elementname == FORMATION_PATTERN))
			{
				std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
				if (formationSig_opt.has_value())
				{
					QString formationSig = formationSig_opt.value();
					auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formation_info(formationSig);
					if (_old_tagFormationInfo.has_value())
					{
						if (elementname == FORMATION_PATTERN)
						{
							resultd = _old_tagFormationInfo.value().m_formationPattern;
						}
						status_code = true;
					}
				}
			}
			else if ((elementname == FORMATION_GET_SIZE))
			{
				auto formations_szie = iagnt::InstagentFormationsPool::instance().get_formations_info();
				resultd = formations_szie.size();
				status_code = true;
			}
			return status_code;

		}), "formation_info");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& agentidstr_) {
			const auto formationCode = QString::fromStdString(formationCode_);
			const auto agentidstr = QString::fromStdString(agentidstr_);
			uint64_t agentid = agentidstr.toULongLong();

			DATATYPE_INTEGER movetype = -1;
			std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
			if (formationSig_opt.has_value())
			{
				QString formationSig = formationSig_opt.value();

				iagnt::InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE move_ret = iagnt::InstagentFormationsPool::instance().move_agent_to_formation(agentid, formationSig, true);
				movetype = move_ret;
			}
			return movetype;
		}), "formation_add_member");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_ID& agentid) {
			const auto formationCode = QString::fromStdString(formationCode_);

			DATATYPE_INTEGER movetype = -1;
			std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
			if (formationSig_opt.has_value())
			{
				QString formationSig = formationSig_opt.value();

				iagnt::InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE move_ret = iagnt::InstagentFormationsPool::instance().move_agent_to_formation(agentid, formationSig, true);
				movetype = move_ret;
			}
			return movetype;
		}), "formation_add_member");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& agentidstr_,bool enableautocreatefromation) {
			const auto formationCode = QString::fromStdString(formationCode_);
			const auto agentidstr = QString::fromStdString(agentidstr_);
			uint64_t agentid = agentidstr.toULongLong();

			DATATYPE_INTEGER movetype = -1;
			std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
			if (formationSig_opt.has_value())
			{
				QString formationSig = formationSig_opt.value();

				iagnt::InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE move_ret = iagnt::InstagentFormationsPool::instance().move_agent_to_formation(agentid, formationSig, enableautocreatefromation);
				movetype = move_ret;
			}
			return movetype;
		}), "formation_add_member");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_ID& agentid, bool enableautocreatefromation) {
			const auto formationCode = QString::fromStdString(formationCode_);

			DATATYPE_INTEGER movetype = -1;
			std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
			if (formationSig_opt.has_value())
			{
				QString formationSig = formationSig_opt.value();

				iagnt::InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE move_ret = iagnt::InstagentFormationsPool::instance().move_agent_to_formation(agentid, formationSig, enableautocreatefromation);
				movetype = move_ret;
			}
			return movetype;
		}), "formation_add_member");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& agentidstr_) {
			const auto formationCode = QString::fromStdString(formationCode_);
			const auto agentidstr = QString::fromStdString(agentidstr_);
			uint64_t agentid = agentidstr.toULongLong();

			auto deal = [&]()->int32_t {
				std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
				if (formationSig_opt.has_value())
				{
					QString formationSig = formationSig_opt.value();
					iagnt::InstagentFormationsPool::instance().remove_agent_from_formation_to_cycle(agentid, formationSig);
					return 1;
				}
				return 0;
			};
			bool _isremove = deal();

			return _isremove;
		}), "formation_remove_member");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_ID& agentid) {
			const auto formationCode = QString::fromStdString(formationCode_);

			auto deal = [&]()->int32_t {
				std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
				if (formationSig_opt.has_value())
				{
					QString formationSig = formationSig_opt.value();
					iagnt::InstagentFormationsPool::instance().remove_agent_from_formation_to_cycle(agentid, formationSig);
					return 1;
				}
				return 0;
			};
			bool _isremove = deal();

			return _isremove;
		}), "formation_remove_member");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationsig_, const DATATYPE_STRING& formationCode_) {
			const auto formationsig = QString::fromStdString(formationsig_);
			const auto formationcode = QString::fromStdString(formationCode_);
			iagnt::InstagentFormationsPool::instance().append_formation(formationsig, formationcode);
		}), "formation_create");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationsig_, const DATATYPE_ID& formationType) {
			const auto formationsig = QString::fromStdString(formationsig_);
			if (formationType == 1)
			{
				iagnt::InstagentFormationsPool::instance().remove_formation_bysig(formationsig);
			}
			else
			{
				iagnt::InstagentFormationsPool::instance().remove_formation_bycode(formationsig);
			}
		}), "formation_remove");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& agentidstr_, const DATATYPE_ID& new_memberindex) {

			const auto agentidstr = QString::fromStdString(agentidstr_);
			uint64_t agentid = agentidstr.toULongLong();

			bool _isudapte = false;
			auto agent_cur_memberindx = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info_memberIndex(agentid);
			if (agent_cur_memberindx == new_memberindex)
			{
				_isudapte = true;
			}
			else
			{
				auto memberinfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
				if (memberinfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo _memberinfo = std::move(memberinfo.value());
					_memberinfo.memberIndex = new_memberindex;
					if (iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid, _memberinfo))
					{
						_isudapte = true;
					}
				}
			}
			return _isudapte;
		}), "formation_set_member_index");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_ID& agentid, const DATATYPE_ID& new_memberindex) {

			bool _isudapte = false;
			auto agent_cur_memberindx = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info_memberIndex(agentid);
			if (agent_cur_memberindx == new_memberindex)
			{
				_isudapte = true;
			}
			else
			{
				auto memberinfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
				if (memberinfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo _memberinfo = std::move(memberinfo.value());
					_memberinfo.memberIndex = new_memberindex;
					if (iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid, _memberinfo))
					{
						_isudapte = true;
					}
				}
			}
			return _isudapte;
		}), "formation_set_member_index");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& agentidstr_, const DATATYPE_STRING& elementname_, const DATATYPE_STRING& setval_s_) {

			const auto agentidstr = QString::fromStdString(agentidstr_);
			auto elementname = QString::fromStdString(elementname_);
			uint64_t agentid = agentidstr.toULongLong();
			QString setval_s = QString::fromStdString(setval_s_);

			bool bupdate = false;
			if (/*(elementname == FORMATION_CODE) ||*/
				(elementname == FORMATION_NAME) ||
				(elementname == FORMATION_NAMEI18N) ||
				(elementname == FORMATION_PATTERNPARAMS))
			{
				auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
				if (_old_tagFormationInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
					/*if(elementname == FORMATION_CODE)
					{
						dstillparam(1);
						_old_tagFormationInfo->m_formationCode = setval_s;
					}
					else */if (elementname == FORMATION_NAME)
					{
						_old_tagFormationInfo->m_formationName = setval_s;
					}
					else if (elementname == FORMATION_NAMEI18N)
					{
						_old_tagFormationInfo->m_formationNameI18n = setval_s;
					}
					else if (elementname == FORMATION_PATTERNPARAMS)
					{
						_old_tagFormationInfo->m_formationPatternParams = setval_s;
					}

					bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(_old_tagFormationInfo->m_formationSig, std::move(_tagFormationInfo));
				}
			}
			else if (elementname == FORMATION_MAINROOT)
			{
				bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formation_mainroot(agentid, setval_s.toULongLong());
			}
			else if (FORMATION_MEMBERINFO_MEMBERLEVELPATH == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();

					if (elementname == FORMATION_MEMBERINFO_MEMBERLEVELPATH)
					{
						_tagFormationMemberInfo.memberLevelPath = setval_s;
					}
					bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid, std::move(_tagFormationMemberInfo));
				}
			}
			return bupdate;

		}), "formation_set_member_info");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& agentidstr_, const DATATYPE_STRING& elementname_, const DATATYPE_NUMERICAL& setval_d) {

			const auto agentidstr = QString::fromStdString(agentidstr_);
			auto elementname = QString::fromStdString(elementname_);
			uint64_t agentid = agentidstr.toULongLong();
			bool bupdate = false;

			if ((elementname == FORMATION_PATTERN))
			{
				auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
				if (_old_tagFormationInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
					_old_tagFormationInfo->m_formationPattern = setval_d;
					bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(_old_tagFormationInfo->m_formationSig, std::move(_tagFormationInfo));
				}
			}
			else if (FORMATION_ISMAINROOT == elementname)
			{
				bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formation_mainroot(agentid, agentid, (setval_d == 1) ? true : false);
			}
			else if (FORMATION_MEMBERINFO_AGENTOFFSETX == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETY == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETZ == elementname ||
				FORMATION_MEMBERINFO_MEMBERINDEX == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
					if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETX)
					{
						_tagFormationMemberInfo.agentOffsetx = setval_d;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETY)
					{
						_tagFormationMemberInfo.agentOffsety = setval_d;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETZ)
					{
						_tagFormationMemberInfo.agentOffsetz = setval_d;
					}
					else if (elementname == FORMATION_MEMBERINFO_MEMBERINDEX)
					{
						_tagFormationMemberInfo.memberIndex = setval_d;
					}
					bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid, std::move(_tagFormationMemberInfo));
				}
			}
			return bupdate;

		}), "formation_set_member_info");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_ID& agentid, const DATATYPE_STRING& elementname_, const DATATYPE_STRING& setval_s_) {

			auto elementname = QString::fromStdString(elementname_);
			QString setval_s = QString::fromStdString(setval_s_);

			bool bupdate = false;
			if (/*(elementname == FORMATION_CODE) ||*/
				(elementname == FORMATION_NAME) ||
				(elementname == FORMATION_NAMEI18N) ||
				(elementname == FORMATION_PATTERNPARAMS))
			{
				auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
				if (_old_tagFormationInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
					/*if(elementname == FORMATION_CODE)
					{
						dstillparam(1);
						_old_tagFormationInfo->m_formationCode = setval_s;
					}
					else */if (elementname == FORMATION_NAME)
					{
						_old_tagFormationInfo->m_formationName = setval_s;
					}
					else if (elementname == FORMATION_NAMEI18N)
					{
						_old_tagFormationInfo->m_formationNameI18n = setval_s;
					}
					else if (elementname == FORMATION_PATTERNPARAMS)
					{
						_old_tagFormationInfo->m_formationPatternParams = setval_s;
					}

					bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(_old_tagFormationInfo->m_formationSig, std::move(_tagFormationInfo));
				}
			}
			else if (elementname == FORMATION_MAINROOT)
			{
				bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formation_mainroot(agentid, setval_s.toULongLong());
			}
			else if (FORMATION_MEMBERINFO_MEMBERLEVELPATH == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();

					if (elementname == FORMATION_MEMBERINFO_MEMBERLEVELPATH)
					{
						_tagFormationMemberInfo.memberLevelPath = setval_s;
					}
					bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid, std::move(_tagFormationMemberInfo));
				}
			}
			return bupdate;

		}), "formation_set_member_info");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_ID& agentid, const DATATYPE_STRING& elementname_, const DATATYPE_NUMERICAL& setval_d) {

			auto elementname = QString::fromStdString(elementname_);
			bool bupdate = false;

			if ((elementname == FORMATION_PATTERN))
			{
				auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_agent_formation_info(agentid);
				if (_old_tagFormationInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
					_old_tagFormationInfo->m_formationPattern = setval_d;
					bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(_old_tagFormationInfo->m_formationSig, std::move(_tagFormationInfo));
				}
			}
			else if (FORMATION_ISMAINROOT == elementname)
			{
				bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formation_mainroot(agentid, agentid, (setval_d == 1) ? true : false);
			}
			else if (FORMATION_MEMBERINFO_AGENTOFFSETX == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETY == elementname ||
				FORMATION_MEMBERINFO_AGENTOFFSETZ == elementname ||
				FORMATION_MEMBERINFO_MEMBERINDEX == elementname)
			{
				auto _old_tagFormationMemberInfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
				if (_old_tagFormationMemberInfo.has_value())
				{
					iagnt::InstagentFormationsPool::tagFormationMemberInfo  _tagFormationMemberInfo = _old_tagFormationMemberInfo.value();
					if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETX)
					{
						_tagFormationMemberInfo.agentOffsetx = setval_d;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETY)
					{
						_tagFormationMemberInfo.agentOffsety = setval_d;
					}
					else if (elementname == FORMATION_MEMBERINFO_AGENTOFFSETZ)
					{
						_tagFormationMemberInfo.agentOffsetz = setval_d;
					}
					else if (elementname == FORMATION_MEMBERINFO_MEMBERINDEX)
					{
						_tagFormationMemberInfo.memberIndex = setval_d;
					}
					bupdate = iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid, std::move(_tagFormationMemberInfo));
				}
			}
			return bupdate;

		}), "formation_set_member_info");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& elementname_, const DATATYPE_STRING& setval_s_) {

			const auto formationCode = QString::fromStdString(formationCode_);
			auto elementname = QString::fromStdString(elementname_);
			QString setval_s = QString::fromStdString(setval_s_);
			bool bupdate = false;
			if ((elementname == FORMATION_NAME) ||
				(elementname == FORMATION_NAMEI18N) ||
				(elementname == FORMATION_PATTERNPARAMS))
			{
				std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
				if (formationSig_opt.has_value())
				{
					QString formationSig = formationSig_opt.value();

					auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formation_info(formationSig);

					if (_old_tagFormationInfo.has_value())
					{
						iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
						_tagFormationInfo.m_formationSig = formationCode;
						if (elementname == FORMATION_NAME)
						{
							_tagFormationInfo.m_formationName = setval_s;
						}
						else if (elementname == FORMATION_NAMEI18N)
						{
							_tagFormationInfo.m_formationNameI18n = setval_s;
						}
						else if (elementname == FORMATION_PATTERNPARAMS)
						{
							_tagFormationInfo.m_formationPatternParams = setval_s;
						}

						bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(formationSig, std::move(_tagFormationInfo));
					}
				}
			}
			else if (elementname == FORMATION_MAINROOT)
			{
				iagnt::InstagentFormationsPool::instance().update_formation_mainroot_by_code(formationCode, setval_s.toULongLong());
				bupdate = true;
			}

			return bupdate;

		}), "formation_set_info");
		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& formationCode_, const DATATYPE_STRING& elementname_, const DATATYPE_NUMERICAL& setval_d) {

			const auto formationCode = QString::fromStdString(formationCode_);
			auto elementname = QString::fromStdString(elementname_);
			bool bupdate = false;
			if ((elementname == FORMATION_PATTERN))
			{
				std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
				if (formationSig_opt.has_value())
				{
					QString formationSig = formationSig_opt.value();

					auto _old_tagFormationInfo = iagnt::InstagentFormationsPool::instance().get_formation_info(formationSig);

					if (_old_tagFormationInfo.has_value())
					{
						iagnt::InstagentFormationsPool::tagFormationsItemInfo  _tagFormationInfo = _old_tagFormationInfo.value();
						_tagFormationInfo.m_formationSig = formationCode;
						 if (elementname == FORMATION_PATTERN)
						{
							_tagFormationInfo.m_formationPattern = setval_d;
						}

						bupdate = iagnt::InstagentFormationsPool::instance().update_formation_info(formationSig, std::move(_tagFormationInfo));
					}
				}
			}
			return bupdate;

		}), "formation_set_info");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	}

	void AgentHandle::registerAgentFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		pChaiScript->add(chaiscript::fun([](const DATATYPE_ID& agentid) -> std::shared_ptr<VariablesSpace::AgentHandle>{
			auto agenthandle = AgentHandleProcessorPool::instance().get_pAgentHandle(agentid);
			if (agenthandle)
			{
				return agenthandle;
			}
			return std::make_shared<VariablesSpace::AgentHandle>();
		}), "system_other_agent");

		pChaiScript->add(chaiscript::fun([](const DATATYPE_STRING& agentid) -> std::shared_ptr<VariablesSpace::AgentHandle> {
			auto agenthandle = AgentHandleProcessorPool::instance().get_pAgentHandle(QString::fromStdString(agentid).toULongLong());
			if (agenthandle)
			{
				return agenthandle;
			}
			return std::make_shared<VariablesSpace::AgentHandle>();
		}), "system_other_agent");
		pChaiScript->add(chaiscript::user_type<std::shared_ptr<VariablesSpace::AgentHandle>>(), "AgentHandlePtr");
		pChaiScript->add(chaiscript::constructor<std::shared_ptr<VariablesSpace::AgentHandle>()>(), "AgentHandlePtr");
		pChaiScript->add(chaiscript::constructor<std::shared_ptr<VariablesSpace::AgentHandle>(const std::shared_ptr<VariablesSpace::AgentHandle>&)>(), "AgentHandlePtr");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& lhs, const  std::shared_ptr<VariablesSpace::AgentHandle>& rhs) -> std::shared_ptr<VariablesSpace::AgentHandle>&{lhs = rhs; return lhs; }), "=");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](std::shared_ptr<VariablesSpace::AgentHandle>& ptr) -> void {ptr->printf(pChaiScriptInstance); }), "print");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& ptr) -> bool {return static_cast<bool>(ptr); }), "system_exists");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& ptr) -> VariablesSpace::AgentHandle& {return *ptr.get(); }), "deref");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::user_type<AgentHandle>(), "AgentHandle");
		pChaiScript->add(chaiscript::constructor<AgentHandle()>(), "AgentHandle");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		//pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf(pChaiScriptInstance); }), "print");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](AgentHandle& handle) ->void {handle.printf(pChaiScriptInstance); }), "printf");
		pChaiScript->add(chaiscript::fun(&AgentHandle::to_string), "to_string");

#if 0
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_variables(pChaiScriptInstance); }), "printf_variables");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_actionvariables(pChaiScriptInstance); }), "printf_actionvariables");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_dynimcs(pChaiScriptInstance); }), "printf_dynimcs");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_pois(pChaiScriptInstance); }), "printf_pois");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_smds(pChaiScriptInstance); }), "printf_smds");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_comms(pChaiScriptInstance); }), "printf_comms");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_waypoints(pChaiScriptInstance); }), "printf_waypoints");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.priprintf_targetsntf(pChaiScriptInstance); }), "printf_targets");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_neighbors(pChaiScriptInstance); }), "printf_neighbors");
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf_eventvariables(pChaiScriptInstance); }), "printf_eventvariables");

#else
		pChaiScript->add(chaiscript::fun([pChaiScriptInstance](const AgentHandle& val) -> void {val.printf(pChaiScriptInstance); }), "print");
#endif
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.position(); }), "_position");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.position(E_MODE_PREV); }), "_position_prev_step");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.attitude(); }), "_attitude");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.attitude(E_MODE_PREV); }), "_attitude_prev_step");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.speed(); }), "_speed");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.speed(E_MODE_PREV); }), "_speed_prev_nonzero");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.collision_warning_valid(); }), "_collision_warning_valid");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.collision_warning_distance(); }), "_collision_warning_distance");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.collision_warning_azimuth(); }), "_collision_warning_azimuth");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.parent(); }), "_parent");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.parent(E_MODE_PREV); }), "_parent_prev_attach");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun(&AgentHandle::children), "_children");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->iffcode().toStdString();
		}), "_iffcode");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->entitySignature().toStdString();
		}), "_entitySignature");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentKey().toStdString();
		}), "_agentKey");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentKeyword().toStdString();
		}), "_agentKeyword");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentOffsetKey().toStdString();
		}), "_agentOffsetKey");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->asmKey().toStdString();
		}), "_asmKey");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentType().toStdString();
		}), "_agentType");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentName().toStdString();
		}), "_agentName");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentNameI18n().toStdString();
		}), "_agentNameI18n");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentDesc().toStdString();
		}), "_agentDesc");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING {
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentPath().toStdString();
		}), "_agentPath");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->asmParentPath().toStdString();
		}), "_asmParentPath");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRING{
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return "";
			}
			return handle.m_pAgent->agentLabel().toStdString();
		}), "_agentLabel");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle)->DATATYPE_STRINGS{
			DATATYPE_STRINGS RET;
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return RET;
			}
			auto clusterCodesjsa = handle.m_pAgent->clusterCodesjsa();
			RET.reserve(clusterCodesjsa.size());
			for (auto item : clusterCodesjsa)
			{
				RET.push_back(item.toStdString());
			}
			return RET;
		}), "_clusterCodesjsa");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.set_lifespan_status(E_AGENT_LIFESPAN_INVALID_STOP_STEP); }), "_stop");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.set_lifespan_status(E_AGENT_LIFESPAN_INVALID_STOP_STEP_CLEAR_RES); }), "_recycle");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& sourceAgentId) { return handle.destroy_by_physical_hit(sourceAgentId); }), "_destroy_by_physical_hit");
		//pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.set_lifespan_status(???); }), "_resume");
		//pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.set_lifespan_status(???); }), "_pause");
		//pChaiScript->add(chaiscript::fun(&AgentHandle::lifespan_status), "lifespan_status");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId, bool isAsParent) { return handle.attach(otherAgentId,isAsParent); }), "_attach");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId) { return handle.attach(otherAgentId); }), "_attach");
		pChaiScript->add(chaiscript::fun(&AgentHandle::move_children_attach_to_other), "_reattach");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) ->DATATYPE_ID {
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return 0;
			}
			return handle.m_pAgent->instagent_id();
		}), "_id");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& variable_name) ->DATATYPE_STRING {
			auto variable = handle.m_Variables.find(variable_name);
			if (variable == handle.m_Variables.end())
			{
				return "";
			}
			auto value = variable->second.get_variable<DATATYPE_STRING>();
			return value.has_value() ? value.value().get() : DATATYPE_STRING();
		}), "_get_string_variable");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& variable_name, const DATATYPE_STRING& value) ->DATATYPE_BOOL {
			auto variable = handle.m_Variables.find(variable_name);
			if (variable == handle.m_Variables.end() ||
				!variable->second.get_variable<DATATYPE_STRING>().has_value())
			{
				return false;
			}
			variable->second.set(value);
			return true;
		}), "_set_string_variable");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& action_keyword, const DATATYPE_ID& delay_time_out_ms) { return handle.trigger_action(action_keyword, delay_time_out_ms); }), "action_do");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& action_keyword) { return handle.trigger_action(action_keyword); }), "action_do");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_NUMERICAL& speed, const DATATYPE_ID& delay_time_out_ms) { return handle.trigger_speed(speed, delay_time_out_ms); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& speed, const DATATYPE_ID& delay_time_out_ms) { return handle.trigger_speed(speed, delay_time_out_ms); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_UINTEGER_32& speed, const DATATYPE_ID& delay_time_out_ms) { return handle.trigger_speed(speed, delay_time_out_ms); }), "_set_speed");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_NUMERICAL& speed, const DATATYPE_UINTEGER_32& delay_time_out_ms) { return handle.trigger_speed(speed, delay_time_out_ms); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& speed, const DATATYPE_UINTEGER_32& delay_time_out_ms) { return handle.trigger_speed(speed, delay_time_out_ms); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_UINTEGER_32& speed, const DATATYPE_UINTEGER_32& delay_time_out_ms) { return handle.trigger_speed(speed, delay_time_out_ms); }), "_set_speed");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_NUMERICAL& speed) { return handle.trigger_speed(speed); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& speed) { return handle.trigger_speed(speed); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_UINTEGER_32& speed) { return handle.trigger_speed(speed); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_INTEGER_32& speed) { return handle.trigger_speed(speed); }), "_set_speed");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////







		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_NUMERICAL& speed, const DATATYPE_UINTEGER_8& eventmode, const DATATYPE_ID& delay_time_out_ms) { return handle.trigger_speed(agentid, sensingmediaid, speed, (E_EVENT_MODE)eventmode, delay_time_out_ms); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_ID& speed, const DATATYPE_UINTEGER_8& eventmode, const DATATYPE_ID& delay_time_out_ms) { return handle.trigger_speed(agentid, sensingmediaid, speed, (E_EVENT_MODE)eventmode, delay_time_out_ms); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_UINTEGER_32& speed, const DATATYPE_UINTEGER_8& eventmode, const DATATYPE_ID& delay_time_out_ms) { return handle.trigger_speed(agentid, sensingmediaid, speed, (E_EVENT_MODE)eventmode, delay_time_out_ms); }), "_set_speed");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_NUMERICAL& speed, const DATATYPE_UINTEGER_8& eventmode) { return handle.trigger_speed(agentid, sensingmediaid, speed, (E_EVENT_MODE)eventmode, 0.0); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_ID& speed, const DATATYPE_UINTEGER_8& eventmode) { return handle.trigger_speed(agentid, sensingmediaid, speed, (E_EVENT_MODE)eventmode, 0.0); }), "_set_speed");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_UINTEGER_32& speed, const DATATYPE_UINTEGER_8& eventmode) { return handle.trigger_speed(agentid, sensingmediaid, speed, (E_EVENT_MODE)eventmode, 0.0); }), "_set_speed");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_ID& otherAgentId) { return handle.detach(dyn_keyword, wpk_keyword, otherAgentId); }), "_detach");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, bool bAppendTargetToWaypoint) { return handle.detach(dyn_keyword, wpk_keyword,0xFF, bAppendTargetToWaypoint); }), "_detach");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword) { return handle.detach(dyn_keyword, wpk_keyword); }), "_detach");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_WAYPOINT& waypoint, const DATATYPE_ID& otherAgentId, bool bAppendTargetToWaypoint) { return handle.detach(dyn_keyword, wpk_keyword, otherAgentId, bAppendTargetToWaypoint); }), "_detach");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_WAYPOINT& waypoint, bool bAppendTargetToWaypoint) { return handle.detach(dyn_keyword, wpk_keyword, 0xFF, bAppendTargetToWaypoint); }), "_detach");


		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_LOCATION& location, const DATATYPE_ID& otherAgentId) { return handle.detach_to_location(dyn_keyword, wpk_keyword, location, otherAgentId); }), "_detach");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_LOCATION& location) { return handle.detach_to_location(dyn_keyword, wpk_keyword, location); }), "_detach");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const E_DYN_SHIFT_OPTION& dyn_shift_option) { return handle.dyn_shift(dyn_keyword, wpk_keyword, dyn_shift_option); }), "dyn_shift");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword) { return handle.dyn_shift(dyn_keyword, wpk_keyword); }), "dyn_shift");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_NUMERICALS& params, bool immediately) { return handle.shift_mode(dyn_keyword, dyn_mode, params, immediately); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_NUMERICALS& params) { return handle.shift_mode(dyn_keyword, dyn_mode, params); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_STRING& params) { return handle.shift_mode(dyn_keyword, dyn_mode, params); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, bool immediately) { return handle.shift_mode(dyn_keyword, dyn_mode, DATATYPE_NUMERICALS(), immediately); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode) { return handle.shift_mode(dyn_keyword, dyn_mode); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& dyn_keyword) { return handle.dyn_mode(dyn_keyword); }), "dyn_mode");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.dyn_mode(); }), "dyn_mode");


		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.m_pAgent->current_total_distance(); }), "dyn_current_distance");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) { return handle.m_pAgent->summary_total_distance(); }), "dyn_total_distance");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle) ->DATATYPE_NUMERICAL {
			if (nullptr == handle.m_pAgent || !handle.m_prepared)
			{
				return 0.0;
			}
			double curdist = handle.m_pAgent->current_total_distance();
			double sumdist = handle.m_pAgent->summary_total_distance();
			if (sumdist > 1E-5) {
				return curdist / sumdist * 100.0;
			}
			return 0.0;
		}), "dyn_progress");

		pChaiScript->add(chaiscript::fun(&AgentHandle::navigating), "dyn_navigate");
		pChaiScript->add(chaiscript::fun(&AgentHandle::is_navigating), "dyn_is_navigating");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& oldworkingmode, const E_FMD_WKMD& newworkingmode,bool bex) { return handle.smd_create_by_tmpl_set_mode_ex(_fldkey, tmplmodsig_, oldworkingmode, newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& oldworkingmode, const E_FMD_WKMD& newworkingmode) { return handle.smd_create_by_tmpl_set_mode(_fldkey, tmplmodsig_, oldworkingmode, newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& _newworkingmode,bool btempl) { return handle.smd_create_by_tmpl(_fldkey, tmplmodsig_, _newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& _modsig, const E_FMD_WKMD& _newworkingmode) { return handle.smd_create_by(_fldkey, _modsig, _newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ID& modsig, const E_FMD_WKMD& newworkingmode) { return handle.smd_field_tmpl_create(otherAgentId, fldkey, tmplmodsig, modsig, newworkingmode); }), "smd_create");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun(&AgentHandle::is_contain_smd_create_by_tmpl), "smd_contains");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ID& modsig) { return handle.is_smd_field_tmpl_exist(otherAgentId, fldkey_, tmplmodsig_, modsig); }), "smd_exists");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& modsig) { return handle.is_smd_exist(modsig); }), "smd_exists");
		pChaiScript->add(chaiscript::fun(&AgentHandle::smd_ctrl), "smd_set_status");
		pChaiScript->add(chaiscript::fun(&AgentHandle::smd_update_workingmode), "smd_set_mode");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& newworkingmode) {
			//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
			if (!handle.m_pAgent || !handle.m_prepared || handle.m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
			{
				return false;
			}

			auto fldkey = QString::fromStdString(fldkey_);
			auto tmplmodsig = tmplmodsig_;
			auto tmplmodsigstr = QString::number(tmplmodsig);
			auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode);
			auto newwkmd = wkmd;
			bool bfiled_key = false;
			if (fldkey.startsWith("field_"))
			{
				bfiled_key = true;
			}

			ifldmd::InstFieldMedia* fldmd = nullptr;
			if (bfiled_key)
			{
				fldmd = handle.m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
			}
			else
			{
				fldmd = handle.m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
			}

			if (!fldmd)
			{
				return false;
			}
			auto smdlist = handle.m_pAgent->sensingmedia_indexes();
			auto sensingmedia_indexes_itor1 = smdlist.begin();
			while (sensingmedia_indexes_itor1 != smdlist.end())
			{
				const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = sensingmedia_indexes_itor1->first;
				ifldmd::InstSensingMedia* smd = handle.m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
				if (smd && smd->fieldmedia() == fldmd && smd->smdtmpl()->smdtmpl_key() == tmplmodsigstr)
				{
					smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
				}
				sensingmedia_indexes_itor1++;
			}
			return true;
		}), "smd_set_mode");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ID& modsig) { return handle.smd_field_tmpl_recycle(otherAgentId, fldkey_, tmplmodsig_, modsig); }), "smd_recycle");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& modsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis_, const E_FMD_WKMD& newworkingmode) { return handle.smd_operate_position(modsig, location, dis_, newworkingmode); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& modsig, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode) { return handle.smd_operate_orient(modsig, attitude, newworkingmode); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode) { return handle.smd_field_tmpl_operate_orient(fldkey, tmplmodsig, attitude, newworkingmode); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_NUMERICAL& radius) { return handle.smd_set_radius(fldkey_, tmplmodsig_, radius); }), "smd_scale_radius");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis, const E_FMD_WKMD& newworkingmode, const DATATYPE_ID& modsig) { return handle.smd_field_tmpl_operate_position(otherAgentId, fldkey, tmplmodsig, location, dis, newworkingmode, modsig); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis, const E_FMD_WKMD& newworkingmode) { return handle.smd_field_tmpl_operate_position(otherAgentId, fldkey, tmplmodsig, location, dis, newworkingmode); }), "smd_orient");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun(&AgentHandle::comm_upsert_contact), "comm_add_contact");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId) ->DATATYPE_NUMERICAL {
			//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
			if (!handle.m_pAgent || !handle.m_prepared)
			{
				return false;
			}

			auto& agntcnts = gaeacomm::AgentContacts::getInstance();
			auto agentIdStr = QString::number(handle.m_pAgent->agentId());
			auto otheragentIdStr = QString::number(otherAgentId);
			agntcnts.removeContactMutually(agentIdStr, otheragentIdStr);

			auto& comm = gaeacomm::GaeaComm::getInstance();
			auto connected = comm.isCommRoutingViable(agentIdStr, otheragentIdStr);

			return !connected;
		}), "comm_remove_contact");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& commStackUsage_, const DATATYPE_STRING& engineKeyedName_, const DATATYPE_STRING& frameTxt_) { return handle.commstack_send(otherAgentId, commStackUsage_, engineKeyedName_, frameTxt_); }), "comm_publish");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& otherAgentId, const DATATYPE_STRING& commStackUsage_, const DATATYPE_STRING& engineKeyedName_, const DATATYPE_STRING& frameTxt_) { return handle.commstack_send(otherAgentId, commStackUsage_, engineKeyedName_, frameTxt_); }), "comm_publish");

		pChaiScript->add(chaiscript::fun(static_cast<bool(AgentHandle::*)(const DATATYPE_ID&, const DATATYPE_STRING&, const DATATYPE_STRING&, const DATATYPE_STRING&)>(&AgentHandle::comm_send)), "comm_control");
		pChaiScript->add(chaiscript::fun(static_cast<bool(AgentHandle::*)(const DATATYPE_ID&, const DATATYPE_STRING&, const DATATYPE_STRING&, const DATATYPE_ID&)>(&AgentHandle::comm_send)), "comm_control");
		pChaiScript->add(chaiscript::fun(static_cast<bool(AgentHandle::*)(const DATATYPE_ID&, const DATATYPE_STRING&, const DATATYPE_STRING&, const DATATYPE_NUMERICAL&)>(&AgentHandle::comm_send)), "comm_control");
		pChaiScript->add(chaiscript::fun(static_cast<bool(AgentHandle::*)(const DATATYPE_ID&, const DATATYPE_STRING&, const DATATYPE_STRING&, const DATATYPE_POSITION&)>(&AgentHandle::comm_send)), "comm_control");
		pChaiScript->add(chaiscript::fun(static_cast<bool(AgentHandle::*)(const DATATYPE_ID&, const DATATYPE_STRING&, const DATATYPE_STRING&, const DATATYPE_LOCATION&)>(&AgentHandle::comm_send)), "comm_control");
		pChaiScript->add(chaiscript::fun(static_cast<bool(AgentHandle::*)(const DATATYPE_ID&, const DATATYPE_STRING&, const DATATYPE_STRING&, const DATATYPE_WAYPOINT&)>(&AgentHandle::comm_send)), "comm_control");
		pChaiScript->add(chaiscript::fun(static_cast<bool(AgentHandle::*)(const DATATYPE_ID&, const DATATYPE_STRING&, const DATATYPE_STRING&, const DATATYPE_WAYPOINTS&)>(&AgentHandle::comm_send)), "comm_control");

		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& messagecode, const DATATYPE_ID mode, const DATATYPE_STRINGS& param_names, const DATATYPE_NUMERICALS& param_values) { return handle.dispatch_custom_msg_frame(messagecode, mode, param_names, param_values); }), "utils_forward");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& messagecode, const DATATYPE_ID mode, const DATATYPE_STRINGS& param_names) { return handle.dispatch_custom_msg_frame(messagecode, mode, param_names); }), "utils_forward");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun(&AgentHandle::neighbors_update), "neighbors_update");
		pChaiScript->add(chaiscript::fun(&AgentHandle::get_neighbors), "neighborids");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun(&AgentHandle::targets_update), "targets_update");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun(&AgentHandle::get_targets), "targetids");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& targethandingid_, const DATATYPE_STRING& followagentId) ->bool {
			QString targethandingid = QString::fromStdString(targethandingid_);
			std::vector<quint64> handling_agent_ids;
			DATATYPE_ID followhandleagentid = QString::fromStdString(followagentId).toULongLong();
			handling_agent_ids.push_back(followhandleagentid);
			std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
			gaeacomm::LocationInformationBase agentlocation;

			auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followhandleagentid);
			if (agent)
			{
				double lon = 0.0;
				double lat = 0.0;
				double hgt = 0.0;

				double roll = 0.0;
				double pitch = 0.0;
				double azimuth = 0.0;
				int ref = 0;
				agent->position(lon, lat, hgt, ref);
				agent->attitude(roll, pitch, azimuth);
				agentlocation = gaeacomm::LocationInformationBase{ lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true };
			}
			handling_agent_locations.push_back(std::move(agentlocation));
			int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
			QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
			auto targethandinglist = targethandingid_val.split("_");
			bool bAppend = false;
			if (targethandinglist.size() == 2)
			{
				DATATYPE_ID targetagentid = targethandinglist.at(0).toULongLong();
				gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetagentid, targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, false, false);
				bAppend = handle.targets_append_handler(targethandingid_,targetagentid, followhandleagentid);
			}
			return bAppend;
		}), "targets_append_handler");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& targethandingid_, const DATATYPE_ID& followhandleagentid) ->bool {

			QString targethandingid = QString::fromStdString(targethandingid_);
			std::vector<quint64> handling_agent_ids;
			handling_agent_ids.push_back(followhandleagentid);
			std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
			gaeacomm::LocationInformationBase agentlocation;

			auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followhandleagentid);
			if (agent)
			{
				double lon = 0.0;
				double lat = 0.0;
				double hgt = 0.0;

				double roll = 0.0;
				double pitch = 0.0;
				double azimuth = 0.0;
				int ref = 0;
				agent->position(lon, lat, hgt, ref);
				agent->attitude(roll, pitch, azimuth);
				agentlocation = gaeacomm::LocationInformationBase{ lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true };
			}
			handling_agent_locations.push_back(std::move(agentlocation));
			int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
			QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
			auto targethandinglist = targethandingid_val.split("_");
			bool bAppend = false;
			if (targethandinglist.size() == 2)
			{
				DATATYPE_ID targetagentid = targethandinglist.at(0).toULongLong();
				gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetagentid, targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, false, false);
				bAppend = handle.targets_append_handler(targethandingid_,targetagentid, followhandleagentid);
			}
			return bAppend;
		}), "targets_append_handler");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& targetagentid, const DATATYPE_STRING& followhandleagentid) ->bool {
			return handle.targets_remove_handler(QString::fromStdString(targetagentid).toULongLong(), QString::fromStdString(followhandleagentid).toULongLong()); 
		}), "targets_remove_handler");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& targetagentid, const DATATYPE_ID& followhandleagentid) ->bool {
			return handle.targets_remove_handler(targetagentid, followhandleagentid); 
		}), "targets_remove_handler");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& targetIdStr) ->bool {
			return handle.targets_clear_handler(QString::fromStdString(targetIdStr).toULongLong());
		}), "targets_clear_handler");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& targetId) ->bool {
			return handle.targets_clear_handler(targetId);
		}), "targets_clear_handler");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& targetIdStr) ->DATATYPE_IDS {
			return handle.targets_handlers(QString::fromStdString(targetIdStr).toULongLong()); 
		}), "targets_handlers");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& targetId) ->DATATYPE_IDS {
			return handle.targets_handlers(targetId); 
		}), "targets_handlers");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun(&AgentHandle::targets_clear), "targets_clear");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& targetIdStr) ->DATATYPE_LOCATION {
			return handle.targets_location(QString::fromStdString(targetIdStr).toULongLong());
		}), "targets_location");
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_ID& targetId) ->DATATYPE_LOCATION {
			return handle.targets_location(targetId);
		}), "targets_location");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& poikwd) ->DATATYPE_ID {
			if (!handle.m_pAgent || !handle.m_prepared)
			{
				return 0;
			}
			auto poi = handle.m_pAgent->poi_or_null_by_keyword(QString::fromStdString(poikwd));
			if (!poi) 
			{
				return 0;
			}
			auto keylist = poi->poiKey().split("_");
			iagnt::AgentIdType occupy_agent_id = 0;
			if (keylist.size() == 2)
			{
				uint64_t poiid = keylist.at(1).toULongLong();
				occupy_agent_id = handle.m_pAgent->get_event_occupy_agent_id(poiid);
			}
			return occupy_agent_id;
		}), "poi_get_space_occupy_agent");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& poikwd,const DATATYPE_ID& occupy_agent_id) ->DATATYPE_BOOL {
			if (!handle.m_pAgent || !handle.m_prepared)
			{
				return false;
			}
			auto poi = handle.m_pAgent->poi_or_null_by_keyword(QString::fromStdString(poikwd));
			if (!poi)
			{
				return false;
			}
			auto keylist = poi->poiKey().split("_");
			if (keylist.size() == 2)
			{
				uint64_t poiid = keylist.at(1).toULongLong();
				handle.m_pAgent->set_event_occupy_agent_id(poiid, occupy_agent_id);
				return true;
			}
			return false;
		}), "poi_set_space_occupy_agent");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& poikwd, const DATATYPE_ID& occupy_agent_id) ->DATATYPE_BOOL {
			if (!handle.m_pAgent || !handle.m_prepared)
			{
				return false;
			}
			auto poi = handle.m_pAgent->poi_or_null_by_keyword(QString::fromStdString(poikwd));
			if (!poi)
			{
				return false;
			}
			auto keylist = poi->poiKey().split("_");
			if (keylist.size() == 2)
			{
				uint64_t poiid = keylist.at(1).toULongLong();
				handle.m_pAgent->remove_event_occupy_agent_id(poiid, occupy_agent_id);
				return true;
			}
			return false;
		}), "poi_remove_space_occupy_agent");


		pChaiScript->add(chaiscript::fun([](AgentHandle& handle, const DATATYPE_STRING& poikey, const DATATYPE_STRING& poikwd) ->DATATYPE_BOOL {
			if (!handle.m_pAgent || !handle.m_prepared)
			{
				return false;
			}
			auto poi = handle.m_pAgent->poi_or_null_by_keyword(QString::fromStdString(poikwd));
			if (!poi)
			{
				return false;
			}
			if(poi->poiKey().toStdString() == poikey)
			{
				return true;
			}
			return false;
		}), "poi_is_matching_keyword");


		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#if 0

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->position(); }), "_position");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->position(E_MODE_PREV); }), "_position_prev_step");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->attitude(); }), "_attitude");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->attitude(E_MODE_PREV); }), "_attitude_prev_step");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->speed(); }), "_speed");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->speed(E_MODE_PREV); }), "_speed_prev_nonzero");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->parent(); }), "_parent");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->parent(E_MODE_PREV); }), "_parent_prev_attach");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return ""; 
			}
				return handle->m_pAgent->iffcode().toStdString(); 
		}), "_iffcode");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return ""; 
			}
				return handle->m_pAgent->entitySignature().toStdString(); 
		}), "_entitySignature");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentKey().toStdString();
		}), "_agentKey");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentKeyword().toStdString();
		}), "_agentKeyword");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {\
			if (nullptr == handle->m_pAgent || !handle->m_prepared)\
			{\
				return ""; \
			}\
				return handle->m_pAgent->agentOffsetKey().toStdString(); \
		}), "_agentOffsetKey");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->asmKey().toStdString();
		}), "_asmKey");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentType().toStdString();
		}), "_agentType");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentName().toStdString();
		}), "_agentName");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentNameI18n().toStdString();
		}), "_agentNameI18n");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentDesc().toStdString();
		}), "_agentDesc");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentPath().toStdString();
		}), "_agentPath");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->asmParentPath().toStdString();
		}), "_asmParentPath");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRING {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return "";
			}
			return handle->m_pAgent->agentLabel().toStdString();
		}), "_agentLabel");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle)->DATATYPE_STRINGS {
			DATATYPE_STRINGS RET;
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return RET;
			}
			auto clusterCodesjsa = handle->m_pAgent->clusterCodesjsa();
			RET.reserve(clusterCodesjsa.size());
			for (auto item : clusterCodesjsa)
			{
				RET.push_back(item.toStdString());
			}
			return RET;
		}), "_clusterCodesjsa");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->set_lifespan_status(E_AGENT_LIFESPAN_INVALID_STOP_STEP); }), "_stop");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->set_lifespan_status(E_AGENT_LIFESPAN_INVALID_STOP_STEP_CLEAR_RES); }), "_recycle");
		//pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->set_lifespan_status(???); }), "_resume");
		//pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->set_lifespan_status(???); }), "_pause");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId, bool isAsParent) { return handle->attach(otherAgentId, isAsParent); }), "_attach");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId) { return handle->attach(otherAgentId); }), "_attach");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) ->DATATYPE_ID {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return 0;
			}
			return handle->m_pAgent->instagent_id();
		}), "_id");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& sourceAgentId) {
			return handle && handle->destroy_by_physical_hit(sourceAgentId);
		}), "_destroy_by_physical_hit");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& variable_name) ->DATATYPE_STRING {
			if (!handle)
			{
				return "";
			}
			auto variable = handle->m_Variables.find(variable_name);
			if (variable == handle->m_Variables.end())
			{
				return "";
			}
			auto value = variable->second.get_variable<DATATYPE_STRING>();
			return value.has_value() ? value.value().get() : DATATYPE_STRING();
		}), "_get_string_variable");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& variable_name, const DATATYPE_STRING& value) ->DATATYPE_BOOL {
			if (!handle)
			{
				return false;
			}
			auto variable = handle->m_Variables.find(variable_name);
			if (variable == handle->m_Variables.end() ||
				!variable->second.get_variable<DATATYPE_STRING>().has_value())
			{
				return false;
			}
			variable->second.set(value);
			return true;
		}), "_set_string_variable");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& action_keyword, const DATATYPE_ID& delay_time_out_ms) { return handle->trigger_action(action_keyword, delay_time_out_ms); }), "action_do");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& action_keyword) { return handle->trigger_action(action_keyword); }), "action_do");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_NUMERICAL& speed, const DATATYPE_ID& delay_time_out_ms) { return handle->trigger_speed(speed, delay_time_out_ms); }), "_set_speed");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& speed, const DATATYPE_ID& delay_time_out_ms) { return handle->trigger_speed(speed, delay_time_out_ms); }), "_set_speed");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_NUMERICAL& speed) { return handle->trigger_speed(speed); }), "_set_speed");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& speed) { return handle->trigger_speed(speed); }), "_set_speed");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_ID& otherAgentId) { return handle->detach(dyn_keyword, wpk_keyword, otherAgentId); }), "_detach");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, bool bAppendTargetToWaypoint) { return handle->detach(dyn_keyword, wpk_keyword, 0xFF, bAppendTargetToWaypoint); }), "_detach");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword) { return handle->detach(dyn_keyword, wpk_keyword); }), "_detach");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_WAYPOINT& waypoint, const DATATYPE_ID& otherAgentId, bool bAppendTargetToWaypoint) { return handle->detach(dyn_keyword, wpk_keyword, otherAgentId, bAppendTargetToWaypoint); }), "_detach");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_WAYPOINT& waypoint, bool bAppendTargetToWaypoint) { return handle->detach(dyn_keyword, wpk_keyword, 0xFF, bAppendTargetToWaypoint); }), "_detach");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_LOCATION& location, const DATATYPE_ID& otherAgentId) { return handle->detach_to_location(dyn_keyword, wpk_keyword, location, otherAgentId); }), "_detach");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_LOCATION& location) { return handle->detach_to_location(dyn_keyword, wpk_keyword, location); }), "_detach");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const E_DYN_SHIFT_OPTION& dyn_shift_option) { return handle->dyn_shift(dyn_keyword, wpk_keyword, dyn_shift_option); }), "dyn_shift");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword) { return handle->dyn_shift(dyn_keyword, wpk_keyword); }), "dyn_shift");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_NUMERICALS& params, bool immediately) { return handle->shift_mode(dyn_keyword, dyn_mode, params, immediately); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_NUMERICALS& params) { return handle->shift_mode(dyn_keyword, dyn_mode, params); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_STRING& params) { return handle->shift_mode(dyn_keyword, dyn_mode, params); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, bool immediately) { return handle->shift_mode(dyn_keyword, dyn_mode, DATATYPE_NUMERICALS(), immediately); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode) { return handle->shift_mode(dyn_keyword, dyn_mode); }), "dyn_set_mode");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& dyn_keyword) { return handle->dyn_mode(dyn_keyword); }), "dyn_mode");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->dyn_mode(); }), "dyn_mode");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->m_pAgent->current_total_distance(); }), "dyn_current_distance");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) { return handle->m_pAgent->summary_total_distance(); }), "dyn_total_distance");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle) ->DATATYPE_NUMERICAL {
			if (nullptr == handle->m_pAgent || !handle->m_prepared)
			{
				return 0.0;
			}
			double curdist = handle->m_pAgent->current_total_distance();
			double sumdist = handle->m_pAgent->summary_total_distance();
			if (sumdist > 1E-5) {
				return curdist / sumdist * 100.0;
			}
			return 0.0;
		}), "dyn_progress");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& oldworkingmode, const E_FMD_WKMD& newworkingmode, bool bex) { return handle->smd_create_by_tmpl_set_mode_ex(_fldkey, tmplmodsig_, oldworkingmode, newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& oldworkingmode, const E_FMD_WKMD& newworkingmode) { return handle->smd_create_by_tmpl_set_mode(_fldkey, tmplmodsig_, oldworkingmode, newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& _newworkingmode, bool btempl) { return handle->smd_create_by_tmpl(_fldkey, tmplmodsig_, _newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& _fldkey, const DATATYPE_ID& _modsig, const E_FMD_WKMD& _newworkingmode) { return handle->smd_create_by(_fldkey, _modsig, _newworkingmode); }), "smd_create");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ID& modsig, const E_FMD_WKMD& newworkingmode) { return handle->smd_field_tmpl_create(otherAgentId, fldkey, tmplmodsig, modsig, newworkingmode); }), "smd_create");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ID& modsig) { return handle->is_smd_field_tmpl_exist(otherAgentId, fldkey_, tmplmodsig_, modsig); }), "smd_exists");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& modsig) { return handle->is_smd_exist(modsig); }), "smd_exists");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const E_FMD_WKMD& newworkingmode) {
			//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
			if (!handle->m_pAgent || !handle->m_prepared || handle->m_pAgent->lifespan_status() != iagnt::AgentLifeSpanWorking)
			{
				return false;
			}

			auto fldkey = QString::fromStdString(fldkey_);
			auto tmplmodsig = tmplmodsig_;
			auto tmplmodsigstr = QString::number(tmplmodsig);
			auto wkmd = static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newworkingmode);
			auto newwkmd = wkmd;
			bool bfiled_key = false;
			if (fldkey.startsWith("field_"))
			{
				bfiled_key = true;
			}

			ifldmd::InstFieldMedia* fldmd = nullptr;
			if (bfiled_key)
			{
				fldmd = handle->m_pAgent->fieldmedia_or_null_by_fieldkey(fldkey);
			}
			else
			{
				fldmd = handle->m_pAgent->fieldmedia_or_null_by_fieldkeyword(fldkey);
			}

			if (!fldmd)
			{
				return false;
			}
			auto smdlist = handle->m_pAgent->sensingmedia_indexes();
			auto sensingmedia_indexes_itor1 = smdlist.begin();
			while (sensingmedia_indexes_itor1 != smdlist.end())
			{
				const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = sensingmedia_indexes_itor1->first;
				ifldmd::InstSensingMedia* smd = handle->m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
				if (smd && smd->fieldmedia() == fldmd && smd->smdtmpl()->smdtmpl_key() == tmplmodsigstr)
				{
					smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
				}
				sensingmedia_indexes_itor1++;
			}
			return true;
		}), "smd_set_mode");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_ID& modsig) { return handle->smd_field_tmpl_recycle(otherAgentId, fldkey_, tmplmodsig_, modsig); }), "smd_recycle");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& modsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis_, const E_FMD_WKMD& newworkingmode) { return handle->smd_operate_position(modsig, location, dis_, newworkingmode); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& modsig, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode) { return handle->smd_operate_orient(modsig, attitude, newworkingmode); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode) { return handle->smd_field_tmpl_operate_orient(fldkey, tmplmodsig, attitude, newworkingmode); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis, const E_FMD_WKMD& newworkingmode, const DATATYPE_ID& modsig) { return handle->smd_field_tmpl_operate_position(otherAgentId, fldkey, tmplmodsig, location, dis, newworkingmode, modsig); }), "smd_orient");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis, const E_FMD_WKMD& newworkingmode) { return handle->smd_field_tmpl_operate_position(otherAgentId, fldkey, tmplmodsig, location, dis, newworkingmode); }), "smd_orient");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId) ->DATATYPE_NUMERICAL {
			//std::cout << "[" << __FILE__ << ":" << __LINE__ << "] " << __FUNCTION__ << " " << __func__ << std::endl;
			if (!handle->m_pAgent || !handle->m_prepared)
			{
				return false;
			}

			auto& agntcnts = gaeacomm::AgentContacts::getInstance();
			auto agentIdStr = QString::number(handle->m_pAgent->agentId());
			auto otheragentIdStr = QString::number(otherAgentId);
			agntcnts.removeContactMutually(agentIdStr, otheragentIdStr);

			auto& comm = gaeacomm::GaeaComm::getInstance();
			auto connected = comm.isCommRoutingViable(agentIdStr, otheragentIdStr);

			return !connected;
		}), "comm_remove_contact");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& commStackUsage_, const DATATYPE_STRING& engineKeyedName_, const DATATYPE_STRING& frameTxt_) { return handle->commstack_send(otherAgentId, commStackUsage_, engineKeyedName_, frameTxt_); }), "comm_publish");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& otherAgentId, const DATATYPE_STRING& commStackUsage_, const DATATYPE_STRING& engineKeyedName_, const DATATYPE_STRING& frameTxt_) { return handle->commstack_send(otherAgentId, commStackUsage_, engineKeyedName_, frameTxt_); }), "comm_publish");

		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& messagecode, const DATATYPE_ID mode, const DATATYPE_STRINGS& param_names, const DATATYPE_NUMERICALS& param_values) { return handle->dispatch_custom_msg_frame(messagecode, mode, param_names, param_values); }), "utils_forward");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& messagecode, const DATATYPE_ID mode, const DATATYPE_STRINGS& param_names) { return handle->dispatch_custom_msg_frame(messagecode, mode, param_names); }), "utils_forward");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& targethandingid_, const DATATYPE_STRING& followagentId) ->bool {
			QString targethandingid = QString::fromStdString(targethandingid_);
			std::vector<quint64> handling_agent_ids;
			DATATYPE_ID followhandleagentid = QString::fromStdString(followagentId).toULongLong();
			handling_agent_ids.push_back(followhandleagentid);
			std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
			gaeacomm::LocationInformationBase agentlocation;

			auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followhandleagentid);
			if (agent)
			{
				double lon = 0.0;
				double lat = 0.0;
				double hgt = 0.0;

				double roll = 0.0;
				double pitch = 0.0;
				double azimuth = 0.0;
				int ref = 0;
				agent->position(lon, lat, hgt, ref);
				agent->attitude(roll, pitch, azimuth);
				agentlocation = gaeacomm::LocationInformationBase{ lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true };
			}
			handling_agent_locations.push_back(std::move(agentlocation));
			int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
			QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
			auto targethandinglist = targethandingid_val.split("_");
			bool bAppend = false;
			if (targethandinglist.size() == 2)
			{
				DATATYPE_ID targetagentid = targethandinglist.at(0).toULongLong();
				gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetagentid, targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, false, false);
				bAppend = handle->targets_append_handler(targethandingid_, targetagentid, followhandleagentid);
			}
			return bAppend;
		}), "targets_append_handler");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& targethandingid_, const DATATYPE_ID& followhandleagentid) ->bool {

			QString targethandingid = QString::fromStdString(targethandingid_);
			std::vector<quint64> handling_agent_ids;
			handling_agent_ids.push_back(followhandleagentid);
			std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
			gaeacomm::LocationInformationBase agentlocation;

			auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followhandleagentid);
			if (agent)
			{
				double lon = 0.0;
				double lat = 0.0;
				double hgt = 0.0;

				double roll = 0.0;
				double pitch = 0.0;
				double azimuth = 0.0;
				int ref = 0;
				agent->position(lon, lat, hgt, ref);
				agent->attitude(roll, pitch, azimuth);
				agentlocation = gaeacomm::LocationInformationBase{ lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true };
			}
			handling_agent_locations.push_back(std::move(agentlocation));
			int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
			QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
			auto targethandinglist = targethandingid_val.split("_");
			bool bAppend = false;
			if (targethandinglist.size() == 2)
			{
				DATATYPE_ID targetagentid = targethandinglist.at(0).toULongLong();
				gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetagentid, targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, false, false);
				bAppend = handle->targets_append_handler(targethandingid_, targetagentid, followhandleagentid);
			}
			return bAppend;
		}), "targets_append_handler");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& targetagentid, const DATATYPE_STRING& followhandleagentid) ->bool {
			return handle->targets_remove_handler(QString::fromStdString(targetagentid).toULongLong(), QString::fromStdString(followhandleagentid).toULongLong());
		}), "targets_remove_handler");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& targetagentid, const DATATYPE_ID& followhandleagentid) ->bool {
			return handle->targets_remove_handler(targetagentid, followhandleagentid);
		}), "targets_remove_handler");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& targetIdStr) ->bool {
			return handle->targets_clear_handler(QString::fromStdString(targetIdStr).toULongLong());
		}), "targets_clear_handler");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& targetId) ->bool {
			return handle->targets_clear_handler(targetId);
		}), "targets_clear_handler");

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& targetIdStr) ->DATATYPE_IDS {
			return handle->targets_handlers(QString::fromStdString(targetIdStr).toULongLong());
		}), "targets_handlers");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& targetId) ->DATATYPE_IDS {
			return handle->targets_handlers(targetId);
		}), "targets_handlers");
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_STRING& targetIdStr) ->DATATYPE_LOCATION {
			return handle->targets_location(QString::fromStdString(targetIdStr).toULongLong());
		}), "targets_location");
		pChaiScript->add(chaiscript::fun([](std::shared_ptr<VariablesSpace::AgentHandle>& handle, const DATATYPE_ID& targetId) ->DATATYPE_LOCATION {
			return handle->targets_location(targetId);
		}), "targets_location");

#endif
	}



	// 向ChaiScript解释器注册代理函数
	void AgentHandle::registerDtoFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance)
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
		//注册数据类型DTO0
#define REGISTER_DTO_TO_SCRIPT(VARTYPE)\
		pChaiScript->add(chaiscript::fun([](const VARTYPE& val) -> std::string { return AgentHandle::parse_object_to_string(val); }), "parse_object_to_string");\
		pChaiScript->add(chaiscript::fun([](const std::string& varDefault, VARTYPE& obj) -> void { AgentHandle::parse_string_to_object_ex(varDefault, obj); }), "parse_string_to_object");\

		REGISTER_DTO_TO_SCRIPT(DATATYPE_BOOL);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_CHAR);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_INTEGER_8);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_INTEGER_16);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_INTEGER_32);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_UINTEGER_8);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_UINTEGER_16);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_UINTEGER_32);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_INTEGER);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_ID);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_NUMERICAL);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_STRING);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_POSITION);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_LOCATION);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_ATTITUDE);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_WAYPOINT);


		REGISTER_DTO_TO_SCRIPT(DATATYPE_BOOLS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_CHARS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_BYTES);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_NUMERICALS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_INTEGERS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_IDS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_STRINGS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_POSITIONS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_LOCATIONS);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_ATTITUDES);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_WAYPOINTS);

		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2b);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2C);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2S);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2I8);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2I16);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2I32);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2I64);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2U8);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2U16);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2U32);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2ID);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2N);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2P);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2L);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2A);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_S2W);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2b);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2C);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2S);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2I8);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2I16);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2I32);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2I64);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2U8);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2U16);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2U32);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2ID);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2N);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2P);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2L);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2A);
		REGISTER_DTO_TO_SCRIPT(DATATYPE_MAP_I2W);
	}

	void AgentHandle::targets_update()
	{
		if (nullptr == m_pAgent || !m_prepared)
		{
			return;
		}
		//////////////////////////////////////////////////////////////////////
		std::set<UINT64> retagenytids;
		std::vector<UINT64> queryagentids;
		queryagentids.push_back(this->m_pAgent->instagent_id());
		AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS sensingconnectitones = gaeacomm::GaeaComm::getInstance().conn_channel().getSensingConnectiones(queryagentids);

		auto sensingconnectitones_itor = sensingconnectitones.cbegin();
		while (sensingconnectitones_itor != sensingconnectitones.cend())
		{
			const MODSIG_AGENTA_SENSINGCONNCTIONS& modsig_hashmap_val = sensingconnectitones_itor->second;
			for (auto modsigitor = modsig_hashmap_val.cbegin(); modsigitor != modsig_hashmap_val.cend(); modsigitor++)
			{
				const AGENTA_SENSINGCONNCTIONS& aidscs = modsigitor->second;
				for (auto aidscs_itor = aidscs.cbegin(); aidscs_itor != aidscs.cend(); aidscs_itor++)
				{
					const gaeacomm::SensingConnection& sc = aidscs_itor->second;
					if ((sc.bvalid_ == E_EVENT_MODE_REMOVE) ? false : true)
					{
						retagenytids.insert(sc.agnt_aid_);
					}
				}
			}
			sensingconnectitones_itor++;
		}

		auto retagenytids_itor = retagenytids.begin();
		while (retagenytids_itor != retagenytids.end())
		{
			const UINT64& id = *retagenytids_itor;
			
			if (m_Targets.find(id) == m_Targets.end())
			{
				m_Targets.insert(std::make_pair(id, DATATYPE_MAP_I2S()));
			}
			retagenytids_itor++;
		}
	}


	DATATYPE_IDS AgentHandle::get_targets()
	{
		DATATYPE_IDS targets;
		if (nullptr == m_pAgent || !m_prepared)
		{
			return targets;
		}

		targets.reserve(m_Targets.size());
		auto itor = m_Targets.begin();
		while (itor != m_Targets.end())
		{
			targets.push_back(itor->first);
			itor++;
		}
		return targets;
	}

	bool AgentHandle::targets_append_handler(const DATATYPE_STRING& targetagentidStr, const DATATYPE_ID& targetagentid, const DATATYPE_ID& followhandleagentid)
	{
		if (nullptr == m_pAgent || !m_prepared)
		{
			return false;
		}
		targets_update();
		auto itor = m_Targets.find(targetagentid);
		if (itor != m_Targets.end())
		{
			DATATYPE_MAP_I2S& handlers = itor->second;
			if (handlers.find(followhandleagentid) == handlers.end())
			{
				handlers.insert(std::make_pair(followhandleagentid, targetagentidStr));
			}
			return true;
		}
		else
		{
			DATATYPE_MAP_I2S handlers;
			if (handlers.find(followhandleagentid) == handlers.end())
			{
				handlers.insert(std::make_pair(followhandleagentid, targetagentidStr));
			}
			m_Targets.insert(std::make_pair(targetagentid, handlers));
			return true;
		}
		return false;
	}

	bool AgentHandle::targets_remove_handler(const DATATYPE_ID& targetagentid, const DATATYPE_ID& followhandleagentid)
	{
		if (nullptr == m_pAgent || !m_prepared)
		{
			return false;
		}
		auto itor = m_Targets.find(targetagentid);
		if (itor != m_Targets.end())
		{
			DATATYPE_MAP_I2S& handlers = itor->second;
			auto handlers_itor = handlers.find(followhandleagentid);
			if (handlers_itor != handlers.end())
			{
				DATATYPE_STRING& targethandingid_ = handlers_itor->second;
				if(!targethandingid_.empty())
				{
					QString targethandingid = QString::fromStdString(targethandingid_);
					std::vector<quint64> handling_agent_ids;
					handling_agent_ids.push_back(followhandleagentid);

					std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
					gaeacomm::LocationInformationBase agentlocation;

					auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followhandleagentid);
					if (agent)
					{
						double lon = 0.0;
						double lat = 0.0;
						double hgt = 0.0;

						double roll = 0.0;
						double pitch = 0.0;
						double azimuth = 0.0;
						int ref = 0;
						agent->position(lon, lat, hgt, ref);
						agent->attitude(roll, pitch, azimuth);
						agentlocation = gaeacomm::LocationInformationBase{ lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true };
					}
					handling_agent_locations.push_back(std::move(agentlocation));
					int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
					QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
					auto targethandinglist = targethandingid_val.split("_");
					if (targethandinglist.size() == 2)
					{
						DATATYPE_ID targetagentid_EX = targethandinglist.at(0).toULongLong();
						if (targetagentid_EX == targetagentid)
						{
							gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetagentid, targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, true, false);
						}
					}
				}
				handlers.erase(handlers_itor);
				return true;
			}
		}
		return false;
	}
	DATATYPE_LOCATION AgentHandle::targets_location(const DATATYPE_ID& targetagentid)
	{
		DATATYPE_LOCATION location;
		if (nullptr == m_pAgent || !m_prepared)
		{
			return location;
		}
		std::vector<double> location_ = gaeacomm::GaeaComm::getInstance().conn_channel().target_mean_location(m_pAgent->instagent_id(),m_pAgent->iffcode().toStdString(), targetagentid);
		location.lon = location_[0];
		location.lat = location_[1];
		location.hgt = location_[2];
		location.ref = location_[3];
		location.sim_timestamp = location_[4];
		return location;
	}

	DATATYPE_IDS AgentHandle::targets_handlers(const DATATYPE_ID& targetagentid)
	{
		DATATYPE_IDS handlerids;
		if (nullptr == m_pAgent || !m_prepared)
		{
			return handlerids;
		}
		auto itor = m_Targets.find(targetagentid);
		if (itor != m_Targets.end())
		{
			DATATYPE_MAP_I2S& handlers = itor->second;
			handlerids.reserve(handlers.size());
			auto handlers_itor = handlers.begin();
			while (handlers_itor != handlers.end())
			{
				handlerids.push_back(handlers_itor->first);
				handlers_itor++;
			}
		}
		return handlerids;
	}

	bool AgentHandle::targets_clear_handler(const DATATYPE_ID& targetagentid)
	{
		if (nullptr == m_pAgent || !m_prepared)
		{
			return false;
		}
		auto itor = m_Targets.find(targetagentid);
		if (itor != m_Targets.end())
		{
			DATATYPE_MAP_I2S& handlers = itor->second;
			auto handlers_itor = handlers.begin();
			while (handlers_itor != handlers.end())
			{
				const DATATYPE_ID& followhandleagentid = handlers_itor->first;
				const DATATYPE_STRING& targethandingid_ = handlers_itor->second;
				if (!targethandingid_.empty())
				{
					QString targethandingid = QString::fromStdString(targethandingid_);
					std::vector<quint64> handling_agent_ids;
					handling_agent_ids.push_back(followhandleagentid);

					std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
					gaeacomm::LocationInformationBase agentlocation;

					auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followhandleagentid);
					if (agent)
					{
						double lon = 0.0;
						double lat = 0.0;
						double hgt = 0.0;

						double roll = 0.0;
						double pitch = 0.0;
						double azimuth = 0.0;
						int ref = 0;
						agent->position(lon, lat, hgt, ref);
						agent->attitude(roll, pitch, azimuth);
						agentlocation = gaeacomm::LocationInformationBase{ lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true };
					}
					handling_agent_locations.push_back(std::move(agentlocation));
					int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
					QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
					auto targethandinglist = targethandingid_val.split("_");
					if (targethandinglist.size() == 2)
					{
						DATATYPE_ID targetagentid_EX = targethandinglist.at(0).toULongLong();
						if (targetagentid_EX == targetagentid)
						{
							gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetagentid, targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, true, false);
						}
					}
				}
				handlers_itor++;
			}
			m_Targets.erase(itor);
			return true;
		}
		return false;
	}

	bool AgentHandle::targets_clear()
	{
		if (nullptr == m_pAgent || !m_prepared)
		{
			return false;
		}

		auto itor = m_Targets.begin();
		while (itor != m_Targets.end())
		{
			DATATYPE_MAP_I2S& handlers = itor->second;
			auto handlers_itor = handlers.begin();
			while (handlers_itor != handlers.end())
			{
				const DATATYPE_ID& followhandleagentid = handlers_itor->first;
				const DATATYPE_STRING& targethandingid_ = handlers_itor->second;
				if (!targethandingid_.empty())
				{
					QString targethandingid = QString::fromStdString(targethandingid_);
					std::vector<quint64> handling_agent_ids;
					handling_agent_ids.push_back(followhandleagentid);

					std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
					gaeacomm::LocationInformationBase agentlocation;

					auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followhandleagentid);
					if (agent)
					{
						double lon = 0.0;
						double lat = 0.0;
						double hgt = 0.0;

						double roll = 0.0;
						double pitch = 0.0;
						double azimuth = 0.0;
						int ref = 0;
						agent->position(lon, lat, hgt, ref);
						agent->attitude(roll, pitch, azimuth);
						agentlocation = gaeacomm::LocationInformationBase{ lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true };
					}
					handling_agent_locations.push_back(std::move(agentlocation));
					int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
					QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
					auto targethandinglist = targethandingid_val.split("_");
					if (targethandinglist.size() == 2)
					{
						DATATYPE_ID targetagentid = targethandinglist.at(0).toULongLong();
						gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targetagentid, targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, true, false);
					}
				}
				handlers_itor++;
			}
			itor++;
		}
		m_Targets.clear();
		return true;
	}

	void AgentHandle::neighbors_update() 
	{
		if (nullptr == m_pAgent || !m_prepared)
		{
			return;
		}
		UINT64 aid = this->m_pAgent->instagent_id();

		bool bDeal = false;
		auto smdlist = this->m_pAgent->sensingmedia_indexes();

		auto itor = std::find_if(smdlist.begin(), smdlist.end(), [&](const std::unordered_map<ifldmd::SensingMediaIdType, std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE> > ::value_type& vt) {
			const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = vt.first;
			ifldmd::InstSensingMedia* smd = m_pAgent->sensingmedia_or_null(sensingmedia_modsig_idtmp);
			if (smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___ &&
				((smd->usage_type() == ifldmd::WAVE_PTY_USAGE_DETECTION || smd->usage_type() == ifldmd::WAVE_PTY_USAGE__INFRARED || smd->usage_type() == ifldmd::WAVE_PTY_USAGE___COMM___)))
			{
				return true;
			}
			return false;
		});
		if (itor != smdlist.end())
		{
			bDeal = true;
		}
		if (!bDeal)
		{
			return;
		}

		auto neighbors = iagnt::RouteGraph::getInstance().get_node_neighbors(aid);
		if (!neighbors.empty())
		{
			for (auto item : neighbors)
			{
				DATATYPE_ID id = item.toULongLong();

				if (m_Neighbors.find(id) == m_Neighbors.end())
				{
					m_Neighbors.insert(std::make_pair(id, 1));
				}
			}
		}
	}

	DATATYPE_IDS AgentHandle::get_neighbors()
	{
		DATATYPE_IDS neighbors;
		if (nullptr == m_pAgent || !m_prepared)
		{
			return neighbors;
		}
		neighbors.reserve(m_Neighbors.size());
		auto itor = m_Neighbors.begin();
		while (itor != m_Neighbors.end())
		{
			neighbors.push_back(itor->first);
			itor++;
		}
		return neighbors;
	}


#if 0
#define GET_VALUE_FROM_VALPOOL(VALUE_TYPE)\
    case VariablesSpace::E_##VALUE_TYPE:\
	{\
		auto vartmp = var.value().get().get_variable<VALUE_TYPE>();\
		if (vartmp.has_value())\
		{\
			if (!varname.empty()){\
				auto element1 = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "varname", varname);\
				vals.push_back(std::move(element1));\
			}\
			if (!varnameI18n.empty()){\
				auto element2 = std::make_tuple(::msg::CustomTransInfo::E_DATATYPE_STRING, "varnamei18n", varnameI18n);\
				vals.push_back(std::move(element2));\
			}\
			auto element = std::make_tuple((::msg::CustomTransInfo::E_DATATYPE)(type), var_name, parse_object_to_string(vartmp.value().get()));\
			vals.push_back(std::move(element));\
		}\
	}\
	break;
#else
#define GET_VALUE_FROM_VALPOOL(VALUE_TYPE)\
    case VariablesSpace::E_##VALUE_TYPE:\
	{\
		auto vartmp = var.value().get().get_variable<VALUE_TYPE>();\
		if (vartmp.has_value())\
		{\
			auto element = std::make_tuple((::msg::CustomTransInfo::E_DATATYPE)(type), var_name, parse_object_to_string(vartmp.value().get()));\
			vals.push_back(std::move(element));\
		}\
	}\
	break;
#endif

	bool AgentHandle::append_utils_forward_val_from_varpool(std::vector<std::tuple<uint32_t, std::string, std::string> >& vals, const std::string& var_name, const std::string& varname, const std::string& varnameI18n)
	{
		auto var = m_AgentSpaceManager.getVariable(var_name);
		if (var.has_value())
		{
			auto type = var.value().get().getParamDataType();
			switch (type)
			{
				GET_VALUE_FROM_VALPOOL(DATATYPE_BOOL);
				GET_VALUE_FROM_VALPOOL(DATATYPE_CHAR);

				GET_VALUE_FROM_VALPOOL(DATATYPE_INTEGER_8);
				GET_VALUE_FROM_VALPOOL(DATATYPE_INTEGER_16);
				GET_VALUE_FROM_VALPOOL(DATATYPE_INTEGER_32);

				GET_VALUE_FROM_VALPOOL(DATATYPE_UINTEGER_8);
				GET_VALUE_FROM_VALPOOL(DATATYPE_UINTEGER_16);
				GET_VALUE_FROM_VALPOOL(DATATYPE_UINTEGER_32);

				GET_VALUE_FROM_VALPOOL(DATATYPE_INTEGER);
				GET_VALUE_FROM_VALPOOL(DATATYPE_ID);

				GET_VALUE_FROM_VALPOOL(DATATYPE_NUMERICAL);
				GET_VALUE_FROM_VALPOOL(DATATYPE_STRING);
				GET_VALUE_FROM_VALPOOL(DATATYPE_POSITION);
				GET_VALUE_FROM_VALPOOL(DATATYPE_LOCATION);
				GET_VALUE_FROM_VALPOOL(DATATYPE_ATTITUDE);
				GET_VALUE_FROM_VALPOOL(DATATYPE_WAYPOINT);
				//List

				GET_VALUE_FROM_VALPOOL(DATATYPE_BOOLS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_CHARS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_BYTES);
				GET_VALUE_FROM_VALPOOL(DATATYPE_NUMERICALS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_INTEGERS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_IDS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_STRINGS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_POSITIONS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_LOCATIONS);
				GET_VALUE_FROM_VALPOOL(DATATYPE_ATTITUDES);
				GET_VALUE_FROM_VALPOOL(DATATYPE_WAYPOINTS);
				//Map
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2b);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2C);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2S);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2I8);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2I16);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2I32);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2I64);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2U8);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2U16);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2U32);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2ID);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2N);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2P);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2L);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2A);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_S2W);

				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2b);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2C);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2S);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2I8);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2I16);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2I32);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2I64);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2U8);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2U16);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2U32);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2ID);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2N);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2P);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2L);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2A);
				GET_VALUE_FROM_VALPOOL(DATATYPE_MAP_I2W);
			default:return false;
				break;
			}
		}
		return true;
	}
	void AgentHandle::trigger_ui_access_period()
	{
		for (auto varkeyword : m_pAgent->vardefs_->varkeywords())
		{
			trigger_ui_access_update(varkeyword);
		}
	}

	void AgentHandle::trigger_ui_access_update(const QString& var_name)
	{
		auto vardef = m_pAgent->vardefs_->vardef_or_null(var_name);

		iagnt::InstagentVariable* pInstagentVariable = nullptr;
		if (m_pAgent->varpool_->data_pool_.contains(var_name))
		{
			pInstagentVariable = m_pAgent->varpool_->data_pool_.value(var_name);
		}

		if (pInstagentVariable)
		{
			auto vardef = pInstagentVariable->vardef();
			if (vardef)
			{
				bool dispatch_var = vardef->access() == 1 ? true : false;
				if (dispatch_var)
				{
					std::vector<std::tuple<UINT32, std::string, std::string> > vals;
					vals.reserve(1);

					if (!append_utils_forward_val_from_varpool(vals, var_name.toStdString(), vardef->varName().toStdString(), vardef->varNameI18n().toStdString()))
					{
						return ;
					}

					if (!vals.empty())
					{
						INT32 messagecode = 0xFFFF;
						m_pAgent->set_dispatch_custom_msgframe(messagecode, m_pAgent->agentId(), std::move(vals));
					}
				}
			}
		}
	}
}
