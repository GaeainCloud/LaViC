#include "InstagentVariablePool.h"
#include "InstagentGlobals.h"
#include "InstagentVariableGlobals.h"
#include "Instagent.h"
#include "InstagentGlobals.h"
#include "InstagentScript/InstagentScriptBase.h"

namespace iagnt {

InstagentVariablePool::InstagentVariablePool(InstagentVariableDefs * vardefs, QObject *parent)
    : QObject(nullptr)
    , vardefs_(vardefs)
    , m_data_pool_mutex(new QReadWriteLock(QReadWriteLock::Recursive))
{

}

InstagentVariablePool::~InstagentVariablePool()
{
    clear_resource();
    if (m_data_pool_mutex)
    {
        delete m_data_pool_mutex;
    }
}

void InstagentVariablePool::from_json(const QJsonObject& jo) {
    InstagentKeys c;
    InstagentVarsKeys varc;
    QJsonArray vja;
    if(jo.contains(c.key_varpool) && jo.value(c.key_varpool).isArray())
    {
        //agent vardefs
        vja = jo[c.key_varpool].toArray();
    }
    else if(jo.contains("poiVarDefs") && jo.value("poiVarDefs").isArray())
    {
        //poi vardefs
        vja = jo["poiVarDefs"].toArray();
    }
    if (!vardefs_) {
        return;
    }
    std::unordered_map<QString, InstagentOneVariableDef*> _varsig_def_map;
    auto varkeywords = vardefs_->varkeywords();
    for (auto vkywd : varkeywords)
    {
        auto vardef = vardefs_->vardef_or_null(vkywd);
        if (vardef)
        {
            _varsig_def_map.insert(std::make_pair(vardef->varSig(), vardef));
        }
    }


    for (auto iv = 0, nv = vja.size(); iv < nv; ++iv)
    {
        auto varja = vja.at(iv).toObject();
        auto vkywdsig = varja.value(varc.key_varSig).toString();



#if 0
        auto vardef = vardefs_->vardef_or_null(vkywd);
        if (vardef) {
            auto var = new iagnt::InstagentVariable(vardef, nullptr);
            var->from_json(varja);
            auto added = this->insert_var(var);
            if (!added) {
                var->deleteLater();
                delete var;
            } else {
                varkeywords_.append(vkywd);
            }
        }
#else
        auto _varsig_def_map_itor = _varsig_def_map.find(vkywdsig);
        if (_varsig_def_map_itor != _varsig_def_map.end())
        {
            auto vardef = _varsig_def_map_itor->second;
            if (vardef)
            {
                auto vkywd = vardef->varKeyword();
                auto var = new iagnt::InstagentVariable(vardef, nullptr);
                var->from_json(varja);
                auto added = this->insert_var(var);
                if (!added)
                {
                    var->deleteLater();
                    delete var;
                }
                else
                {
                    varkeywords_.append(vkywd);
                }
            }
        }

        //auto varkeywords = vardefs_->varkeywords();
        //for (auto vkywd : varkeywords)
        //{
        //    auto vardef = vardefs_->vardef_or_null(vkywd);
        //    if (vardef && vardef->varSig() == vkywdsig)
        //    {
        //        auto var = new iagnt::InstagentVariable(vardef, nullptr);
        //        var->from_json(varja);
        //        auto added = this->insert_var(var);
        //        if (!added) 
        //        {
        //            var->deleteLater();
        //            delete var;
        //        }
        //        else 
        //        {
        //            varkeywords_.append(vkywd);
        //        }
        //        break;
        //    }
        //}
#endif
    }
}
void InstagentVariablePool::to_json(QJsonObject& jo) {

    InstagentKeys c;
    QJsonArray varja;
    for (auto varkeyword : this->varkeywords_)
    {
        QReadLocker locker(m_data_pool_mutex);

        InstagentVariable* pInstagentVariable = nullptr;
        if (this->data_pool_.contains(varkeyword))
        {
            pInstagentVariable = this->data_pool_.value(varkeyword);
        }

        if(pInstagentVariable)
        {
            QJsonObject vja;
            pInstagentVariable->to_json(vja);
            varja.append(vja);
        }
    }
    jo[c.key_varpool] = varja;
}

void InstagentVariablePool::clear_resource()
{
    QWriteLocker locker(m_data_pool_mutex);
    DELETELATER_CONTAINER_MAP(this->data_pool_);
    this->varkeywords_.clear();
}

bool InstagentVariablePool::has_var(const QString &var)
{
    QReadLocker locker(m_data_pool_mutex);
    return this->data_pool_.contains(var);
}

bool InstagentVariablePool::insert_var(InstagentVariable *var)
{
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
}

//InstagentVariable *InstagentVariablePool::get_var(const QString &var)
//{
//    QReadLocker locker(m_data_pool_mutex);
//    if (this->data_pool_.contains(var))
//    {
//        return this->data_pool_.value(var);
//    }
//    else
//    {
//        return nullptr;
//    }
//}

void InstagentVariablePool::reset_var(InstagentOneVariableDef *vardef)
{
    if (!vardef) {
        return;
    }
    bool bUpdateNewValue = false;
    auto vkeyword = vardef->varKeyword();
    if (!has_var(vkeyword)) {
        // 如果不包含关键字，那么要新建一个变量
        auto var = new iagnt::InstagentVariable(vardef, nullptr);
        bUpdateNewValue = var->set_raw_data(vardef->varDefaultRawRef());
        auto added = insert_var(var);
        if (!added)
        {
            // 加载失败要负责释放var
            var->deleteLater();
            delete var;
            bUpdateNewValue = false;
        }
    }
    else
    {
        // 如果已经包含变量，那么此时直接刷新变量值

        QReadLocker locker(m_data_pool_mutex);

        InstagentVariable* pInstagentVariable = nullptr;
        if (this->data_pool_.contains(vkeyword))
        {
            pInstagentVariable = this->data_pool_.value(vkeyword);
        }

        if(pInstagentVariable)
        {
            bUpdateNewValue = pInstagentVariable->set_raw_data(vardef->varDefaultRawRef());
        }
    }
//    if(bUpdateNewValue)
    {
        trigger_var_update_callback(vkeyword);
    }
}

AgentVardefType InstagentVariablePool::varType(const QString &var_name)
{
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return AGENT_VARDEF_NUMBER;
    }
    return pInstagentVariable->vardef()->varType();
}

void InstagentVariablePool::setVarType(const QString &var_name, const AgentVardefType &newVarType)
{
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return;
    }
    return pInstagentVariable->vardef()->setVarType(newVarType);
}

bool InstagentVariablePool::getUpdateStatus(const QString &var_name)
{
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
    return pInstagentVariable->getUpdateStatus();
}

void InstagentVariablePool::setUpdateStatus(const QString &var_name,bool bUpdate)
{
    QReadLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return;
    }
    return pInstagentVariable->setUpdateStatus(bUpdate);
}

void InstagentVariablePool::set_data_updatestatus_new(const QString &var_name)
{
    QWriteLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return;
    }
    return pInstagentVariable->set_data_updatestatus_new();
}

void InstagentVariablePool::set_data_updatestatus_old(const QString &var_name)
{
    QWriteLocker locker(m_data_pool_mutex);

    InstagentVariable* pInstagentVariable = nullptr;
    if (this->data_pool_.contains(var_name))
    {
        pInstagentVariable = this->data_pool_.value(var_name);
    }

    if(nullptr == pInstagentVariable)
    {
        return;
    }
    return pInstagentVariable->set_data_updatestatus_old();
}



bool InstagentVariablePool::get_var_data_string(const QString &var_name,QString& value,const QJsonArray& extras/* = QJsonArray()*/)
{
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
    return true;
}

bool InstagentVariablePool::get_var_data_stringlist(const QString &var_name,QStringList& value,const QJsonArray& extras/* = QJsonArray()*/)
{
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
    return true;
}

bool InstagentVariablePool::get_var_data_position(const QString &var_name,double& x, double& y, double& z, double &sim_timestamp, const QJsonArray& extras /*= QJsonArray()*/)
{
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

    return true;
}

bool InstagentVariablePool::get_var_data_location(const QString &var_name,double& lon, double& lat, double& hgt, int& ref, double &sim_timestamp, const QJsonArray& extras /*= QJsonArray()*/)
{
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
    return true;
}

bool InstagentVariablePool::set_var_data_raw(const QString &var_name,const QJsonArray& value)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        bUpdateNewValue = pInstagentVariable->set_raw_data(value);
    }

    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}

bool InstagentVariablePool::set_var_data_position(const QString &var_name,const double& x, const double& y, const double& z, const double& sim_timestamp, const QJsonArray& extras/* = QJsonArray()*/)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        POSITION_TYPE_REF_EX val;
        val.position_ref.x = x;
        val.position_ref.y = y;
        val.position_ref.z = z;
        val.position_ref.sim_timestamp = sim_timestamp;
        bUpdateNewValue=pInstagentVariable->set_data(val);
    }

    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}

bool InstagentVariablePool::set_var_data_location(const QString &var_name,const double& lon, const double& lat, const double& hgt,const int& ref, const double& sim_timestamp, const QJsonArray& extras/* = QJsonArray()*/)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        LOCATION_TYPE_REF_EX val;
        val.location_ref.lon = lon;
        val.location_ref.lat = lat;
        val.location_ref.hgt = hgt;
        val.location_ref.ref = ref;
        val.location_ref.sim_timestamp = sim_timestamp;
        bUpdateNewValue=pInstagentVariable->set_data(val);
    }

    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}


bool InstagentVariablePool::set_var_data_stringlist_item(const QString &var_name,const int32_t& index, const QString& value)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        bUpdateNewValue=pInstagentVariable->set_data_stringlist_item(index, value);
    }
    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}

bool InstagentVariablePool::set_var_data_stringlist_item_insert(const QString &var_name,const int32_t& index, const QString& value)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        bUpdateNewValue=pInstagentVariable->set_data_stringlist_item_insert(var_name, index, value);
    }
    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}

bool InstagentVariablePool::set_var_data_stringlist_item_remove(const QString &var_name,const int32_t& index)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        bUpdateNewValue=pInstagentVariable->set_data_stringlist_item_remove(index);
    }
    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}

bool InstagentVariablePool::set_var_data_waypoints_item(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        bUpdateNewValue=pInstagentVariable->set_data_waypoints_item(index, value);
    }
    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}


bool InstagentVariablePool::set_var_data_waypoints_item_insert(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value)
{    
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        bUpdateNewValue=pInstagentVariable->set_data_waypoints_item_insert(var_name, index, value);
    }
    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}

bool InstagentVariablePool::set_var_data_waypoints_item_remove(const QString &var_name,const int32_t& index)
{
    bool bUpdateNewValue = false;
    {
        InstagentVariable* pInstagentVariable = nullptr;
        {
            QWriteLocker locker(m_data_pool_mutex);

            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if (nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
            }
        }
        bUpdateNewValue=pInstagentVariable->set_data_waypoints_item_remove(index);
    }
    if(bUpdateNewValue)
    {
        trigger_var_update_callback(var_name);
    }
    return bUpdateNewValue;
}



bool InstagentVariablePool::get_var_data_stringlist_item(const QString &var_name,const int32_t& index, QString& value)
{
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
}

bool InstagentVariablePool::get_var_data_waypoints_item(const QString &var_name,const int32_t& index, WAYPOINT_TYPE_REF_EX& value)
{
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
}

int32_t InstagentVariablePool::get_var_data_stringlist_size(const QString &var_name)
{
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
}

int32_t InstagentVariablePool::get_var_data_waypoints_size(const QString &var_name)
{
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
}

void InstagentVariablePool::append_var_update_callback_func_list(var_update_trigger_callback _var_update_trigger_callback)
{
    QWriteLocker locker(&m_var_update_callback_func_list_mutex);
    auto itor = std::find_if(m_var_update_callback_func_list.begin(),
                             m_var_update_callback_func_list.end(),[&](const std::list<var_update_trigger_callback>::value_type &vt)
                             {
                                 return vt.target<void(*)(const QString &)>() == _var_update_trigger_callback.target<void(*)(const QString &)>();
                             });
    if(itor == m_var_update_callback_func_list.end())
    {
        m_var_update_callback_func_list.push_back(std::move(_var_update_trigger_callback));
    }
}

void InstagentVariablePool::remove_var_update_callback_func_list(var_update_trigger_callback _var_update_trigger_callback)
{
    QWriteLocker locker(&m_var_update_callback_func_list_mutex);
    auto itor = std::find_if(m_var_update_callback_func_list.begin(),
                             m_var_update_callback_func_list.end(),[&](const std::list<var_update_trigger_callback>::value_type &vt)
                             {
                                 return vt.target<void(*)(const QString &)>() == _var_update_trigger_callback.target<void(*)(const QString &)>();
                             });
    if(itor != m_var_update_callback_func_list.end())
    {
        m_var_update_callback_func_list.erase(itor);
    }
}

void InstagentVariablePool::trigger_var_update_callback(const QString &var_name)
{
    switch (iagnt::InstagentScriptBase::get_script_version())
    {
    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&m_var_update_callback_func_list_mutex);
        auto itor = m_var_update_callback_func_list.begin();
        while (itor != m_var_update_callback_func_list.end())
        {
            const var_update_trigger_callback& _var_update_trigger_callback = *itor;
            if (_var_update_trigger_callback)
            {
                _var_update_trigger_callback(var_name);
            }
            itor++;
        }
#endif
    }
    break;
    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
}

}


