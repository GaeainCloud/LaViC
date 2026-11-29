#include "InstagentAxnScript.h"
#include "InstagentVariables.h"
#include "I18nLabel.h"
#include "InstagentCommon.h"

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif
#include "easy/profiler.h"
#include "AosKernelCommon.h"
#include "../InstagentVariable.h"
#include "script/AgentHandle.h"

namespace {

double waypointNumber(const QJsonValue& value, double fallback = 0.0)
{
    if (value.isDouble()) {
        return value.toDouble(fallback);
    }
    if (value.isString()) {
        bool ok = false;
        const double parsed = value.toString().toDouble(&ok);
        return ok ? parsed : fallback;
    }
    return fallback;
}

QJsonObject waypointObject(const QJsonValue& value)
{
    if (value.isObject()) {
        return value.toObject();
    }
    if (value.isString()) {
        return aos::AosKernelCommon::string_to_json_object(value.toString());
    }
    return QJsonObject{};
}

struct WaypointValues
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    double ref = 0.0;
    double time = 0.0;
    double useExt = 0.0;
    double speed = 0.0;
    double roll = 0.0;
    double pitch = 0.0;
    double yaw = 0.0;
    double yawEx = 0.0;
};

bool waypointCore(const QJsonValue& value, WaypointValues& waypoint)
{
    const QJsonObject object = waypointObject(value);
    if (object.isEmpty()) {
        return false;
    }

    const QJsonArray core = object.value("wpsCore").toArray();
    if (core.size() >= 3) {
        waypoint.lon = waypointNumber(core.at(0));
        waypoint.lat = waypointNumber(core.at(1));
        waypoint.hgt = waypointNumber(core.at(2));
        waypoint.ref = core.size() > 3 ? waypointNumber(core.at(3)) : 0.0;
        waypoint.time = core.size() > 4 ? waypointNumber(core.at(4)) : 0.0;
    } else if (object.contains("lon") && object.contains("lat") && object.contains("hgt")) {
        waypoint.lon = waypointNumber(object.value("lon"));
        waypoint.lat = waypointNumber(object.value("lat"));
        waypoint.hgt = waypointNumber(object.value("hgt"));
        waypoint.ref = waypointNumber(object.value("ref"));
        waypoint.time = waypointNumber(object.value("t"), waypointNumber(object.value("simTime")));
    } else {
        return false;
    }

    waypoint.useExt = waypointNumber(object.value("useExt"));
    waypoint.speed = waypointNumber(object.value("speed"));
    waypoint.roll = waypointNumber(object.value("roll"));
    waypoint.pitch = waypointNumber(object.value("pitch"));
    waypoint.yaw = waypointNumber(object.value("yaw"));
    waypoint.yawEx = waypointNumber(object.value("yawEx"));
    return true;
}

bool updateWaypoint(const QJsonValue& value, iagnt::WAYPOINT_TYPE_REF_EX& waypoint)
{
    WaypointValues parsed;
    if (!waypointCore(value, parsed)) {
        return false;
    }
    waypoint.waypoint_ref.lon = parsed.lon;
    waypoint.waypoint_ref.lat = parsed.lat;
    waypoint.waypoint_ref.hgt = parsed.hgt;
    waypoint.waypoint_ref.ref = parsed.ref;
    waypoint.waypoint_ref.t = parsed.time;
    waypoint.waypoint_ref.useExt = parsed.useExt;
    waypoint.waypoint_ref.speed = parsed.speed;
    waypoint.waypoint_ref.roll = parsed.roll;
    waypoint.waypoint_ref.pitch = parsed.pitch;
    waypoint.waypoint_ref.yaw = parsed.yaw;
    waypoint.waypoint_ref.yawEx = parsed.yawEx;
    return true;
}

bool updateWaypoint(const QJsonValue& value, VariablesSpace::DATATYPE_WAYPOINT& waypoint)
{
    WaypointValues parsed;
    if (!waypointCore(value, parsed)) {
        return false;
    }
    waypoint.lon = parsed.lon;
    waypoint.lat = parsed.lat;
    waypoint.hgt = parsed.hgt;
    waypoint.ref = static_cast<VariablesSpace::DATATYPE_INTEGER_32>(parsed.ref);
    waypoint.t = parsed.time;
    waypoint.useExt = parsed.useExt;
    waypoint.speed = parsed.speed;
    waypoint.roll = parsed.roll;
    waypoint.pitch = parsed.pitch;
    waypoint.yaw = parsed.yaw;
    waypoint.yawEx = parsed.yawEx;
    return true;
}

}

namespace iagnt {
InstagentAxnScript::InstagentAxnScript(QObject *parent)
    : InstagentScriptBase{parent}
    , i18Label_(new iagnt::I18nLabel(nullptr))
    , vardefs_(new iagnt::InstagentVariableDefs(nullptr))

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    , m_pStateEvaluatorSpaceManager_mutex(new QReadWriteLock(QReadWriteLock::Recursive))
    , m_pStateEvaluatorSpaceManager(new StateEvaluatorSpaceManager(nullptr))
    , m_data_pool_mutex(new QReadWriteLock(QReadWriteLock::Recursive))
#endif
    , m_bExcute(false)
    , m_action_mutex(new QReadWriteLock(QReadWriteLock::Recursive))
{

}

InstagentAxnScript::~InstagentAxnScript()
{
    if(i18Label_)
    {
        i18Label_->deleteLater();
    }

    if(vardefs_)
    {
        vardefs_->deleteLater();
    }

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->deleteLater();
    }

#endif
    clear_resource();


#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if (m_data_pool_mutex)
    {
        delete m_data_pool_mutex;
    }
#endif
}

void InstagentAxnScript::from_json(const QJsonObject &jo)
{
    InstagentScriptBase::from_json(jo);
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    this->script()->set_script_id(this->script_id());
    this->script()->set_script_keyword(axnKeyword_);
#endif

    InstagentAxnsKeys c;
    this->axnVersion_  = jo[c.key_axnVersion].toInt(1);
    this->axnKeyword_  = jo[c.key_axnKeyword].toString();
    this->axnName_     = jo[c.key_axnName].toString();
    this->axnNameI18n_ = jo[c.key_axnNameI18n].toString();
    this->axnIcon_     = jo[c.key_axnIcon].toString();
    this->axnRunningPlan_     = jo[c.key_axnRunningPlan].toInt();
    this->axnActivated_ = jo[c.key_axnActivated].toBool(true);
    this->actionTypeOODA_ = jo["actionTypeOODA"].toString();
    auto scrptja = jo[c.key_axnScript].toArray();
    this->axnExpression_ = iagnt::InstagentCommon::json_array_to_stringlist(scrptja);

    auto scrpttlkja = jo[c.key_scriptTalk].toArray();
    this->scriptTalk_ = iagnt::InstagentCommon::json_array_to_stringlist(scrpttlkja);

    this->i18Label_->from_json(jo);
    this->vardefs_->from_json(jo);

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        this->m_pStateEvaluatorSpaceManager->clear();

        auto bind_space_to_script = [&](const QString& spacename)
        {
            StateEvaluatorSpace* pStateEvaluatorSpace = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
            if (pStateEvaluatorSpace)
            {
                EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
                if (ptr)
                {
                    switch (pStateEvaluatorSpace->getEvaluatorType())
                    {
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE:
                    {
                        NUMERICAL_TYPE* dptr = reinterpret_cast<NUMERICAL_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_variable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING:
                    {
                        STRING_TYPE* dptr = reinterpret_cast<STRING_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_variable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION:
                    {
                        POSITION_TYPE* dptr = reinterpret_cast<POSITION_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_positionvariable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION:
                    {
                        LOCATION_TYPE* dptr = reinterpret_cast<LOCATION_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_locationvariable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT:
                    {
                        WAYPOINT_TYPE* dptr = reinterpret_cast<WAYPOINT_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_waypointitemvariable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    default:
                        break;
                    }
                }
            }
        };

        for (auto varkeyword : this->vardefs_->varkeywords())
        {
            auto vardef = this->vardefs_->vardef_or_null(varkeyword);
            if (vardef)
            {
                switch (vardef->varType())
                {
                case AGENT_VARDEF_NUMBER:
                case AGENT_VARDEF_INTEGER:
                {
                    auto varDefault = vardef->varDefaultRawRef();
                    double defaultval = 0.0;
                    if (!varDefault.empty())
                    {
                        defaultval = varDefault.at(0).toString().toDouble();
                    }
                    m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval);
                    bind_space_to_script(varkeyword);
                }
                break;
                case AGENT_VARDEF_STRING:
                {
                    auto varDefault = vardef->varDefaultRawRef();
                    std::string defaultval = "";
                    if (!varDefault.empty())
                    {
                        defaultval = varDefault.at(0).toString().toStdString();
                    }
                    m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval);
                    bind_space_to_script(varkeyword);
                }
                break;

                case AGENT_VARDEF_BYTES:
                {
                }
                break;
                case AGENT_VARDEF_POSITION: {
                    auto varDefault = vardef->varDefaultRawRef();
                    POSITION_TYPE_REF_EX defaultval;
                    memset(&defaultval, 0, sizeof(defaultval));
                    if (!varDefault.empty() && varDefault.size() >= POSITION_ELEMENT_SIZE)
                    {
                        defaultval.position_ref.x = varDefault.at(0).toString().toDouble();
                        defaultval.position_ref.y = varDefault.at(1).toString().toDouble();
                        defaultval.position_ref.z = varDefault.at(2).toString().toDouble();
                        defaultval.position_ref.sim_timestamp = varDefault.at(3).toString().toDouble();
                    }
                    m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval.position);
                    bind_space_to_script(varkeyword);
                }
                break;
                case AGENT_VARDEF_LOCATION: {
                    auto varDefault = vardef->varDefaultRawRef();
                    LOCATION_TYPE_REF_EX defaultval;
                    memset(&defaultval, 0, sizeof(defaultval));
                    if (!varDefault.empty() && varDefault.size() >= LOCATION_ELEMENT_SIZE)
                    {
                        defaultval.location_ref.lon = varDefault.at(0).toString().toDouble();
                        defaultval.location_ref.lat = varDefault.at(1).toString().toDouble();
                        defaultval.location_ref.hgt = varDefault.at(2).toString().toDouble();
                        defaultval.location_ref.ref = varDefault.at(3).toString().toDouble();
                        defaultval.location_ref.sim_timestamp = varDefault.at(4).toString().toDouble();
                    }
                    m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval.location);
                    bind_space_to_script(varkeyword);
                }
                break;
                case AGENT_VARDEF_STRINGS:
                {
                    auto varDefault = vardef->varDefaultRawRef();
                    QJsonObject varja;
                    varja.insert("varData", varDefault);
                    auto var = new iagnt::InstagentVariable(vardef, nullptr);
                    var->from_json(varja);
                    auto added = this->insert_var(var);
                    if (!added)
                    {
                        var->deleteLater();
                        delete var;
                    }
                }
                break;
                case AGENT_VARDEF_WAYPOINTS: {
                    auto varDefault = vardef->varDefaultRawRef();
                    QJsonObject varja;
                    varja.insert("varData", varDefault);
                    auto var = new iagnt::InstagentVariable(vardef, nullptr);
                    var->from_json(varja);
                    auto added = this->insert_var(var);
                    if (!added)
                    {
                        var->deleteLater();
                        delete var;
                    }
                }break;
                default:break;
                }
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
}

void InstagentAxnScript::to_json(QJsonObject &jo)
{
    InstagentScriptBase::to_json(jo);

    InstagentAxnsKeys c;
    jo[c.key_axnVersion] = this->axnVersion_;
    jo[c.key_axnKeyword] = this->axnKeyword_;
    jo[c.key_axnName] = this->axnName_;
    jo[c.key_axnNameI18n] = this->axnNameI18n_;
    jo[c.key_axnIcon] = this->axnIcon_;
    jo[c.key_axnActivated] = this->axnActivated_;
    jo[c.key_axnRunningPlan] = this->axnRunningPlan_;
    jo["actionTypeOODA"] = this->actionTypeOODA_;
    jo[c.key_axnScript] = iagnt::InstagentCommon::stringlist_to_json_array(this->axnExpression_);
    jo[c.key_scriptTalk] = iagnt::InstagentCommon::stringlist_to_json_array(this->scriptTalk_);

    this->i18Label_->to_json(jo);
    this->vardefs_->to_json(jo);
}

void InstagentAxnScript::init(const QString &expression)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        this->script()->reset();
        if (expression.trimmed().isEmpty())
        {
            QString validexpression;
            for (auto item : this->axnExpression_)
            {
                validexpression += item;
                validexpression += "\n";
            }
            this->script()->set_expression(validexpression);
        }
        else
        {
            this->script()->set_expression(expression);
        }

        auto bind_space_to_script = [&](const QString& spacename)
        {
            StateEvaluatorSpace* pStateEvaluatorSpace = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
            if (pStateEvaluatorSpace)
            {
                EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
                if (ptr)
                {
                    switch (pStateEvaluatorSpace->getEvaluatorType())
                    {
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE:
                    {
                        NUMERICAL_TYPE* dptr = reinterpret_cast<NUMERICAL_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_variable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING:
                    {
                        STRING_TYPE* dptr = reinterpret_cast<STRING_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_variable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_POSITION:
                    {
                        POSITION_TYPE* dptr = reinterpret_cast<POSITION_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_positionvariable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_LOCATION:
                    {
                        LOCATION_TYPE* dptr = reinterpret_cast<LOCATION_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_locationvariable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    case StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_WAYPOINT:
                    {
                        WAYPOINT_TYPE* dptr = reinterpret_cast<WAYPOINT_TYPE*>(ptr);
                        if (dptr)
                        {
                            this->insert_waypointitemvariable_by_default(spacename, dptr);
                        }
                    }
                    break;
                    default:
                        break;
                    }
                }
            }
        };
        {
            QWriteLocker locker(m_pStateEvaluatorSpaceManager_mutex);
            for (auto varkeyword : this->vardefs_->varkeywords()) {
                auto vardef = this->vardefs_->vardef_or_null(varkeyword);
                if (vardef) {
                    switch (vardef->varType()) {
                    case AGENT_VARDEF_NUMBER:
                    case AGENT_VARDEF_INTEGER: {
                        auto varDefault = vardef->varDefaultRawRef();
                        double defaultval = 0.0;
                        if (!varDefault.empty())
                        {
                            defaultval = varDefault.at(0).toString().toDouble();
                        }
                        //                m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval);
                        m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval);
                        bind_space_to_script(varkeyword);
                    }
                                             break;
                    case AGENT_VARDEF_STRING: {
                        auto varDefault = vardef->varDefaultRawRef();
                        std::string defaultval = "";
                        if (!varDefault.empty())
                        {
                            defaultval = varDefault.at(0).toString().toStdString();
                        }
                        //                m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval);
                        m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval);
                        bind_space_to_script(varkeyword);
                    }
                                            break;

                    case AGENT_VARDEF_BYTES: {
                    }
                                           break;
                    case AGENT_VARDEF_POSITION: {
                        auto varDefault = vardef->varDefaultRawRef();
                        POSITION_TYPE_REF_EX defaultval;
                        memset(&defaultval, 0, sizeof(defaultval));
                        if (!varDefault.empty() && varDefault.size() >= POSITION_ELEMENT_SIZE)
                        {
                            defaultval.position_ref.x = varDefault.at(0).toString().toDouble();
                            defaultval.position_ref.y = varDefault.at(1).toString().toDouble();
                            defaultval.position_ref.z = varDefault.at(2).toString().toDouble();
                            defaultval.position_ref.sim_timestamp = varDefault.at(3).toString().toDouble();
                        }
                        //                    m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval);
                        m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval);
                        bind_space_to_script(varkeyword);
                    }
                                              break;
                    case AGENT_VARDEF_LOCATION: {
                        auto varDefault = vardef->varDefaultRawRef();
                        LOCATION_TYPE_REF_EX defaultval;
                        memset(&defaultval, 0, sizeof(defaultval));
                        if (!varDefault.empty() && varDefault.size() >= LOCATION_ELEMENT_SIZE)
                        {
                            defaultval.location_ref.lon = varDefault.at(0).toString().toDouble();
                            defaultval.location_ref.lat = varDefault.at(1).toString().toDouble();
                            defaultval.location_ref.hgt = varDefault.at(2).toString().toDouble();
                            defaultval.location_ref.ref = varDefault.at(3).toString().toDouble();
                            defaultval.location_ref.sim_timestamp = varDefault.at(4).toString().toDouble();
                        }
                        //                    m_pStateEvaluatorSpaceManager->createSpaces(varkeyword, defaultval);
                        m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval.location);
                        bind_space_to_script(varkeyword);
                    }
                                              break;

                    case AGENT_VARDEF_STRINGS: {
                        auto varDefault = vardef->varDefaultRawRef();
                        QStringList vals;
                        for (int i = 0; i < varDefault.size(); i++)
                        {
                            QString stringstr = varDefault.at(i).toString();
                            vals.push_back(std::move(stringstr));
                        }
                        set_var_data(varkeyword, vals);
                    }
                                             break;
                    case AGENT_VARDEF_WAYPOINTS: {
                        auto varDefault = vardef->varDefaultRawRef();
                        QList<WAYPOINT_TYPE_REF_EX> vals;
                        for (int i = 0; i < varDefault.size(); i++)
                        {
                            QString waypointstr = varDefault.at(i).toString();
                            QJsonObject waypointsobj = aos::AosKernelCommon::string_to_json_object(waypointstr);

                            WAYPOINT_TYPE_REF_EX defaultval;
                            memset(&defaultval, 0, sizeof(defaultval));


                            QJsonArray wpscore = waypointsobj.value("wpsCore").toArray();
                            defaultval.waypoint_ref.lon = wpscore.at(0).toDouble();
                            defaultval.waypoint_ref.lat = wpscore.at(1).toDouble();
                            defaultval.waypoint_ref.hgt = wpscore.at(2).toDouble();
                            defaultval.waypoint_ref.ref = wpscore.at(3).toDouble();
                            defaultval.waypoint_ref.t = wpscore.at(4).toDouble();

                            defaultval.waypoint_ref.useExt = waypointsobj.value("useExt").toDouble();
                            defaultval.waypoint_ref.speed = waypointsobj.value("speed").toDouble();
                            defaultval.waypoint_ref.roll = waypointsobj.value("roll").toDouble();
                            defaultval.waypoint_ref.pitch = waypointsobj.value("pitch").toDouble();
                            defaultval.waypoint_ref.yaw = waypointsobj.value("yaw").toDouble();
                            defaultval.waypoint_ref.yawEx = waypointsobj.value("yawEx").toDouble();

                            vals.push_back(std::move(defaultval));
                        }
                        set_var_data(varkeyword, vals);
                    }
                                               break;
                    default:break;
                    }
                }
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
}

bool InstagentAxnScript::engage(Instagent *agent,
                                QStringList& error)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        const auto good = this->script()->engage(error);
        set_well_engaged(good);
        return good;
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        set_well_engaged(true);
        return true;
    }
    break;
    default:
        break;
    }
    return true;
}

void InstagentAxnScript::reevaluate()
{
    EASY_FUNCTION(profiler::colors::DarkBrown)
    if (well_engaged())
    {
        {
            m_bExcute.store(true);
        }

        {
            QWriteLocker locker(m_action_mutex);
            switch (InstagentScriptBase::get_script_version())
            {
            case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                this->script()->evaluate();
#endif
            }
            break;
            case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
            {
                if (m_AgentScript)
                {
                    auto pscript = m_AgentScript->getChaiScript(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_ACTION, script_id());
                    if (pscript.has_value() && pscript.value() && pscript.value()->script_activated())
                    {
                        //m_AgentScript->printf_objects(pscript.value().get()->m_pChaiScript.get());
                        //m_AgentScript->printf_funcs(pscript.value().get()->m_pChaiScript.get());
                        pscript.value()->Evaluate();
                    }                   
                }
            }
            break;
            default:
                break;
            }            
        }
        {
            m_bExcute.store(false);
        }
    }
}

bool InstagentAxnScript::axnActivated() const
{
    return axnActivated_;
}

QString InstagentAxnScript::axnKeyword() const
{
    return axnKeyword_;
}

QStringList InstagentAxnScript::scriptTalk() const
{
    return scriptTalk_;
}

void InstagentAxnScript::setScriptTalk(const QStringList &newScriptTalk)
{
    scriptTalk_ = newScriptTalk;
}

void InstagentAxnScript::update_vardef_defaults()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    { 
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(m_pStateEvaluatorSpaceManager_mutex);
        for (auto varkeyword : this->vardefs_->varkeywords()) 
        {
        auto vardef = this->vardefs_->vardef_or_null(varkeyword);
        if (vardef) {
            switch (vardef->varType()) {
            case AGENT_VARDEF_NUMBER:
            case AGENT_VARDEF_INTEGER: {
                auto& varvals = vardef->varDefaultRawRef();
                if (varvals.size() == 1) {
                    m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, varvals.at(0).toDouble());
                }
            }
                                     break;

            case AGENT_VARDEF_BYTES: {
            }
                                   break;

            case AGENT_VARDEF_STRING: {
                auto& varvals = vardef->varDefaultRawRef();
                if (varvals.size() == 1) {
                    m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, varvals.at(0).toString());
                }
            }
                                    break;
            case AGENT_VARDEF_POSITION: {
                auto& varvals = vardef->varDefaultRawRef();
                POSITION_TYPE_REF_EX defaultval;
                memset(&defaultval, 0, sizeof(defaultval));
                if (!varvals.empty() && varvals.size() >= POSITION_ELEMENT_SIZE)
                {
                    defaultval.position_ref.x = varvals.at(0).toString().toDouble();
                    defaultval.position_ref.y = varvals.at(1).toString().toDouble();
                    defaultval.position_ref.z = varvals.at(2).toString().toDouble();
                    defaultval.position_ref.sim_timestamp = varvals.at(3).toString().toDouble();
                }
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval.position);
            }
                                      break;
            case AGENT_VARDEF_LOCATION: {
                auto& varvals = vardef->varDefaultRawRef();
                LOCATION_TYPE_REF_EX defaultval;
                memset(&defaultval, 0, sizeof(defaultval));
                if (!varvals.empty() && varvals.size() >= LOCATION_ELEMENT_SIZE)
                {
                    defaultval.location_ref.lon = varvals.at(0).toString().toDouble();
                    defaultval.location_ref.lat = varvals.at(1).toString().toDouble();
                    defaultval.location_ref.hgt = varvals.at(2).toString().toDouble();
                    defaultval.location_ref.ref = varvals.at(3).toString().toDouble();
                    defaultval.location_ref.sim_timestamp = varvals.at(4).toString().toDouble();
                }
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval.location);
            }
                                      break;

            case AGENT_VARDEF_STRINGS: {
                auto varDefault = vardef->varDefaultRawRef();
                QStringList vals;
                for (int i = 0; i < varDefault.size(); i++)
                {
                    QString stringstr = varDefault.at(i).toString();
                    vals.push_back(std::move(stringstr));
                }
                set_var_data(varkeyword, vals);
            }
                                     break;
            case AGENT_VARDEF_WAYPOINTS: {

                auto varDefault = vardef->varDefaultRawRef();
                QList<WAYPOINT_TYPE_REF_EX> vals;
                for (int i = 0; i < varDefault.size(); i++)
                {
                    QString waypointstr = varDefault.at(i).toString();
                    QJsonObject waypointsobj = aos::AosKernelCommon::string_to_json_object(waypointstr);

                    WAYPOINT_TYPE_REF_EX defaultval;
                    memset(&defaultval, 0, sizeof(defaultval));


                    QJsonArray wpscore = waypointsobj.value("wpsCore").toArray();
                    defaultval.waypoint_ref.lon = wpscore.at(0).toDouble();
                    defaultval.waypoint_ref.lat = wpscore.at(1).toDouble();
                    defaultval.waypoint_ref.hgt = wpscore.at(2).toDouble();
                    defaultval.waypoint_ref.ref = wpscore.at(3).toDouble();
                    defaultval.waypoint_ref.t = wpscore.at(4).toDouble();

                    defaultval.waypoint_ref.useExt = waypointsobj.value("useExt").toDouble();
                    defaultval.waypoint_ref.speed = waypointsobj.value("speed").toDouble();
                    defaultval.waypoint_ref.roll = waypointsobj.value("roll").toDouble();
                    defaultval.waypoint_ref.pitch = waypointsobj.value("pitch").toDouble();
                    defaultval.waypoint_ref.yaw = waypointsobj.value("yaw").toDouble();
                    defaultval.waypoint_ref.yawEx = waypointsobj.value("yawEx").toDouble();

                    vals.push_back(std::move(defaultval));
                }
                set_var_data(varkeyword, vals);
            }
                                       break;
            default:break;
            }
        }
    }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        for (auto varkeyword : this->vardefs_->varkeywords())
        {
            auto vardef = this->vardefs_->vardef_or_null(varkeyword);
            if (vardef) 
            {
                switch (vardef->varType()) 
                {
                case AGENT_VARDEF_NUMBER:
                case AGENT_VARDEF_INTEGER: 
                {
                    auto& varvals = vardef->varDefaultRawRef();
                    if (varvals.size() == 1) 
                    {
                        m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), varvals.at(0).toDouble());
                    }
                }
                break;

                case AGENT_VARDEF_BYTES: 
                {
                }
                break;

                case AGENT_VARDEF_STRING: 
                {
                    auto& varvals = vardef->varDefaultRawRef();
                    if (varvals.size() == 1) 
                    {
                        m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), varvals.at(0).toString("").toStdString());

                    }
                }
                break;
                case AGENT_VARDEF_POSITION: 
                {
                    auto& varvals = vardef->varDefaultRawRef();
                    VariablesSpace::DATATYPE_POSITION defaultval;
                    if (!varvals.empty() && varvals.size() >= POSITION_ELEMENT_SIZE)
                    {
                        defaultval.x = varvals.at(0).toString().toDouble();
                        defaultval.y = varvals.at(1).toString().toDouble();
                        defaultval.z = varvals.at(2).toString().toDouble();
                        defaultval.sim_timestamp = varvals.at(3).toString().toDouble();
                    }
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), defaultval);
                }
                break;
                case AGENT_VARDEF_LOCATION: 
                {
                    auto& varvals = vardef->varDefaultRawRef();
                    VariablesSpace::DATATYPE_LOCATION defaultval;
                    if (!varvals.empty() && varvals.size() >= LOCATION_ELEMENT_SIZE)
                    {
                        defaultval.lon = varvals.at(0).toString().toDouble();
                        defaultval.lat = varvals.at(1).toString().toDouble();
                        defaultval.hgt = varvals.at(2).toString().toDouble();
                        defaultval.ref = varvals.at(3).toString().toDouble();
                        defaultval.sim_timestamp = varvals.at(4).toString().toDouble();
                    }
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), defaultval);
                }
                break;
                case AGENT_VARDEF_STRINGS: 
                {
                    auto varDefault = vardef->varDefaultRawRef();
                    VariablesSpace::DATATYPE_STRINGS vals;
                    vals.resize(varDefault.size());
                    for (int i = 0; i < varDefault.size(); i++)
                    {
                        auto stringstr = varDefault.at(i).toString().toStdString();
                        vals[i] = std::move(stringstr);
                    }
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), vals);
                }
                break;
                case AGENT_VARDEF_WAYPOINTS: 
                {

                    auto varDefault = vardef->varDefaultRawRef();
                    VariablesSpace::DATATYPE_WAYPOINTS vals;
                    vals.resize(varDefault.size());
                    for (int i = 0; i < varDefault.size(); i++)
                    {
                        QString waypointstr = varDefault.at(i).toString();
                        QJsonObject waypointsobj = aos::AosKernelCommon::string_to_json_object(waypointstr);

                        VariablesSpace::DATATYPE_WAYPOINT defaultval;


                        QJsonArray wpscore = waypointsobj.value("wpsCore").toArray();
                        defaultval.lon = wpscore.at(0).toDouble();
                        defaultval.lat = wpscore.at(1).toDouble();
                        defaultval.hgt = wpscore.at(2).toDouble();
                        defaultval.ref = wpscore.at(3).toDouble();
                        defaultval.t = wpscore.at(4).toDouble();

                        defaultval.useExt = waypointsobj.value("useExt").toDouble();
                        defaultval.speed = waypointsobj.value("speed").toDouble();
                        defaultval.roll = waypointsobj.value("roll").toDouble();
                        defaultval.pitch = waypointsobj.value("pitch").toDouble();
                        defaultval.yaw = waypointsobj.value("yaw").toDouble();
                        defaultval.yawEx = waypointsobj.value("yawEx").toDouble();

                        vals[i] = std::move(defaultval);
                    }
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), vals);
                }
                break;
                default:break;
                }
            }
        }
    }
    break;
    default:
        break;
    }
}

void InstagentAxnScript::update_variables(const QJsonObject &varjson)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        for (auto varkeyword : varjson.keys())
        {
            auto valuejv = varjson.value(varkeyword);

            auto vardef = this->vardefs_->vardef_or_null(varkeyword);
            if (vardef)
            {
                switch (vardef->varType())
                {

                case AGENT_VARDEF_NUMBER:
                case AGENT_VARDEF_INTEGER:
                {
                    QWriteLocker locker(m_pStateEvaluatorSpaceManager_mutex);
                    m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, valuejv.toDouble(0.0));
                }
                break;
                case AGENT_VARDEF_STRING:
                {
                    QWriteLocker locker(m_pStateEvaluatorSpaceManager_mutex);
                    m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, valuejv.toString("").toStdString());
                }
                break;

                case AGENT_VARDEF_BYTES:
                {
                }
                break;
                case AGENT_VARDEF_POSITION:
                {
                    auto arr = valuejv.toArray();
                    if (arr.size() == POSITION_ELEMENT_SIZE)
                    {
                        POSITION_TYPE_REF_EX defaultval;
                        memset(&defaultval, 0, sizeof(defaultval));
                        defaultval.position_ref.x = arr.at(0).toString().toDouble();
                        defaultval.position_ref.y = arr.at(1).toString().toDouble();
                        defaultval.position_ref.z = arr.at(2).toString().toDouble();
                        defaultval.position_ref.sim_timestamp = arr.at(3).toString().toDouble();

                        {
                            QWriteLocker locker(m_pStateEvaluatorSpaceManager_mutex);
                            m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval);
                        }
                    }
                }
                break;
                case AGENT_VARDEF_LOCATION:
                {
                    auto arr = valuejv.toArray();
                    if (arr.size() == LOCATION_ELEMENT_SIZE)
                    {
                        LOCATION_TYPE_REF_EX defaultval;

                        memset(&defaultval, 0, sizeof(defaultval));
                        defaultval.location_ref.lon = arr.at(0).toString().toDouble();
                        defaultval.location_ref.lat = arr.at(1).toString().toDouble();
                        defaultval.location_ref.hgt = arr.at(2).toString().toDouble();
                        defaultval.location_ref.ref = arr.at(3).toString().toDouble();
                        defaultval.location_ref.sim_timestamp = arr.at(4).toString().toDouble();

                        {
                            QWriteLocker locker(m_pStateEvaluatorSpaceManager_mutex);
                            m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, defaultval.location);
                        }
                    }
                }
                break;


                case AGENT_VARDEF_STRINGS:
                {
                    auto arr = valuejv.toArray();
                    QStringList vals;
                    for (int i = 0; i < arr.size(); i++)
                    {
                        QString stringstr = arr.at(i).toString();
                        vals.push_back(std::move(stringstr));
                    }
                    set_var_data(varkeyword, vals);
                }
                break;
                case AGENT_VARDEF_WAYPOINTS: {
                    auto arr = valuejv.toArray();
                    QList<WAYPOINT_TYPE_REF_EX> vals;
                    for (int i = 0; i < arr.size(); i++)
                    {
                        WAYPOINT_TYPE_REF_EX defaultval;
                        memset(&defaultval, 0, sizeof(defaultval));
                        if (updateWaypoint(arr.at(i), defaultval)) {
                            vals.push_back(std::move(defaultval));
                        }
                    }
                    set_var_data(varkeyword, vals);
                }
                                           break;
                default:break;
                }
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        for (auto varkeyword : varjson.keys())
        {
            auto valuejv = varjson.value(varkeyword);

            auto vardef = this->vardefs_->vardef_or_null(varkeyword);
            if (vardef)
            {
                switch (vardef->varType())
                {

                case AGENT_VARDEF_NUMBER:
                case AGENT_VARDEF_INTEGER:
                {
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), valuejv.toDouble(0.0));
                }
                break;
                case AGENT_VARDEF_STRING:
                {
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), valuejv.toString("").toStdString());
                }
                break;

                case AGENT_VARDEF_BYTES:
                {
                }
                break;
                case AGENT_VARDEF_POSITION:
                {
                    auto arr = valuejv.toArray();
                    if (arr.size() == POSITION_ELEMENT_SIZE)
                    {
                        VariablesSpace::DATATYPE_POSITION defaultval;
                        defaultval.x = arr.at(0).toString().toDouble();
                        defaultval.y = arr.at(1).toString().toDouble();
                        defaultval.z = arr.at(2).toString().toDouble();
                        defaultval.sim_timestamp = arr.at(3).toString().toDouble();
                        m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), defaultval);
                    }
                }
                break;
                case AGENT_VARDEF_LOCATION:
                {
                    auto arr = valuejv.toArray();
                    if (arr.size() == LOCATION_ELEMENT_SIZE)
                    {
                        VariablesSpace::DATATYPE_LOCATION defaultval;
                        defaultval.lon = arr.at(0).toString().toDouble();
                        defaultval.lat = arr.at(1).toString().toDouble();
                        defaultval.hgt = arr.at(2).toString().toDouble();
                        defaultval.ref = arr.at(3).toString().toDouble();
                        defaultval.sim_timestamp = arr.at(4).toString().toDouble();
                        m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), defaultval);
                    }
                }
                break;


                case AGENT_VARDEF_STRINGS:
                {
                    auto arr = valuejv.toArray();
                    VariablesSpace::DATATYPE_STRINGS vals;
                    vals.resize(arr.size());
                        
                    for (int i = 0; i < arr.size(); i++)
                    {
                        auto stringstr = arr.at(i).toString().toStdString();
                        vals[i] = std::move(stringstr);
                    }
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), vals);
                }
                break;
                case AGENT_VARDEF_WAYPOINTS: {
                    auto arr = valuejv.toArray();
                    VariablesSpace::DATATYPE_WAYPOINTS vals;
                    for (int i = 0; i < arr.size(); i++)
                    {
                        VariablesSpace::DATATYPE_WAYPOINT defaultval{};
                        if (updateWaypoint(arr.at(i), defaultval)) {
                            vals.push_back(std::move(defaultval));
                        }
                    }
                    m_AgentHandle->m_AgentSpaceManager.updateActionsVariable(axnKeyword().toStdString(), varkeyword.toStdString(), vals);
                }
                break;
                default:break;
                }
            }
        }
    }
    break;
    default:
        break;
    }
}


int InstagentAxnScript::axnRunningPlan() const
{
    return axnRunningPlan_;
}

QString InstagentAxnScript::actionTypeOODA() const
{
    return actionTypeOODA_;
}

QString InstagentAxnScript::expression()
{
    QString validexpression;
    if (!this->axnExpression_.empty())
    {
        //        qDebug()<<oodaScript_;
        for (auto item : this->axnExpression_)
        {
            validexpression += item;
            validexpression += "\n";
        }
    }
    return validexpression;
}


InstagentVariableDefs* InstagentAxnScript::vardefs()
{
    return vardefs_;
}

bool InstagentAxnScript::bExcute() const
{
    return m_bExcute.load();
}

bool InstagentAxnScript::get_var_data_string(const QString &var_name,QString& value,const QJsonArray& extras/* = QJsonArray()*/)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    pInstagentVariable->get_data(value, extras);
#endif
    return true;
}

bool InstagentAxnScript::get_var_data_stringlist(const QString &var_name,QStringList& value,const QJsonArray& extras/* = QJsonArray()*/)
{

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    pInstagentVariable->get_data(value, extras);
#endif
    return true;
}

bool InstagentAxnScript::get_var_data_position(const QString &var_name,double& x, double& y, double& z, double &sim_timestamp, const QJsonArray& extras /*= QJsonArray()*/)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    POSITION_TYPE_REF_EX val;
    pInstagentVariable->get_data(val, extras);
    x = val.position_ref.x;
    y = val.position_ref.y;
    z = val.position_ref.z;
    sim_timestamp = val.position_ref.sim_timestamp;
#endif
    return true;
}

bool InstagentAxnScript::get_var_data_location(const QString &var_name,double& lon, double& lat, double& hgt, int& ref, double &sim_timestamp, const QJsonArray& extras /*= QJsonArray()*/)
{

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    LOCATION_TYPE_REF_EX val;
    pInstagentVariable->get_data(val, extras);
    lon = val.location_ref.lon;
    lat = val.location_ref.lat;
    hgt = val.location_ref.hgt;
    ref = (int)val.location_ref.ref;
    sim_timestamp = val.location_ref.sim_timestamp;
#endif
    return true;
}

bool InstagentAxnScript::set_var_data_raw(const QString &var_name,const QJsonArray& value)
{
    bool bUpdateNewValue = false;
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    {
        QWriteLocker locker(m_data_pool_mutex);

        InstagentVariable* pInstagentVariable = nullptr;
        if (this->data_pool_.contains(var_name))
        {
            pInstagentVariable = this->data_pool_.value(var_name);
        }

        if(nullptr == pInstagentVariable)
        {
            return bUpdateNewValue;
        }
        bUpdateNewValue = pInstagentVariable->set_raw_data(value);
    }

//    if(bUpdateNewValue)
//    {
//        trigger_var_update_callback(var_name);
//    }
#endif
    return bUpdateNewValue;
}

bool InstagentAxnScript::set_var_data_position(const QString &var_name,const double& x, const double& y, const double& z, const double& sim_timestamp, const QJsonArray& extras/* = QJsonArray()*/)
{
    bool bUpdateNewValue = false;
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    {
        QWriteLocker locker(m_data_pool_mutex);
        InstagentVariable* pInstagentVariable = nullptr;
        if (this->data_pool_.contains(var_name))
        {
            pInstagentVariable = this->data_pool_.value(var_name);
        }

        if(nullptr == pInstagentVariable)
        {
            return bUpdateNewValue;
        }
        POSITION_TYPE_REF_EX val;
        val.position_ref.x = x;
        val.position_ref.y = y;
        val.position_ref.z = z;
        val.position_ref.sim_timestamp = sim_timestamp;
        bUpdateNewValue=pInstagentVariable->set_data(val);
    }

//    if(bUpdateNewValue)
//    {
//        trigger_var_update_callback(var_name);
//    }
#endif
    return bUpdateNewValue;
}

bool InstagentAxnScript::set_var_data_location(const QString &var_name,const double& lon, const double& lat, const double& hgt,const int& ref, const double& sim_timestamp, const QJsonArray& extras/* = QJsonArray()*/)
{
    bool bUpdateNewValue = false;
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    {
        QWriteLocker locker(m_data_pool_mutex);
        InstagentVariable* pInstagentVariable = nullptr;
        if (this->data_pool_.contains(var_name))
        {
            pInstagentVariable = this->data_pool_.value(var_name);
        }

        if(nullptr == pInstagentVariable)
        {
            return bUpdateNewValue;
        }
        LOCATION_TYPE_REF_EX val;
        val.location_ref.lon = lon;
        val.location_ref.lat = lat;
        val.location_ref.hgt = hgt;
        val.location_ref.ref = ref;
        val.location_ref.sim_timestamp = sim_timestamp;
        bUpdateNewValue=pInstagentVariable->set_data(val);
    }

//    if(bUpdateNewValue)
//    {
//        trigger_var_update_callback(var_name);
//    }
#endif
    return bUpdateNewValue;
}


bool InstagentAxnScript::get_var_data(const QString &var_name, QStringList &value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    pInstagentVariable->get_data(value);
    return true;
#else
    return false;
#endif
}

bool InstagentAxnScript::get_var_data(const QString &var_name, QList<WAYPOINT_TYPE_REF_EX> &value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    pInstagentVariable->get_data(value);
    return true;
#else
    return false;
#endif

}

bool InstagentAxnScript::set_var_data(const QString &var_name, const QStringList &value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    QWriteLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    pInstagentVariable->set_data(value);
    return true;
#else
    return false;
#endif

}

bool InstagentAxnScript::set_var_data(const QString &var_name, const QList<WAYPOINT_TYPE_REF_EX> &value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QWriteLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    pInstagentVariable->set_data(value);
    return true;
#else
    return false;
#endif

}


bool InstagentAxnScript::set_var_data_stringlist_item(const QString &var_name,const int32_t& index, const QString& value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    QWriteLocker locker(m_data_pool_mutex);
    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->set_data_stringlist_item(index, value);
#else
    return false;
#endif
}

bool InstagentAxnScript::set_var_data_stringlist_item_insert(const QString &var_name,const int32_t& index, const QString& value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QWriteLocker locker(m_data_pool_mutex);
    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->set_data_stringlist_item_insert(var_name, index, value);
#else
    return false;
#endif
}
bool InstagentAxnScript::set_var_data_stringlist_item_remove(const QString &var_name,const int32_t& index)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QWriteLocker locker(m_data_pool_mutex);
    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->set_data_stringlist_item_remove(index);
#else
    return false;
#endif
}

bool InstagentAxnScript::set_var_data_waypoints_item(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QWriteLocker locker(m_data_pool_mutex);
    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->set_data_waypoints_item(index, value);
#else
    return false;
#endif
}


bool InstagentAxnScript::set_var_data_waypoints_item_insert(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QWriteLocker locker(m_data_pool_mutex);
    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->set_data_waypoints_item_insert(var_name, index, value);
#else
    return false;
#endif
}
bool InstagentAxnScript::set_var_data_waypoints_item_remove(const QString &var_name,const int32_t& index)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QWriteLocker locker(m_data_pool_mutex);
    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->set_data_waypoints_item_remove(index);
#else
    return false;
#endif
}



bool InstagentAxnScript::get_var_data_stringlist_item(const QString &var_name,const int32_t& index, QString& value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);
    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->get_data_stringlist_item(index, value);
#else
    return false;
#endif
}


bool InstagentAxnScript::get_var_data_waypoints_item(const QString &var_name, const int32_t &index, WAYPOINT_TYPE_REF_EX &value)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return false;
    }
    return pInstagentVariable->get_data_waypoints_item(index, value);
#else
    return false;
#endif
}

int32_t InstagentAxnScript::get_var_data_stringlist_size(const QString &var_name)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return 0;
    }
    return pInstagentVariable->get_data_stringlist_size();
#else
    return 0;
#endif
}

int32_t InstagentAxnScript::get_var_data_waypoints_size(const QString &var_name)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return 0;
    }
    return pInstagentVariable->get_data_waypoints_size();
#else
    return 0;
#endif
}


bool InstagentAxnScript::has_var(const QString &var)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadLocker locker(m_data_pool_mutex);
    return this->data_pool_.contains(var);
#else
    return false;
#endif
}

bool InstagentAxnScript::insert_var(InstagentVariable *var)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (!var) {
            return false;
        }
        auto name = var->vardef()->varKeyword();
        if (this->has_var(name))
        {
            return false;
        }
        else
        {
            QWriteLocker locker(m_data_pool_mutex);
            this->data_pool_.insert(name, var);
            return true;
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        //if (m_AgentHandle)
        //{
        //    auto name = var->vardef()->varKeyword();
        //    auto var = m_AgentHandle->m_AgentSpaceManager.getActionsVariable(axnKeyword().toStdString(), name.toStdString());
        //    if (var.has_value())
        //    {
        //        return false;
        //    }
        //    return true;
        //}
        return false;
    }
    break;
    default:
        break;
    }
    return false;
}

void InstagentAxnScript::clear_resource()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(m_data_pool_mutex);
        DELETELATER_CONTAINER_MAP(this->data_pool_);
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_AgentHandle)
        {
            m_AgentHandle->clearActionsVariables(axnKeyword_.toStdString());
        }
    }
    break;
    default:
        break;
    }
}
}
