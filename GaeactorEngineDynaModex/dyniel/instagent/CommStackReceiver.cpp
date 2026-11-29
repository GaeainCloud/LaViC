#include "CommStackReceiver.h"
#include "FrameEngineCore.h"
#include "Instagent.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "InstSensingMediaPhysics.h"
#include "ParamValuePack.h"
#include "ParameterDef.h"
#include "easy/profiler.h"
#include "runningmodeconfig.h"

namespace iagnt {


CommStackReceiver::CommStackReceiver(Instagent* agent, QObject *parent)
    : QObject{nullptr}
    , agent_(agent)
{

}

CommStackReceiver::~CommStackReceiver()
{

}

void CommStackReceiver::from_json(const QJsonObject &jo)
{
    // clear usages and settings hash table
    commstack_usages_.clear();
    settings_.clear();


    // update usages and settings hash table
    auto cmmstkja = jo["commStacks"].toArray();
    for (auto icj = 0, ncj = cmmstkja.size(); icj < ncj; ++icj) {
        auto cmmstkjo = cmmstkja[icj].toObject();
        cmmstk::CommStackSettings cmmstk;
        cmmstk.from_json(cmmstkjo);
        settings_.insert(cmmstk.usage, cmmstk);
        commstack_usages_.append(cmmstk.usage);
        auto physicsjo = cmmstkjo["physics"].toObject();
        ifldmd::InstSensingMediaPhysics physics;
        physics.from_json(physicsjo);
        physics_set_.insert(cmmstk.usage, physics);
    }
}

void CommStackReceiver::to_json(QJsonObject &jo)
{
    QJsonArray cmmstkja;
    for (auto usage : commstack_usages_) {
        QJsonObject cmmstkjo;
        settings_[usage].to_json(cmmstkjo);

        QJsonObject physicsjo;
        physics_set_[usage].to_json(physicsjo);
        cmmstkjo["physics"] = physicsjo;

        cmmstkja.append(cmmstkjo);
        
    }
    jo["commStacks"] = cmmstkja;
}


bool CommStackReceiver::receive_commstack_frame(const QString &usage,
                                                const QString &engineKeyedName,
                                                const QString &frameHexTxt)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
#if 0
    bool bExtract= false;
    if (settings_.contains(usage)) {
        auto& s = settings_[usage];
        if (s.refFrameMappings.contains(engineKeyedName))
        {
            // get the engine
#if 0
            auto engine = aos::FrameEngineCore::load_engine(qApp,
                                                            engineKeyedName);

#else
            const auto kep = aos::KernelEnginePool::instance();
            const auto engine = kep->engine_or_null(engineKeyedName);
#endif
    // get mappings
            auto varMappings = s.refFrameMappings.value(engineKeyedName);
            // loop on all mappings
            auto keywords = varMappings.keys();
            for (auto var_name : keywords)
            {
                bExtract = true;
                bool b_var_exist = agent_->varpool()->has_var(var_name);
                if(b_var_exist)
                {
                    auto _AgentVardefType = agent_->varpool()->varType(var_name);
                    switch (_AgentVardefType) {
                    case iagnt::AGENT_VARDEF_NUMBER:
                    case iagnt::AGENT_VARDEF_INTEGER:
                    case iagnt::AGENT_VARDEF_STRING:
                    case iagnt::AGENT_VARDEF_BYTES:
                    case iagnt::AGENT_VARDEF_STRINGS:
                    {
                        QHash<qint32, QString> params = varMappings.value(var_name);
                        if(params.size() == 1)
                        {
                            for(auto vararrayindex : params.keys())
                            {
                                auto param = params.value(vararrayindex);
                                // get param
                                aos::ParamDataType t;
                                auto value = engine->reparse(QByteArray::fromHex(frameHexTxt.toUtf8()), param.toUtf8(), t);

                                if(value.isEmpty())
                                {
                                    bExtract &= false;
//                                    std::cout<<"error --- comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;
                                }
                                else
                                {
//                                    std::cout<<"succeed +++ comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;

                                    switch (_AgentVardefType) {
                                    case iagnt::AGENT_VARDEF_NUMBER:
                                    {
                                        double tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        agent_->varpool()->set_var_data<double>(var_name,tmpval);
                                    }
                                    break;

                                    case iagnt::AGENT_VARDEF_INTEGER:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        agent_->varpool()->set_var_data<int32_t>(var_name,tmpval);
                                    }
                                    break;

                                    case iagnt::AGENT_VARDEF_STRING:
                                    {
                                        //To Do
                                        //agent_->varpool()->set_var_data<QByteArray>(var_name,value);
                                    }
                                    break;

                                    case iagnt::AGENT_VARDEF_BYTES:
                                    {
                                        agent_->varpool()->set_var_data<QByteArray>(var_name,value);
                                    }
                                    break;

                                    case iagnt::AGENT_VARDEF_STRINGS:
                                    {
                                        //To Do
                                        //agent_->varpool()->set_var_data<QByteArray>(var_name,value);
                                    }
                                    break;
                                    default:
                                        break;
                                    }
                                }
                            }
                        }
                    }break;
                    case iagnt::AGENT_VARDEF_POSITION:
                    {
                        QHash<qint32, QString> params = varMappings.value(var_name);
                        if(params.size() == 4)
                        {
                            double x = 0.0;
                            double y = 0.0;
                            double z = 0.0;
                            double sim_timestamp = 0.0;
                            for(auto vararrayindex : params.keys())
                            {
                                auto param = params.value(vararrayindex);
                                // get param
                                aos::ParamDataType t;
                                auto value = engine->reparse(QByteArray::fromHex(frameHexTxt.toUtf8()), param.toUtf8(), t);
                                if(value.isEmpty())
                                {
                                    bExtract &= false;
                                }
                                else
                                {
                                    switch(vararrayindex)
                                    {
                                    case 0:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        x = static_cast<double>(tmpval) / std::pow(10, 7);
                                    }break;
                                    case 1:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        y = static_cast<double>(tmpval) / std::pow(10, 7);
                                    }break;
                                    case 2:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        z = static_cast<double>(tmpval) / std::pow(10, 7);
                                    }break;
                                    case 3:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        sim_timestamp = static_cast<double>(tmpval);
                                    }break;
                                    default:break;
                                    }
                                }
                            }
                            if(bExtract)
                            {
                                // switch type to update the value in varpool in Agent
                                // TODO:
                                // 更新细致的参数映射关系
                                agent_->varpool()->set_var_data_position(var_name,x, y, z, sim_timestamp);
                                std::cout<<"succeed +++ comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<" \n";
                            }
                            else
                            {
//                                std::cout<<"error --- comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<" \n";
                            }
                        }
                    }
                    break;
                    case iagnt::AGENT_VARDEF_LOCATION:
                    {
                        QHash<qint32, QString> params = varMappings.value(var_name);
                        if(params.size() == 5)
                        {
                            double lon = 0.0;
                            double lat = 0.0;
                            double hgt = 0.0;
                            int ref = 0.0;
                            double sim_timestamp = 0.0;

                            for(auto vararrayindex : params.keys())
                            {
                                auto param = params.value(vararrayindex);
                                // get param
                                aos::ParamDataType t;
                                auto value = engine->reparse(QByteArray::fromHex(frameHexTxt.toUtf8()), param.toUtf8(), t);

                                if(value.isEmpty())
                                {
                                    bExtract &= false;
                                }
                                else
                                {
                                    switch(vararrayindex)
                                    {
                                    case 0:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        lon = static_cast<double>(tmpval) / std::pow(10, 7);
                                    }break;
                                    case 1:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        lat = static_cast<double>(tmpval) / std::pow(10, 7);
                                    }break;
                                    case 2:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        hgt = static_cast<double>(tmpval) / std::pow(10, 3);
                                    }break;
                                    case 3:
                                    {
                                        uint8_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        ref = static_cast<int>(tmpval);
                                    }break;
                                    case 4:
                                    {
                                        int32_t tmpval;
                                        memcpy(&tmpval, value.data(), value.size());
                                        sim_timestamp = static_cast<double>(tmpval);
                                    }break;
                                    default:break;
                                    }
                                }
                            }

                            if(bExtract)
                            {
                                //                            std::cout<<"location var_name "<<var_name.toStdString() <<" "<< lon<<" "<< lat<<" "<< hgt<<" "<< ref<<" "<<sim_timestamp<<" \n";
                                // switch type to update the value in varpool in Agent
                                // TODO:
                                // 更新细致的参数映射关系
                                agent_->varpool()->set_var_data_location(var_name, lon, lat, hgt, ref,sim_timestamp);
                                //std::cout<<"succeed +++ comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<" \n";
                            }
                            else
                            {
//                                std::cout<<"error --- comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<" \n";
                            }

                        }
                    }
                    break;
                    case iagnt::AGENT_VARDEF_WAYPOINTS:
                    {
                    }
                    break;
                    default:
                        break;

                    }
                }
            }
        }
    }
    return bExtract;
#else
    bool bExtract= true;

    if (settings_.contains(usage)) {
        auto& s = settings_[usage];
        if (s.refFrameMappings.contains(engineKeyedName))
        {
            // get the engine
#if 0
            auto engine = aos::FrameEngineCore::load_engine(qApp,
                                                            engineKeyedName);

#else
            const auto kep = aos::KernelEnginePool::instance();
            const auto engine = kep->engine_or_null(engineKeyedName);
#endif
    //update checksum result
            QByteArray rechecksumed;

            QByteArray framehexba = QByteArray::fromHex(frameHexTxt.toLocal8Bit());
            auto ok = aos::ParamValuePack::post_process(framehexba,
                                                        engine,
                                                        QMap<QByteArray, QByteArray>(),
                                                        rechecksumed);
            if (ok) {
                bExtract = (rechecksumed == framehexba)?true:false;
            }
            else
            {
                bExtract = false;
            }
            if(!bExtract)
            {
//                std::cout<<"error --- comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;
            }
            else
            {
//                std::cout<<"succeed +++ comm stack send recv frame id "<<agent_->instagent_id()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;
            }


            // get mappings
            auto varMappings = s.refFrameMappings.value(engineKeyedName);
            // loop on all mappings
            auto keywords = varMappings.keys();
            for (auto var_name : keywords)
            {
                bool b_var_exist = agent_->varpool()->has_var(var_name);
                if(b_var_exist)
                {
                    auto _AgentVardefType = agent_->varpool()->varType(var_name);
                    switch (_AgentVardefType) {
                    case iagnt::AGENT_VARDEF_NUMBER:
                    case iagnt::AGENT_VARDEF_INTEGER:
                    case iagnt::AGENT_VARDEF_STRING:
                    case iagnt::AGENT_VARDEF_BYTES:
                    case iagnt::AGENT_VARDEF_STRINGS:
                    {
                        QHash<qint32, QString> params = varMappings.value(var_name);
                        if(params.size() == 1)
                        {
                            for(auto vararrayindex : params.keys())
                            {
                                auto param = params.value(vararrayindex);
                                // get param
                                aos::ParamDataType t;
                                auto value = engine->reparse(QByteArray::fromHex(frameHexTxt.toUtf8()), param.toUtf8(), t);

                                switch (_AgentVardefType) {
                                case iagnt::AGENT_VARDEF_NUMBER:
                                {
                                    double tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    agent_->varpool()->set_var_data<double>(var_name,tmpval);
                                }
                                break;

                                case iagnt::AGENT_VARDEF_INTEGER:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    agent_->varpool()->set_var_data<int32_t>(var_name,tmpval);
                                }
                                break;

                                case iagnt::AGENT_VARDEF_STRING:
                                {
                                    //To Do
                                    //agent_->varpool()->set_var_data<QByteArray>(var_name,value);
                                }
                                break;

                                case iagnt::AGENT_VARDEF_BYTES:
                                {
                                    agent_->varpool()->set_var_data<QByteArray>(var_name,value);
                                }
                                break;

                                case iagnt::AGENT_VARDEF_STRINGS:
                                {
                                    //To Do
                                    //agent_->varpool()->set_var_data<QByteArray>(var_name,value);
                                }
                                break;
                                default:
                                    break;
                                }
                            }
                        }
                    }break;
                    case iagnt::AGENT_VARDEF_POSITION:
                    {
                        QHash<qint32, QString> params = varMappings.value(var_name);
                        if(params.size() == 4)
                        {
                            double x = 0.0;
                            double y = 0.0;
                            double z = 0.0;
                            double sim_timestamp = 0.0;
                            for(auto vararrayindex : params.keys())
                            {
                                auto param = params.value(vararrayindex);
                                // get param
                                aos::ParamDataType t;
                                auto value = engine->reparse(QByteArray::fromHex(frameHexTxt.toUtf8()), param.toUtf8(), t);
                                switch(vararrayindex)
                                {
                                case 0:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    x = static_cast<double>(tmpval) / std::pow(10, 7);
                                }break;
                                case 1:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    y = static_cast<double>(tmpval) / std::pow(10, 7);
                                }break;
                                case 2:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    z = static_cast<double>(tmpval) / std::pow(10, 7);
                                }break;
                                case 3:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    x = static_cast<double>(tmpval);
                                }break;
                                default:break;
                                }
                            }
                            agent_->varpool()->set_var_data_position(var_name,x, y, z, sim_timestamp);
                        }
                    }
                    break;
                    case iagnt::AGENT_VARDEF_LOCATION:
                    {
                        QHash<qint32, QString> params = varMappings.value(var_name);
                        if(params.size() == 5)
                        {
                            double lon = 0.0;
                            double lat = 0.0;
                            double hgt = 0.0;
                            int ref = 0.0;
                            double sim_timestamp = 0.0;

                            for(auto vararrayindex : params.keys())
                            {
                                auto param = params.value(vararrayindex);
                                // get param
                                aos::ParamDataType t;
                                auto value = engine->reparse(QByteArray::fromHex(frameHexTxt.toUtf8()), param.toUtf8(), t);

                                switch(vararrayindex)
                                {
                                case 0:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    lon = static_cast<double>(tmpval) / std::pow(10, 7);
                                }break;
                                case 1:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    lat = static_cast<double>(tmpval) / std::pow(10, 7);
                                }break;
                                case 2:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    hgt = static_cast<double>(tmpval) / std::pow(10, 3);
                                }break;
                                case 3:
                                {
                                    uint8_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    ref = static_cast<int>(tmpval);
                                }break;
                                case 4:
                                {
                                    int32_t tmpval;
                                    memcpy(&tmpval, value.data(), value.size());
                                    sim_timestamp = static_cast<double>(tmpval);
                                }break;
                                default:break;
                                }
                            }
                            if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_FILTER_TARGET())
                            {
                                agent_->varpool()->set_var_data_location(var_name, lon, lat, hgt, ref,sim_timestamp);
                            }
                            else
                            {
                                if(lon >= -180.0 && lon <= 180.0 && lat >= -85 && lat <= 85)
                                {
                                    agent_->varpool()->set_var_data_location(var_name, lon, lat, hgt, ref,sim_timestamp);
                                }
                                else
                                {
                                    bExtract = false;
                                }
                            }
                        }
                    }
                    break;
                    case iagnt::AGENT_VARDEF_WAYPOINTS:
                    {
                    }
                    break;
                    default:
                        break;

                    }
                }
            }
        }
    }
    return bExtract;
#endif
}

QStringList CommStackReceiver::getKeywords(const QString &usage, const QString &engineKeyedName)
{
    if (settings_.contains(usage)) {
        auto& s = settings_[usage];
        if (s.refFrameMappings.contains(engineKeyedName))
        {
            auto varMappings = s.refFrameMappings.value(engineKeyedName);
            // loop on all mappings
            auto keywords = varMappings.keys();
            return keywords;
        }
    }
    return QStringList();
}
}

