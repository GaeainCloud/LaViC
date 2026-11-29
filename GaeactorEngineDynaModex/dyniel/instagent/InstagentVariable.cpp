#include "InstagentVariable.h"
#include "InstagentVariableGlobals.h"
#include "InstagentVariables.h"
#include "InstagentGlobals.h"
#include  <QWriteLocker>
#include  <QReadLocker>
#include "VariableDecoratorBase.h"
#include "VariableDecoratorFactory.h"
#include "AosKernelCommon.h"
#include "InstagentScript/InstagentScriptBase.h"
#include "script/AgentHandle.h"



namespace iagnt {

InstagentVariable::InstagentVariable(InstagentOneVariableDef* vardef,
                                     QObject *parent)
    : QObject(nullptr)
    , vardef_(vardef)
    , m_pAgentHandle(nullptr)
    , m_pStateSpace(nullptr)

{

}

void InstagentVariable::from_json(const QJsonObject &ja)
{

    if(ja.contains("varDefault") && ja.value("varDefault").isArray())
    {
        m_varkeyword = "varDefault";
        m_varData = ja.value("varDefault").toArray();
    }

    if(ja.contains("varData") && ja.value("varData").isArray())
    {
        m_varkeyword = "varData";
        m_varData = ja.value("varData").toArray();
    }

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (vardef_)
        {
            auto varkeyword = vardef_->varKeyword();
            switch (vardef_->varType())
            {
            case AGENT_VARDEF_NUMBER:
            {
                double val = 0.0;
                if (m_varData.size() == 1)
                {
                    val = m_varData.at(0).toString().toDouble();
                }
                data_.push_back(this->createSpaces(varkeyword, val));
            }
            break;
            case AGENT_VARDEF_INTEGER:
            {
                int val = 0.0;
                if (m_varData.size() == 1)
                {
                    val = m_varData.at(0).toString().toInt();
                }
                data_.push_back(this->createSpaces(varkeyword, val));
            }
            break;
            case AGENT_VARDEF_STRINGS:
            {
                for (int i = 0; i < m_varData.size(); i++)
                {
                    QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(i);
                    data_.push_back(this->createSpaces(varkeyword_final, m_varData.at(i).toString().toStdString()));
                }
            }
            break;
            case AGENT_VARDEF_BYTES:
            case AGENT_VARDEF_STRING:
            {
                std::string val;
                if (m_varData.size() == 1)
                {
                    val = m_varData.at(0).toString().toStdString();
                }
                data_.push_back(this->createSpaces(varkeyword, val));
            }
            break;
            case AGENT_VARDEF_POSITION:
            {
                POSITION_TYPE_REF_EX defaultval;
                memset(&defaultval, 0, sizeof(defaultval));
                if (m_varData.size() == POSITION_ELEMENT_SIZE)
                {
                    defaultval.position_ref.x = m_varData.at(0).toString().toDouble();
                    defaultval.position_ref.y = m_varData.at(1).toString().toDouble();
                    defaultval.position_ref.z = m_varData.at(2).toString().toDouble();
                    defaultval.position_ref.sim_timestamp = m_varData.at(3).toString().toDouble();
                }
                data_.push_back(this->createSpaces(varkeyword, defaultval.position));
            }
            break;
            case AGENT_VARDEF_LOCATION:
            {
                LOCATION_TYPE_REF_EX defaultval;
                memset(&defaultval, 0, sizeof(defaultval));
                if (m_varData.size() == LOCATION_ELEMENT_SIZE)
                {
                    defaultval.location_ref.lon = m_varData.at(0).toString().toDouble();
                    defaultval.location_ref.lat = m_varData.at(1).toString().toDouble();
                    defaultval.location_ref.hgt = m_varData.at(2).toString().toDouble();
                    defaultval.location_ref.ref = m_varData.at(3).toString().toDouble();
                    defaultval.location_ref.sim_timestamp = m_varData.at(4).toString().toDouble();
                }
                data_.push_back(this->createSpaces(varkeyword, defaultval.location));
            }
            break;
            case AGENT_VARDEF_WAYPOINTS:
            {
                for (int i = 0; i < m_varData.size(); i++)
                {
                    QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(i);
                    QJsonObject waypointsobj = aos::AosKernelCommon::string_to_json_object(m_varData.at(i).toString());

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

                    data_.push_back(this->createSpaces(varkeyword_final, defaultval.waypoint));
                }
            }
            break;
            default:break;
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

void InstagentVariable::to_json(QJsonObject &ja)
{
    ja = QJsonObject();
    InstagentVarsKeys varc;
    ja.insert(varc.key_varSig, vardef_->varKeyword());


    QJsonArray varData;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (vardef_)
        {
            auto varkeyword = vardef_->varKeyword();
            switch (vardef_->varType())
            {
            case AGENT_VARDEF_NUMBER:
            {
                if (data_.size() == 1)
                {
                    auto space = data_.begin();
                    double val = 0.0;
                    std::get<1>(*space)->get_variable(val);
                    varData.push_back(QString::number(val));
                }
            }
            break;
            case AGENT_VARDEF_INTEGER:
            {
                if (data_.size() == 1)
                {
                    auto space = data_.begin();
                    int32_t val = 0.0;
                    std::get<1>(*space)->get_variable(val);
                    varData.push_back(QString::number(val));
                }
            }
            break;
            case AGENT_VARDEF_STRINGS:
            {
                auto itor = data_.begin();
                while (itor != data_.end())
                {
                    auto& space = *itor;
                    std::string val = "";
                    std::get<1>(space)->get_variable(val);
                    varData.push_back(QString::fromStdString(val));
                    itor++;
                }
            }
            break;
            case AGENT_VARDEF_BYTES:
            case AGENT_VARDEF_STRING:
            {
                if (data_.size() == 1)
                {
                    auto space = data_.begin();
                    std::string val = "";
                    std::get<1>(*space)->get_variable(val);
                    varData.push_back(QString::fromStdString(val));
                }
            }
            break;
            case AGENT_VARDEF_POSITION:
            {
                if (data_.size() == 1)
                {
                    auto space = data_.begin();
                    POSITION_TYPE val;
                    memset(&val, 0, sizeof(val));
                    std::get<1>(*space)->get_variable(val);
                    for (int j = 0; j < POSITION_ELEMENT_SIZE; j++)
                    {
                        varData.push_back(QString::number(val.data[j]));
                    }
                }
            }
            break;
            case AGENT_VARDEF_LOCATION:
            {

                if (data_.size() == 1)
                {
                    auto space = data_.begin();
                    LOCATION_TYPE val;
                    memset(&val, 0, sizeof(val));
                    std::get<1>(*space)->get_variable(val);
                    for (int j = 0; j < LOCATION_ELEMENT_SIZE; j++)
                    {
                        varData.push_back(QString::number(val.data[j]));
                    }
                }
            }
            break;
            case AGENT_VARDEF_WAYPOINTS:
            {
                auto itor = data_.begin();
                while (itor != data_.end())
                {
                    auto& space = *itor;

                    WAYPOINT_TYPE_REF_EX defaultval;
                    memset(&defaultval, 0, sizeof(defaultval));
                    std::get<1>(space)->get_variable(defaultval.waypoint);

                    QJsonObject valjs;
                    QJsonArray wpsCore;
                    wpsCore.append(defaultval.waypoint_ref.lon);
                    wpsCore.append(defaultval.waypoint_ref.lat);
                    wpsCore.append(defaultval.waypoint_ref.hgt);
                    wpsCore.append(defaultval.waypoint_ref.ref);
                    wpsCore.append(defaultval.waypoint_ref.t);
                    valjs.insert("wpsCore", wpsCore);
                    valjs.insert("useExt", defaultval.waypoint_ref.useExt);
                    valjs.insert("speed", defaultval.waypoint_ref.speed);
                    valjs.insert("roll", defaultval.waypoint_ref.roll);
                    valjs.insert("pitch", defaultval.waypoint_ref.pitch);
                    valjs.insert("yaw", defaultval.waypoint_ref.yaw);
                    valjs.insert("yawEx", defaultval.waypoint_ref.yawEx);

                    QString val = aos::AosKernelCommon::json_object_to_string(valjs);
                    varData.push_back(val);
                    itor++;
                }
            }
            break;
            default:break;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
#define TO_JSON(VARTYPE)\
case VariablesSpace::E_##VARTYPE:\
    {\
        auto valref = m_pStateSpace->get_variable<VariablesSpace::VARTYPE>();\
        if (valref.has_value())\
        {\
            varData.append(QString::fromStdString(m_pAgentHandle->parse_object_to_string(valref.value().get())));\
        }\
    }\
    break;

#define TO_JSON_EX(VARTYPE)\
case VariablesSpace::E_##VARTYPE:\
    {\
        auto valref = m_pStateSpace->get_variable<VariablesSpace::VARTYPE>();\
        if (valref.has_value())\
        {\
            varData = aos::AosKernelCommon::string_to_json_array(QString::fromStdString(m_pAgentHandle->parse_object_to_string(valref.value().get())));\
        }\
    }\
    break;

        if (m_pAgentHandle && m_pStateSpace)
        {
            auto paramtype = m_pStateSpace->getParamDataType();
            switch (paramtype)
            {
            case VariablesSpace::E_DATATYPE_NULL:
                break;
            TO_JSON(DATATYPE_BOOL)
            TO_JSON(DATATYPE_CHAR)
            TO_JSON(DATATYPE_INTEGER_8)
            TO_JSON(DATATYPE_INTEGER_16)
            TO_JSON(DATATYPE_INTEGER_32)
            TO_JSON(DATATYPE_UINTEGER_8)
            TO_JSON(DATATYPE_UINTEGER_16)
            TO_JSON(DATATYPE_UINTEGER_32)
            TO_JSON(DATATYPE_NUMERICAL)
            TO_JSON(DATATYPE_INTEGER)
            TO_JSON(DATATYPE_ID)
            TO_JSON(DATATYPE_STRING)
            TO_JSON_EX(DATATYPE_POSITION)
            TO_JSON_EX(DATATYPE_LOCATION)
            TO_JSON_EX(DATATYPE_ATTITUDE)
            TO_JSON_EX(DATATYPE_WAYPOINT)
            TO_JSON_EX(DATATYPE_BOOLS)
            TO_JSON_EX(DATATYPE_CHARS)
            TO_JSON_EX(DATATYPE_BYTES)
            TO_JSON_EX(DATATYPE_NUMERICALS)
            TO_JSON_EX(DATATYPE_INTEGERS)
            TO_JSON_EX(DATATYPE_IDS)
            TO_JSON_EX(DATATYPE_STRINGS)
            TO_JSON_EX(DATATYPE_POSITIONS)
            TO_JSON_EX(DATATYPE_LOCATIONS)
            TO_JSON_EX(DATATYPE_ATTITUDES)
            TO_JSON_EX(DATATYPE_WAYPOINTS)
            TO_JSON_EX(DATATYPE_MAP_S2b)
            TO_JSON_EX(DATATYPE_MAP_S2C)
            TO_JSON_EX(DATATYPE_MAP_S2S)
            TO_JSON_EX(DATATYPE_MAP_S2I8)
            TO_JSON_EX(DATATYPE_MAP_S2I16)
            TO_JSON_EX(DATATYPE_MAP_S2I32)
            TO_JSON_EX(DATATYPE_MAP_S2I64)
            TO_JSON_EX(DATATYPE_MAP_S2U8)
            TO_JSON_EX(DATATYPE_MAP_S2U16)
            TO_JSON_EX(DATATYPE_MAP_S2U32)
            TO_JSON_EX(DATATYPE_MAP_S2ID)
            TO_JSON_EX(DATATYPE_MAP_S2N)
            TO_JSON_EX(DATATYPE_MAP_S2P)
            TO_JSON_EX(DATATYPE_MAP_S2L)
            TO_JSON_EX(DATATYPE_MAP_S2A)
            TO_JSON_EX(DATATYPE_MAP_S2W)
            TO_JSON_EX(DATATYPE_MAP_I2b)
            TO_JSON_EX(DATATYPE_MAP_I2C)
            TO_JSON_EX(DATATYPE_MAP_I2S)
            TO_JSON_EX(DATATYPE_MAP_I2I8)
            TO_JSON_EX(DATATYPE_MAP_I2I16)
            TO_JSON_EX(DATATYPE_MAP_I2I32)
            TO_JSON_EX(DATATYPE_MAP_I2I64)
            TO_JSON_EX(DATATYPE_MAP_I2U8)
            TO_JSON_EX(DATATYPE_MAP_I2U16)
            TO_JSON_EX(DATATYPE_MAP_I2U32)
            TO_JSON_EX(DATATYPE_MAP_I2ID)
            TO_JSON_EX(DATATYPE_MAP_I2N)
            TO_JSON_EX(DATATYPE_MAP_I2P)
            TO_JSON_EX(DATATYPE_MAP_I2L)
            TO_JSON_EX(DATATYPE_MAP_I2A)
            TO_JSON_EX(DATATYPE_MAP_I2W)
            default:
                break;
            }
        }
    }
    break;
    default:
        break;
    }
    ja.insert(m_varkeyword, varData);
}

InstagentOneVariableDef *InstagentVariable::vardef() const
{
    return vardef_;
}

void InstagentVariable::set_agent_handle(VariablesSpace::AgentHandle* _AgentHandle)
{
    m_pAgentHandle = _AgentHandle;
}
void InstagentVariable::set_statespace(VariablesSpace::StateSpace* _pStateSpace)
{
    m_pStateSpace = _pStateSpace;
}

bool InstagentVariable::getUpdateStatus() const
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (data_.size() == 1)
        {
            auto space = data_.begin();
            return std::get<1>(*space)->getUpdateStatus();
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            return m_pStateSpace->getUpdateStatus();
        }
    }
    break;
    default:
        break;
    }

    return false;
}

void InstagentVariable::setUpdateStatus(bool bUpdate)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->setUpdateStatus(bUpdate);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            m_pStateSpace->setUpdateStatus(bUpdate);
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::set_data_updatestatus_new()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->set_data_updatestatus_new();
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            m_pStateSpace->set_data_updatestatus_new();
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::set_data_updatestatus_old()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->set_data_updatestatus_old();
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            m_pStateSpace->set_data_updatestatus_old();
        }
    }
    break;
    default:
        break;
    }
}

bool InstagentVariable::set_data(const double& data)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_NUMBER &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(data);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            m_pStateSpace->update_variable(data);
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}


bool InstagentVariable::set_data(const POSITION_TYPE_REF_EX &position)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_POSITION &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(position.position);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            VariablesSpace::DATATYPE_POSITION pos;
            pos.x = position.position_ref.x;
            pos.y = position.position_ref.y;
            pos.z = position.position_ref.z;
            pos.sim_timestamp = position.position_ref.sim_timestamp;
            bUpdateNewValue = m_pStateSpace->update_variable(pos);
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data(const LOCATION_TYPE_REF_EX &location)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_LOCATION &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(location.location);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            VariablesSpace::DATATYPE_LOCATION loc;
            loc.lon = location.location_ref.lon;
            loc.lat = location.location_ref.lat;
            loc.hgt = location.location_ref.hgt;
            loc.ref = location.location_ref.ref;
            loc.sim_timestamp = location.location_ref.sim_timestamp;
            bUpdateNewValue = m_pStateSpace->update_variable(loc);
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data(const int& data)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);

        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_INTEGER &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(data);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            bUpdateNewValue = m_pStateSpace->update_variable(data);
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data(const QString &data)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRING &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(data.toStdString());
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            bUpdateNewValue = m_pStateSpace->update_variable(data.toStdString());
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data(const QStringList &data)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            auto varkeyword = vardef_->varKeyword();

            int index = 0;
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (index < data.size())
                {
                    const QString& val = data.at(index);
                    QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(index);
                    std::get<3>(space) = true;
                    bUpdateNewValue |= std::get<1>(space)->update_variable(val.toStdString());
                }
                else
                {
                    bUpdateNewValue |= std::get<3>(space);
                    std::get<3>(space) = false;
                }
                index++;
                itor++;
            }
            for (int i = index; i < data.size(); i++)
            {
                const QString& val = data.at(i);
                QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(i);
                data_.push_back(this->createSpaces(varkeyword_final, val.toStdString()));
                bUpdateNewValue = true;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            VariablesSpace::DATATYPE_STRINGS strs;
            auto srcitor = data.begin();
            while (srcitor != data.end())
            {
                strs.push_back((*srcitor).toStdString());
                srcitor++;
            }
            bUpdateNewValue = m_pStateSpace->update_variable(strs);
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data(const QByteArray &data)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_BYTES &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::string val = QString(data.toHex()).toStdString();
            bUpdateNewValue = std::get<1>(*space)->update_variable(data);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            VariablesSpace::DATATYPE_BYTES bys;
            QByteArray byhex = data.toHex();
            //bys.reserve(byhex.size());
            bys.insert(bys.end(), byhex.begin(), byhex.end());
            bUpdateNewValue = m_pStateSpace->update_variable(bys);
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_raw_data(const QJsonArray &raw_data)
{
    bool bUpdateNewValue = false;
    if (!vardef_)
    {
        return false;
    }
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_->varType() == AGENT_VARDEF_NUMBER && raw_data.size() == 1)
        {
            if (data_.size() < 1)
            {
                double val = 0.0;
                auto varkeyword = vardef_->varKeyword();
                data_.push_back(this->createSpaces(varkeyword, val));
            }

            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(raw_data[0].toString().toDouble());
        }
        else if (vardef_->varType() == AGENT_VARDEF_INTEGER && raw_data.size() == 1)
        {
            if (data_.size() < 1)
            {
                int val = 0.0;
                auto varkeyword = vardef_->varKeyword();
                data_.push_back(this->createSpaces(varkeyword, val));
            }

            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(raw_data[0].toString().toInt());
        }
        else if (vardef_->varType() == AGENT_VARDEF_STRING && raw_data.size() == 1)
        {
            if (data_.size() < 1)
            {
                std::string val;
                auto varkeyword = vardef_->varKeyword();
                data_.push_back(this->createSpaces(varkeyword, val));
            }
            auto space = data_.begin();
            bUpdateNewValue = std::get<1>(*space)->update_variable(raw_data[0].toString().toStdString());
        }
        else if (vardef_->varType() == AGENT_VARDEF_BYTES && raw_data.size() == 1)
        {
            if (data_.size() < 1)
            {
                std::string val;
                auto varkeyword = vardef_->varKeyword();
                data_.push_back(this->createSpaces(varkeyword, val));
            }
            auto space = data_.begin();
            std::string val = QString(raw_data[0].toString().toUtf8().toHex()).toStdString();
            bUpdateNewValue = std::get<1>(*space)->update_variable(val);
        }
        else if (vardef_->varType() == AGENT_VARDEF_POSITION && raw_data.size() == POSITION_ELEMENT_SIZE)
        {
            POSITION_TYPE_REF_EX position;
            if (data_.size() < 1)
            {
                memset(&position, 0, sizeof(position));
                auto varkeyword = vardef_->varKeyword();
                data_.push_back(this->createSpaces(varkeyword, position.position));
            }
            auto space = data_.begin();
            position.position_ref.x = raw_data[0].toString().toDouble();
            position.position_ref.y = raw_data[1].toString().toDouble();
            position.position_ref.z = raw_data[2].toString().toDouble();
            position.position_ref.sim_timestamp = raw_data[3].toString().toDouble();
            bUpdateNewValue = std::get<1>(*space)->update_variable(position.position);
        }
        else if (vardef_->varType() == AGENT_VARDEF_LOCATION && raw_data.size() == LOCATION_ELEMENT_SIZE)
        {
            LOCATION_TYPE_REF_EX location;
            if (data_.size() < 1)
            {
                memset(&location, 0, sizeof(location));
                auto varkeyword = vardef_->varKeyword();
                data_.push_back(this->createSpaces(varkeyword, location.location));
            }
            auto space = data_.begin();

            location.location_ref.lon = raw_data[0].toString().toDouble();
            location.location_ref.lat = raw_data[1].toString().toDouble();
            location.location_ref.hgt = raw_data[2].toString().toDouble();
            location.location_ref.ref = raw_data[3].toString().toInt();
            location.location_ref.sim_timestamp = raw_data[4].toString().toDouble();
            bUpdateNewValue = std::get<1>(*space)->update_variable(location.location);
        }
        else if (vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            auto varkeyword = vardef_->varKeyword();

            int index = 0;
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (index < raw_data.size())
                {
                    const QString& val = raw_data.at(index).toString();
                    QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(index);
                    std::get<3>(space) = true;
                    bUpdateNewValue |= std::get<1>(space)->update_variable(val.toStdString());
                }
                else
                {
                    bUpdateNewValue |= std::get<3>(space);
                    std::get<3>(space) = false;
                }
                index++;
                itor++;
            }
            for (int i = index; i < raw_data.size(); i++)
            {
                const QString& val = raw_data.at(i).toString();
                QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(i);
                data_.push_back(this->createSpaces(varkeyword_final, val.toStdString()));
            }
        }
        else if (vardef_->varType() == AGENT_VARDEF_WAYPOINTS)
        {
            auto varkeyword = vardef_->varKeyword();
            int index = 0;
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (index < raw_data.size())
                {
                    auto wpsarr = aos::AosKernelCommon::string_to_json_array(raw_data.at(index).toString());
                    if (wpsarr.size() == WAYPOINT_ELEMENT_SIZE)
                    {
                        WAYPOINT_TYPE_REF_EX val;
                        val.waypoint_ref.lon = wpsarr.at(0).toDouble();
                        val.waypoint_ref.lat = wpsarr.at(1).toDouble();
                        val.waypoint_ref.hgt = wpsarr.at(2).toDouble();
                        val.waypoint_ref.ref = wpsarr.at(3).toDouble();
                        val.waypoint_ref.t = wpsarr.at(4).toDouble();
                        val.waypoint_ref.useExt = wpsarr.at(5).toDouble();
                        val.waypoint_ref.speed = wpsarr.at(6).toDouble();
                        val.waypoint_ref.roll = wpsarr.at(7).toDouble();
                        val.waypoint_ref.pitch = wpsarr.at(8).toDouble();
                        val.waypoint_ref.yaw = wpsarr.at(9).toDouble();
                        val.waypoint_ref.yawEx = wpsarr.at(10).toDouble();
                        QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(index);
                        std::get<3>(space) = true;
                        bUpdateNewValue |= std::get<1>(space)->update_variable(val.waypoint);
                    }
                }
                else
                {
                    bUpdateNewValue |= std::get<3>(space);
                    std::get<3>(space) = false;
                }
                index++;
                itor++;
            }
            for (int i = index; i < raw_data.size(); i++)
            {
                auto wpsarr = aos::AosKernelCommon::string_to_json_array(raw_data.at(i).toString());
                if (wpsarr.size() == WAYPOINT_ELEMENT_SIZE)
                {
                    WAYPOINT_TYPE_REF_EX val;
                    val.waypoint_ref.lon = wpsarr.at(0).toDouble();
                    val.waypoint_ref.lat = wpsarr.at(1).toDouble();
                    val.waypoint_ref.hgt = wpsarr.at(2).toDouble();
                    val.waypoint_ref.ref = wpsarr.at(3).toDouble();
                    val.waypoint_ref.t = wpsarr.at(4).toDouble();
                    val.waypoint_ref.useExt = wpsarr.at(5).toDouble();
                    val.waypoint_ref.speed = wpsarr.at(6).toDouble();
                    val.waypoint_ref.roll = wpsarr.at(7).toDouble();
                    val.waypoint_ref.pitch = wpsarr.at(8).toDouble();
                    val.waypoint_ref.yaw = wpsarr.at(9).toDouble();
                    val.waypoint_ref.yawEx = wpsarr.at(10).toDouble();
                    QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(i);
                    data_.push_back(this->createSpaces(varkeyword_final, val.waypoint));
                    bUpdateNewValue = true;
                }
            }
        }

#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        //if (m_pStateSpace)
        //{
        //    m_pStateSpace->set_data_updatestatus_old(bUpdate);
        //}
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data(const QList<WAYPOINT_TYPE_REF_EX> &data)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_WAYPOINTS)
        {
            auto varkeyword = vardef_->varKeyword();

            int index = 0;
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (index < data.size())
                {
                    const WAYPOINT_TYPE_REF_EX& val = data.at(index);
                    QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(index);
                    std::get<3>(space) = true;
                    bUpdateNewValue |= std::get<1>(space)->update_variable(val.waypoint);
                }
                else
                {
                    bUpdateNewValue |= std::get<3>(space);
                    std::get<3>(space) = false;
                }
                index++;
                itor++;
            }
            for (int i = index; i < data.size(); i++)
            {
                const WAYPOINT_TYPE_REF_EX& val = data.at(i);
                QString varkeyword_final = QString("%1_%2").arg(varkeyword).arg(i);
                data_.push_back(this->createSpaces(varkeyword_final, val.waypoint));
                bUpdateNewValue = true;
            }
        }

#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            VariablesSpace::DATATYPE_WAYPOINTS waypoints;
            waypoints.resize(data.size());
            auto srcitor = data.begin();
            auto itor = waypoints.begin();
            while (itor != waypoints.end() && srcitor != data.end())
            {
                VariablesSpace::DATATYPE_WAYPOINT& wp = *itor;
                wp.lon = (*srcitor).waypoint_ref.lon;
                wp.lat = (*srcitor).waypoint_ref.lat;
                wp.hgt = (*srcitor).waypoint_ref.hgt;
                wp.ref = (*srcitor).waypoint_ref.ref;
                wp.t = (*srcitor).waypoint_ref.t;
                wp.useExt = (*srcitor).waypoint_ref.useExt;
                wp.speed = (*srcitor).waypoint_ref.speed;
                wp.roll = (*srcitor).waypoint_ref.roll;
                wp.pitch = (*srcitor).waypoint_ref.pitch;
                wp.yaw = (*srcitor).waypoint_ref.yaw;
                wp.yawEx = (*srcitor).waypoint_ref.yawEx;
                itor++;
                srcitor++;
            }
            bUpdateNewValue = m_pStateSpace->update_variable(waypoints);
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

void InstagentVariable::get_data(double &val,const QJsonArray& extras)
{
    val = 0.0;
    data_decorator_read(extras);

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_NUMBER &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->get_variable(val);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_NUMERICAL>();
            if (variable.has_value())
            {
                val = variable.value().get();
            }
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::get_data(int &val,const QJsonArray& extras)
{
    val = 0;
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_INTEGER &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->get_variable(val);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_ID>();
            if (variable.has_value())
            {
                val = variable.value().get();
            }
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::get_data(QString& ret,const QJsonArray& extras)
{
    std::string val = "";
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRING &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->get_variable(val);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_STRING>();
            if (variable.has_value())
            {
                val = variable.value().get();
            }
        }
    }
    break;
    default:
        break;
    }
    ret = QString::fromStdString(val);
}

void InstagentVariable::get_data(QByteArray& ret, const QJsonArray& extras)
{
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        std::string val = "";
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_BYTES &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->get_variable(val);
        }
        ret = QByteArray::fromHex(QString::fromStdString(val).toUtf8());
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_BYTES>();
            if (variable.has_value())
            {
                auto val = variable.value().get();
                QByteArray byhex;
                byhex.reserve(val.size());
                for (auto item : val)
                {
                    byhex.push_back(item);
                }
                ret = QByteArray::fromHex(byhex);
            }
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::get_data(QStringList &ret, const QJsonArray &extras)
{
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (std::get<3>(space))
                {
                    std::string val = "";
                    std::get<1>(space)->get_variable(val);
                    ret.push_back(std::move(QString::fromStdString(val)));
                }
                itor++;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_STRINGS>();
            if (variable.has_value())
            {
                auto val = variable.value().get();
                ret.reserve(val.size());
                for (auto item : val)
                {
                    ret.push_back(QString::fromStdString(item));
                }
            }
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::get_raw_data(QJsonArray& raw_data,const QJsonArray& extras)
{
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);

        std::string val = "";
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRING &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->get_variable(val);
        }
        raw_data = aos::AosKernelCommon::string_to_json_array(QString::fromStdString(val));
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


void InstagentVariable::get_data(POSITION_TYPE_REF_EX &position, const QJsonArray &extras)
{
    memset(&position, 0, sizeof(position));
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_POSITION &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->get_variable(position.position);
    }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_POSITION>();
            if (variable.has_value())
            {
                auto pos = variable.value().get();
                position.position_ref.x = pos.x;
                position.position_ref.y = pos.y;
                position.position_ref.z = pos.z;
                position.position_ref.sim_timestamp = pos.sim_timestamp;
            }
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::get_data(LOCATION_TYPE_REF_EX &location, const QJsonArray &extras)
{
    memset(&location, 0, sizeof(location));
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_LOCATION &&
            data_.size() == 1)
        {
            auto space = data_.begin();
            std::get<1>(*space)->get_variable(location.location);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_LOCATION>();
            if (variable.has_value())
            {
                auto loc = variable.value().get();
                location.location_ref.lon = loc.lon;
                location.location_ref.lat = loc.lat;
                location.location_ref.hgt = loc.hgt;
                location.location_ref.ref = loc.ref;
                location.location_ref.sim_timestamp = loc.sim_timestamp;
            }
        }
    }
    break;
    default:
        break;
    }
}

void InstagentVariable::get_data(QList<WAYPOINT_TYPE_REF_EX> &data, const QJsonArray &extras)
{
    data_decorator_read(extras);
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_WAYPOINTS)
        {
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (std::get<3>(space))
                {
                    WAYPOINT_TYPE_REF_EX val;
                    memset(&val, 0, sizeof(val));
                    std::get<1>(space)->get_variable(val.waypoint);
                    data.push_back(std::move(val));
                }
                itor++;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_WAYPOINTS>();
            if (variable.has_value())
            {
                auto waypoints = variable.value().get();
                data.reserve(waypoints.size());

                auto itor = waypoints.begin();
                while (itor != waypoints.end())
                {
                    VariablesSpace::DATATYPE_WAYPOINT& wp = *itor;
                    WAYPOINT_TYPE_REF_EX tmp;
                    tmp.waypoint_ref.lon= wp.lon;
                    tmp.waypoint_ref.lat = wp.lat;
                    tmp.waypoint_ref.hgt = wp.hgt;
                    tmp.waypoint_ref.ref = wp.ref;
                    tmp.waypoint_ref.t = wp.t;
                    tmp.waypoint_ref.useExt = wp.useExt;
                    tmp.waypoint_ref.speed = wp.speed;
                    tmp.waypoint_ref.roll = wp.roll;
                    tmp.waypoint_ref.pitch = wp.pitch;
                    tmp.waypoint_ref.yaw = wp.yaw;
                    tmp.waypoint_ref.yawEx = wp.yawEx;
                    data.push_back(tmp);
                    itor++;
                }
            }
        }
    }
    break;
    default:
        break;
    }
}

bool InstagentVariable::set_data_stringlist_item(const int32_t& index, const QString& value)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);

        if (index < 0 || index > data_.size())
        {
            return bUpdateNewValue;
        }
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            auto& space = data_.at(index);

            if (std::get<3>(space))
            {
                bUpdateNewValue = std::get<1>(space)->update_variable(value.toStdString());
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_STRINGS>();
            if (variable.has_value())
            {
                auto strings = variable.value().get();
                if (index < 0 || index > strings.size())
                {
                    return bUpdateNewValue;
                }
                auto it = strings.begin();
                std::advance(it, index);
                if (it != strings.end())
                {
                    *it = value.toStdString();
                    bUpdateNewValue = true;
                }
            }
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}


bool InstagentVariable::set_data_stringlist_item_insert(const QString &var_name, const int32_t& index, const QString& value)
{
    bool bUpdateNewValue = false;
    if(index < 0)
    {
        return bUpdateNewValue;
    }
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            if (index < data_.size())
            {
                QString varkeyword_final = QString("%1_%2").arg(var_name).arg(index);
                data_.insert(index, this->createSpaces(varkeyword_final, value.toStdString()));
            }
            else
            {
                QString varkeyword_final = QString("%1_%2").arg(var_name).arg(data_.size());
                data_.push_back(this->createSpaces(varkeyword_final, value.toStdString()));
            }
            bUpdateNewValue = true;
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_STRINGS>();
            if (variable.has_value())
            {
                auto strings = variable.value().get();
                if (index < strings.size())
                {
                    auto it = strings.begin();
                    std::advance(it, index);
                    if (it != strings.end())
                    {
                        strings.insert(it, value.toStdString());
                        bUpdateNewValue = true;
                    }
                }
                else
                {
                    strings.push_back(value.toStdString());
                    bUpdateNewValue = true;
                }
            }
        }
    }
    break;
    default:
        break;
    }

    return bUpdateNewValue;
}

bool InstagentVariable::set_data_stringlist_item_remove(const int32_t& index)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (index < 0 || index > data_.size())
        {
            return false;
        }
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            auto& space = data_.at(index);

            if (std::get<1>(space))
            {
                delete std::get<1>(space);
            }
            data_.removeAt(index);
            bUpdateNewValue = true;
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_STRINGS>();
            if (variable.has_value())
            {
                auto strings = variable.value().get();
                if (index < 0 || index > strings.size())
                {
                    return bUpdateNewValue;
                }
                auto it = strings.begin();
                std::advance(it, index);
                if (it != strings.end())
                {
                    strings.erase(it);
                    bUpdateNewValue = true;
                }
            }
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data_waypoints_item(const int32_t& index, const WAYPOINT_TYPE_REF_EX& value)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (index < 0 || index > data_.size())
        {
            return false;
        }
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_WAYPOINTS)
        {
            auto& space = data_.at(index);

            if (std::get<3>(space))
            {
                bUpdateNewValue = std::get<1>(space)->update_variable(value.waypoint);
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_WAYPOINTS>();
            if (variable.has_value())
            {
                auto waypoints = variable.value().get();
                if (index < 0 || index > waypoints.size())
                {
                    return bUpdateNewValue;
                }
                auto it = waypoints.begin();
                std::advance(it, index);
                if (it != waypoints.end())
                {
                    VariablesSpace::DATATYPE_WAYPOINT waypoint;
                    waypoint.lon = value.waypoint_ref.lon;
                    waypoint.lat = value.waypoint_ref.lat;
                    waypoint.hgt = value.waypoint_ref.hgt;
                    waypoint.ref = value.waypoint_ref.ref;
                    waypoint.t = value.waypoint_ref.t;
                    waypoint.useExt = value.waypoint_ref.useExt;
                    waypoint.speed = value.waypoint_ref.speed;
                    waypoint.roll = value.waypoint_ref.roll;
                    waypoint.pitch = value.waypoint_ref.pitch;
                    waypoint.yaw = value.waypoint_ref.yaw;
                    waypoint.yawEx = value.waypoint_ref.yawEx;
                    *it = waypoint;
                    bUpdateNewValue = true;
                }
            }
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data_waypoints_item_insert(const QString &var_name, const int32_t& index, const WAYPOINT_TYPE_REF_EX& value)
{
    bool bUpdateNewValue = false;
    if(index < 0)
    {
        return bUpdateNewValue;
    }
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);

        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            if (index < data_.size())
            {
                QString varkeyword_final = QString("%1_%2").arg(var_name).arg(index);
                data_.insert(index, this->createSpaces(varkeyword_final, value.waypoint));
            }
            else
            {
                QString varkeyword_final = QString("%1_%2").arg(var_name).arg(data_.size());
                data_.push_back(this->createSpaces(varkeyword_final, value.waypoint));
            }

            bUpdateNewValue = true;
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_WAYPOINTS>();
            if (variable.has_value())
            {
                auto waypoints = variable.value().get();

                VariablesSpace::DATATYPE_WAYPOINT waypoint;
                waypoint.lon = value.waypoint_ref.lon;
                waypoint.lat = value.waypoint_ref.lat;
                waypoint.hgt = value.waypoint_ref.hgt;
                waypoint.ref = value.waypoint_ref.ref;
                waypoint.t = value.waypoint_ref.t;
                waypoint.useExt = value.waypoint_ref.useExt;
                waypoint.speed = value.waypoint_ref.speed;
                waypoint.roll = value.waypoint_ref.roll;
                waypoint.pitch = value.waypoint_ref.pitch;
                waypoint.yaw = value.waypoint_ref.yaw;
                waypoint.yawEx = value.waypoint_ref.yawEx;
                if (index < waypoints.size())
                {
                    auto it = waypoints.begin();
                    std::advance(it, index);
                    if (it != waypoints.end())
                    {
                        waypoints.insert(it, waypoint);
                        bUpdateNewValue = true;
                    }
                }
                else
                {
                    waypoints.push_back(waypoint);
                    bUpdateNewValue = true;
                }
            }
        }

    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::set_data_waypoints_item_remove(const int32_t& index)
{
    bool bUpdateNewValue = false;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&data_mtx_rw_);
        if (index < 0 || index > data_.size())
        {
            return bUpdateNewValue;
        }
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_WAYPOINTS)
        {
            auto& space = data_.at(index);

            if (std::get<1>(space))
            {
                delete std::get<1>(space);
            }
            data_.removeAt(index);
            bUpdateNewValue = true;
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_WAYPOINTS>();
            if (variable.has_value())
            {
                auto waypoints = variable.value().get();
                if (index < 0 || index > waypoints.size())
                {
                    return bUpdateNewValue;
                }
                auto it = waypoints.begin();
                std::advance(it, index);
                if (it != waypoints.end())
                {
                    waypoints.erase(it);
                    bUpdateNewValue = true;
                }
            }
        }
    }
    break;
    default:
        break;
    }
    return bUpdateNewValue;
}

bool InstagentVariable::get_data_stringlist_item(const int32_t& index, QString& value)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);

        if (index < 0 || index > data_.size())
        {
            return false;
        }
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            auto& space = data_.at(index);

            if (std::get<3>(space))
            {
                std::string val = "";
                std::get<1>(space)->get_variable(val);
                value = QString::fromStdString(val);
                return true;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_STRINGS>();
            if (variable.has_value())
            {
                auto strings = variable.value().get();
                if (index < 0 || index > strings.size())
                {
                    return false;
                }
                auto it = strings.begin();
                std::advance(it, index);
                if (it != strings.end())
                {
                    value = QString::fromStdString(*it);
                    return true;
                }
            }
        }
    }
    break;
    default:
        break;
    }
    return false;
}

bool InstagentVariable::get_data_waypoints_item(const int32_t& index, WAYPOINT_TYPE_REF_EX& value)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);

        if (index < 0 || index > data_.size())
        {
            return false;
        }
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_WAYPOINTS)
        {
            auto& space = data_.at(index);

            if (std::get<3>(space))
            {
                memset(&value, 0, sizeof(value));
                std::get<1>(space)->get_variable(value.waypoint);
                return true;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_WAYPOINTS>();
            if (variable.has_value())
            {
                auto waypoints = variable.value().get();
                if (index < 0 || index > waypoints.size())
                {
                    return false;
                }
                auto it = waypoints.begin();
                std::advance(it, index);
                if (it != waypoints.end())
                {
                    VariablesSpace::DATATYPE_WAYPOINT waypoint = *it;
                    value.waypoint_ref.lon = waypoint.lon;
                    value.waypoint_ref.lat = waypoint.lat;
                    value.waypoint_ref.hgt = waypoint.hgt;
                    value.waypoint_ref.ref = waypoint.ref;
                    value.waypoint_ref.t = waypoint.t;
                    value.waypoint_ref.useExt = waypoint.useExt;
                    value.waypoint_ref.speed = waypoint.speed;
                    value.waypoint_ref.roll = waypoint.roll;
                    value.waypoint_ref.pitch = waypoint.pitch;
                    value.waypoint_ref.yaw = waypoint.yaw;
                    value.waypoint_ref.yawEx = waypoint.yawEx;
                    return true;
                }
            }
        }
    }
    break;
    default:
        break;
    }
    return false;
}

int32_t InstagentVariable::get_data_stringlist_size()
{
    int32_t isize = 0;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_STRINGS)
        {
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (std::get<3>(space))
                {
                    isize++;
                }
                itor++;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_STRINGS>();
            if (variable.has_value())
            {
                auto strings = variable.value().get();
                isize = strings.size();
            }
        }
    }
    break;
    default:
        break;
    }
    return isize;
}

int32_t InstagentVariable::get_data_waypoints_size()
{
    int32_t isize = 0;
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&data_mtx_rw_);
        if (vardef_ &&
            vardef_->varType() == AGENT_VARDEF_WAYPOINTS)
        {
            auto itor = data_.begin();
            while (itor != data_.end())
            {
                auto& space = *itor;
                if (std::get<3>(space))
                {
                    isize++;
                }
                itor++;
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {

        if (m_pStateSpace)
        {
            auto variable = m_pStateSpace->get_variable<VariablesSpace::DATATYPE_WAYPOINTS>();
            if (variable.has_value())
            {
                auto waypoints = variable.value().get();
                isize = waypoints.size();
            }
        }
    }
    break;
    default:
        break;
    }
    return isize;
}

void InstagentVariable::init_decorator(Instagent *agent, QString bind_key)
{
    if (!require_decorator()) {
        return;
    }

    // initialize the decorate using decorator factory
    auto decorator_plugin = this->vardef()->decorator();

    // instantiate decorate with agent and bind key
    this->decorator_ = iagnt::VariableDecoratorFactory::build_vardecorator_or_null(decorator_plugin,
                                                                                   agent,
                                                                                   bind_key,
                                                                                   this);
}

bool InstagentVariable::require_decorator()
{
    if (this->vardef()->decorator().trimmed().isEmpty()) {
        return false;
    } else if (this->decorator_ != nullptr) {
        return false;
    } else {
        return true;
    }
}

void InstagentVariable::data_decorator_read(const QJsonArray& extras)
{
    if (this->decorator_)
    {
        this->decorator_->decorate(QJsonArray(), extras);
    }

}

}

