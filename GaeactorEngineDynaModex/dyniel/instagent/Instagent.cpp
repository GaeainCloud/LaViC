#include "../runtime-control/RuntimeControl.h"
#include "Instagent.h"
#include "InstagentWaypoint.h"
#include <QElapsedTimer>
#include <algorithm>
#include <string>
#include "InstagentCommon.h"
#include "InstagentUtilities.h"
#include "InstagentPool.h"
#include "InstagentFeatures.h"

#include "GengineCommon.h"
#include "ModulationPack.h"

#include "InstagentStopCondition.h"
#include "IntelligenceBoard/IntelligenceBoard.h"
#include "IntelligenceBoard/IntelligenceItem.h"
#include "InstagentVariables.h"
#include "StateEvaluatorSpace.h"
#include "InstagentScript/InstagentAxnScript.h"
#include "InstagentScript/InstagentOODAScript.h"

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#include "ExprtkScriptFunctionPool.h"
#endif

#include "InstagentVariable.h"
#include "InstagentVariablePool.h"
#include "InstagentVariables.h"

#include "DynamicsBase.h"
#include "DynamicsFactory.h"

#include "ResourceSchedulerBase.h"
#include "ResourceSchedulerFactory.h"

#include "PointOfInterest.h"
#include "ControlFence.h"
#include "TimeSpaceMark.h"
#include "InstagentWaypoint.h"
#include "InstagentWaypointPack.h"

#include "GaeaComm.h"

#include "InstagentsRelation.h"

#include "BehaviorTree/BehaviorTree.h"
#include "CommStackReceiver.h"

#include "easy/profiler.h"

#include "loghelper.h"
#include "ConnectionGraph.h"

#include "transformdata_define.h"
#include "GainGraphFactory.h"
#include "FreqHoppingFactory.h"
#include "PropagatorFactory.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QTextStream>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <unistd.h>

namespace {
bool lavic_env_enabled(const char* name)
{
    const char* value = std::getenv(name);
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}

bool lavic_ooda_chain_log_enabled()
{
    const char* disabled = std::getenv("LAVIC_OODA_CHAIN_DISABLED");
    if(disabled && disabled[0] != '\0' && !(disabled[0] == '0' && disabled[1] == '\0'))
    {
        return false;
    }
    return lavic_env_enabled("LAVIC_OODA_CHAIN_FILE_LOG")
        || lavic_env_enabled("LAVIC_DEBUG_OODA_CHAIN")
        || lavic_env_enabled("LAVIC_DEBUG_COVERAGE_ECHO");
}

QString lavic_ooda_chain_log_path()
{
    const char* configured = std::getenv("LAVIC_OODA_CHAIN_LOG_FILE");
    if(configured && configured[0] != '\0')
    {
        return QString::fromLocal8Bit(configured);
    }
    const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
    if(log_dir && log_dir[0] != '\0')
    {
        return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_ooda_chain.log"));
    }
    return QStringLiteral("lavic_ooda_chain.log");
}

void append_lavic_ooda_chain_log(const QString& stage, const QString& detail)
{
    if(!lavic_ooda_chain_log_enabled())
    {
        return;
    }

    static QMutex log_mutex;
    QMutexLocker locker(&log_mutex);

    const QString path = lavic_ooda_chain_log_path();
    const QFileInfo file_info(path);
    if(!file_info.absolutePath().isEmpty())
    {
        QDir().mkpath(file_info.absolutePath());
    }

    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        return;
    }

    QTextStream stream(&file);
    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    stream << now_ms
           << " pid=" << static_cast<qulonglong>(getpid())
           << " [lavic_ooda_chain] stage=" << stage
           << " " << detail
           << " utc_ms=" << now_ms << "\n";
    if(lavic_env_enabled("LAVIC_OODA_CHAIN_FLUSH_EACH_LINE"))
    {
        stream.flush();
        file.flush();
    }
}

bool lavic_px4ctbr_step_trace_enabled()
{
    return lavic_env_enabled("LAVIC_DEBUG_PX4CTBR_STEP");
}

QString lavic_px4ctbr_step_trace_path()
{
    const char* configured = std::getenv("LAVIC_PX4CTBR_STEP_TRACE_FILE");
    if(configured && configured[0] != '\0')
    {
        return QString::fromLocal8Bit(configured);
    }
    const char* log_dir = std::getenv("GAEACTOR_LOG_DIR");
    if(log_dir && log_dir[0] != '\0')
    {
        return QDir(QString::fromLocal8Bit(log_dir)).filePath(QStringLiteral("lavic_px4ctbr_step_trace.log"));
    }
    return QStringLiteral("lavic_px4ctbr_step_trace.log");
}

bool lavic_is_px4ctbr_dynamics(iagnt::DynamicsBase* dynamics)
{
    return dynamics && dynamics->inherits("iagnt_dynamics_px4_ctbr");
}

bool lavic_is_px4ctbr_dynamics_key(const QString& dynamics_key)
{
    return dynamics_key.compare(QStringLiteral("iagnt_dynamics_px4_ctbr"), Qt::CaseInsensitive) == 0
        || dynamics_key.compare(QStringLiteral("PX4CTBR"), Qt::CaseInsensitive) == 0;
}

void append_lavic_px4ctbr_step_trace(const char* stage, const QString& detail)
{
    if(!lavic_px4ctbr_step_trace_enabled())
    {
        return;
    }

    static QMutex trace_mutex;
    QMutexLocker locker(&trace_mutex);

    const QString path = lavic_px4ctbr_step_trace_path();
    const QFileInfo file_info(path);
    if(!file_info.absolutePath().isEmpty())
    {
        QDir().mkpath(file_info.absolutePath());
    }

    QFile file(path);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        return;
    }

    QTextStream stream(&file);
    const qint64 now_ms = QDateTime::currentMSecsSinceEpoch();
    stream << "[PX4CTBR_STEP_TRACE] pid=" << static_cast<qulonglong>(getpid())
           << " stage=" << QString::fromLatin1(stage)
           << " " << detail
           << " utc_ms=" << now_ms << "\n";
    stream.flush();
    file.flush();
}

class ScopedPx4CtbrStepTrace
{
public:
    ScopedPx4CtbrStepTrace(bool enabled, const char* stage, const QString& detail)
        : m_enabled(enabled)
        , m_stage(stage)
        , m_detail(detail)
        , m_begin_ms(QDateTime::currentMSecsSinceEpoch())
    {
        if(m_enabled)
        {
            append_lavic_px4ctbr_step_trace((m_stage + "_enter").c_str(), m_detail);
        }
    }

    ~ScopedPx4CtbrStepTrace()
    {
        if(m_enabled)
        {
            append_lavic_px4ctbr_step_trace((m_stage + "_leave").c_str(),
                                            QStringLiteral("%1 cost_ms=%2")
                                                .arg(m_detail)
                                                .arg(QDateTime::currentMSecsSinceEpoch() - m_begin_ms));
        }
    }

private:
    bool m_enabled;
    std::string m_stage;
    QString m_detail;
    qint64 m_begin_ms;
};
}


namespace iagnt {


InstagentInstance::InstagentInstance(Instagent* agent, QObject *parent)
    : QObject(nullptr)
    , agent_(agent)
    , instagent_id_(gng::GengineCommon::generate_random_positive_uint64())
{
    resetOffsetRuntime();
}

InstagentInstance::~InstagentInstance()
{

}

void InstagentInstance::base_from_json(const QJsonObject &jo)
{
    iagnt::InstagentKeys c;
//    this->instagent_id_ = static_cast<AgentIdType>(jo[c.key_agentId].toString().toULongLong());
    this->agentKey_ = jo[c.key_agentKey].toString();
    this->agentDesc_ = jo[c.key_agentDesc].toString();
    this->entitySignature_ = jo[c.key_entitySignature].toString();
    this->agentInstId_ = jo[c.key_agentInstId].toString();
    this->agentKeyword_ = jo[c.key_agentKeyword].toString();
    this->agentPath_ = jo[c.key_agentPath].toString();    
    this->agentOffsetKey_ = jo[c.key_agentOffsetKey].toString();
    this->asmKey_ = jo[c.key_asmKey].toString();
    this->agentType_ = jo[c.key_agentType].toString();
    this->modelUrlSlim_ = jo[c.key_modelUrlSlim].toString();
    this->modelUrlFat_ = jo[c.key_modelUrlFat].toString();
    this->modelUrlMedium_ = jo[c.key_modelUrlMedium].toString();
    auto symbolsja = jo[c.key_modelUrlSymbols].toArray();
    for (auto is = 0, ns = symbolsja.size(); is < ns; ++is) {
        auto symboljo = symbolsja.at(is).toObject();
        auto key = symboljo[c.key_symbolSeries].toString();
        auto url = symboljo[c.key_symbolName].toString();
        this->modelUrlSymbols_.insert(key, url);
    }
    this->agentName_ = jo[c.key_agentName].toString();
    this->agentNameI18n_ = jo[c.key_agentNameI18n].toString();

    // deal with subagent instances
    //    auto sija = jo[c.key_subagentInstances].toArray();
    //    for (auto is = 0, ns = sija.size(); is < ns; ++is) {
    //        auto sijo = sija.at(is).toObject();
    //        auto subagent = new InstagentInstance(this->agent_, this);
    //        subagent->from_json(sijo);
    //        this->add_subagent_inst(subagent);
    //    }

}

void InstagentInstance::base_to_json(QJsonObject &tjo)
{
    auto jo = tjo;
    iagnt::InstagentKeys c;
    jo[c.key_agentId] = static_cast<double>(this->instagent_id_);
    jo[c.key_agentKey] = this->agentKey_;
    jo[c.key_agentDesc] = this->agentDesc_;
    jo[c.key_entitySignature] = this->entitySignature_;
    jo[c.key_agentInstId] = this->agentInstId_;
    jo[c.key_agentKeyword] = this->agentKeyword_;
    jo[c.key_agentPath] = this->agentPath_;
    jo[c.key_agentOffsetKey] = this->agentOffsetKey_;
    jo[c.key_asmKey] = this->asmKey_;
    jo[c.key_agentType] = this->agentType_;
    jo[c.key_modelUrlSlim] = this->modelUrlSlim_;
    jo[c.key_modelUrlFat] = this->modelUrlFat_;
    jo[c.key_modelUrlMedium] = this->modelUrlMedium_;
    QJsonArray symbolsja;
    for (auto key : this->modelUrlSymbols_.keys()) {
        QJsonObject symboljo;
        symboljo[c.key_symbolSeries] = key;
        symboljo[c.key_symbolName] = this->modelUrlSymbols_.value(key);
        symbolsja.append(symboljo);
    }
    jo[c.key_modelUrlSymbols] = symbolsja;
    jo[c.key_agentName] = this->agentName_;
    jo[c.key_agentNameI18n] = this->agentNameI18n_;

    // deal with subagent instances
    //    QJsonArray sija;
    //    for (auto subagent_id : this->subagent_inst_ids_ordered()) {
    //        auto subagent = this->subagent_inst_or_null(subagent_id);
    //        if (subagent) {
    //            QJsonObject sijo;
    //            subagent->to_json(sijo);
    //            sija.append(sijo);
    //        }
    //    }
    //    jo[c.key_subagentInstances] = sija;
    tjo = jo;
}



void InstagentInstance::______update_instagent_id______(const AgentIdType &instagent_id)
{
    this->instagent_id_ = instagent_id;
}

//QList<AgentIdType> InstagentInstance::subagent_inst_ids_ordered() const
//{
//    return this->subagent_instance_ids_ordered_;
//}

//InstagentInstance *InstagentInstance::subagent_inst_or_null(const AgentIdType &subagent_id) const
//{
//    if (this->subagent_instances_.contains(subagent_id)) {
//        return this->subagent_instances_.value(subagent_id);
//    } else {
//        return nullptr;
//    }
//}

//void InstagentInstance::add_subagent_inst(InstagentInstance *subagent)
//{
//    if (subagent && !this->subagent_instances_.contains(subagent->agentId())) {
//        this->subagent_instances_.insert(subagent->agentId(), subagent);
//        this->subagent_instance_ids_ordered_.append(subagent->agentId());
//    }
//}

//void InstagentInstance::remove_subagent_inst(const AgentIdType &subagent_id)
//{
//    if (this->subagent_instances_.contains(subagent_id)) {
//        this->subagent_instances_.remove(subagent_id);
//        auto subagent = this->subagent_instances_.value(subagent_id);
//        subagent->deleteLater();
//        this->subagent_instance_ids_ordered_.removeOne(subagent_id);
//    }
//}

//void InstagentInstance::remove_all_subagent_insts()
//{
//    this->subagent_instances_.clear();
//    this->subagent_instance_ids_ordered_.clear();
//}

Instagent *InstagentInstance::agent() const
{
    return this->agent_;
}

QString InstagentInstance::agentKey() const
{
    return this->agentKey_;
}

void InstagentInstance::setAgentKey(const QString &newAgentKey)
{
    this->agentKey_ = newAgentKey;
}

QString InstagentInstance::agentInstId() const
{
    return this->agentInstId_;
}

void InstagentInstance::setAgentInstId(const QString &agentInstId)
{
    this->agentInstId_ = agentInstId;
}

QString InstagentInstance::agentKeyword() const
{
    return this->agentKeyword_;
}

void InstagentInstance::setAgentKeyword(const QString &agentKeyword)
{
    this->agentKeyword_ = agentKeyword;
}

QString InstagentInstance::agentPath() const
{
    return this->agentPath_;
}

void InstagentInstance::setAgentPath(const QString& agentPath)
{
    this->agentPath_ = agentPath;
}

QString InstagentInstance::agentOffsetKey() const
{
    return this->agentOffsetKey_;
}

void InstagentInstance::setAgentOffsetKey(const QString &agentOffsetKey)
{
    this->agentOffsetKey_ = agentOffsetKey;
}

QString InstagentInstance::asmKey() const
{
    return this->asmKey_;
}

void InstagentInstance::setAsmKey(const QString &asmKey)
{
    this->asmKey_ = asmKey;
}

QString InstagentInstance::agentType() const
{
    return this->agentType_;
}

void InstagentInstance::setAgentType(const QString &agentType)
{
    this->agentType_ = agentType;
}

QString InstagentInstance::modelUrlSlim() const
{
    return this->modelUrlSlim_;
}

void InstagentInstance::setModelUrlSlim(const QString &modelUrlSlim)
{
    this->modelUrlSlim_ = modelUrlSlim;
}

QString InstagentInstance::modelUrlFat() const
{
    return this->modelUrlFat_;
}

void InstagentInstance::setModelUrlFat(const QString &modelUrlFat)
{
    this->modelUrlFat_ = modelUrlFat;
}

QString InstagentInstance::modelUrlMedium() const
{
    return this->modelUrlMedium_;
}

void InstagentInstance::setModelUrlMedium(const QString &modelUrlMedium)
{
    this->modelUrlMedium_ = modelUrlMedium;
}

QHash<QString, QString> InstagentInstance::modelUrlSymbols() const
{
    return this->modelUrlSymbols_;
}

void InstagentInstance::setModelUrlSymbols(const QHash<QString, QString> &modelUrlSymbols)
{
    this->modelUrlSymbols_ = modelUrlSymbols;
}

QString InstagentInstance::modelUrlSymbolInUse() const
{
    if (this->modelUrlSymbols_.isEmpty()) {
        return QString();
    }
    auto key1st = this->modelUrlSymbols_.keys().first();
    return this->modelUrlSymbols_.value(key1st);
}

AgentIdType InstagentInstance::instagent_id() const
{
    return this->instagent_id_;
}

AgentIdType InstagentInstance::agentId() const
{
    return this->instagent_id();
}

QString InstagentInstance::agentName() const
{
    return this->agentName_;
}

void InstagentInstance::setAgentName(const QString &agentName)
{
    this->agentName_ = agentName;
}

QString InstagentInstance::agentNameI18n() const
{
    return this->agentNameI18n_;
}

void InstagentInstance::setAgentNameI18n(const QString &agentNameI18n)
{
    this->agentNameI18n_ = agentNameI18n;
}

QString InstagentInstance::agentDesc() const
{
    return agentDesc_;
}
void InstagentInstance::setAgentDesc(const QString& agentDesc)
{
    agentDesc_ = agentDesc;
}


QString InstagentInstance::entitySignature() const
{
    return entitySignature_;
}

void InstagentInstance::setEntitySignature(const QString &newEntitySignature)
{
    entitySignature_ = newEntitySignature;
}

QString InstagentInstance::asmParentPath() const
{
    return asmParentPath_;
}

void InstagentInstance::setAsmParentPath(const QString &newAsmParentPath)
{
    asmParentPath_ = newAsmParentPath;
}


QString InstagentInstance::iffcode() const
{
    return m_iffcode;
}

void InstagentInstance::setIffcode(const QString &newIffcode)
{
    m_iffcode = newIffcode;
}

QString InstagentInstance::agentLabel() const
{
    return m_agentLabel;
}

void InstagentInstance::setagentLabel(const QString &newagentLabel)
{
    m_agentLabel = newagentLabel;
}

QStringList InstagentInstance::clusterCodesjsa() const
{
    return m_clusterCodesjsa;
}

void InstagentInstance::setClusterCodesjsa(const QStringList &newClusterCodesjsa)
{
    m_clusterCodesjsa = newClusterCodesjsa;
}

bool InstagentInstance::getOffsetRuntime(double& offset_x_rt,
                                         double& offset_y_rt,
                                         double& offset_z_rt,
                                         double& offset_roll_rt,
                                         double& offset_pitch_rt,
                                         double& offset_yaw_rf)
{
    if (!isOffsetRuntimeValid())
    {
        return false;
    }
    offset_x_rt   = this->offset_x_rt_  ;
    offset_y_rt   = this->offset_y_rt_  ;
    offset_z_rt   = this->offset_z_rt_  ;
    offset_roll_rt  = this->offset_roll_rt_ ;
    offset_pitch_rt = this->offset_pitch_rt_;
    offset_yaw_rf   = this->offset_yaw_rf_  ;
    return true;
}

bool InstagentInstance::setOffsetRuntime(const double& offset_x_rt,
                                         const double& offset_y_rt,
                                         const double& offset_z_rt,
                                         const double& offset_roll_rt,
                                         const double& offset_pitch_rt,
                                         const double& offset_yaw_rf)
{
//    if (!isOffsetRuntimeValid())
//    {
//        return false;
//    }
    this->offset_x_rt_   = offset_x_rt  ;
    this->offset_y_rt_   = offset_y_rt  ;
    this->offset_z_rt_   = offset_z_rt  ;
    this->offset_roll_rt_  = offset_roll_rt ;
    this->offset_pitch_rt_ = offset_pitch_rt;
    this->offset_yaw_rf_   = offset_yaw_rf  ;
    return true;
}

void InstagentInstance::resetOffsetRuntime()
{
    this->offset_x_rt_   = 0.0;
    this->offset_y_rt_   = 0.0;
    this->offset_z_rt_   = 0.0;
    this->offset_roll_rt_  = 0.0;
    this->offset_pitch_rt_ = 0.0;
    this->offset_yaw_rf_   = 0.0;
}

bool InstagentInstance::isOffsetRuntimeValid()
{
    return this->agent()->mounting_parent() != nullptr;
}





























Instagent::Instagent(QObject *parent)
    : InstagentInstance{this, parent}
    ,m_instagent_smds_modify_sig_func_callback(nullptr)
    ,m_instagent_sense_update_immediately_func_callback(nullptr)
    ,m_delay_trigger_set_speed_event_func_callback(nullptr)
    ,m_dispatch_custom_msgframe_callback(nullptr)
    ,m_navigate_target_update_callback(nullptr)
    ,m_delay_trigger_set_action_func_callback(nullptr)
    ,m_agent_lifespan_clear_func_callback(nullptr)
    ,m_agent_detach_func_callback(nullptr)
    , m_action_exec_trigger_callback(nullptr)
    ,m_oodas_mutex(nullptr)
    ,m_p_instant_mutex(new QMutex(QMutex::Recursive))
    ,m_lifespan_status(E_LIFESPAN_STATUS_VALID)
    ,m_patterndataobj(nullptr)
    ,m_waypointsIndexActive(0)
{
    m_axns_mutex = new QReadWriteLock(QReadWriteLock::Recursive);
    m_oodas_mutex = new QReadWriteLock(QReadWriteLock::Recursive);
    m_bResourceValid.store(false);
    create_base_resource();
    init_resource();
}

Instagent::~Instagent()
{
    clear_all_resource();
    /////////////////////////////////////////////////////////////
    DELETE_PTR(m_p_instant_mutex)
    if(m_oodas_mutex)
    {
        delete m_oodas_mutex;
    }
}

void Instagent::from_json(const QJsonObject &jo)
{
    this->check_resource();
    // An Instagent object may be reused for another runtime instance after its
    // previous course has completed.  Never leak the previous instance's final
    // pose into the newly loaded configuration.
    this->reset_last_valid_world_pose();
    {
        QMutexLocker locker(&m_exact_detection_connections_mutex);
        m_exact_detection_connections.clear();
    }
    InstagentInstance::base_from_json(jo);
    iagnt::InstagentKeys c;

    auto rpty = jo.value(c.key_recoveryProperty).toInt(iagnt::InstagentRecoveryTransport);
    this->recovery_properties_ = static_cast<iagnt::InstagentRecovery>(rpty);

    {
        QWriteLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
        this->sensingmedia_acceleration_indexes_.clear();
    }

    {
        QWriteLocker locker(&m_fieldmedias_mutex);
        this->fieldmedia_indices_ordered_.clear();
        this->fieldmedia_keywords_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->fieldmedias_);
    }


    auto snsja = jo.value(c.key_fldmds).toArray();
    for (auto is = 0, ns = snsja.size(); is < ns; ++is) {
        auto snsjo = snsja.at(is).toObject();
        auto fldmd = new ifldmd::InstFieldMedia(this, nullptr);
        auto index = this->insert_fieldmedia(fldmd);
        fldmd->from_json(snsjo);

        //        {
        //            QWriteLocker locker(&m_fieldmedias_mutex);
        //            this->fieldmedias_.insert(std::make_pair(index, fldmd));
        //            if (!this->fieldmedia_indices_ordered_.contains(index))
        //            {
        //                this->fieldmedia_indices_ordered_.append(index);
        //                this->fieldmedia_keywords_.insert(std::make_pair(fldmd->keyword(), index));
        //            }
        //        }
    }

    {
        auto scondjo = jo[c.key_stopCond].toObject();
        this->stop_cond()->from_json(scondjo);
    }

    {
        auto use_ib = jo[c.key_useIb].toBool(false);
        if (use_ib) {
            ___init_ib___();
        }
    }

    {
        this->set_freelanceable(jo[c.key_freelanceable].toBool(false));
        this->set_locatable(jo[c.key_locatable].toBool(false));
        this->set_navigatable(jo[c.key_navigatable].toBool(false));
        this->set_missionable(jo[c.key_missionable].toBool(false));
        this->set_operatable(jo[c.key_operatable].toBool(false));

        this->set_azimuth0(jo[c.key_azimuth0].toDouble(0.0));

        this->set_speed(jo[c.key_speed].toDouble(0.0));

        this->__load_default_dynamics__(jo);
    }

    {
        this->remove_all_asm_relation();
        this->__load_asm_relations__(jo);
    }

    InstagentWaypointPack * wpkRootInit = nullptr;

    if (waypoints_version(jo) == AgentWaypointsVersion_Version1) {
        // init waypoints
        this->remove_all_wpks();
//        waypointsIndexActive = jo[c.key_waypointsIndexActive].toInt();
        auto wpksja = jo[c.key_waypoints].toArray();
        for (auto iwpk = 0, nwpk = wpksja.size(); iwpk < nwpk; ++iwpk)
        {
            auto wpkjo = wpksja.at(iwpk).toObject();
            auto wpk = new InstagentWaypointPack(this, nullptr);
            wpk->from_json(wpkjo);
            if (wpkRootInit == nullptr && wpk->wpsUsage() == iagnt::wps_usage_rootinit) {
                wpkRootInit = wpk;
            }
//            if(wpkRootInit == nullptr && waypointsIndexActive < wpksja.size() && waypointsIndexActive >= 0 && waypointsIndexActive == iwpk)
//            {
//                wpkRootInit = wpk;
//            }
            this->add_wpk(wpk);
        }

    }

    switch(waypoints_version(jo)) {
    case AgentWaypointsVersion_Undefined: {
        break;
    }
    case AgentWaypointsVersion_Version0: {
        update_current_dynamics_runtime_waypoints(jo);
        break;
    }
    case AgentWaypointsVersion_Version1: {
        if (wpkRootInit)
        {
            QJsonObject wpkjo;
            wpkRootInit->to_json(wpkjo);
            update_current_dynamics_runtime_waypoints(wpkjo);
        }
        break;
    }
    }

    reset_share_variable();

    {
        __load_vardefs__(jo);
        __load_varpool__(jo);
    }

    {
        ___load_axns___(jo);
        ___load_oodas___(jo);
    }

    {
        __load_behavior_trees__(jo);
    }

    {

        // init pois
        this->remove_all_pois();
        auto poisja = jo[c.key_pois].toArray();
        for (auto ipoi = 0, npoi = poisja.size(); ipoi < npoi; ++ipoi) {
            auto poijo = poisja.at(ipoi).toObject();
            auto poi = new iagnt::PointOfInterest(this, nullptr);
            poi->from_json(poijo);
            this->add_poi(poi);
        }

        // init fences
        this->remove_all_fences();
        auto fencesja = jo[c.key_fences].toArray();
        for (auto ifence = 0, nfence = fencesja.size(); ifence < nfence; ++ifence) {
            auto fencejo = fencesja.at(ifence).toObject();
            auto fence = new iagnt::ControlFence(this, nullptr);
            fence->from_json(fencejo);
            this->add_fence(fence);
        }

        // init tsmarks
        this->remove_all_tsmarks();
        auto tsmarksja = jo[c.key_tsmarks].toArray();
        for (auto itsmark = 0, ntsmark = tsmarksja.size(); itsmark < ntsmark; ++itsmark) {
            auto tsmarkjo = tsmarksja.at(itsmark).toObject();
            auto tsmark = new iagnt::TimeSpaceMark(this, nullptr);
            tsmark->from_json(tsmarkjo);
            this->add_tsmark(tsmark);
        }

    }

    {
        // init resource schedulers
        InstagentRscSchedulerKeys k;
        this->remove_all_rschedulers();
        auto rSchdlrja = jo[c.key_rSchedulers].toArray();
        for (auto irs = 0, nrs = rSchdlrja.size(); irs < nrs; ++irs) {
            auto rSchdlrjo = rSchdlrja.at(irs);
            auto pluginName = rSchdlrjo[k.key_pluginName].toString();
            auto rSchdlrKwd = rSchdlrjo[k.key_rSchedulerKeyword].toString();
            auto rSchdlrName = rSchdlrjo[k.key_rSchedulerName].toString();
            auto rSchdlrNameI18n = rSchdlrjo[k.key_rSchedulerNameI18n].toString();
            auto rSchdlr = iagnt::ResourceSchedulerFactory::build_rscheduler_or_null(pluginName, this, nullptr);
            if (rSchdlr) {
                rSchdlr->set_rscheduler_name(rSchdlrName);
                rSchdlr->set_rscheduler_name_i18n(rSchdlrNameI18n);
                this->add_rscheduler(rSchdlrKwd, rSchdlr);
            }
        }
    }

    if(jo.contains("commStackConfig") && jo.value("commStackConfig").isObject())
    {
        this->cmmstk_rcv_->from_json(jo.value("commStackConfig").toObject());
    }

}

void Instagent::to_json(QJsonObject &tjo)
{
    QJsonObject jo;
    base_to_json(jo);

    iagnt::InstagentKeys c;
    jo[c.key_recoveryProperty] = this->recovery_properties_;

    QJsonArray snsja;
    for (auto index : this->fieldmedia_indices_ordered_) {
        auto fldmd = this->fieldmedia_or_null(index);
        if (fldmd) {
            QJsonObject snsjo;
            fldmd->to_json(snsjo);
            snsja.append(snsjo);
        }
    }
    jo[c.key_fldmds] = snsja;

    {
        QJsonObject scondjo;
        this->stop_cond()->to_json(scondjo);
        jo[c.key_stopCond] = scondjo;
    }

    {
        jo[c.key_useIb] = intelligenceboard_or_null() ? true : false;
    }

    {
        jo[c.key_freelanceable] = this->freelanceable();
        jo[c.key_locatable] = this->freelanceable();
        jo[c.key_navigatable] = this->navigatable();
        jo[c.key_missionable] = this->missionable();
        jo[c.key_operatable] = this->operatable();

        jo[c.key_azimuth0] = this->azimuth0();
        jo[c.key_speed] = this->speed();
    }

    {
        __save_default_dynamics__(jo);
    }



    {
        __save_vardefs__(jo);
        __save_varpool__(jo);
    }

    {
        ___save_axns___(jo);
        ___save_oodas___(jo);
    }

    {
        __save_behavior_trees__(jo);
    }

    {
        QJsonArray wpkja;
        for (auto wpkkey : this->wpkkeys_ordered()) {
            auto wpk = this->wpk_or_null(wpkkey);
            if (wpk) {
                QJsonObject wpkjo;
                wpk->to_json(wpkjo);
                wpkja.append(wpkjo);
            }
        }
        jo[c.key_waypoints] = wpkja;
        
    }

    {
        // persist pois
        QJsonArray poisja;
        for (auto poikey : this->poi_keys_ordered()) {
            auto poi = this->poi_or_null(poikey);
            if (poi) {
                QJsonObject poijo;
                poi->to_json(poijo);
                poisja.append(poijo);
            }
        }
        jo[c.key_pois] = poisja;

    }

    {
        // persist fences
        QJsonArray fenceja;
        for (auto fencekey : this->fence_keys_ordered()) {
            auto fence = this->fence_or_null(fencekey);
            if (fence) {
                QJsonObject fencejo;
                fence->to_json(fencejo);
                fenceja.append(fencejo);
            }
        }
        jo[c.key_fences] = fenceja;
    }

    {
        InstagentRscSchedulerKeys k;
        // persist resource schedulers
        QJsonArray rschdlrsja;
        for (auto kwd : this->rscheduler_keywords_ordered()) {
            auto rschdlr = this->rscheduler_or_null(kwd);
            if (rschdlr) {
                QJsonObject rschdlrjo;
                rschdlr->to_json(rschdlrjo);
                rschdlrjo[k.key_rSchedulerKeyword] = kwd;
                rschdlrsja.append(rschdlrjo);
            }
        }
        jo[c.key_rSchedulers] = rschdlrsja;
    }

    tjo = jo;
}

void Instagent::init_pattern_data(const QJsonObject *jo)
{
    if(nullptr == jo)
    {
        return;
    }
    m_patterndataobj = jo;

    if(m_patterndataobj->contains("iffcode"))
    {
        QString iffcode = m_patterndataobj->value("iffcode").toString();
        this->setIffcode(iffcode);
    }
    if(m_patterndataobj->contains("clusterCodes"))
    {
        QStringList _clusterCodes;
        auto clusterCodesjsa = m_patterndataobj->value("clusterCodes").toArray();
        for(auto item:clusterCodesjsa)
        {
            _clusterCodes.append(item.toString());
        }
        this->setClusterCodesjsa(_clusterCodes);
    }

    if(m_patterndataobj->contains("agentLabel"))
    {
        auto agentLabel = m_patterndataobj->value("agentLabel").toString();
        this->setagentLabel(agentLabel);
    }

    iagnt::InstagentKeys c;
    iagnt::InstagentWaypointsKeys cc;
    m_waypointsIndexActive = m_patterndataobj->value("waypointsIndexActive").toInt();
    auto waypoints = m_patterndataobj->value(c.key_waypoints).toArray();

    m_waypoints.clear();
    m_waypoints.resize(waypoints.count());
    for (int i = 0; i < waypoints.count(); i++)
    {
        auto waypointsitem = waypoints[i].toObject();
        auto wpsKeyword = waypointsitem.value(cc.key_wpsKeyword).toString();
//        QJsonArray wps = waypointsitem.value(cc.key_wps).toArray();

//        QJsonArray wpja2;
//        iagnt::SplineTaskPackage::refine_corners(wps, wpja2);
//        waypointsitem.insert(cc.key_wps,wpja2);
        m_waypoints[i] = std::make_tuple(wpsKeyword,waypointsitem);
    }
}

QMutex *Instagent::get_instagent_mutux()
{
    return m_p_instant_mutex;
}

QReadWriteLock *Instagent::get_oodas_mutex()
{
    return m_oodas_mutex;
}

void Instagent::check_resource()
{
    if(!m_bResourceValid.load())
    {
        create_base_resource();
    }
}

void Instagent::init_resource()
{
    this->set_freelanceable(false);
    this->set_locatable(false);
    this->set_navigatable(false);
    this->set_missionable(false);
    this->set_operatable(false);

    this->set_azimuth0(0.0);

    //    this->set_speed(0.0);

    this->set_current_dynamics_keyword("");
    this->update_dynamics_predicted_distance(50.0);
    this->set_dynamics_prepared(false);
    this->set_runtime_delta_t(1.0);
    this->set_runtime_t(0.0);
    this->set_runtime_d(0.0);
    this->set_attach_runtime_t(0.0);
    this->set_attach_runtime_d(0.0);
    this->update_prestep_waypoint_size(0);
    this->prestep_waypoint_except_size(20);
    init_share_variable();

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        {
            QWriteLocker locker(&m_pExprtkScriptFunctionPool_mutex);
            if (m_pExprtkScriptFunctionPool)
            {
                m_pExprtkScriptFunctionPool->init_functions(this);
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

void Instagent::clear_base_resource()
{
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_features_mutex);
        DELETELATER_PTR(features_)
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_modpack_mutex);
        DELETELATER_PTR(this->modpack_)
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_stop_cond_mutex);
        DELETELATER_PTR(this->stop_cond_)
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_ib_mutex);
        DELETELATER_PTR(this->ib_)
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_vardefs_mutex);
        DELETELATER_PTR(this->vardefs_)
    }
    {
        QWriteLocker locker(&m_varpool_mutex);
        DELETELATER_PTR(this->varpool_)
    }
    /////////////////////////////////////////////////////////////

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        {
            QWriteLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
            DELETELATER_PTR(m_pStateEvaluatorSpaceManager)
        }

        {
            QWriteLocker locker(&m_pExprtkScriptFunctionPool_mutex);
            DELETELATER_PTR(m_pExprtkScriptFunctionPool)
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


    {
        QWriteLocker locker(&m_cmmstk_rcv_mutex);
        DELETELATER_PTR(cmmstk_rcv_)
    }

    /////////////////////////////////////////////////////////////
    //DELETELATER_PTR(this->datafusioner_)
    /////////////////////////////////////////////////////////////
    m_bResourceValid.store(false);
}

void Instagent::create_base_resource()
{
    {
        QWriteLocker locker(&m_features_mutex);
        this->features_ = new InstagentFeatures(this, nullptr);
    }
    {
        QWriteLocker locker(&m_modpack_mutex);
        this->modpack_ = new ifldmd::ModulationPack(nullptr);
    }
    {
        QWriteLocker locker(&m_stop_cond_mutex);
        this->stop_cond_ = new InstagentStopCondition(nullptr);
    }
    {
        QWriteLocker locker(&m_ib_mutex);
        this->ib_ = new iagnt::IntelligenceBoard(this, nullptr);
    }
    {
        QWriteLocker locker(&m_vardefs_mutex);
        this->vardefs_ = new InstagentVariableDefs(nullptr);
    }
    {
        QWriteLocker locker(&m_varpool_mutex);
        this->varpool_ = new InstagentVariablePool(vardefs_, nullptr);
    }
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        {
            QWriteLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
            this->m_pStateEvaluatorSpaceManager = new StateEvaluatorSpaceManager(nullptr);
        }

        {
            QWriteLocker locker(&m_pExprtkScriptFunctionPool_mutex);
            this->m_pExprtkScriptFunctionPool = new ExprtkScriptFunctionPool(nullptr);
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

    {
        QWriteLocker locker(&m_cmmstk_rcv_mutex);
        this->cmmstk_rcv_ = new CommStackReceiver(this, nullptr);
    }

    init_share_variable();
    m_bResourceValid.store(true);
}

void Instagent::clear_reuse_resource()
{
    {
        QWriteLocker locker(&m_ib_mutex);
        if(this->ib_)
        {
            this->ib_->clear_resource();
        }
    }
    {
        QWriteLocker locker(&m_vardefs_mutex);
        if(this->vardefs_)
        {
            this->vardefs_->clear_resource();
        }
    }

    {
        QWriteLocker locker(&m_varpool_mutex);
        if(this->varpool_)
        {
            this->varpool_->clear_resource();
        }
    }
    /////////////////////////////////////////////////////////////
    this->dynamics_keyword_in_category_.clear();
    {
        QWriteLocker locker(&m_dynamics_map_mutex);
        // loop on the map and call finalize on each dynamics
        for (auto dynamics = dynamics_map_.begin();
             dynamics != this->dynamics_map_.end();
             dynamics++)
        {
            if(dynamics->second)
            {
                dynamics->second->finalize();
            }
        }
        this->dynamics_map_keywwords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->dynamics_map_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
        this->sensingmedia_acceleration_indexes_.clear();
    }
    {
        QWriteLocker locker(&m_fieldmedias_mutex);
        this->fieldmedia_indices_ordered_.clear();
        this->fieldmedia_keywords_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->fieldmedias_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_asm_relations_mutex);
        this->asm_relation_keys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->asm_relations_);
    }
    /////////////////////////////////////////////////////////////
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(m_axns_mutex);
        DELETELATER_CONTAINER_UNORDER_MAP(this->axns_);
        this->axn_ids_ordered_.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(m_oodas_mutex);
        DELETELATER_CONTAINER_UNORDER_MAP(this->oodas_);
        this->ooda_ids_ordered_.clear();
    }
    /////////////////////////////////////////////////////////////

    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_wpps_mutex);
        this->wppkeys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->wpps_);
    }

    {
        QWriteLocker locker(&m_wpps_pattern_mutex);
        this->wppkeys_ordered_pattern.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->wpps_pattern);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_pois_mutex);
        this->poikeys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->pois_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_fences_mutex);
        this->fencekeys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->fences_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_rschedulers_mutex);
        this->rscheduler_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->rschedulers_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_modsig_freqhoppings_mutex);
        this->modsig_freqhoppings_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->modsig_freqhoppings_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_modsig_gaingraphs_mutex);
        this->modsig_gaingraphs_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->modsig_gaingraphs_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_modsig_propagators_mutex);
        this->modsig_propagators_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->modsig_propagators_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_effects_mutex);
        this->effects_.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_visitor_agent_registries_mutex);
        this->visitor_agent_registries_.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_event_record_mutex);
        this->m_event_record.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&prestep_waypoints_mtx_);
        this->prestep_waypoints_.clear();
        this->prestep_waypoint_except_size(20);
        this->update_prestep_waypoint_size(0);
    }

    this->set_runtime_t(0.0);
    this->set_runtime_d(0.0);
    this->set_attach_runtime_t(0.0);
    this->set_attach_runtime_d(0.0);
}

void Instagent::clear_reuse_resource_exclude_dynamics()
{

    {
        QWriteLocker locker(&m_ib_mutex);
        if(this->ib_)
        {
            this->ib_->clear_resource();
        }
    }
    {
        QWriteLocker locker(&m_vardefs_mutex);
        if(this->vardefs_)
        {
            this->vardefs_->clear_resource();
        }
    }

//    {
//        QWriteLocker locker(&m_varpool_mutex);
//        if(this->varpool_)
//        {
//            this->varpool_->clear_resource();
//        }
//    }
    /////////////////////////////////////////////////////////////
//    this->dynamics_keyword_in_category_.clear();
//    {
//        QWriteLocker locker(&m_dynamics_map_mutex);
//        // loop on the map and call finalize on each dynamics
//        for (auto dynamics = dynamics_map_.begin();
//             dynamics != this->dynamics_map_.end();
//             dynamics++)
//        {
//            if(dynamics->second)
//            {
//                dynamics->second->finalize();
//            }
//        }
//        this->dynamics_map_keywwords_ordered_.clear();
//        DELETELATER_CONTAINER_UNORDER_MAP(this->dynamics_map_);
//    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
        this->sensingmedia_acceleration_indexes_.clear();
    }
    {
        QWriteLocker locker(&m_fieldmedias_mutex);
        this->fieldmedia_indices_ordered_.clear();
        this->fieldmedia_keywords_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->fieldmedias_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_asm_relations_mutex);
        this->asm_relation_keys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->asm_relations_);
    }
    /////////////////////////////////////////////////////////////
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(m_axns_mutex);
        DELETELATER_CONTAINER_UNORDER_MAP(this->axns_);
        this->axn_ids_ordered_.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(m_oodas_mutex);
        DELETELATER_CONTAINER_UNORDER_MAP(this->oodas_);
        this->ooda_ids_ordered_.clear();
    }
    /////////////////////////////////////////////////////////////

    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_wpps_mutex);
        this->wppkeys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->wpps_);
    }

    {
        QWriteLocker locker(&m_wpps_pattern_mutex);
        this->wppkeys_ordered_pattern.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->wpps_pattern);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_pois_mutex);
        this->poikeys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->pois_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_fences_mutex);
        this->fencekeys_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->fences_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_rschedulers_mutex);
        this->rscheduler_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->rschedulers_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_modsig_freqhoppings_mutex);
        this->modsig_freqhoppings_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->modsig_freqhoppings_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_modsig_gaingraphs_mutex);
        this->modsig_gaingraphs_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->modsig_gaingraphs_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_modsig_propagators_mutex);
        this->modsig_propagators_keywords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->modsig_propagators_);
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_effects_mutex);
        this->effects_.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_visitor_agent_registries_mutex);
        this->visitor_agent_registries_.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&m_event_record_mutex);
        this->m_event_record.clear();
    }
    /////////////////////////////////////////////////////////////
    {
        QWriteLocker locker(&prestep_waypoints_mtx_);
        this->prestep_waypoints_.clear();
        this->prestep_waypoint_except_size(20);
        this->update_prestep_waypoint_size(0);
    }
}

void Instagent::clear_all_resource()
{
    /////////////////////////////////////////////////////////////
    init_resource();
    clear_reuse_resource();
    clear_base_resource();
    /////////////////////////////////////////////////////////////
}

InstagentInstance *Instagent::agent_instance()
{
    return static_cast<InstagentInstance*>(this);
}

DynamicsBase *Instagent::current_dynamics_or_null()
{
    return dynamics_or_null(this->current_dynamics_keyname());
}

void Instagent::update_current_dynamics_runtime_waypoints(const QJsonObject &wpkjo)
{
    auto dyn = this->current_dynamics_or_null();
    if (dyn)
    {
        dyn->update_runtime_major_waypoints(wpkjo);
    }
}

void Instagent::append_runtime_waypoints(const QString &wpkname, const QJsonObject &wpkjo)
{
    auto wpk = this->wpk_by_keyword_or_null(wpkname);
    if (wpk != nullptr) {
        wpk->from_json(wpkjo);
        wpk->setWpsKeyword(wpkname);
    } else {
        auto wpk = new InstagentWaypointPack(this, nullptr);
        wpk->from_json(wpkjo);
        wpk->setWpsKeyword(wpkname);
        this->add_wpk(wpk);
    }
}

DynamicsBase *Instagent::dynamics_or_null(const QString &dynamics_keyword)
{
    QReadLocker locker(&m_dynamics_map_mutex);
    if (this->dynamics_map_.find(dynamics_keyword) !=  this->dynamics_map_.end())
    {
        return this->dynamics_map_.at(dynamics_keyword);
    }
    return nullptr;
}

void Instagent::prepare(QStringList &errors)
{
    {
        QWriteLocker locker(&m_dynamics_map_mutex);
        for (auto dynamics = dynamics_map_.begin();dynamics != this->dynamics_map_.end(); dynamics++)
        {
            dynamics->second->prepare(errors);
        }
    }

    // 初始化动作列表
    QStringList axns_errors;
    ___prepare_axns___(axns_errors);
    errors.append(axns_errors);

    // 初始化ooda列表
    QStringList oodas_errors;
    ___prepare_oodas___(oodas_errors);
    errors.append(oodas_errors);

    // set dynamics prepared
    this->set_dynamics_prepared(true);
}

void Instagent::step(double &lon,
                     double &lat,
                     double &hgt,
                     int &ref,
                     double &roll,
                     double &pitch,
                     double &azimuth)
{
    EASY_FUNCTION(profiler::colors::Navy)


    auto calc_dist3d=[](const double &lat1_, const double &lon1_,const double &hgt1_, const int &ref1_,
                          const double &lat2_, const double &lon2_,const double &hgt2_, const int &ref2_)->double{

        std::function<double (double)> toRadians=[](double degree)->double {
            return degree * M_PI / 180.0;
        };
#if 0 \
    // 地球半径（米）
        const double EarthRadius = 6371007.180918475L;
#if 1
        double radLat1 = toRadians(lat1);
        double radLat2 = toRadians(lat2);
        double a = radLat1 - radLat2;
        double b = toRadians(lon1) - toRadians(lon2);
        double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
        s = s * EarthRadius;
        s = round(s * 10000) / 10000;
        return s;
#else \
    // 经纬高坐标转换为直角坐标
        double x1 = (EarthRadius + hgt1) * cos(lat1) * cos(lon1);
        double y1 = (EarthRadius + hgt1) * cos(lat1) * sin(lon1);
        double z1 = (EarthRadius + hgt1) * sin(lat1);

        double x2 = (EarthRadius + hgt2) * cos(lat2) * cos(lon2);
        double y2 = (EarthRadius + hgt2) * cos(lat2) * sin(lon2);
        double z2 = (EarthRadius + hgt2) * sin(lat2);

        // 计算两点之间的距离
        double distance = sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2) + pow(z2 - z1, 2));

        return distance;
#endif
#else

        std::function<double (double)> EarthRadiusInMeters=[](double latitudeRadians)->double {
            const double a = 6378137.0;
            const double b = 6356752.3;
            double cos_lat = cos(latitudeRadians);
            double sin_lat = sin(latitudeRadians);
            double t1 = a * a * cos_lat;
            double t2 = b * b * sin_lat;
            double t3 = a * cos_lat;
            double t4 = b * sin_lat;
            return sqrt((t1 * t1 + t2 * t2) / (t3 * t3 + t4 * t4));
        };

        auto LocationToPoint=[&EarthRadiusInMeters, &toRadians](const double &lat_, const double &lon_,const double &hgt_)->std::tuple<double,double,double,double>{
            double lat_rad = toRadians(lat_);
            double lon_rad = toRadians(lon_);
            double radius = hgt_ + EarthRadiusInMeters(lat_rad);
            double cos_lon = cos(lon_rad);
            double sin_lon = sin(lon_rad);
            double cos_lat = cos(lat_rad);
            double sin_lat = sin(lat_rad);
            double x = cos_lon * cos_lat * radius;
            double y = sin_lon * cos_lat * radius;
            double z = sin_lat * radius;
            return std::make_tuple( x, y, z, radius);
        };

        auto ap = LocationToPoint(lat1_, lon1_,hgt1_);
        auto bp = LocationToPoint(lat2_, lon2_,hgt2_);
        double dx = std::get<0>(ap) - std::get<0>(bp);
        double dy = std::get<1>(ap) - std::get<1>(bp);
        double dz = std::get<2>(ap) - std::get<2>(bp);;
        return sqrt(dx * dx + dy * dy + dz * dz);
#endif
    };

    double _prev_lon = 0.0;
    double _prev_lat = 0.0;
    double _prev_hgt = 0.0;
    int _prev_ref = 0;

    double delta_d = 0.0;
    // 如果有父级实体，那么位置姿态来自于父级实体
    if (this->mounting_parent() != nullptr) {
        // 考虑一下父子级的位置偏移量计算
        if (this->mounting_parent()->lifespan_status() != iagnt::AgentLifeSpanInValid) {

            this->prev_position(_prev_lon, _prev_lat, _prev_hgt, _prev_ref);
            _position_attitude_wrt_parent(lon, lat, hgt, ref, roll, pitch, azimuth);
            stabilize_world_position(lon, lat, hgt, ref);
            stabilize_world_attitude(roll, pitch, azimuth);
            delta_d = calc_dist3d(lat, lon, hgt, ref, _prev_lat, _prev_lon,_prev_hgt,_prev_ref);
        }
        this->increment_attach_runtime_t();
        this->increment_attach_runtime_d(delta_d);

        // Attached agents do not run local dynamics collision checks in this branch.
        // Clear warning state every tick to avoid stale collision warnings.
        this->update_collision_warning_info(false, -1.0, 0.0);
        refresh_fieldmedia(lon, lat, hgt, ref, false);
        return;
    }

    auto dynamics = current_dynamics_or_null();
    if (!dynamics) {
        // Completed/recycled agents remain addressable by runtime-state and
        // lifecycle consumers.  Keep publishing their last world pose instead
        // of leaking the caller's zero-initialized output arguments.
        const double nan = std::numeric_limits<double>::quiet_NaN();
        double candidate_lon = nan;
        double candidate_lat = nan;
        double candidate_hgt = nan;
        int candidate_ref = 0;
        if (stabilize_world_position(candidate_lon,
                                     candidate_lat,
                                     candidate_hgt,
                                     candidate_ref)) {
            lon = candidate_lon;
            lat = candidate_lat;
            hgt = candidate_hgt;
            ref = candidate_ref;
        }

        double candidate_roll = nan;
        double candidate_pitch = nan;
        double candidate_azimuth = nan;
        if (stabilize_world_attitude(candidate_roll,
                                     candidate_pitch,
                                     candidate_azimuth)) {
            roll = candidate_roll;
            pitch = candidate_pitch;
            azimuth = candidate_azimuth;
        }
        this->set_speed(0.0);
        // No active dynamics means no collision check this tick.
        this->update_collision_warning_info(false, -1.0, 0.0);
        return;
    }

    const QString dynamics_key = this->current_dynamics_keyname();
    const bool trace_px4ctbr_step = lavic_is_px4ctbr_dynamics(dynamics)
        || lavic_is_px4ctbr_dynamics_key(dynamics_key);
    const QString px4ctbr_step_detail = QStringLiteral("agent=%1 dynamics=%2 runtime_t=%3 runtime_dt=%4")
                                            .arg(static_cast<qulonglong>(this->instagent_id()))
                                            .arg(dynamics_key)
                                            .arg(this->runtime_t())
                                            .arg(this->runtime_delta_t());
    ScopedPx4CtbrStepTrace px4ctbr_step_scope(trace_px4ctbr_step,
                                              "instagent_step_total",
                                              px4ctbr_step_detail);


    this->position(_prev_lon, _prev_lat, _prev_hgt, _prev_ref);

    iagnt::AgentLifeSpan  AgentLifeSpanstatus = this->lifespan_status();
    if(AgentLifeSpanstatus == iagnt::AgentLifeSpanExited &&
        this->agent()->stop_cond()->type() == iagnt::AgentStoppingCourseEnd)
    {
        this->position(lon,
                       lat,
                       hgt,
                       ref);

        this->attitude(roll,
                       pitch,
                       azimuth);
    }
    else
    {
        {
            ScopedPx4CtbrStepTrace px4ctbr_stage(trace_px4ctbr_step,
                                                 "instagent_dynamics_step",
                                                 px4ctbr_step_detail);
            dynamics->step(lon,
                           lat,
                           hgt,
                           ref,
                           roll,
                           pitch,
                           azimuth);
        }
        if (trace_px4ctbr_step
            && (dynamics->working_status() == iagnt::AgentDynamicsWorkingExited
                || this->get_lifespan_status() != E_LIFESPAN_STATUS_VALID)) {
            this->position(lon, lat, hgt, ref);
            this->attitude(roll, pitch, azimuth);
            return;
        }

        const bool abort_after_dynamics_step = should_abort_current_step();
        if (!abort_after_dynamics_step) {
            const double predicted_distance = this->dynamics_predicted_distance();
            const int predicted_steps = this->prestep_waypoints_except_size();
            {
                ScopedPx4CtbrStepTrace px4ctbr_stage(
                    trace_px4ctbr_step,
                    "instagent_dynamics_prestep",
                    QStringLiteral("%1 predicted_distance=%2 predicted_steps=%3")
                        .arg(px4ctbr_step_detail)
                        .arg(predicted_distance)
                        .arg(predicted_steps));
                dynamics->prestep(predicted_distance,
                                  predicted_steps);
            }

            // update agent physical features
            {
                ScopedPx4CtbrStepTrace px4ctbr_stage(trace_px4ctbr_step,
                                                     "instagent_features_step",
                                                     px4ctbr_step_detail);
                this->features()->step();
            }
        }
    }

    // A dynamics implementation may clear or stop writing its pose on the
    // exact tick that its route exits.  Normalize before distance accounting,
    // sensing-field refresh, and entity publication so every downstream
    // consumer observes the same final location.
    stabilize_world_position(lon, lat, hgt, ref);
    stabilize_world_attitude(roll, pitch, azimuth);
    if (dynamics->working_status() == iagnt::AgentDynamicsWorkingExited) {
        this->set_speed(0.0);
    }
    // publish agent location to gaeactor(TM)
    // publish agent location to collaborate fieldmedias

    /**
     *
     * increment runtime t
     *
     */
//    const auto v = this->speed();
//    if (fabs(v) > EPSILON_12)
    {
        //更新运行时间
        this->increment_runtime_t();
        this->increment_attach_runtime_t();

        //更新运行距离
        delta_d = calc_dist3d(lat, lon, hgt, ref, _prev_lat, _prev_lon,_prev_hgt,_prev_ref);
        this->increment_attach_runtime_d(delta_d);
        this->increment_runtime_d(delta_d);
    }

    if (should_abort_current_step()) {
        refresh_fieldmedia(lon, lat, hgt, ref, false);
        return;
    }

    {
        ScopedPx4CtbrStepTrace px4ctbr_stage(trace_px4ctbr_step,
                                             "instagent_collision_check",
                                             px4ctbr_step_detail);
        dynamics->check_and_handle_collision_event();
    }

    if (should_abort_current_step()) {
        refresh_fieldmedia(lon, lat, hgt, ref, false);
        return;
    }

    {
        ScopedPx4CtbrStepTrace px4ctbr_stage(trace_px4ctbr_step,
                                             "instagent_refresh_fieldmedia",
                                             px4ctbr_step_detail);
        refresh_fieldmedia(lon, lat, hgt, ref, false);
    }

    if (should_abort_current_step()) {
        return;
    }

    // update all behavior trees
    {
        ScopedPx4CtbrStepTrace px4ctbr_stage(
            trace_px4ctbr_step,
            "instagent_behavior_trees",
            QStringLiteral("%1 bt_count=%2")
                .arg(px4ctbr_step_detail)
                .arg(this->btkeys_.size()));
        for (auto btKey : this->btkeys_) {
            if (should_abort_current_step()) {
                break;
            }
            QReadLocker lcoker(&m_bts_mutex);
            auto bt = element_or_null(this->bts_,btKey);
            if (bt) {
                bt->behave();
            }
        }
    }

}

bool Instagent::should_abort_current_step() const
{
    return m_step_should_abort_func_callback && m_step_should_abort_func_callback();
}

void Instagent::refresh_fieldmedia(double &lon, double &lat, double &hgt, int &ref, bool honor_step_abort)
{
    // 刷新被动感知域的覆盖区域变化
    for (auto ifldmd : this->fieldmedias_list()) {
        if (honor_step_abort && should_abort_current_step()) {
            return;
        }
        auto fldmd = this->fieldmedia_or_null(ifldmd);
        if (fldmd) {
            fldmd->emit_passive_smd(lon,
                                    lat,
                                    hgt,
                                    ref);
        }
    }
}

double Instagent::current_total_distance()
{
    auto dynamics = current_dynamics_or_null();
    if (!dynamics) {
        return 0.0;
    }
    return dynamics->current_total_distance();
}

double Instagent::summary_total_distance()
{
    auto dynamics = current_dynamics_or_null();
    if (!dynamics) {
        return 0.0;
    }
    return dynamics->summary_total_distance();
}

void Instagent::_position_attitude_wrt_parent(double &lon, double &lat, double &hgt, int &ref,
                                              double &roll, double &pitch, double &azimuth)
{
    // 获取父级实体和当前实体的姿态偏差
    // 然后通过姿态偏差计算当前的姿态
    double troll = 0.0;
    double tpitch = 0.0;
    double tazimuth = 0.0;
    this->mounting_parent()->attitude(troll, tpitch, tazimuth);


    double offsetx = 0.0;
    double offsety = 0.0;
    double offsetz = 0.0;

    double offsetrll = 0.0;
    double offsetpch = 0.0;
    double offsetyaw = 0.0;

    this->agent_instance()->getOffsetRuntime(offsetx, offsety, offsetz, offsetrll, offsetpch, offsetyaw);

    roll    = troll    + offsetrll;
    pitch   = tpitch   + offsetpch;
    azimuth = tazimuth + offsetyaw;

    double tlon = 0.0;
    double tlat = 0.0;
    double thgt = 0.0;
    int tref = 0;
    this->mounting_parent()->position(tlon, tlat, thgt, tref);
    // 计算相对父级的偏移量
    auto frame_azimuth_rotate = (180.0 + azimuth) / 180.0 * arma::datum::pi;
    arma::vec2 offsetrot = iagnt::InstagentUtilities::rotate_theta(arma::vec2{offsetx, offsety},
                                                                   frame_azimuth_rotate);
    iagnt::InstagentUtilities::xy2lonlat(offsetrot(0), offsetrot(1), tlon, tlat, lon, lat);
    hgt = thgt + offsetz;
    ref = tref;
}


void Instagent::prev_position_attitude_wrt_parent(double &lon, double &lat, double &hgt, int &ref,
                                              double &roll, double &pitch, double &azimuth)
{
    // 获取父级实体和当前实体的姿态偏差
    // 然后通过姿态偏差计算当前的姿态
    double troll = 0.0;
    double tpitch = 0.0;
    double tazimuth = 0.0;
    this->mounting_parent()->prev_attitude(troll, tpitch, tazimuth);


    double offsetx = 0.0;
    double offsety = 0.0;
    double offsetz = 0.0;

    double offsetrll = 0.0;
    double offsetpch = 0.0;
    double offsetyaw = 0.0;

    this->agent_instance()->getOffsetRuntime(offsetx, offsety, offsetz, offsetrll, offsetpch, offsetyaw);

    roll    = troll    + offsetrll;
    pitch   = tpitch   + offsetpch;
    azimuth = tazimuth + offsetyaw;

    double tlon = 0.0;
    double tlat = 0.0;
    double thgt = 0.0;
    int tref = 0;
    this->mounting_parent()->prev_position(tlon, tlat, thgt, tref);
    // 计算相对父级的偏移量
    auto frame_azimuth_rotate = (180.0 + azimuth) / 180.0 * arma::datum::pi;
    arma::vec2 offsetrot = iagnt::InstagentUtilities::rotate_theta(arma::vec2{offsetx, offsety},
                                                                   frame_azimuth_rotate);
    iagnt::InstagentUtilities::xy2lonlat(offsetrot(0), offsetrot(1), tlon, tlat, lon, lat);
    hgt = thgt + offsetz;
    ref = tref;
}

bool Instagent::resolve_detach_pose(Instagent *detach_parent,
                                    double &lon,
                                    double &lat,
                                    double &hgt,
                                    int &ref,
                                    double &roll,
                                    double &pitch,
                                    double &azimuth,
                                    double &speed,
                                    QString &source)
{
    const double invalid = std::numeric_limits<double>::quiet_NaN();
    const auto valid_lla = [](double candidate_lon, double candidate_lat, double candidate_hgt) {
        return std::isfinite(candidate_lon)
            && std::isfinite(candidate_lat)
            && std::isfinite(candidate_hgt)
            && candidate_lon >= -180.0
            && candidate_lon <= 180.0
            && candidate_lat >= -90.0
            && candidate_lat <= 90.0;
    };

    // position() leaves outputs untouched when no current dynamics exists, so
    // NaN distinguishes "unavailable" from the valid geographic point (0, 0).
    if(detach_parent)
    {
        double parent_lon = invalid;
        double parent_lat = invalid;
        double parent_hgt = invalid;
        int parent_ref = 0;
        detach_parent->position(parent_lon, parent_lat, parent_hgt, parent_ref);
        if(valid_lla(parent_lon, parent_lat, parent_hgt))
        {
            lon = invalid;
            lat = invalid;
            hgt = invalid;
            ref = parent_ref;
            this->position(lon, lat, hgt, ref);
            if(!valid_lla(lon, lat, hgt))
            {
                lon = parent_lon;
                lat = parent_lat;
                hgt = parent_hgt;
                ref = parent_ref;
            }

            roll = 0.0;
            pitch = 0.0;
            azimuth = 0.0;
            this->attitude(roll, pitch, azimuth);
            if(!std::isfinite(roll)) roll = 0.0;
            if(!std::isfinite(pitch)) pitch = 0.0;
            if(!std::isfinite(azimuth)) azimuth = 0.0;
            speed = detach_parent->speed();
            if(!std::isfinite(speed)) speed = 0.0;
            source = QStringLiteral("runtime");
            return true;
        }
    }

    const auto configured_pose = [&](Instagent *agent, const QString &configured_source) {
        if(!agent || agent->m_waypointsIndexActive >= agent->m_waypoints.size())
        {
            return false;
        }

        const QJsonObject &waypoint_pack = std::get<1>(agent->m_waypoints.at(agent->m_waypointsIndexActive));
        const QJsonArray waypoints = waypoint_pack.value(QStringLiteral("wps")).toArray();
        if(waypoints.isEmpty())
        {
            return false;
        }

        const QJsonObject waypoint = waypoints.first().toObject();
        const QJsonArray core = waypoint.value(QStringLiteral("wpsCore")).toArray();
        if(core.size() < 4)
        {
            return false;
        }

        const double configured_lon = core.at(0).toDouble(invalid);
        const double configured_lat = core.at(1).toDouble(invalid);
        const double configured_hgt = core.at(2).toDouble(invalid);
        if(!valid_lla(configured_lon, configured_lat, configured_hgt))
        {
            return false;
        }

        lon = configured_lon;
        lat = configured_lat;
        hgt = configured_hgt;
        ref = core.at(3).toInt(0);
        roll = waypoint.value(QStringLiteral("roll")).toDouble(0.0);
        pitch = waypoint.value(QStringLiteral("pitch")).toDouble(0.0);
        azimuth = waypoint.value(QStringLiteral("yaw")).toDouble(0.0);
        speed = waypoint.value(QStringLiteral("speed")).toDouble(0.0);
        source = configured_source;
        return true;
    };

    // Mounted munitions normally carry a load-site waypoint, which preserves
    // their configured mounting altitude. Keep the carrier waypoint as the
    // compatibility fallback for other detachable agents.
    return configured_pose(this, QStringLiteral("child-configured-waypoint"))
        || configured_pose(detach_parent, QStringLiteral("parent-configured-waypoint"));
}

void Instagent::reset_last_valid_world_pose()
{
    QWriteLocker locker(&m_last_valid_world_pose_mutex);
    m_last_valid_world_pose = LastValidWorldPose{};
}

bool Instagent::stabilize_world_position(double &lon,
                                         double &lat,
                                         double &hgt,
                                         int &ref)
{
    const bool finite_and_in_range = std::isfinite(lon)
        && std::isfinite(lat)
        && std::isfinite(hgt)
        && lon >= -180.0 && lon <= 180.0
        && lat >= -90.0 && lat <= 90.0;
    const bool at_zero_origin = finite_and_in_range
        && std::fabs(lon) <= EPSILON_12
        && std::fabs(lat) <= EPSILON_12;

    QWriteLocker locker(&m_last_valid_world_pose_mutex);
    const bool cached_at_zero_origin = m_last_valid_world_pose.has_position
        && std::fabs(m_last_valid_world_pose.lon) <= EPSILON_12
        && std::fabs(m_last_valid_world_pose.lat) <= EPSILON_12;

    // (0, 0) is a valid geographic coordinate, so accept it for a genuinely
    // origin-based instance.  Once an instance has published a non-origin
    // position, however, an exact return to (0, 0) is the engine's missing-pose
    // sentinel rather than a physically plausible course transition.
    const bool use_cached_position = m_last_valid_world_pose.has_position
        && (!finite_and_in_range || (at_zero_origin && !cached_at_zero_origin));
    if (use_cached_position) {
        lon = m_last_valid_world_pose.lon;
        lat = m_last_valid_world_pose.lat;
        hgt = m_last_valid_world_pose.hgt;
        ref = m_last_valid_world_pose.ref;
        return true;
    }

    if (!finite_and_in_range) {
        return false;
    }

    m_last_valid_world_pose.has_position = true;
    m_last_valid_world_pose.lon = lon;
    m_last_valid_world_pose.lat = lat;
    m_last_valid_world_pose.hgt = hgt;
    m_last_valid_world_pose.ref = ref;
    return true;
}

bool Instagent::stabilize_world_attitude(double &roll,
                                         double &pitch,
                                         double &azimuth)
{
    const bool finite = std::isfinite(roll)
        && std::isfinite(pitch)
        && std::isfinite(azimuth);

    QWriteLocker locker(&m_last_valid_world_pose_mutex);
    if (!finite) {
        if (!m_last_valid_world_pose.has_attitude) {
            return false;
        }
        roll = m_last_valid_world_pose.roll;
        pitch = m_last_valid_world_pose.pitch;
        azimuth = m_last_valid_world_pose.azimuth;
        return true;
    }

    m_last_valid_world_pose.has_attitude = true;
    m_last_valid_world_pose.roll = roll;
    m_last_valid_world_pose.pitch = pitch;
    m_last_valid_world_pose.azimuth = azimuth;
    return true;
}

void Instagent::position(double &lon, double &lat, double &hgt, int &ref)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    double candidate_lon = nan;
    double candidate_lat = nan;
    double candidate_hgt = nan;
    int candidate_ref = 0;

    if (this->mounting_parent() != nullptr) {
        if (this->mounting_parent()->lifespan_status() != iagnt::AgentLifeSpanInValid) {
            double tmproll = 0.0;
            double tmpptch = 0.0;
            double tmpazmt = 0.0;
            _position_attitude_wrt_parent(candidate_lon,
                                          candidate_lat,
                                          candidate_hgt,
                                          candidate_ref,
                                          tmproll,
                                          tmpptch,
                                          tmpazmt);
        }
    } else {
        auto dynamics = current_dynamics_or_null();
        if (dynamics) {
            dynamics->position(candidate_lon, candidate_lat, candidate_hgt, candidate_ref);
        }
    }

    if (stabilize_world_position(candidate_lon, candidate_lat, candidate_hgt, candidate_ref)) {
        lon = candidate_lon;
        lat = candidate_lat;
        hgt = candidate_hgt;
        ref = candidate_ref;
    }
}

void Instagent::attitude(double &roll, double &pitch, double &azimuth)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    double candidate_roll = nan;
    double candidate_pitch = nan;
    double candidate_azimuth = nan;

    if (this->mounting_parent() != nullptr) {
        if (this->mounting_parent()->lifespan_status() != iagnt::AgentLifeSpanInValid) {
            double tmplon = nan;
            double tmplat = nan;
            double tmphgt = nan;
            int tmpref = 0;
            _position_attitude_wrt_parent(tmplon, tmplat, tmphgt,
                                          tmpref,
                                          candidate_roll,
                                          candidate_pitch,
                                          candidate_azimuth);
        }
    } else {
        auto dynamics = current_dynamics_or_null();
        if (dynamics) {
            dynamics->attitude(candidate_roll, candidate_pitch, candidate_azimuth);
        }
    }

    if (stabilize_world_attitude(candidate_roll, candidate_pitch, candidate_azimuth)) {
        roll = candidate_roll;
        pitch = candidate_pitch;
        azimuth = candidate_azimuth;
    }
}



void Instagent::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    double candidate_lon = nan;
    double candidate_lat = nan;
    double candidate_hgt = nan;
    int candidate_ref = 0;

    if (this->mounting_parent() != nullptr) {
        if (this->mounting_parent()->lifespan_status() != iagnt::AgentLifeSpanInValid) {
            double tmproll = 0.0;
            double tmpptch = 0.0;
            double tmpazmt = 0.0;
            prev_position_attitude_wrt_parent(candidate_lon,
                                              candidate_lat,
                                              candidate_hgt,
                                              candidate_ref,
                                              tmproll,
                                              tmpptch,
                                              tmpazmt);
        }
    } else {
        auto dynamics = current_dynamics_or_null();
        if (dynamics) {
            dynamics->prev_position(candidate_lon, candidate_lat, candidate_hgt, candidate_ref);
        }
    }

    if (stabilize_world_position(candidate_lon, candidate_lat, candidate_hgt, candidate_ref)) {
        lon = candidate_lon;
        lat = candidate_lat;
        hgt = candidate_hgt;
        ref = candidate_ref;
    }
}

void Instagent::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    double candidate_roll = nan;
    double candidate_pitch = nan;
    double candidate_azimuth = nan;

    if (this->mounting_parent() != nullptr) {
        if (this->mounting_parent()->lifespan_status() != iagnt::AgentLifeSpanInValid) {
            double tmplon = nan;
            double tmplat = nan;
            double tmphgt = nan;
            int tmpref = 0;
            prev_position_attitude_wrt_parent(tmplon, tmplat, tmphgt,
                                          tmpref,
                                          candidate_roll,
                                          candidate_pitch,
                                          candidate_azimuth);
        }
    } else {
        auto dynamics = current_dynamics_or_null();
        if (dynamics) {
            dynamics->prev_attitude(candidate_roll, candidate_pitch, candidate_azimuth);
        }
    }

    if (stabilize_world_attitude(candidate_roll, candidate_pitch, candidate_azimuth)) {
        roll = candidate_roll;
        pitch = candidate_pitch;
        azimuth = candidate_azimuth;
    }
}
void Instagent::shift_dynamics(const QString &dynamics_name)
{
    this->set_current_dynamics_keyword(dynamics_name);
    std::cout << "shift_dynamics "<<dynamics_name.toStdString()<<"\n";
}

void Instagent::shift_dynamics_by_default_category(iagnt::DynamicsCategory category)
{
    auto dynkeyword = this->dynkeyword_of_category(category);
    if (dynkeyword.isEmpty()) {
        return;
    }
    this->set_current_dynamics_keyword(dynkeyword);
}

void Instagent::prepare_dynamics(QStringList& errors)
{
    auto dynamics = current_dynamics_or_null();
    if (!dynamics) {
        return;
    }
    dynamics->prepare(errors);
}

AgentLifeSpan Instagent::lifespan_status()
{
    auto dync = this->current_dynamics_or_null();
    if (dync == nullptr)
    {
        return iagnt::AgentLifeSpanExited;
    }
    switch(dync->working_status())
    {
    case iagnt::AgentDynamicsWorkingRunning:
    {
        if(m_lifespan_status == E_LIFESPAN_STATUS_VALID)
        {
            return iagnt::AgentLifeSpanWorking;
        }
        else
        {
            return iagnt::AgentLifeSpanExited;
        }
    }
    case iagnt::AgentDynamicsWorkingExited:
    {
        return iagnt::AgentLifeSpanExited;
    }
    case iagnt::AgentDynamicsWorkingInValid:
    {
        if(this->mounting_parent() != nullptr)
        {
            if(m_lifespan_status == E_LIFESPAN_STATUS_VALID)
            {
                return this->mounting_parent()->lifespan_status();
            }
            else
            {
                return iagnt::AgentLifeSpanExited;
            }
        }
        else
        {
            return iagnt::AgentLifeSpanInValid;
        }
    }
    default:
    {
        return iagnt::AgentLifeSpanExited;
    }
    }
}


ResourceSchedulerBase *Instagent::rscheduler_or_null(const QString &rschedulerKeyword)
{
    QReadLocker locker(&m_rschedulers_mutex);    
    return element_or_null(this->rschedulers_,rschedulerKeyword);
}

QStringList Instagent::rscheduler_keywords_ordered()
{
    QReadLocker locker(&m_rschedulers_mutex);
    return this->rscheduler_keywords_ordered_;
}

void Instagent::add_rscheduler(const QString& rschedulerKeyword, ResourceSchedulerBase *rscheduler)
{
    if (rscheduler)
    {
        QWriteLocker locker(&m_rschedulers_mutex);
        add_element(this->rschedulers_, this->rscheduler_keywords_ordered_, rschedulerKeyword, rscheduler);
    }
}

void iagnt::Instagent::remove_rscheduler(const QString &rschedulerKeyword)
{    
    QWriteLocker locker(&m_rschedulers_mutex);
    remove_element(this->rschedulers_, this->rscheduler_keywords_ordered_,rschedulerKeyword);
}

void iagnt::Instagent::remove_all_rschedulers()
{    
    QWriteLocker locker(&m_rschedulers_mutex);    
    remove_all_element(this->rschedulers_, this->rscheduler_keywords_ordered_);
}

ggph::GainGraphBase *Instagent::get_gaingraph(const UINT64 &sensingmediaId, const int &index)
{
    auto aidmodsig = QString("%1~%2").arg(sensingmediaId).arg(index);
    auto pGainGraphBase = gaingraph_or_null(aidmodsig);
    if(pGainGraphBase == nullptr)
    {
//        pGainGraphBase = ggph::GainGraphFactory::build_gaingraph_default();
        pGainGraphBase = ggph::GainGraphFactory::build_gaingraph_by_index(index);
        if (pGainGraphBase == nullptr)
        {
            pGainGraphBase = ggph::GainGraphFactory::build_gaingraph_by_index(0);
        }
        pGainGraphBase->initialize();
        add_gaingraph(aidmodsig, pGainGraphBase);
    }
    return pGainGraphBase;
}

ggph::GainGraphBase* iagnt::Instagent::gaingraph_or_null(const QString& rschedulerKeyword)
{
    QReadLocker locker(&m_modsig_gaingraphs_mutex);
    return element_or_null(this->modsig_gaingraphs_,rschedulerKeyword);
}


QStringList  iagnt::Instagent::gaingraph_keywords_ordered()
{
    QReadLocker locker(&m_modsig_gaingraphs_mutex);
    return this->modsig_gaingraphs_keywords_ordered_;
}


void iagnt::Instagent::add_gaingraph(const QString& rschedulerKeyword, ggph::GainGraphBase* rscheduler)
{
    if (rscheduler)
    {
        QWriteLocker locker(&m_modsig_gaingraphs_mutex);
        add_element(this->modsig_gaingraphs_, this->modsig_gaingraphs_keywords_ordered_, rschedulerKeyword, rscheduler);
    }
}


void iagnt::Instagent::remove_gaingraph(const QString &rschedulerKeyword)
{
    QWriteLocker locker(&m_modsig_gaingraphs_mutex);
    remove_element(this->modsig_gaingraphs_, this->modsig_gaingraphs_keywords_ordered_,rschedulerKeyword);
}


void iagnt::Instagent::remove_all_gaingraphs()
{
    QWriteLocker locker(&m_modsig_gaingraphs_mutex);
    remove_all_element(this->modsig_gaingraphs_, this->modsig_gaingraphs_keywords_ordered_);
}


frqdst::FreqHoppingBase *Instagent::get_freqhopping(const UINT64 &sensingmediaId, const int &index)
{
    auto aidmodsig = QString("%1~%2").arg(sensingmediaId).arg(index);
    auto pFreqHoppingBase = freqhopping_or_null(aidmodsig);
    if(pFreqHoppingBase == nullptr)
    {
        pFreqHoppingBase = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(index);
        if (pFreqHoppingBase == nullptr)
        {
            pFreqHoppingBase = frqdst::FreqHoppingFactory::build_freqhopping_by_pluginindex_or_null(1);
        }
        pFreqHoppingBase->initialize();
        // TODO:
        // B iffcode HERE
        pFreqHoppingBase->reseed_prng_seedcode(this->iffcode());
        add_freqhopping(aidmodsig, pFreqHoppingBase);
    }
    return pFreqHoppingBase;
}

frqdst::FreqHoppingBase* iagnt::Instagent::freqhopping_or_null(const QString& rschedulerKeyword)
{
    QReadLocker locker(&m_modsig_freqhoppings_mutex);
    return element_or_null(this->modsig_freqhoppings_,rschedulerKeyword);
}


QStringList iagnt::Instagent::freqhopping_keywords_ordered()
{
    QReadLocker locker(&m_modsig_freqhoppings_mutex);
    return this->modsig_freqhoppings_keywords_ordered_;
}


void iagnt::Instagent::add_freqhopping(const QString& rschedulerKeyword, frqdst::FreqHoppingBase* rscheduler)
{
    if (rscheduler)
    {
        QWriteLocker locker(&m_modsig_freqhoppings_mutex);
        add_element(this->modsig_freqhoppings_, this->modsig_freqhoppings_keywords_ordered_, rschedulerKeyword, rscheduler);
    }
}

void iagnt::Instagent::remove_freqhopping(const QString& rschedulerKeyword)
{
    QWriteLocker locker(&m_modsig_freqhoppings_mutex);
    remove_element(this->modsig_freqhoppings_, this->modsig_freqhoppings_keywords_ordered_,rschedulerKeyword);
}


void iagnt::Instagent::remove_all_freqhopping()
{
    QWriteLocker locker(&m_modsig_freqhoppings_mutex);
    remove_all_element(this->modsig_freqhoppings_, this->modsig_freqhoppings_keywords_ordered_);
}

ppgt::PropagatorBase *Instagent::get_propagator(const UINT64 &sensingmediaId, const int &index)
{
    auto aidmodsig = QString("%1~%2").arg(sensingmediaId).arg(index);
    auto pPropagatorBase = propagator_or_null(aidmodsig);
    if(pPropagatorBase == nullptr)
    {
        pPropagatorBase = ppgt::PropagatorFactory::build_propagator_by_plugin_index(index);
        if (pPropagatorBase == nullptr)
        {
            pPropagatorBase = ppgt::PropagatorFactory::build_propagator_by_plugin_index(0);
        }
        pPropagatorBase->initialize();
        add_propagator(aidmodsig, pPropagatorBase);
    }
    return pPropagatorBase;
}


ppgt::PropagatorBase* iagnt::Instagent::propagator_or_null(const QString& rschedulerKeyword)
{
    QReadLocker locker(&m_modsig_propagators_mutex);
    return element_or_null(this->modsig_propagators_,rschedulerKeyword);
}

QStringList iagnt::Instagent::propagator_keywords_ordered()
{
    QReadLocker locker(&m_modsig_propagators_mutex);
    return this->modsig_propagators_keywords_ordered_;
}

void iagnt::Instagent::add_propagator(const QString& rschedulerKeyword, ppgt::PropagatorBase* rscheduler)
{
    if (rscheduler)
    {
        QWriteLocker locker(&m_modsig_propagators_mutex);
        add_element(this->modsig_propagators_, this->modsig_propagators_keywords_ordered_, rschedulerKeyword, rscheduler);
    }
}

void iagnt::Instagent::remove_propagator(const QString& rschedulerKeyword)
{
    QWriteLocker locker(&m_modsig_propagators_mutex);
    remove_element(this->modsig_propagators_, this->modsig_propagators_keywords_ordered_,rschedulerKeyword);
}

void iagnt::Instagent::remove_all_propagators()
{
    QWriteLocker locker(&m_modsig_propagators_mutex);
    remove_all_element(this->modsig_propagators_, this->modsig_propagators_keywords_ordered_);
}


void Instagent::register_visitor_agent_poi(const QString &visitorAgentId,
                                           const QString &visitingPoiKeyword,
                                           const arma::vec4& location)
{
    QWriteLocker locker(&m_visitor_agent_registries_mutex);
    if (this->visitor_agent_registries_.find(visitorAgentId) != this->visitor_agent_registries_.end())
    {
        this->visitor_agent_registries_[visitorAgentId] = qMakePair(visitingPoiKeyword, location);
    } else {
        this->visitor_agent_registries_.insert(std::make_pair(visitorAgentId, qMakePair(visitingPoiKeyword, location)));
    }
}

void Instagent::unregister_visitor_agent_poi(const QString &visitorAgentId)
{
    QWriteLocker locker(&m_visitor_agent_registries_mutex);
    auto itor =  this->visitor_agent_registries_.find(visitorAgentId);
    if (itor != this->visitor_agent_registries_.end())
    {
        this->visitor_agent_registries_.erase(itor);
    }
}

QPair<QString, arma::vec4> Instagent::get_visitor_agent_poi(const QString &visitorAgentId)
{
    QReadLocker locker(&m_visitor_agent_registries_mutex);
    auto itor =  this->visitor_agent_registries_.find(visitorAgentId);
    if (itor != this->visitor_agent_registries_.end())
    {
        return this->visitor_agent_registries_.at(visitorAgentId);
    }
    return QPair<QString, arma::vec4>();
}

ifldmd::FieldMediaIndexType Instagent::insert_fieldmedia(ifldmd::InstFieldMedia *fieldmedia)
{
    auto index = _create_new_fieldmedia_id();
    fieldmedia->set_field_media_id(index);
    fieldmedia->set_smds_modify_sig_func_callback(std::bind(&Instagent::deal_smds_modify_sig_func_callback,this));
    fieldmedia->set_sense_update_immediately_func_callback(std::bind(&Instagent::deal_sense_update_immediately_func_callback,this, std::placeholders::_1));

    {
        QWriteLocker locker(&m_fieldmedias_mutex);
        this->fieldmedias_.insert(std::make_pair(index, fieldmedia));
        if (!this->fieldmedia_indices_ordered_.contains(index))
        {
            this->fieldmedia_indices_ordered_.append(index);
            this->fieldmedia_keywords_.insert(std::make_pair(fieldmedia->keyword(), index));
        }
    }
    return index;
}

bool Instagent::remove_fieldmedia(ifldmd::FieldMediaIndexType ifldmd)
{
    QWriteLocker locker(&m_fieldmedias_mutex);
    auto itor = this->fieldmedias_.find(ifldmd);
    if (itor != this->fieldmedias_.end())
    {
        auto &fldmd = itor->second;
        fldmd->set_smds_modify_sig_func_callback(nullptr);        
        fldmd->set_sense_update_immediately_func_callback(nullptr);
        if (this->fieldmedia_indices_ordered_.contains(ifldmd))
        {
            this->fieldmedia_indices_ordered_.removeAll(ifldmd);
            auto itor2 = this->fieldmedia_keywords_.find(fldmd->keyword());
            if (itor2 != this->fieldmedia_keywords_.end())
            {
                this->fieldmedia_keywords_.erase(itor2);
            }
        }
        delete fldmd;
        fldmd = nullptr;
        this->fieldmedias_.erase(itor);
        return true;
    }
    return false;
}

ifldmd::FieldMediaIndexTypes Instagent::fieldmedias_list()
{
    QReadLocker locker(&m_fieldmedias_mutex);
    return this->fieldmedia_indices_ordered_;
}

ifldmd::InstFieldMedia *Instagent::fieldmedia_or_null(ifldmd::FieldMediaIndexType ifldmd)
{
    QReadLocker locker(&m_fieldmedias_mutex);
    return element_or_null(this->fieldmedias_, ifldmd);
}

ifldmd::InstFieldMedia *Instagent::fieldmedia_or_null_by_fieldkey(const QString &sfldkey)
{
    QReadLocker locker(&m_fieldmedias_mutex);
    auto itor = std::find_if(this->fieldmedias_.begin(),
                             this->fieldmedias_.end(),[&](const std::unordered_map<ifldmd::FieldMediaIndexType, ifldmd::InstFieldMedia*>::value_type &vt){
                                 return vt.second->key() == sfldkey;
                             });
    if(itor != this->fieldmedias_.end())
    {
        return itor->second;
    }
    return nullptr;
}

ifldmd::InstFieldMedia *Instagent::fieldmedia_or_null_by_fieldkeyword(const QString &sfldkeyword)
{
    QReadLocker locker(&m_fieldmedias_mutex);
    auto itor = std::find_if(this->fieldmedias_.begin(),
                             this->fieldmedias_.end(),[&](const std::unordered_map<ifldmd::FieldMediaIndexType, ifldmd::InstFieldMedia*>::value_type &vt){
                                 return vt.second->keyword() == sfldkeyword;
                             });
    if(itor != this->fieldmedias_.end())
    {
        return itor->second;
    }
    return nullptr;
}

ifldmd::FieldMediaIndexType Instagent::fieldmedia_index_by_sensingmedia_modsig(ifldmd::SensingMediaIdType ismd)
{
    QReadLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
    if (this->sensingmedia_acceleration_indexes_.find(ismd) != this->sensingmedia_acceleration_indexes_.end())
    {
        return std::get<0>(this->sensingmedia_acceleration_indexes_.at(ismd));
    }
    return ifldmd::FieldMediaIndexType(-1);
}

ifldmd::InstSensingMedia *Instagent::sensingmedia_or_null(ifldmd::SensingMediaIdType ismd)
{
    ifldmd::FieldMediaIndexType ifldmd = -1;
    QString ismdstr;
    {
        QReadLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
        if (this->sensingmedia_acceleration_indexes_.find(ismd) != this->sensingmedia_acceleration_indexes_.end())
        {
            ifldmd = std::get<0>(this->sensingmedia_acceleration_indexes_.at(ismd));
            ismdstr = std::get<1>(this->sensingmedia_acceleration_indexes_.at(ismd));
        }
    }

    if(ifldmd != -1 && !ismdstr.isEmpty())
    {
        auto fldmd = this->fieldmedia_or_null(ifldmd);
        if (fldmd) {
            return fldmd->sensingmedia_or_null(ismd,ismdstr);
        }
    }
    return nullptr;
}

ifldmd::InstSensingMedia *Instagent::sensingmedia_or_null_by_fieldkey_tmplsig_modsig(const QString &sfldkey,
                                                                              const QString &smdtmplkey,
                                                                              const ifldmd::SensingMediaIdType &modsig)
{
    auto fldmd = this->fieldmedia_or_null_by_fieldkey(sfldkey);
    if (fldmd)
    {
        return fldmd->sensingmedia_or_null(modsig,smdtmplkey);
    }
    return nullptr;
}

ifldmd::InstSensingMedia *Instagent::sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(const QString &sfldkey, const QString &smdtmplkey, const uint64_t &agentid, const ifldmd::SensingMediaIdType &associationmodsig)
{
    auto fldmd = this->fieldmedia_or_null_by_fieldkey(sfldkey);
    if (fldmd)
    {
        auto tmpl = fldmd->sensingmediaTmpl_or_null(smdtmplkey);
        if(tmpl)
        {
            auto sensingmediaids = tmpl->sensing_media_modsigs_ordered();
            for(auto item : sensingmediaids)
            {
                auto sensingmedia = tmpl->sensing_media_or_null(item);
                if(sensingmedia)
                {
                    if(sensingmedia->is_modsig_association(agentid,associationmodsig))
                    {
                        return sensingmedia;
                    }
                }
            }
        }
    }
    return nullptr;
}

bool Instagent::is_effects_empty()
{
    QReadLocker locker(&m_effects_mutex);
    return effects_.empty();
}

bool Instagent::is_effect_contains_agentid(const AgentIdType &effect_agentid)
{
    QReadLocker locker(&m_effects_mutex);
    auto itor = std::find_if(effects_.begin(),
                             effects_.end(),[&effect_agentid](const  std::unordered_map<QPair<AgentIdType,ifldmd::SensingMediaIdType>, bool>::value_type &vt)
                             {
                                 return vt.first.first == effect_agentid;
                             });
    if(itor != effects_.end())
    {
        return true;
    }
    return false;
}

bool Instagent::is_effect_contains(const AgentIdType &effect_agentid,const ifldmd::SensingMediaIdType &effect_agent_sesingid)
{
    QReadLocker locker(&m_effects_mutex);
    auto keypair = qMakePair(effect_agentid,effect_agent_sesingid);
    return (effects_.find(keypair) != effects_.end()) ? true : false;
}

void Instagent::add_effects(const AgentIdType &effect_agentid,const ifldmd::SensingMediaIdType &effect_agent_sesingid)
{
    auto keypair = qMakePair(effect_agentid,effect_agent_sesingid);
    {
        QReadLocker locker(&m_effects_mutex);
        if(effects_.find(keypair) != effects_.end())
        {
            return;
        }
    }
    {
        QWriteLocker locker(&m_effects_mutex);
        effects_.insert(std::make_pair(keypair, true));
    }
}

void Instagent::remove_effects(const AgentIdType &effect_agentid,const ifldmd::SensingMediaIdType &effect_agent_sesingid)
{
    QWriteLocker locker(&m_effects_mutex);
    auto keypair = qMakePair(effect_agentid,effect_agent_sesingid);
    auto itor = effects_.find(keypair);
    if(itor != effects_.end())
    {
        effects_.erase(itor);
    }
}

void Instagent::clear_effects()
{
    QWriteLocker locker(&m_effects_mutex);
    effects_.clear();
}

ifldmd::FieldMediaIndexType Instagent::fieldmedia_index_by_keyword(const QString &fldmdkwd,
                                                                   bool& ok)
{
    QReadLocker locker(&m_fieldmedias_mutex);
    if (this->fieldmedia_keywords_.find(fldmdkwd) != this->fieldmedia_keywords_.end())
    {
        ok = true;
        return this->fieldmedia_keywords_.at(fldmdkwd);
    }
    else
    {
        ok = false;
        return ifldmd::FieldMediaIndexType(-1);
    }
}

void Instagent::add_sensingmedia_index(ifldmd::SensingMediaIdType ismd,
                                       ifldmd::FieldMediaIndexType ifldmd,
                                       QString smdtmplkey,
                                       ifldmd::WAVE_PTY_USAGE_TYPE new_usage_type)
{
    QWriteLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
    if (this->sensingmedia_acceleration_indexes_.find(ismd) == this->sensingmedia_acceleration_indexes_.end())
    {
        auto tu =  std::make_tuple(ifldmd, smdtmplkey, new_usage_type);
        this->sensingmedia_acceleration_indexes_.insert(std::make_pair(ismd, std::move(tu)));
    }
}

void Instagent::remove_sensingmedia_index(ifldmd::SensingMediaIdType ismd)
{
    QWriteLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
    auto itor = this->sensingmedia_acceleration_indexes_.find(ismd);
    if (itor != this->sensingmedia_acceleration_indexes_.end())
    {
        this->sensingmedia_acceleration_indexes_.erase(itor);
    }
}

bool Instagent::get_sensingmedia_index(ifldmd::SensingMediaIdType ismd,
                                       std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE> &tuple)
{
    QReadLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
    if (this->sensingmedia_acceleration_indexes_.find(ismd) != this->sensingmedia_acceleration_indexes_.end())
    {
        tuple = this->sensingmedia_acceleration_indexes_.at(ismd);
        return true;
    } else {
        return false;
    }
}

void Instagent::swap_sensingmedia_index(ifldmd::SensingMediaIdType ismdold,
                                        ifldmd::SensingMediaIdType ismdnew,
                                        ifldmd::WAVE_PTY_USAGE_TYPE new_usage_type)
{
    if (ismdold == ismdnew) {
        return;
    }
    QWriteLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
    auto itor = this->sensingmedia_acceleration_indexes_.find(ismdold);
    if (itor != this->sensingmedia_acceleration_indexes_.end())
    {
        this->sensingmedia_acceleration_indexes_.insert(std::make_pair(ismdnew, std::move(this->sensingmedia_acceleration_indexes_.at(ismdold))));
        this->sensingmedia_acceleration_indexes_.erase(itor);
    }
}

void Instagent::feedback_APaB_for_spaceoverlap_only(const double &fldmd_src_agent_poi_lon,
                                                    const double &fldmd_src_agent_poi_lat,
                                                    const double &fldmd_src_agent_poi_hgt,
                                                    const int fldmd_src_agent_poi_ref,
                                                    const QString &poiKeySig,
                                                    const quint64 &agent_A_id,
                                                    const double &fldmd_src_agent_B_lon,
                                                    const double &fldmd_src_agent_B_lat,
                                                    const double &fldmd_src_agent_B_hgt,
                                                    const int fldmd_src_agent_B_ref,
                                                    const quint64 &agent_B_id,
                                                    const double distance_AB,
                                                    const transdata_sensorposinfo &fldmd_src_wave_A_info,
                                                    const int fbb_event)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    /**
     * @brief register_visitor_agent_poi
     */
    if (fbb_event >= 0 ) {
        // fbb_event_add > 0, fbb_event_update == 0
        register_visitor_agent_poi(QString::number(agent_B_id),
                                   poiKeySig,
                                   {fldmd_src_agent_B_lon, fldmd_src_agent_B_lat, fldmd_src_agent_B_hgt, static_cast<double>(fldmd_src_agent_B_ref)});
    } else {
        // fbb_event < 0, fbb_event_remove
        unregister_visitor_agent_poi(QString::number(agent_B_id));
    }

}

void Instagent::feedback_to_agent_B(const double &fldmd_src_agent_A_lon,
                                    const double &fldmd_src_agent_A_lat,
                                    const double &fldmd_src_agent_A_hgt,
                                    const int     fldmd_src_agent_A_ref,
                                    const double &fldmd_src_agent_A_simtime,
                                    const AgentIdType& agent_A_id,
                                    const double distance_AB,
                                    const transdata_sensorposinfo& fldmd_src_wave_A_info)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
        switch (InstagentScriptBase::get_script_version())
        {
        case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
            //    QWriteLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
            if (m_pStateEvaluatorSpaceManager)
            {
                EvaluatorKeys keys;
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_alon, fldmd_src_agent_A_lon);
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_alat, fldmd_src_agent_A_lat);
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_ahgt, fldmd_src_agent_A_hgt);
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_abdist, distance_AB);
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_aref, QString::number(fldmd_src_agent_A_ref).toStdString());
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_asimtime, fldmd_src_agent_A_simtime);
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_aid, QString::number(agent_A_id).toStdString());
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_usage, QString::number(fldmd_src_wave_A_info.PARAM_wave_usage).toStdString());
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_modsig, QString::number(fldmd_src_wave_A_info.PARAM_wave_modsig_id).toStdString());
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(keys.key_fbb_field, QString::number(fldmd_src_wave_A_info.PARAM_wave_field_media_id).toStdString());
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

void Instagent::do_ooda_reevaluate(const UINT8 & PARAM_wave_usage)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    const bool trace_ooda_usage =
        PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE ||
        PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_DETECTION;
    if(trace_ooda_usage)
    {
        append_lavic_ooda_chain_log(QStringLiteral("ooda_reevaluate_begin"),
                                    QStringLiteral("agent=%1 usage=%2 ooda_count=%3 runtime=%4")
                                        .arg(instagent_id())
                                        .arg(static_cast<int>(PARAM_wave_usage))
                                        .arg(static_cast<qulonglong>(this->oodas_.size()))
                                        .arg(runtime_t()));
    }
    for(auto itor = this->oodas_.begin(); itor != this->oodas_.end(); itor++)
    {
        auto& ooda = itor->second;
        const bool activated = ooda && ooda->oodaActivated();
        const int filter = ooda ? static_cast<int>(ooda->getOodaUsageFilter()) : -1;
        const bool well_engaged = ooda && ooda->well_engaged();
        const int expression_chars = ooda ? ooda->expression().size() : 0;
        const bool usage_matched = ooda && ((PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_UNDEFINED) ||
                                            (PARAM_wave_usage == ooda->getOodaUsageFilter()));
        if(trace_ooda_usage)
        {
            append_lavic_ooda_chain_log(QStringLiteral("ooda_reevaluate_item"),
                                        QStringLiteral("agent=%1 script=%2 script_label=ooda_%3 usage=%4 filter=%5 activated=%6 matched=%7 well=%8 expr_chars=%9")
                                            .arg(instagent_id())
                                            .arg(itor->first)
                                            .arg(itor->first)
                                            .arg(static_cast<int>(PARAM_wave_usage))
                                            .arg(filter)
                                            .arg(activated ? 1 : 0)
                                            .arg(usage_matched ? 1 : 0)
                                            .arg(well_engaged ? 1 : 0)
                                            .arg(expression_chars));
        }
        if(activated && usage_matched)
        {
            // 1. 过滤OODA脚本
            // 2. 运行执行OODA脚本
            ooda->reevaluate();
            if(trace_ooda_usage)
	            {
	                append_lavic_ooda_chain_log(QStringLiteral("ooda_reevaluate_run"),
	                                            QStringLiteral("agent=%1 script=%2 script_label=ooda_%3 usage=%4")
	                                                .arg(instagent_id())
	                                                .arg(itor->first)
	                                                .arg(itor->first)
	                                                .arg(static_cast<int>(PARAM_wave_usage)));
	            }
        }
    }
}

void Instagent::update_A_alpha_B_to_sensorcluster_input(const EVENT_INFO &_eventinfo, const quint64 &timestamp, E_EVENT_MODE bValid)
{
    //ifldmd::WAVE_PTY_USAGE_DETECTION aid 是雷达站 bid 是飞机
    //ifldmd::WAVE_PTY_USAGE_ECHOSENSE aid 是飞机 bid 是雷达站
    // H3 coverage is only a broad-phase lookup.  Cells overlapping the edge of
    // a sensing polygon can contain entities whose exact distance is greater
    // than the configured radius.  Do not let those coarse candidates become
    // valid detection connections (and subsequently trigger OODA) until they
    // cross the real radial boundary.
    const auto usage = _eventinfo.m_sensorproprety.PARAM_wave_usage;
    const double distance = _eventinfo.m_distance;
    const double wave_radius = _eventinfo.m_sensorproprety.PARAM_wave_direction_radius;
    bool exact_radius_remove = false;
    if(usage == ifldmd::WAVE_PTY_USAGE_DETECTION &&
       std::isfinite(wave_radius) && wave_radius > 0.0)
    {
        const QString exact_key = QStringLiteral("%1:%2:%3:%4")
            .arg(_eventinfo.m_sensorid)
            .arg(_eventinfo.m_entityid)
            .arg(_eventinfo.m_sensorproprety.PARAM_wave_modsig_id)
            .arg(_eventinfo.m_sensorproprety.PARAM_wave_field_media_id);
        const bool in_exact_range = std::isfinite(distance) &&
                                    distance >= 0.0 &&
                                    distance <= wave_radius;
        QMutexLocker locker(&m_exact_detection_connections_mutex);
        const bool was_exactly_active = m_exact_detection_connections.contains(exact_key);

        if(bValid == E_EVENT_MODE_REMOVE)
        {
            // A coarse REMOVE for a target that never crossed the real radius
            // must not create a tombstone that suppresses its later UPDATE.
            if(!was_exactly_active)
            {
                return;
            }
            m_exact_detection_connections.remove(exact_key);
        }
        else if(!in_exact_range)
        {
            if(!was_exactly_active)
            {
                return;
            }
            m_exact_detection_connections.remove(exact_key);
            bValid = E_EVENT_MODE_REMOVE;
            exact_radius_remove = true;
            append_lavic_ooda_chain_log(QStringLiteral("detection_exact_radius_remove"),
                                        QStringLiteral("sensor=%1 entity=%2 modsig=%3 distance=%4 radius=%5")
                                            .arg(_eventinfo.m_sensorid)
                                            .arg(_eventinfo.m_entityid)
                                            .arg(_eventinfo.m_sensorproprety.PARAM_wave_modsig_id)
                                            .arg(distance, 0, 'f', 3)
                                            .arg(wave_radius, 0, 'f', 3));
        }
        else if(!was_exactly_active)
        {
            // H3 may have emitted ADD outside the real radius, followed only
            // by UPDATEs. Promote the first in-range UPDATE to an exact ADD so
            // connection caches and remove tombstones get a complete lifecycle.
            m_exact_detection_connections.insert(exact_key);
            bValid = E_EVENT_MODE_ADD;
            append_lavic_ooda_chain_log(QStringLiteral("detection_exact_radius_add"),
                                        QStringLiteral("sensor=%1 entity=%2 modsig=%3 distance=%4 radius=%5")
                                            .arg(_eventinfo.m_sensorid)
                                            .arg(_eventinfo.m_entityid)
                                            .arg(_eventinfo.m_sensorproprety.PARAM_wave_modsig_id)
                                            .arg(distance, 0, 'f', 3)
                                            .arg(wave_radius, 0, 'f', 3));
        }
    }
    // The exact-radius guard can run for every coarse H3 UPDATE near a field
    // edge.  Keep its diagnostic behind the OODA file-log gate above instead
    // of turning it into high-frequency production stdout.
    if (bValid == E_EVENT_MODE_REMOVE && !exact_radius_remove)
    {
        std::cout << "[GAEA-841][outdomain_remove] instagent_sensing_graph_input"
                  << " event_type=" << static_cast<int>(bValid)
                  << " usage=" << static_cast<int>(_eventinfo.m_sensorproprety.PARAM_wave_usage)
                  << " sensor=" << _eventinfo.m_sensorid
                  << " entity=" << _eventinfo.m_entityid
                  << " modsig=" << _eventinfo.m_sensorproprety.PARAM_wave_modsig_id
                  << " field=" << _eventinfo.m_sensorproprety.PARAM_wave_field_media_id
                  << " distance=" << _eventinfo.m_distance
                  << " sensor_sim=" << (double)(_eventinfo.m_sensorposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
                  << " entity_sim=" << (double)(_eventinfo.m_entityposinfo.PARAM_sim_timestamp) / LON_LAT_ACCURACY
                  << " wall_ms=" << timestamp
                  << std::endl;
    }
#ifdef USING_TRANS_BY_ECAL
    const bool is_echosense = _eventinfo.m_sensorproprety.PARAM_wave_usage == ifldmd::WAVE_PTY_USAGE_ECHOSENSE;
    const bool in_array_send = !is_echosense;
    if(is_echosense)
    {
        append_lavic_ooda_chain_log(QStringLiteral("sensing_conn_echosense_immediate_publish"),
                                    QStringLiteral("event_type=%1 aid=%2 bid=%3 modsig=%4 smd=%5 timestamp=%6")
                                        .arg(static_cast<int>(bValid))
                                        .arg(_eventinfo.m_sensorid)
                                        .arg(_eventinfo.m_entityid)
                                        .arg(_eventinfo.m_sensorproprety.PARAM_wave_modsig_id)
                                        .arg(_eventinfo.m_sensorproprety.PARAM_wave_field_media_id)
                                        .arg(timestamp));
    }
    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateSensingGraph(bValid,
                                                                      _eventinfo.m_sensorid,
                                                                      _eventinfo.m_entityid,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_modsig_id,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_field_media_id,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_freq_mean_sgnfcnt,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_freq_std_dvtn_sgnfcnt,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_freq_distbtn,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_frequency_scale,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_usage,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_power_in_watts,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_propagation_model,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_direction_pitch,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_direction_azimuth,
                                                                      _eventinfo.m_sensorproprety.PARAM_elecmag_wave_properties,
                                                                      _eventinfo.m_sensorproprety.PARAM_sound_wave_properties,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_gaingraph,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_snd_rcv,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_longitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_latitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_amsl)/1000.0f,
                                                                      _eventinfo.m_sensorposinfo.PARAM_ref,
                                                                      _eventinfo.m_sensorposinfo.PARAM_timestamp,
                                                                      _eventinfo.m_sensorposinfo.PARAM_roll,
                                                                      _eventinfo.m_sensorposinfo.PARAM_pitch,
                                                                      _eventinfo.m_sensorposinfo.PARAM_yaw,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_speed)/1000.0f,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_sim_timestamp)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_longitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_latitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_amsl)/1000.0f,
                                                                      _eventinfo.m_entityposinfo.PARAM_ref,
                                                                      _eventinfo.m_entityposinfo.PARAM_timestamp,
                                                                      _eventinfo.m_entityposinfo.PARAM_roll,
                                                                      _eventinfo.m_entityposinfo.PARAM_pitch,
                                                                      _eventinfo.m_entityposinfo.PARAM_yaw,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_speed)/1000.0f,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_sim_timestamp)/LON_LAT_ACCURACY,
                                                                      _eventinfo.m_distance,
                                                                      timestamp,
                                                                      in_array_send);
#else    
    gaeacomm::GaeaComm::getInstance().conn_graph().updateSensingGraph(bValid,
                                                                      _eventinfo.m_sensorid,
                                                                      _eventinfo.m_entityid,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_modsig_id,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_field_media_id,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_freq_mean_sgnfcnt,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_freq_std_dvtn_sgnfcnt,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_freq_distbtn,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_frequency_scale,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_usage,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_power_in_watts,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_propagation_model,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_direction_pitch,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_direction_azimuth,
                                                                      _eventinfo.m_sensorproprety.PARAM_elecmag_wave_properties,
                                                                      _eventinfo.m_sensorproprety.PARAM_sound_wave_properties,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_gaingraph,
                                                                      _eventinfo.m_sensorproprety.PARAM_wave_snd_rcv,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_longitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_latitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_amsl)/1000.0f,
                                                                      _eventinfo.m_sensorposinfo.PARAM_ref,
                                                                      (double)(_eventinfo.m_sensorposinfo.PARAM_sim_timestamp)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_longitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_latitude)/LON_LAT_ACCURACY,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_amsl)/1000.0f,
                                                                      _eventinfo.m_entityposinfo.PARAM_ref,
                                                                      (double)(_eventinfo.m_entityposinfo.PARAM_sim_timestamp)/LON_LAT_ACCURACY,
                                                                      _eventinfo.m_distance,
                                                                      timestamp);
#endif
}


int Instagent::_create_new_fieldmedia_id()
{
    auto keys = this->fieldmedias_list();
    // 如果列表为空，直接返回0，从0开始
    if (keys.isEmpty()) {
        return 0;
    }
    // 之后顺次递加
    auto max = std::numeric_limits<int>::min();
    for (auto key : keys) {
        if (key > max) {
            max = key;
        }
    }
    return ++max;
}




InstagentRecovery Instagent::recovery_properties() const
{
    return recovery_properties_;
}

void Instagent::set_recovery_properties(InstagentRecovery newRecovery_properties)
{
    recovery_properties_ = newRecovery_properties;
}





//Instagent *Instagent::detach(const AgentIdType& child_agent_id, const QJsonObject &jo, QObject *parent)
//{
//    auto ipool = iagnt::InstagentPool::instance();
//    iagnt::Instagent* instg = nullptr;
//    if (ipool->has_instagent_id(child_agent_id)) {
//        instg = ipool->instagnt_or_null(child_agent_id);
//    } else {
//        instg = ipool->create_instagent(child_agent_id);
//    }
//    instg->set_mounting_parent(nullptr);
//    this->set_mounting_childs(instg->instagent_id(), nullptr);
//    instg->from_json(jo);
//    instg->initialize();
//    QStringList errors;
//    instg->prepare(errors);
//    return instg;
//}

void Instagent::detach(const AgentIdType &parent_agent_id,
                       const AgentIdType& child_agent_id,
                       const QString& dynKeyword,
                       const QString& wpkKeyword, 
                       bool bappendtargettowaypoint)
{
    auto ipool = iagnt::InstagentPool::instance();
    auto parent_instg = ipool->instagnt_or_null(parent_agent_id);
    auto child_instg = ipool->instagnt_or_null(child_agent_id);
    if (child_instg /*&& parent_instg*/)
    {
        auto _parent = child_instg->mounting_parent();

        iagnt::Instagent *_detach_parent = child_instg;

        if(_parent == parent_instg)
        {
            if(parent_instg)
            {
                _detach_parent = parent_instg;
            }
        }
        else
        {
            if(_parent)
            {
                _detach_parent = _parent;
            }
        }

        double detach_lon = 0.0;
        double detach_lat = 0.0;
        double detach_hgt = 0.0;
        int detach_ref = 0;
        double detach_roll = 0.0;
        double detach_pitch = 0.0;
        double detach_azimuth = 0.0;
        double detach_speed = 0.0;
        QString detach_pose_source;
        if(!child_instg->resolve_detach_pose(_detach_parent,
                                             detach_lon, detach_lat, detach_hgt, detach_ref,
                                             detach_roll, detach_pitch, detach_azimuth,
                                             detach_speed, detach_pose_source))
        {
            qCritical().noquote()
                << QStringLiteral("detach rejected: no valid launch pose child=%1 parent=%2")
                       .arg(static_cast<qulonglong>(child_agent_id))
                       .arg(static_cast<qulonglong>(parent_agent_id));
            return;
        }
        if(detach_pose_source != QStringLiteral("runtime"))
        {
            qWarning().noquote()
                << QStringLiteral("detach pose fallback child=%1 parent=%2 source=%3 lon=%4 lat=%5 hgt=%6")
                       .arg(static_cast<qulonglong>(child_agent_id))
                       .arg(static_cast<qulonglong>(parent_agent_id))
                       .arg(detach_pose_source)
                       .arg(detach_lon, 0, 'f', 8)
                       .arg(detach_lat, 0, 'f', 8)
                       .arg(detach_hgt, 0, 'f', 3);
        }

        InstagentWaypointPack * wpk = nullptr;
        if(!wpkKeyword.isEmpty())
        {
            wpk = child_instg->wpk_by_keyword_or_null(wpkKeyword);
        }
        child_instg->shift_dynamics(dynKeyword);
        auto curdyn = child_instg->current_dynamics_or_null();
        if (nullptr == curdyn)
        {
            return;
        }

        double target_longitude = 0.0;
        double target_latitude = 0.0;

        //////////////////////////////////////////////////////////
        // 默认路径完毕之后，追加 运行样式中的路径
        QJsonArray wpsja;
        if(child_instg->m_waypointsIndexActive >= 0 && child_instg->m_waypointsIndexActive < child_instg->m_waypoints.size())
        {
            const QJsonObject &waypointsitem = std::get<1>(child_instg->m_waypoints.at(child_instg->m_waypointsIndexActive));
            wpsja = waypointsitem.value("wps").toArray();

        }

        double lon_ = 0.0;
        double lat_ = 0.0;
        double hgt_ = 0.0;
        int ref_ = 0;
        double sim_timestamp_ = 0.0;

        bool bHasTarget = false;
        if(child_instg->varpool()->has_var("targetlocation") &&
            child_instg->varpool()->get_var_data_location("targetlocation",lon_, lat_, hgt_, ref_,sim_timestamp_) &&
            (fabs(lon_ - 0.0) > 1E-12 &&
             fabs(lat_ - 0.0) > 1E-12))
        {
            //当detach 的发生情况为 发射，但并不是去执行运行样式中指定的路径的时候，而是去引导到一个不断变化的目标的时候，根据引导的变化目标的位置，去形成当前点和目标位置之间的方向，
            //结合默认路径中首尾点
            target_longitude = lon_;
            target_latitude = lat_;
            bHasTarget = true;
        }


        //////////////////////////////////////////////////////////

        //20240619 lj
        // move to the current agent site
        if(wpk)
        {
            auto& wpkref = *wpk;
            // A configured course has its own heading.  A mounting offset must
            // only translate that course; rotating it is valid only when the
            // caller supplied an actual runtime target.
            iagnt::InstagentWaypointPack::move_onsite(detach_lon, detach_lat, detach_azimuth,
                                                      target_longitude, target_latitude, wpkref,
                                                      bHasTarget);
        }

        if(nullptr == wpk)
        {
            wpk = new InstagentWaypointPack(child_instg,nullptr);
            QList<InstagentWaypointEx *> newWps;
            auto wp = new InstagentWaypointEx(nullptr);
            wp->lon_ = detach_lon;
            wp->lat_ = detach_lat;
            wp->hgt_ = detach_hgt;
            wp->ref_ = detach_ref;
            wp->virt_t_ = 0;

            wp->speed_ = detach_speed;
            wp->roll_ = detach_roll;
            wp->pitch_ = detach_pitch;
            wp->yaw_ = detach_azimuth;
            wp->yawex_ = detach_azimuth;

            newWps.push_back(wp);
            wpk->appendWps(newWps);

            //////////////////////////////////////////////////////////
            // 默认路径完毕之后，追加 运行样式中的路径
            if(!bHasTarget)
            {
                wpk->appendWps(wpsja);
            }

            //增加目标点到路径中
            if(bappendtargettowaypoint)
            {
                if((fabs(lon_ - 0.0) > 1E-12 &&
                     fabs(lat_ - 0.0) > 1E-12))
                {
                    QList<InstagentWaypointEx *> newWps2;
                    auto wp2 = new InstagentWaypointEx(nullptr);
                    wp2->lon_ = lon_;
                    wp2->lat_ = lat_;
                    wp2->hgt_ = hgt_;
                    wp2->ref_ = ref_;

                    QList<InstagentWaypointEx*>  wpslist = wpk->wps();
                    wp2->virt_t_ = wpslist.last()->virt_t_+10;
                    wp2->speed_ = wpslist.last()->speed_;
                    wp2->roll_ = wpslist.last()->roll_;
                    wp2->pitch_ = wpslist.last()->pitch_;
                    wp2->yaw_ = wpslist.last()->yaw_;
                    wp2->yawex_ = wpslist.last()->yawex_;

                    newWps2.push_back(wp2);
                    wpk->appendWps(newWps2);
                }
            }
            //////////////////////////////////////////////////////////
            wpk->setWpsFrame(POSITION_FRAME_ABS_LLA);
            wpk->setWpsKeyword("tmpwps");
            QJsonObject wpkjo;
            wpk->to_json(wpkjo);
            std::cout<<"using wpks "<<aos::AosKernelCommon::json_object_to_string(wpkjo).toStdString();
            curdyn->update_runtime_major_waypoints(wpkjo);

            wpk->deleteLater();
        }
        else
        {
            //////////////////////////////////////////////////////////
            // 默认路径完毕之后，追加 运行样式中的路径
            //if(!bHasTarget)
            //{
            //    wpk->appendWps(wpsja);
            //}

            //增加目标点到路径中
            if(bappendtargettowaypoint)
            {
                if((fabs(lon_ - 0.0) > 1E-12 &&
                     fabs(lat_ - 0.0) > 1E-12))
                {
                    QList<InstagentWaypointEx *> newWps;
                    auto wp = new InstagentWaypointEx(nullptr);
                    wp->lon_ = lon_;
                    wp->lat_ = lat_;
                    wp->hgt_ = hgt_;
                    wp->ref_ = ref_;

                    QList<InstagentWaypointEx*>  wpslist = wpk->wps();
                    wp->virt_t_ = wpslist.last()->virt_t_+10;

                    wp->speed_ = wpslist.last()->speed_;
                    wp->roll_ = wpslist.last()->roll_;
                    wp->pitch_ = wpslist.last()->pitch_;
                    wp->yaw_ = wpslist.last()->yaw_;
                    wp->yawex_ = wpslist.last()->yawex_;

                    newWps.push_back(wp);
                    wpk->appendWps(newWps);
                }
            }
            //////////////////////////////////////////////////////////

            QJsonObject wpkjo;
            wpk->to_json(wpkjo);
            std::cout<<"using wpks "<<aos::AosKernelCommon::json_object_to_string(wpkjo).toStdString();
            curdyn->update_runtime_major_waypoints(wpkjo);
        }
        QStringList errors;
        curdyn->prepare(errors);
        child_instg->set_mounting_parent(nullptr);
        child_instg->setAsmParentPath(QString::number(child_instg->agentId()));

        if(parent_instg)
        {
            parent_instg->trigger_detach_callback(child_agent_id, parent_instg->instagent_id(), true);
        }
        return;
    }
}

void Instagent::detach_to_location(const AgentIdType &parent_agent_id, const AgentIdType &child_agent_id, const QString &dynKeyword, const QString &wpkKeyword, const tagSpaceLocation *plocation)
{
    if(plocation)
    {
        auto ipool = iagnt::InstagentPool::instance();
        auto parent_instg = ipool->instagnt_or_null(parent_agent_id);
        auto child_instg = ipool->instagnt_or_null(child_agent_id);
        if (child_instg/* && parent_instg*/)
        {
            auto _parent = child_instg->mounting_parent();
            iagnt::Instagent *_detach_parent = child_instg;

            if(_parent == parent_instg)
            {
                if(parent_instg)
                {
                    _detach_parent = parent_instg;
                }
            }
            else
            {
                if(_parent)
                {
                    _detach_parent = _parent;
                }
            }

            double detach_lon = 0.0;
            double detach_lat = 0.0;
            double detach_hgt = 0.0;
            int detach_ref = 0;
            double detach_roll = 0.0;
            double detach_pitch = 0.0;
            double detach_azimuth = 0.0;
            double detach_speed = 0.0;
            QString detach_pose_source;
            if(!child_instg->resolve_detach_pose(_detach_parent,
                                                 detach_lon, detach_lat, detach_hgt, detach_ref,
                                                 detach_roll, detach_pitch, detach_azimuth,
                                                 detach_speed, detach_pose_source))
            {
                qCritical().noquote()
                    << QStringLiteral("detach_to_location rejected: no valid launch pose child=%1 parent=%2")
                           .arg(static_cast<qulonglong>(child_agent_id))
                           .arg(static_cast<qulonglong>(parent_agent_id));
                return;
            }
            if(detach_pose_source != QStringLiteral("runtime"))
            {
                qWarning().noquote()
                    << QStringLiteral("detach_to_location pose fallback child=%1 parent=%2 source=%3 lon=%4 lat=%5 hgt=%6")
                           .arg(static_cast<qulonglong>(child_agent_id))
                           .arg(static_cast<qulonglong>(parent_agent_id))
                           .arg(detach_pose_source)
                           .arg(detach_lon, 0, 'f', 8)
                           .arg(detach_lat, 0, 'f', 8)
                           .arg(detach_hgt, 0, 'f', 3);
            }
            InstagentWaypointPack * wpk = nullptr;
            if(!wpkKeyword.isEmpty())
            {
                wpk = child_instg->wpk_by_keyword_or_null(wpkKeyword);
            }
            child_instg->shift_dynamics(dynKeyword);
            auto curdyn = child_instg->current_dynamics_or_null();
            if (nullptr == curdyn)
            {
                return;
            }

            double target_longitude = 0.0;
            double target_latitude = 0.0;

            //////////////////////////////////////////////////////////

            //当detach 的发生情况为 发射，但并不是去执行运行样式中指定的路径的时候，而是去引导到一个不断变化的目标的时候，根据引导的变化目标的位置，去形成当前点和目标位置之间的方向，
            //结合默认路径中首尾点
            target_longitude = plocation->data[0];
            target_latitude = plocation->data[1];
            double hgt_ = plocation->data[2];
            int ref_ = plocation->data[3];
            //////////////////////////////////////////////////////////

            //20240619 lj
            // move to the current agent site
            if(wpk)
            {
                auto& wpkref = *wpk;
                iagnt::InstagentWaypointPack::move_onsite(detach_lon, detach_lat, detach_azimuth,
                                                          target_longitude, target_latitude, wpkref,
                                                          true);
            }

            //////////////////////////////////////////////////////////
            // 默认路径完毕之后，追加 运行样式中的路径

            if(nullptr == wpk)
            {
                wpk = new InstagentWaypointPack(child_instg,nullptr);
                QList<InstagentWaypointEx *> newWps;
                auto wp = new InstagentWaypointEx(nullptr);
                wp->lon_ = detach_lon;
                wp->lat_ = detach_lat;
                wp->hgt_ = detach_hgt;
                wp->ref_ = detach_ref;
                wp->virt_t_ = 0;

                wp->speed_ = detach_speed;
                wp->roll_ = detach_roll;
                wp->pitch_ = detach_pitch;
                wp->yaw_ = detach_azimuth;
                wp->yawex_ = detach_azimuth;

                newWps.push_back(wp);
                if((fabs(target_longitude - 0.0) > 1E-12 &&
                     fabs(target_latitude - 0.0) > 1E-12))
                {
                    auto wp2 = new InstagentWaypointEx(nullptr);
                    wp2->lon_ = target_longitude;
                    wp2->lat_ = target_latitude;
                    wp2->hgt_ = hgt_;
                    wp2->ref_ = ref_;
                    wp2->virt_t_ = 10;

                    wp2->virt_t_ = newWps.last()->virt_t_+10;

                    wp2->speed_ = newWps.last()->speed_;
                    wp2->roll_ = newWps.last()->roll_;
                    wp2->pitch_ = newWps.last()->pitch_;
                    wp2->yaw_ = newWps.last()->yaw_;
                    wp2->yawex_ = newWps.last()->yawex_;

                    newWps.push_back(wp2);
                }

                wpk->appendWps(newWps);

                wpk->setWpsFrame(POSITION_FRAME_ABS_LLA);
                wpk->setWpsKeyword("tmpwps");
                QJsonObject wpkjo;
                wpk->to_json(wpkjo);
                qDebug()<<" tmp wps"<<wpkjo;
                curdyn->update_runtime_major_waypoints(wpkjo);

                wpk->deleteLater();
            }
            else
            {
                if((fabs(target_longitude - 0.0) > 1E-12 &&
                     fabs(target_latitude - 0.0) > 1E-12))
                {
                    QList<InstagentWaypointEx *> newWps;
                    auto wp = new InstagentWaypointEx(nullptr);
                    wp->lon_ = target_longitude;
                    wp->lat_ = target_latitude;
                    wp->hgt_ = hgt_;
                    wp->ref_ = ref_;
                    QList<InstagentWaypointEx*>  wpslist = wpk->wps();
                    wp->virt_t_ = wpslist.last()->virt_t_+10;

                    wp->speed_ = wpslist.last()->speed_;
                    wp->roll_ = wpslist.last()->roll_;
                    wp->pitch_ = wpslist.last()->pitch_;
                    wp->yaw_ = wpslist.last()->yaw_;
                    wp->yawex_ = wpslist.last()->yawex_;

                    newWps.push_back(wp);
                    wpk->appendWps(newWps);
                    std::cout<<" lon "<<target_longitude<<" lat "<<target_latitude<<"\n";
                }

                //////////////////////////////////////////////////////////

                QJsonObject wpkjo;
                wpk->to_json(wpkjo);
                curdyn->update_runtime_major_waypoints(wpkjo);
            }

            QStringList errors;
            curdyn->prepare(errors);
            child_instg->set_mounting_parent(nullptr);
            child_instg->setAsmParentPath(QString::number(child_instg->agentId()));
            if(parent_instg)
            {
                parent_instg->trigger_detach_callback(child_agent_id, parent_instg->instagent_id(), true);
            }
            return;
        }
    }
}

void Instagent::detach_to_dyn_shift_mode_params(const AgentIdType &child_agent_id, const QString &dynKeyword, const int& mode, const std::vector<double> &shiftparams, const bool& immediately, const bool &bShift_dyn)
{

    auto ipool = iagnt::InstagentPool::instance();
    auto child_instg = ipool->instagnt_or_null(child_agent_id);
    if (child_instg/* && parent_instg*/)
    {
        auto parent_instg = child_instg->mounting_parent();
        DynamicsBase * target_dyn = nullptr;
        if(bShift_dyn)
        {
            child_instg->shift_dynamics(dynKeyword);
            target_dyn = child_instg->current_dynamics_or_null();
        }
        else
        {
            target_dyn = child_instg->dynamics_or_null(dynKeyword);
        }
        if (nullptr == target_dyn)
        {
            return;
        }

        QJsonObject params;
        QJsonArray paramsarr;
        for(auto it:shiftparams)
        {
            paramsarr.push_back(it);
        }
        params.insert("params",paramsarr);
        params.insert("immediately",immediately);
        target_dyn->prepare_and_shift_mode(mode, params);

        child_instg->set_mounting_parent(nullptr);
        child_instg->setAsmParentPath(QString::number(child_instg->agentId()));


        if(parent_instg)
        {
            parent_instg->trigger_detach_callback(child_agent_id, parent_instg->instagent_id(), true);
        }
    }
}

void Instagent::trigger_detach_callback(const iagnt::AgentIdType& child_agent_id, const AgentIdType &parent_agent_id, bool bdetach)
{
    if(m_agent_detach_func_callback)
    {
        m_agent_detach_func_callback(child_agent_id, parent_agent_id, bdetach);
    }
}

void Instagent::attach(const AgentIdType &parent_agent_id, const AgentIdType &child_agent_id)
{
    auto ipool = iagnt::InstagentPool::instance();
    if (ipool->has_instagent_id(child_agent_id))
    {
        // 检查父级关系不存在递归关系
        QSet<QString> pointerstrs;
        bool iscyclic = false;
        std::function<void(Instagent* instg)> check_cyclic_parenting = [&pointerstrs, &iscyclic, &check_cyclic_parenting](Instagent* instg){
            if (instg == nullptr) {
                return;
            }
            const auto pointerstr = aos::AosKernelCommon::pointer_to_string(instg);
            if (pointerstrs.contains(pointerstr)) {
                iscyclic = true;
                return;
            }
            pointerstrs.insert(pointerstr);
            check_cyclic_parenting(instg->mounting_parent());
        };

        auto child_instg = ipool->instagnt_or_null(child_agent_id);
        auto parent_instg = ipool->instagnt_or_null(parent_agent_id);
        if (child_instg && parent_instg)
        {
            // 设置父级关系
            child_instg->set_mounting_parent(parent_instg);
            child_instg->setAsmParentPath(QString("%1/%2")
                                              .arg(parent_instg->asmParentPath())
                                              .arg(QString::number(child_instg->agentId())));

            child_instg->trigger_detach_callback(child_agent_id, parent_agent_id, false);
            // 检查是否有递归关系
            check_cyclic_parenting(child_instg);
            if (iscyclic)
            {
                // 如果有递归关系则不可以设定父级关系
                AgentIdType parent_agent_id_tmp = 0;
                if(child_instg->mounting_parent())
                {
                    parent_agent_id_tmp = child_instg->mounting_parent()->instagent_id();
                }
                child_instg->set_mounting_parent(nullptr);
                child_instg->trigger_detach_callback(child_agent_id, parent_agent_id_tmp, true);
                // TODO:
                // 给出错误提示
            }
        }
    }
}

void Instagent::move_mounting_offsets()
{
    // update
    // TODO:
    // mounting_offset_x_
    // mounting_offset_y_
    // mounting_offset_z_
}








void Instagent::___load_axns___(const QJsonObject &jo)
{
    {
        QWriteLocker locker(m_axns_mutex);
        DELETELATER_CONTAINER_UNORDER_MAP(this->axns_);

        this->axn_ids_ordered_.clear();
    }

    InstagentKeys c;
    InstagentAxnsKeys cc;
    auto axnsja = jo[c.key_axns].toArray();
    for (auto ia = 0, na = axnsja.size(); ia < na; ++ia) {
        auto axnjo = axnsja.at(ia).toObject();
        //if(axnjo[cc.key_axnActivated].toBool(false))
        {
            auto axn = new InstagentAxnScript(nullptr);
            axn->from_json(axnjo);
            {
                QWriteLocker locker(m_axns_mutex);
                if(this->axns_.find(axn->script_id()) == this->axns_.end())
                {
                    this->axns_.insert(std::make_pair(axn->script_id(), axn));
                    this->axn_ids_ordered_.append(axn->script_id());
                }
                else
                {
                    delete axn;
                }
            }
        }
    }
}

void Instagent::___load_oodas___(const QJsonObject &jo)
{
    {
        QWriteLocker locker(m_oodas_mutex);
        DELETELATER_CONTAINER_UNORDER_MAP(this->oodas_);
        this->ooda_ids_ordered_.clear();
    }

    InstagentKeys c;
    InstagentOODAKeys cc;
    auto oodasja = jo[c.key_oodas].toArray();
    for (auto iooda = 0, nooda = oodasja.size(); iooda < nooda; ++iooda) {
        auto oodajo = oodasja.at(iooda).toObject();
        oodajo.insert("oodaindex",iooda);
        //if (oodajo[cc.key_oodaActivated].toBool(false))
        {
            auto ooda = new InstagentOODAScript(nullptr);
            ooda->from_json(oodajo);
            //			___oodas_script_init_share_variable__(ooda);
            //			___oodas_script_init_share_function__(ooda);
            {
                QWriteLocker locker(m_oodas_mutex);
                if(this->oodas_.find(ooda->script_id()) == this->oodas_.end())
                {
                    this->oodas_.insert(std::make_pair(ooda->script_id(), ooda));
                    this->ooda_ids_ordered_.append(ooda->script_id());
                }
                else
                {
                    delete ooda;
                }
            }
        }
    }
}

void Instagent::___save_axns___(QJsonObject &jo)
{
    QJsonArray axnsja;
    {
        QReadLocker locker(m_axns_mutex);
        for (auto i : this->axn_ids_ordered_)
        {
            if(this->axns_.find(i) != this->axns_.end())
            {
                auto axn = this->axns_.at(i);
                QJsonObject axnjo;
                axn->to_json(axnjo);
                axnsja.append(axnjo);
            }
        }
    }

    InstagentKeys c;
    jo[c.key_axns] = axnsja;
}

void Instagent::___save_oodas___(QJsonObject &jo)
{
    QJsonArray oodasja;
    {
        QReadLocker locker(m_oodas_mutex);
        for (auto i : this->ooda_ids_ordered_)
        {
            if(this->oodas_.find(i) != this->oodas_.end())
            {
                auto ooda = this->oodas_.at(i);
                QJsonObject oodajo;
                ooda->to_json(oodajo);
                oodasja.append(oodajo);
            }
        }
    }

    InstagentKeys c;
    jo[c.key_oodas] = oodasja;
}

void Instagent::___prepare_axns___(QStringList& errors)
{
    errors.clear();
    QWriteLocker locker(m_axns_mutex);
    for (auto a : this->axn_ids_ordered_)
    {
        if(this->axns_.find(a) != this->axns_.end())
        {
            auto axn = this->axns_.at(a);
            axn->init();
            switch (InstagentScriptBase::get_script_version())
            {
            case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                ___script_init_share_variable__(axn);
                ___script_init_share_function__(axn);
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

            axn->engage(this, errors);
        }
    }
}

void Instagent::___prepare_oodas___(QStringList &errors)
{
    errors.clear();
    QWriteLocker locker(m_oodas_mutex);
    for (auto o : this->ooda_ids_ordered_)
    {
        if(this->oodas_.find(o) != this->oodas_.end())
        {
            auto ooda = this->oodas_.at(o);
            ooda->init();
            switch (InstagentScriptBase::get_script_version())
            {
            case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                ___script_init_share_variable__(ooda);
                ___script_init_share_function__(ooda);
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

            ooda->engage(this, errors);
        }
    }
}

void Instagent::__load_vardefs__(const QJsonObject &jo)
{
    this->vardefs()->from_json(jo);
}

void Instagent::__save_vardefs__(QJsonObject &jo)
{
    this->vardefs()->to_json(jo);
}

void Instagent::__load_varpool__(const QJsonObject &jo)
{
    this->varpool()->from_json(jo);

    auto varnames = this->vardefs()->varkeywords();
    for (auto varname : varnames)
    {
//        if (this->varpool()->has_var(varname))
        {
            auto vardef = this->vardefs()->vardef_or_null(varname);
            if (vardef)
            {
                this->varpool()->reset_var(vardef);
            }
        }
    }
}

void Instagent::__save_varpool__(QJsonObject &jo)
{
    this->varpool_->to_json(jo);
}


void Instagent::__load_default_dynamics__(const QJsonObject& jo)
{
    this->dynamics_keyword_in_category_.clear();
    {
        QWriteLocker locker(&m_dynamics_map_mutex);
        this->dynamics_map_keywwords_ordered_.clear();
        DELETELATER_CONTAINER_UNORDER_MAP(this->dynamics_map_);
    }


    auto build_dynamics = [this](const QString& dynkey, const QJsonObject& jo, QString& last_default_dyn_keyword){
        if (jo.contains(dynkey) && !jo[dynkey].toArray().isEmpty()) {
            auto dynsja = jo[dynkey].toArray();
            QStringList local_dyn_keywords;
            for (auto id = 0, nd = dynsja.size(); id < nd; ++id) {
                auto dynsjo = dynsja.at(id).toObject();
                DynamicsSettings dyns;
                dyns.from_json(dynsjo);

                auto dyn = DynamicsFactory::build_dynamics_or_null(dyns, this, nullptr);
                assert(dyn != nullptr);
                dyn->settings()->from_json(dynsjo);

                std::stringstream tracestr;
                tracestr<<" build_dynamics "<<dynkey.toStdString()<<" "<<dyns.dynPluginName.toStdString()<<" "<< dyns.dynKeyword.toStdString();
                tracestr<<aos::AosKernelCommon::json_object_to_string(dynsjo).toStdString()<<"\n";
                TRACE_LOG_PRINT_EX2(tracestr);

                QJsonObject pluginDefaultSettings;
                // Dr.T 2024 0904 令想定配置中的动力学配置生效
                if (dyns.dynSettings.keys().size() != 0) {
                    // 配置不为空，此时要复写配置到默认配置JSON中
                    if(dyns.dynSettings.contains("pluginDefaultSettings") && dyns.dynSettings.value("pluginDefaultSettings").isString())
                    {
                        QString pluginDefaultSettings_str = dyns.dynSettings.value("pluginDefaultSettings").toString().remove(QRegExp("\\s+"));
                        pluginDefaultSettings = aos::AosKernelCommon::string_to_json_object(pluginDefaultSettings_str);
                        if(pluginDefaultSettings.isEmpty())
                        {
                            std::stringstream str;
                            str<<" pluginDefaultSettings is invalid "<<aos::AosKernelCommon::json_object_to_string(dynsjo).toStdString()<<"\n";
                            TRACE_LOG_PRINT_EX2(str);
                        }
                        else
                        {
                            QJsonObject dynSettingsjo;
                            dynSettingsjo = pluginDefaultSettings;
                            dyn->set_plugin_default_settings(dynSettingsjo);
                        }
                    }
                    else
                    {

//                        std::stringstream str;
//                        str<<" pluginDefaultSettings is null";
//                        TRACE_LOG_PRINT_EX2(str);
                        // Dr.T 2024 0925 如果没有相关配置，直接就构造一个默认的
                        QJsonObject pluginDefaultSettings;
                        pluginDefaultSettings["dynSettings"] = dyns.dynSettings;
                        dyn->set_plugin_default_settings(pluginDefaultSettings);

                    }
                }
                // 此时initialize方可读取到被复写的默认配置
                dyn->initialize(QJsonObject());

                {
                    QWriteLocker locker(&m_dynamics_map_mutex);
                    this->dynamics_map_.insert(std::make_pair(dyns.dynKeyword, dyn));
                }
                local_dyn_keywords.append(dyns.dynKeyword);
                if (dyns.dynAsDefault) {
                    last_default_dyn_keyword = dyns.dynKeyword;
                }
            }
            {
                QWriteLocker locker(&m_dynamics_map_mutex);
                this->dynamics_map_keywwords_ordered_[dynkey] = local_dyn_keywords;
            }
            return true;
        } else {
            return false;
        }
    };


    auto update_by_toggle = [&build_dynamics, &jo, this](bool ability, const QString& dynkey, DynamicsCategory category){
        if (ability) {
            QString last_default_dyn_keyword;
            if (build_dynamics(dynkey, jo, last_default_dyn_keyword)) {
                this->set_current_dynamics_keyword(last_default_dyn_keyword);

                QStringList lst;
                lst<< last_default_dyn_keyword;
                this->dynamics_keyword_in_category_.insert(std::make_pair(category, std::move(lst)));
            }
        }
    };
    iagnt::InstagentKeys c;
    update_by_toggle(locatable(),     c.key_locatableDynamics,      iagnt::DynamicsCategoryLocatable);
    update_by_toggle(missionable(),   c.key_missionableDynamics,    iagnt::DynamicsCategoryMissionable);
    update_by_toggle(navigatable(),   c.key_navigatableDynamics,    iagnt::DynamicsCategoryNavigatable);
    update_by_toggle(freelanceable(), c.key_freelanceableDynamics,  iagnt::DynamicsCategoryFreeLanceable);

    this->set_init_dynamics(jo[c.key_initDynamics].toString());
    this->prestep_waypoint_except_size(jo[c.key_dynamicsPredictedNSteps].toDouble(20));

    bool bcontains = false;
    {
        QReadLocker locker(&m_dynamics_map_mutex);
        bcontains = (this->dynamics_map_.find(this->init_dynamics()) != this->dynamics_map_.end()) ? true:false;
    }
    if (bcontains) {
        this->shift_dynamics(this->init_dynamics());
    } else {
        // if the init dynamics not found, use the default dynamics of DynamicsCategoryMissionable type
        this->shift_dynamics_by_default_category(iagnt::DynamicsCategoryMissionable);
    }
}

void Instagent::__save_default_dynamics__(QJsonObject &jo)
{
    iagnt::InstagentKeys c;
    jo[c.key_initDynamics] = this->init_dynamics();
    jo[c.key_dynamicsPredictedNSteps] = static_cast<double>(this->prestep_waypoints_except_size());
    {
        QReadLocker locker(&m_dynamics_map_mutex);
        for(auto dyntypekey_itor = this->dynamics_map_keywwords_ordered_.begin(); dyntypekey_itor != this->dynamics_map_keywwords_ordered_.end(); dyntypekey_itor++)
        {
            QJsonArray dynsja;
            auto &dyntypekey = dyntypekey_itor->first;
            auto &dynkeys = dyntypekey_itor->second;
            for (auto dynkey : dynkeys)
            {
                if(this->dynamics_map_.find(dynkey) != this->dynamics_map_.end())
                {
                    auto dynamics = this->dynamics_map_.at(dynkey);
                    if (dynamics)
                    {
                        auto dyns = dynamics->settings();
                        QJsonObject dynsjo;
                        dyns->to_json(dynsjo);
                        dynsja.append(dynsjo);
                    }
                }
            }
            // dyntypekeys are like:
            //  c.key_locatableDynamics,
            //  c.key_missionableDynamics,
            //  c.key_navigatableDynamics,
            //  c.key_freelanceableDynamics,
            jo[dyntypekey] = dynsja;
        }
    }

}

void Instagent::__load_behavior_trees__(const QJsonObject &jo)
{
    {
        QWriteLocker lcoker(&m_bts_mutex);
        DELETELATER_CONTAINER_UNORDER_MAP(this->bts_);
        this->bts_.clear();
        this->btkeys_.clear();
    }

    iagnt::InstagentKeys c;
    auto tja = jo[c.key_bts].toArray();
    for (auto it = 0, nt = tja.size(); it < nt; ++it) {
        auto tjo = tja.at(it).toObject();
        auto bt = new BehaviorTree(this, nullptr);
        bt->from_json(tjo);
        this->btkeys_.append(bt->btKey());
        {
            QWriteLocker lcoker(&m_bts_mutex);
            this->bts_.insert(std::make_pair(bt->btKey(), bt));
        }
    }
}

void Instagent::__save_behavior_trees__(QJsonObject &jo)
{
    QJsonArray btja;
    for (auto btkey : this->btkeys_) {
        QReadLocker lcoker(&m_bts_mutex);
        auto bt = element_or_null(this->bts_,btkey);
        if (bt) {
            QJsonObject btjo;
            bt->to_json(btjo);
            btja.append(btjo);
        }
    }
    iagnt::InstagentKeys c;
    jo[c.key_bts] = btja;
}

bool Instagent::locatable()
{
    QReadLocker locker(&m_locatable_mutex);
    return locatable_;
}

void Instagent::set_locatable(bool newLocatable)
{
    QWriteLocker locker(&m_locatable_mutex);
    locatable_ = newLocatable;
}

bool Instagent::freelanceable()
{
    QReadLocker locker(&m_freelanceable_mutex);
    return freelanceable_;
}

void Instagent::set_freelanceable(bool newFreelanceable)
{
    QWriteLocker locker(&m_freelanceable_mutex);
    freelanceable_ = newFreelanceable;
}

double Instagent::azimuth0()
{
    QReadLocker locker(&m_azimuth0_mutex);
    return azimuth0_;
}

void Instagent::set_azimuth0(const double &az)
{
    QWriteLocker locker(&m_azimuth0_mutex);
    azimuth0_ = az;
}

double Instagent::runtime_delta_t()
{
    QReadLocker locker(&m_runtime_delta_t_mutex);
    auto rtdt = fabs(runtime_delta_t_);
    rtdt = std::max(rtdt, this->runtime_delat_t_min_);
    //rtdt = rtdt < this->runtime_delat_t_min_ ? this->runtime_delat_t_min_ : rtdt;
    return rtdt;
}

void Instagent::set_runtime_delta_t(const double & new_runtime_delta_t)
{
    QWriteLocker locker(&m_runtime_delta_t_mutex);
    auto rtdt = fabs(new_runtime_delta_t);
    runtime_delta_t_ = std::max(rtdt, this->runtime_delat_t_min_);
    //runtime_delta_t_ = rtdt < this->runtime_delat_t_min_ ? this->runtime_delat_t_min_ : rtdt;
}

void Instagent::set_one_second_sim_step_second(const uint64_t &new_runtime_delta_t)
{
    m_one_second_sim_step_second = new_runtime_delta_t;
}

const uint64_t& Instagent::one_second_sim_step_second() const
{
    return m_one_second_sim_step_second;
}

void Instagent::set_step_interval(const UINT32 &new_runtime_delta_t)
{
    m_step_interval = new_runtime_delta_t;
}

const UINT32& Instagent::step_interval() const
{
    return m_step_interval;
}

double Instagent::runtime_t()
{
    QReadLocker locker(&m_runtime_t_mutex);
    return runtime_t_;
}

void Instagent::set_runtime_t(const double & new_runtime_t_)
{
    QWriteLocker locker(&m_runtime_t_mutex);
    runtime_t_ = new_runtime_t_;
}

double Instagent::runtime_d()
{
    QReadLocker locker(&m_rundistance_mutex);
    return m_rundistance;
}

void Instagent::set_runtime_d(const double & new_runtime_d_)
{
    QWriteLocker locker(&m_rundistance_mutex);
    m_rundistance = new_runtime_d_;
}

void Instagent::increment_runtime_t()
{
    QWriteLocker locker(&m_runtime_t_mutex);
    this->runtime_t_ = this->runtime_t_ + this->runtime_delta_t();
}

void Instagent::increment_runtime_d(const double &delta_d)
{
    QWriteLocker locker(&m_rundistance_mutex);
    m_rundistance += delta_d;
}

double Instagent::attach_runtime_t()
{
    QReadLocker locker(&m_attach_runtime_t_mutex);
    return attach_runtime_t_;
}

void Instagent::set_attach_runtime_t(const double & new_runtime_t_)
{
    QWriteLocker locker(&m_attach_runtime_t_mutex);
    attach_runtime_t_ = new_runtime_t_;
}

double Instagent::attach_runtime_d()
{
    QReadLocker locker(&m_attach_rundistance_mutex);
    return m_attach_rundistance;
}

void Instagent::set_attach_runtime_d(const double & new_runtime_d_)
{
    QWriteLocker locker(&m_attach_rundistance_mutex);
    m_attach_rundistance = new_runtime_d_;
}

void Instagent::increment_attach_runtime_t()
{
    QWriteLocker locker(&m_attach_runtime_t_mutex);
    this->attach_runtime_t_ = this->attach_runtime_t_ + this->runtime_delta_t();
}

void Instagent::increment_attach_runtime_d(const double &delta_d)
{
    QWriteLocker locker(&m_attach_rundistance_mutex);
    m_attach_rundistance += delta_d;
}


QStringList Instagent::poi_keys_ordered()
{
    QReadLocker locker(&m_pois_mutex);
    return this->poikeys_ordered_;
}

PointOfInterest *Instagent::poi_or_null(const QString &poiKey)
{
    QReadLocker locker(&m_pois_mutex);
    return element_or_null(this->pois_,poiKey);
}

PointOfInterest *Instagent::poi_or_null_by_keyword(const QString &poiKeyword)
{
    QReadLocker locker(&m_pois_mutex);
#if 1
    return element_by_keyword_or_null(this->pois_, [&poiKeyword](const std::unordered_map<QString, PointOfInterest*>::value_type &vt){
        return  vt.second && vt.second->poiKeyword() == poiKeyword;
    });
#else
    auto itor = std::find_if(this->pois_.begin(),
                             this->pois_.end(),[&poiKeyword](const std::unordered_map<QString, PointOfInterest*>::value_type &vt){
                                 return  vt.second->poiKeyword() == poiKeyword;
                             });
    if(itor != this->pois_.end())
    {
        return itor->second;
    }
    return nullptr;
#endif
}

void Instagent::add_poi(PointOfInterest *poi)
{
    if(poi)
    {
        QWriteLocker locker(&m_pois_mutex);
        add_element(this->pois_, this->poikeys_ordered_, poi->poiKey(), poi);
    }
}

void Instagent::remove_poi(const QString &poiKey)
{
    QWriteLocker locker(&m_pois_mutex);
    remove_element(this->pois_, this->poikeys_ordered_,poiKey);
}

void Instagent::remove_all_pois()
{
    QWriteLocker locker(&m_pois_mutex);
    remove_all_element(this->pois_, this->poikeys_ordered_);
}

QStringList Instagent::fence_keys_ordered()
{
    QReadLocker locker(&m_fences_mutex);
    return this->fencekeys_ordered_;
}

ControlFence *Instagent::fence_or_null(const QString &fenceKey)
{
    QReadLocker locker(&m_fences_mutex);
    return element_or_null(this->fences_,fenceKey);;
}

ControlFence *Instagent::fence_or_null_by_keyword(const QString &fenceKeyword)
{
    QReadLocker locker(&m_fences_mutex);
#if 1
    return element_by_keyword_or_null(this->fences_, [&fenceKeyword](const std::unordered_map<QString, ControlFence*>::value_type &vt){
        return  vt.second && vt.second->fenceKeyword() == fenceKeyword;
    });
#else
    auto itor = std::find_if(this->fences_.begin(),
                             this->fences_.end(),[&fenceKeyword](const std::unordered_map<QString, ControlFence*>::value_type &vt){
                                 return  vt.second->fenceKeyword() == fenceKeyword;
                             });
    if(itor != this->fences_.end())
    {
        return itor->second;
    }
    return nullptr;
#endif
}

void Instagent::add_fence(ControlFence *fence)
{
    if(fence)
    {
        QWriteLocker locker(&m_fences_mutex);
        add_element(this->fences_, this->fencekeys_ordered_, fence->fenceKey(), fence);
    }
}

void Instagent::remove_fence(const QString &fenceKey)
{
    QWriteLocker locker(&m_fences_mutex);
    remove_element(this->fences_, this->fencekeys_ordered_,fenceKey);
}

void Instagent::remove_all_fences()
{
    QWriteLocker locker(&m_fences_mutex);
    remove_all_element(this->fences_, this->fencekeys_ordered_);
}

QStringList Instagent::tsmark_keys_ordered()
{
    QReadLocker locker(&m_tsmarks_mutex);
    return this->tsmarkkeys_ordered_;
}

TimeSpaceMark *Instagent::tsmark_or_null(const QString &tsmKey)
{
    QReadLocker locker(&m_tsmarks_mutex);
    return element_or_null(this->tsmarks_, tsmKey);
}

void Instagent::add_tsmark(TimeSpaceMark *tsm)
{
    if(tsm)
    {
        QWriteLocker locker(&m_tsmarks_mutex);
        add_element(this->tsmarks_, this->tsmarkkeys_ordered_, tsm->tsmarkKey(), tsm);
    }
}

void Instagent::remove_tsmark(const QString &tsmKey)
{
    QWriteLocker locker(&m_tsmarks_mutex);
    remove_element(this->tsmarks_, this->tsmarkkeys_ordered_,tsmKey);
}

void Instagent::remove_all_tsmarks()
{
    QWriteLocker locker(&m_tsmarks_mutex);
    remove_all_element(this->tsmarks_, this->tsmarkkeys_ordered_);
}

void Instagent::update_event_record(const EVENT_KEY_TYPE &eventtitle, E_EVENT_MODE eEventType)
{
    QWriteLocker locker(&m_event_record_mutex);
    switch (eEventType)
    {
    case E_EVENT_MODE_ADD:
    case E_EVENT_MODE_UPDATE:
    {
        auto itor = m_event_record.find(eventtitle.sensingmediaid);
        if(itor == m_event_record.end())
        {
            std::list<TYPE_ULID> poicatchlist;
            poicatchlist.push_back(eventtitle.entityid);
            m_event_record.insert(std::make_pair(eventtitle.sensingmediaid, std::move(poicatchlist)));
        }
        else
        {
            std::list<TYPE_ULID>& poicatchlist = itor->second;
            auto poicatchlist_itor = std::find_if(poicatchlist.begin(),
                                                  poicatchlist.end(),[&eventtitle](const std::list<TYPE_ULID>::value_type& vt){
                                                      return eventtitle.entityid == vt;
                                                  });
            if(poicatchlist_itor == poicatchlist.end())
            {
                poicatchlist.push_back(eventtitle.entityid);
            }
        }
    }break;
    case E_EVENT_MODE_REMOVE:
    {
        auto itor = m_event_record.find(eventtitle.sensingmediaid);
        if(itor != m_event_record.end())
        {
            std::list<TYPE_ULID>& poicatchlist = itor->second;
            auto poicatchlist_itor = std::find_if(poicatchlist.begin(),
                                                  poicatchlist.end(),[&eventtitle](const std::list<TYPE_ULID>::value_type& vt){
                                                      return eventtitle.entityid == vt;
                                                  });
            if(poicatchlist_itor != poicatchlist.end())
            {
                poicatchlist.erase(poicatchlist_itor);
            }
            if(poicatchlist.empty())
            {
                m_event_record.erase(itor);
            }
        }
    }break;
    default:
        break;
    }
}

AgentIdType Instagent::get_event_occupy_agent_id(const AgentIdType &poiid)
{
    AgentIdType ientityagentid = 0;
    QReadLocker locker(&m_event_record_mutex);
    auto itor = m_event_record.find(poiid);
    if(itor != m_event_record.end())
    {
        std::list<TYPE_ULID>& poicatchlist = itor->second;
        if(!poicatchlist.empty())
        {
            ientityagentid = poicatchlist.front();
        }
    }
    return ientityagentid;
}

void Instagent::set_event_occupy_agent_id(const AgentIdType &poiid, const AgentIdType &agentid)
{
    QWriteLocker locker(&m_event_record_mutex);
    auto itor = m_event_record.find(poiid);
    if(itor == m_event_record.end())
    {
        std::list<TYPE_ULID> poicatchlist;
        poicatchlist.push_back(agentid);
        m_event_record.insert(std::make_pair(poiid, std::move(poicatchlist)));
    }
    else
    {
        std::list<TYPE_ULID>& poicatchlist = itor->second;
        auto poicatchlist_itor = std::find_if(poicatchlist.begin(),
                                              poicatchlist.end(),[&agentid](const std::list<TYPE_ULID>::value_type& vt){
                                                  return agentid == vt;
                                              });
        if(poicatchlist_itor == poicatchlist.end())
        {
            poicatchlist.push_back(agentid);
        }
    }
}

void Instagent::remove_event_occupy_agent_id(const AgentIdType &poiid, const AgentIdType &agentid)
{
    QWriteLocker locker(&m_event_record_mutex);
    auto itor = m_event_record.find(poiid);
    if(itor != m_event_record.end())
    {
        std::list<TYPE_ULID>& poicatchlist = itor->second;
        auto poicatchlist_itor = std::find_if(poicatchlist.begin(),
                                              poicatchlist.end(),[&agentid](const std::list<TYPE_ULID>::value_type& vt){
                                                  return agentid == vt;
                                              });
        if(poicatchlist_itor != poicatchlist.end())
        {
            poicatchlist.erase(poicatchlist_itor);
        }
        if(poicatchlist.empty())
        {
            m_event_record.erase(itor);
        }
    }
}

void Instagent::slotProcessCommRecvString(const QString &agentIdSnd,
                                          const QString &agentIdRcv,
                                          const QString &topic,
                                          const QString &subtopic, const QString &params)
{
    processCommRecvCore(agentIdSnd, agentIdRcv, topic, subtopic, params);
}

void Instagent::slotProcessCommRecvNumber(const QString &agentIdSnd,
                                          const QString &agentIdRcv,
                                          const QString &topic,
                                          const QString &subtopic,
                                          const double &params)
{
    processCommRecvCore(agentIdSnd, agentIdRcv, topic, subtopic, params);
}

void Instagent::slotProcessCommRecvPosition(const QString &agentIdSnd,
                                            const QString &agentIdRcv,
                                            const QString &topic,
                                            const QString &subtopic,
                                            const double &x,
                                            const double &y,
                                            const double &z,
                                            const double& sim_timestamp)
{
    if ("variables" == topic) {
        // variabels update
        auto vardef = this->vardefs()->vardef_or_null(subtopic);
        if (vardef && this->varpool()->has_var(subtopic)) {
            if (vardef->varType() == iagnt::AGENT_VARDEF_POSITION) {
                this->varpool()->set_var_data_position(subtopic, x, y, z, sim_timestamp);
            }
        } else {
            return;
        }
    }
}

void Instagent::slotProcessCommRecvLocation(const QString &agentIdSnd,
                                            const QString &agentIdRcv,
                                            const QString &topic,
                                            const QString &subtopic,
                                            const double &lon,
                                            const double &lat,
                                            const double &hgt,
                                            const int &ref,
                                            const double &sim_timestamp)
{
    if ("variables" == topic) {
        // variabels update
        auto vardef = this->vardefs()->vardef_or_null(subtopic);
        if (vardef && this->varpool()->has_var(subtopic)) {
            if (vardef->varType() == iagnt::AGENT_VARDEF_LOCATION) {
                this->varpool()->set_var_data_location(subtopic, lon, lat, hgt, ref, sim_timestamp);
            }
        } else {
            return;
        }
    } else if ("dynamics" == topic) {
        if (subtopic == "Navigatable") {

            auto itor = this->dynamics_keyword_in_category_.find(iagnt::DynamicsCategoryNavigatable);
            if(itor == this->dynamics_keyword_in_category_.end()) {
                return;
            }

            QStringList &dynamics_keyword = itor->second;
            if (dynamics_keyword.isEmpty()){
                return;
            }
            //std::cout<<QDateTime::currentMSecsSinceEpoch() <<" comm send recv location "<<std::endl;

            auto dynkeyword = dynamics_keyword.first();
            {
                QReadLocker locker(&m_dynamics_map_mutex);
                auto dyn_itor = this->dynamics_map_.find(dynkeyword);
                if(dyn_itor == this->dynamics_map_.end()) {
                    return;
                }
                auto dynamics = current_dynamics_or_null();
                if (!dynamics) {
                    return;
                }
                if(dynamics == dyn_itor->second && dyn_itor->second && dyn_itor->second->is_navigating())
                {
                    dyn_itor->second->navigate(this->runtime_delta_t(),
                                               lon,
                                               lat,
                                               hgt,
                                               ref,
                                               sim_timestamp);
#if 0
                    if(m_navigate_target_update_callback)
                    {
                        m_navigate_target_update_callback(this->instagent_id(),
                                                          lon,
                                                          lat,
                                                          hgt,
                                                          ref,
                                                          sim_timestamp);
                    }
#endif
                }
            }

        }
    }
}

bool Instagent::slotProcessCommStackRecvFrame(const QString &agentIdSnd,
                                              const QString &agentIdRcv,
                                              const QString &cmmstkUsage,
                                              const QString &engineKeyedName,
                                              const QString &frameHexTxt)
{
//    std::cout<<"************comm stack send recv frame id "<<agentIdSnd.toStdString()<<" "<<agentIdRcv.toStdString()<<" cmmstkUsage "<< cmmstkUsage.toStdString()<<" engineKeyedName "<< engineKeyedName.toStdString()<<" frameHexTxt "<< frameHexTxt.toStdString()<<std::endl;

    EASY_FUNCTION(profiler::colors::BlueGrey)

    QStringList allmapkeywords;
    bool bExtract;

    {
        QReadLocker locker(&m_cmmstk_rcv_mutex);
        bExtract = this->cmmstk_rcv_->receive_commstack_frame(cmmstkUsage,engineKeyedName,frameHexTxt);
        allmapkeywords = this->cmmstk_rcv_->getKeywords(cmmstkUsage,engineKeyedName);
    }
////    if(bExtract)
//    {
//        QString targetidstr;
//        if(this->varpool()->get_var_data_string("targetid",targetidstr) && targetidstr != "0")
//        {
//        }
//
//        auto deal_Navigate=[&]()->bool
//        {
//            EASY_FUNCTION(profiler::colors::Olive)
//            if (allmapkeywords.contains("Navigatable"))
//            {
//                double lon;
//                double lat;
//                double hgt;
//                int ref;
//                double sim_timestamp;
//                if(this->varpool()->get_var_data_location("Navigatable",lon, lat, hgt, ref,sim_timestamp))
//                {
//                    bool ret = navigate(lon, lat, hgt, ref, sim_timestamp);
//#if 1
//                    if(ret && m_navigate_target_update_callback)
//                    {
//                        m_navigate_target_update_callback(this->instagent_id(),
//                                                          lon,
//                                                          lat,
//                                                          hgt,
//                                                          ref,
//                                                          sim_timestamp);
//                    }
//#endif
//                }
//
//            }
//            return true;
//        };
//
//        auto deal_PointTo=[&]()
//        {
//            EASY_FUNCTION(profiler::colors::Rose)
//            if (allmapkeywords.contains("PointTo"))
//            {
//                double tgtlon;
//                double tgtlat;
//                double tgthgt;
//                int tgtref;
//                double tgtsim_timestamp;
//                if(this->varpool()->get_var_data_location("PointTo",tgtlon, tgtlat, tgthgt, tgtref,tgtsim_timestamp) && targetidstr != "0")
//                {
////                    {
////                        std::cout.precision(17);
////                        std::stringstream str;
////                        str<< instagent_id() <<" update  PointTo ++++++++++++++++++++++++++++3"<<" "<< tgtlon<<" "<< tgtlat<<" "<< tgthgt<<" "<< tgtref<<" "<<tgtsim_timestamp<<" \n";
////                        TRACE_LOG_PRINT_EX2(str)
////                    }
//
//                    auto calc_dist=[](const double &lat1, const double &lon1, const double &lat2, const double &lon2) ->double{
//                        double radLat1 = lat1 * M_PI / 180.0;
//                        double radLat2 = lat2 * M_PI / 180.0;
//                        double a = radLat1 - radLat2;
//                        double b = lon1 * M_PI / 180.0 - lon2 * M_PI / 180.0;
//                        double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
//                        s = s * (6371007.180918475L);
//                        s = round(s * 10000) / 10000;
//                        return s;
//                    };
//                    double agtlon = 0.0;
//                    double agtlat = 0.0;
//                    double agthgt = 0.0;
//                    int agtref = 0;
//                    this->position(agtlon, agtlat, agthgt, agtref);
//                    double distance = calc_dist(agtlat,agtlon,tgtlat,tgtlon);
//
//                    auto smdlist = this->sensingmedia_indexes();
//
//                    auto sensingmedia_indexes_itor1 = smdlist.begin();
//                    while(sensingmedia_indexes_itor1 != smdlist.end())
//                    {
//                        const ifldmd::SensingMediaIdType& sensingmedia_modsig_idtmp = sensingmedia_indexes_itor1->first;
////                        const ifldmd::FieldMediaIndexType& field_media_id = std::get<0>(sensingmedia_indexes_itor1->second);
//                        ifldmd::InstSensingMedia * smd = this->sensingmedia_or_null(sensingmedia_modsig_idtmp);
//                        if(smd && smd->workingmode() != ifldmd::FMD_WKMD____SLEEP___)
//                        {
////                            ifldmd::SensingMediaIdType sensingmedia_modsig_id = smd->modulation_sig();
////                            ifldmd::WAVE_PTY_USAGE_TYPE usage_type = smd->usage_type();
////                            if(usage_type == ifldmd::WAVE_PTY_USAGE_INTFERNCE ||
////                                usage_type == ifldmd::WAVE_PTY_USAGE_SUPRESSOR)
//                            {
//
//                                smd->set_workingmode(ifldmd::FMD_WKMD_REFLECTION_);
//                                auto pitch = iagnt::InstagentUtilities::lonlat_pitch(agtlon, agtlat, agthgt, tgtlon, tgtlat, tgthgt);
//                                auto azimuth = iagnt::InstagentUtilities::lonlat_azimuth(agtlon, agtlat, tgtlon, tgtlat);
//                                smd->set_custom_radius(distance+500);
//                                smd->sense(agtlon, agtlat, agthgt, agtref, pitch, azimuth);
//
//                                smd->sense_update_immediately();
//                            }
//                        }
//                        sensingmedia_indexes_itor1++;
//                    }
//#if 1
//                    if(m_navigate_target_update_callback)
//                    {
//                        m_navigate_target_update_callback(this->instagent_id(),
//                                                          tgtlon,
//                                                          tgtlat,
//                                                          tgthgt,
//                                                          tgtref,
//                                                          tgtsim_timestamp);
//                    }
//#endif
//                }
//            }
//        };
//        deal_Navigate();
//        deal_PointTo();
//    }
    return bExtract;
}

bool Instagent::navigate(const double &tgtlon, const double &tgtlat, const double &tgthgt, const int &tgtref, const double &sim_timestamp)
{
    bool ret = false;
    auto itor = this->dynamics_keyword_in_category_.find(iagnt::DynamicsCategoryNavigatable);
    if(itor == this->dynamics_keyword_in_category_.end()) {
        return ret;
    }

    QStringList &dynamics_keyword = itor->second;
    if (dynamics_keyword.isEmpty()){
        return ret;
    }

    auto dynkeyword = dynamics_keyword.first();
    {
        QReadLocker locker(&m_dynamics_map_mutex);
        auto dyn_itor = this->dynamics_map_.find(dynkeyword);
        if(dyn_itor == this->dynamics_map_.end()) {
            return ret;
        }
        auto dynamics = current_dynamics_or_null();
        if (!dynamics) {
            return ret;
        }
        if(dynamics == dyn_itor->second && dyn_itor->second && dyn_itor->second->is_navigating())
        {
//            {
//                std::cout.precision(17);
//                std::stringstream str;
//                str<< instagent_id() <<" update  Navigatable ++++++++++++++++++++++++++++"<<" "<< tgtlon<<" "<< tgtlat<<" "<< tgthgt<<" "<< tgtref<<" "<<sim_timestamp<<" \n";
//                TRACE_LOG_PRINT_EX2(str)
//            }
            dyn_itor->second->navigate(this->runtime_delta_t(),
                                       tgtlon,
                                       tgtlat,
                                       tgthgt,
                                       tgtref,
                                       sim_timestamp);
            ret = true;
        }
    }
    return ret;
}

void Instagent::processCommRecvCore(const QString &agentIdSnd,
                                    const QString &agentIdRcv,
                                    const QString &topic,
                                    const QString &subtopic,
                                    const QJsonValue &params)
{
    //std::cout<<"processCommRecvCore action"<<agentIdRcv.toStdString()<<" topic "<<topic.toStdString()<<" subtopic "<< subtopic.toStdString() <<std::endl;
    if ("waypoints" == topic) {
        QJsonObject wpsjson;
        if (params.isString() && iagnt::InstagentCommon::is_json_object(params.toString())) {
            wpsjson = iagnt::InstagentCommon::string_to_json_object(params.toString());
        } else {
            // bad params format, JSON Object for wpk initialization expected
            return;
        }
        const auto newWpsKeyword = subtopic;
        auto wpk = this->wpk_by_keyword_or_null(newWpsKeyword);
        if (wpk != nullptr) {
            wpk->from_json(wpsjson);
            wpk->setWpsKeyword(newWpsKeyword);
        } else {
            auto wpk = new InstagentWaypointPack(this, nullptr);
            wpk->from_json(wpsjson);
            wpk->setWpsKeyword(newWpsKeyword);
            this->add_wpk(wpk);
        }
    } else if ("actions" == topic) {
        // actions

        do_action(subtopic);
    } else if ("variables") {
        // variabels update
        auto vardef = this->vardefs()->vardef_or_null(subtopic);
        if (vardef && this->varpool()->has_var(subtopic)) {
            if (vardef->varType() == iagnt::AGENT_VARDEF_NUMBER) {
                this->varpool()->set_var_data<double>(subtopic, params.toDouble());
            } else if (vardef->varType() == iagnt::AGENT_VARDEF_INTEGER) {
                this->varpool()->set_var_data<int>(subtopic, params.toInt());
            } else if (vardef->varType() == iagnt::AGENT_VARDEF_STRING
                       ||
                       vardef->varType() == iagnt::AGENT_VARDEF_BYTES) {
                this->varpool()->set_var_data<QString>(subtopic, params.toString());
            }
        } else {
            return;
        }
    }
}

QStringList Instagent::asm_relation_keys_ordered()
{
    QReadLocker locker(&m_asm_relations_mutex);
    return asm_relation_keys_ordered_;
}

InstagentsRelation *Instagent::asm_relation_or_null(const QString &asmKey)
{
    QReadLocker locker(&m_asm_relations_mutex);
    return element_or_null(this->asm_relations_, asmKey);
}

bool Instagent::add_asm_relation(InstagentsRelation *asm_relation)
{
    if (asm_relation)
    {
        auto asmkey = asm_relation->asmKey();
        if (asmkey.trimmed().isEmpty()) {
            return false;
        }
        QWriteLocker locker(&m_asm_relations_mutex);
        return add_element(this->asm_relations_,this->asm_relation_keys_ordered_, asm_relation->asmKey(),asm_relation);
    }
    return false;
}

bool Instagent::remove_asm_relation(const QString &asmKey)
{
    QWriteLocker locker(&m_asm_relations_mutex);
    return remove_element(this->asm_relations_,this->asm_relation_keys_ordered_, asmKey);
}

void Instagent::remove_all_asm_relation()
{
    QWriteLocker locker(&m_asm_relations_mutex);
    remove_all_element(this->asm_relations_,this->asm_relation_keys_ordered_);
}

void Instagent::clear_prestep_waypoints()
{
    {
        QWriteLocker locker(&prestep_waypoints_mtx_);
        prestep_waypoints_.clear();
    }
    this->prestep_waypoint_except_size(20);
    this->update_prestep_waypoint_size(0);
}

void Instagent::prestep_waypoint_except_size(int sz)
{
    prestep_waypoints_except_size_.store(sz);
}

void Instagent::update_prestep_waypoint_size(int sz)
{
    prestep_waypoints_valid_size_.store(sz);
}

void Instagent::update_prestep_waypoint(int index, double lon, double lat, double hgt, int ref)
{
    if (index < prestep_waypoints_valid_size())
    {
        QWriteLocker locker(&prestep_waypoints_mtx_);
        auto realsz = this->prestep_waypoints_.size();
        if (index >= realsz)
        {
            prestep_waypoints_.emplace_back(arma::vec4{lon, lat, hgt, static_cast<double>(ref)});
        }
        else
        {
            // 索引已经存在，直接刷新其中数据
            prestep_waypoints_[index](0) = lon;
            prestep_waypoints_[index](1) = lat;
            prestep_waypoints_[index](2) = hgt;
            prestep_waypoints_[index](3) = static_cast<double>(ref);
        }
    }
}

void Instagent::__load_asm_relations__(const QJsonObject &jo)
{
    InstagentKeys c;
    auto asmja = jo[c.key_subagents].toArray();
    for (auto ia = 0, na = asmja.size(); ia < na; ++ia) {
        auto asmjo = asmja.at(ia).toObject();
        auto asmr = new iagnt::InstagentsRelation(nullptr);
        asmr->from_json(asmjo);
        auto good_add = this->add_asm_relation(asmr);
        if (!good_add) {
            asmr->deleteLater();
        }
    }
}

void Instagent::__save_asm_relations__(QJsonObject &jo)
{
    InstagentKeys c;
    QJsonArray asmja;
    auto asmrkeys = this->asm_relation_keys_ordered();
    for (auto asmkey : asmrkeys) {
        QJsonObject asmjo;
        auto asmr = this->asm_relation_or_null(asmkey);
        if (asmr) {
            asmr->to_json(asmjo);
            asmja.append(asmjo);
        }
    }
    jo[c.key_subagents] = asmja;
}

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
ExprtkScriptFunctionPool *Instagent::exprtkScriptFunctionPool()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
        QReadLocker locker(&m_pExprtkScriptFunctionPool_mutex);
        return m_pExprtkScriptFunctionPool;
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
    return nullptr;
}
#endif

bool Instagent::get_evaluator_double_val(const QString &statename, double &getval)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        //    QReadLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
        if (m_pStateEvaluatorSpaceManager)
        {
            return m_pStateEvaluatorSpaceManager->getEvaluatorSpace(statename, getval);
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
    return false;
}

bool Instagent::get_evaluator_string_val(const QString &statename, std::string &getval)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        //    QReadLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
        if (m_pStateEvaluatorSpaceManager)
        {
            return m_pStateEvaluatorSpaceManager->getEvaluatorSpace(statename, getval);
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
    return false;
}

CommStackReceiver *Instagent::cmmstk_rcv() const
{
    return cmmstk_rcv_;
}

void Instagent::set_lifespan_status(E_LIFESPAN_STATUS newLifespan_status)
{
    QWriteLocker locker(&m_working_status_mutex);
    m_lifespan_status = newLifespan_status;
    if (newLifespan_status == E_LIFESPAN_STATUS_VALID)
    {
        m_destroyed_by_physical_hit = false;
        m_physical_hit_source_agent_id = 0;
    }
}

Instagent::E_LIFESPAN_STATUS Instagent::get_lifespan_status()
{
    QReadLocker locker(&m_working_status_mutex);
    return m_lifespan_status;
}

void Instagent::mark_destroyed_by_physical_hit(AgentIdType sourceAgentId)
{
    QWriteLocker locker(&m_working_status_mutex);
    m_destroyed_by_physical_hit = true;
    m_physical_hit_source_agent_id = sourceAgentId;
}

bool Instagent::was_destroyed_by_physical_hit()
{
    QReadLocker locker(&m_working_status_mutex);
    return m_destroyed_by_physical_hit;
}

AgentIdType Instagent::physical_hit_source_agent_id()
{
    QReadLocker locker(&m_working_status_mutex);
    return m_physical_hit_source_agent_id;
}

bool Instagent::is_curr_speed_zero()
{
    double speed_ = this->speed();
    if (this->mounting_parent() != nullptr)
    {
        speed_ = this->mounting_parent()->speed();
    }

    if (fabs(speed_ - 0.0) < EPSILON_7) {
        return true;
    }
    return false;
}



double Instagent::dynamics_predicted_distance()
{
    QReadLocker locker(&m_dynamics_predicted_distance_mutex);
    return dynamics_predicted_distance_;
}

void Instagent::update_dynamics_predicted_distance(const double dyn_predicted_dist)
{
    QWriteLocker locker(&m_dynamics_predicted_distance_mutex);
    this->dynamics_predicted_distance_ = dyn_predicted_dist;
}

int Instagent::prestep_waypoints_valid_size()
{
    return prestep_waypoints_valid_size_.load();
}

const std::vector<arma::vec4>& Instagent::prestep_waypoints() const
{
    // 返回索引0~dynamics_predicted_nsteps_ - 1之间的对象
    return prestep_waypoints_;
}

int Instagent::prestep_waypoints_except_size()
{
    return prestep_waypoints_except_size_.load();
}

bool Instagent::dynamics_prepared() const
{
    return dynamics_prepared_.load();
}

void Instagent::set_dynamics_prepared(bool bprepared)
{
    dynamics_prepared_.store(bprepared);
}

QString Instagent::init_dynamics()
{
    QReadLocker locker(&m_init_dynamics_mutex);
    return init_dynamics_;
}

void Instagent::set_init_dynamics(const QString &_init_dynamics_)
{
    QWriteLocker locker(&m_init_dynamics_mutex);
    init_dynamics_ = _init_dynamics_;
}

std::unordered_map<ifldmd::SensingMediaIdType, std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE> > Instagent::sensingmedia_indexes()
{
    QReadLocker locker(&m_sensingmedia_acceleration_indexes_mutex);
    return sensingmedia_acceleration_indexes_;
}

QStringList Instagent::wpkkeys_ordered()
{
    QReadLocker locker(&m_wpps_mutex);
    return wppkeys_ordered_;
}

InstagentWaypointPack *Instagent::wpk_or_null(const QString &wpkKey)
{
    QReadLocker locker(&m_wpps_mutex);
    return element_or_null(this->wpps_,wpkKey);
}

InstagentWaypointPack *Instagent::wpk_by_keyword_or_null(const QString &wpkKeyword)
{
    QReadLocker locker(&m_wpps_mutex);
    return element_by_keyword_or_null(this->wpps_, [&wpkKeyword](const std::unordered_map<QString, InstagentWaypointPack*>::value_type &vt){
        return  vt.second && vt.second->wpsKeyword() == wpkKeyword;
    });
}

void Instagent::add_wpk(InstagentWaypointPack *wpk)
{
    if(wpk)
    {
        QWriteLocker locker(&m_wpps_mutex);
        add_element(this->wpps_, this->wppkeys_ordered_, wpk->wpsKey(), wpk);
    }
}

void Instagent::remove_wpk(const QString &wpkKey)
{
    QWriteLocker locker(&m_wpps_mutex);
    remove_element(this->wpps_, this->wppkeys_ordered_,wpkKey);
}

void Instagent::remove_all_wpks()
{
    QWriteLocker locker(&m_wpps_mutex);
    remove_all_element(this->wpps_, this->wppkeys_ordered_);
}

QStringList Instagent::wpkkeys_ordered_pattern()
{
    QReadLocker locker(&m_wpps_pattern_mutex);
    return wppkeys_ordered_pattern;
}

// get one waypoint pack
InstagentWaypointPack* Instagent::wpk_pattern_or_null(const QString& wpkKey)
{
    QReadLocker locker(&m_wpps_pattern_mutex);
    return element_or_null(this->wpps_pattern,wpkKey);
}

InstagentWaypointPack* Instagent::wpk_pattern_by_keyword_or_null(const QString& wpkKeyword)
{
    QReadLocker locker(&m_wpps_pattern_mutex);
    return element_by_keyword_or_null(this->wpps_pattern, [&wpkKeyword](const std::unordered_map<QString, InstagentWaypointPack*>::value_type &vt){
        return  vt.second && vt.second->wpsKeyword() == wpkKeyword;
    });
}


// add a new wpk
void Instagent::add_wpk_pattern(InstagentWaypointPack* wpk)
{
    if(wpk)
    {
        QWriteLocker locker(&m_wpps_pattern_mutex);
        add_element(this->wpps_pattern, this->wppkeys_ordered_pattern, wpk->wpsKey(), wpk);
    }
}

// remove a wpk
void Instagent::remove_wpk_pattern(const QString& wpkKey)
{
    QWriteLocker locker(&m_wpps_pattern_mutex);
    remove_element(this->wpps_pattern, this->wppkeys_ordered_pattern,wpkKey);
}

// remove all wpks
void Instagent::remove_all_wpks_pattern()
{
    QWriteLocker locker(&m_wpps_pattern_mutex);
    remove_all_element(this->wpps_pattern, this->wppkeys_ordered_pattern);
}

void Instagent::set_waypointsIndexActive(uint32_t _waypointsIndexActive)
{
    waypointsIndexActive =  _waypointsIndexActive;
}

uint32_t Instagent::get_waypointsIndexActive()
{
    return waypointsIndexActive;
}


int32_t Instagent::shift_waypointsIndex_to_active(const uint32_t& new_waypointsIndexActive)
{
    if(waypointsIndexActive != new_waypointsIndexActive && new_waypointsIndexActive < wppkeys_ordered_pattern.size() && new_waypointsIndexActive >= 0)
    {
        const auto& wpkKey = this->wppkeys_ordered_pattern.at(new_waypointsIndexActive);
        InstagentWaypointPack * pInstagentWaypointPack = wpk_pattern_or_null(wpkKey);
        if(pInstagentWaypointPack)
        {
            QJsonObject wpkjo;
            pInstagentWaypointPack->to_json(wpkjo);
            update_current_dynamics_runtime_waypoints(wpkjo);
            waypointsIndexActive = new_waypointsIndexActive;

            auto dyn = this->current_dynamics_or_null();
            if (dyn)
            {
                QStringList errors;
                dyn->prepare(errors);
                return 0;
            }
        }
    }
    return -1;
}



void Instagent::set_navigatable(bool new_navigatable)
{
    QWriteLocker locker(&m_navigatable_mutex);
    navigatable_ = new_navigatable;
}

bool Instagent::navigatable()
{
    QReadLocker locker(&m_navigatable_mutex);
    return navigatable_;
}

QString Instagent::current_dynamics_keyname()
{
    QReadLocker locker(&m_current_dynamics_keyword_mutex);
    return current_dynamics_keyword_;
}

void Instagent::set_current_dynamics_keyword(const QString &dynKeyword)
{
    QWriteLocker locker(&m_current_dynamics_keyword_mutex);
    current_dynamics_keyword_ = dynKeyword;
}

QString iagnt::Instagent::dynkeyword_of_category(DynamicsCategory category)
{
    auto itor = this->dynamics_keyword_in_category_.find(category);
    if (itor != this->dynamics_keyword_in_category_.end() &&
        !itor->second.isEmpty())
    {
        return itor->second.first();
    }
    return QString();
}

QList<ScriptEngineIdType> Instagent::ooda_ids_ordered(bool activated_only)
{
    if (activated_only) {
        QList<ScriptEngineIdType> temp;
        for (auto oodaid : this->ooda_ids_ordered_) {
            auto ooda = ooda_or_null(oodaid);
            if (ooda && ooda->oodaActivated()) {
                temp.append(ooda->script_id());
            }
        }
        return temp;
    }
    return ooda_ids_ordered_;
}

InstagentOODAScript *Instagent::ooda_or_null(const ScriptEngineIdType &oodaid)
{
    QReadLocker locker(m_oodas_mutex);
    return element_or_null(this->oodas_, oodaid);
}

void Instagent::do_ooda(const ScriptEngineIdType &oodaid)
{
    auto ooda = this->ooda_or_null(oodaid);
    if (ooda) {
        ooda->reevaluate();
    }
}

AgentWaypointsVersion Instagent::waypoints_version(const QJsonObject &agent_jo)
{
    iagnt::InstagentKeys c;
    if (!agent_jo.contains(c.key_waypoints)
        ||
        !agent_jo[c.key_waypoints].isArray()) {
        return AgentWaypointsVersion_Undefined;
    }

    auto wpsja = agent_jo[c.key_waypoints].toArray();
    auto all_simple_wps_array = true;
    auto all_complex_wps_array = true;
    for (auto iwps = 0, nwps = wpsja.size(); iwps < nwps; ++iwps) {
        auto wpsjv = wpsja.at(iwps);
        if (wpsjv.isArray()) {
            all_simple_wps_array = all_simple_wps_array && true;
            all_complex_wps_array = all_complex_wps_array && false;
        }
        if (wpsjv.isObject()) {
            all_simple_wps_array = all_simple_wps_array && false;
            all_complex_wps_array = all_complex_wps_array && true;
        }
    }
    if (all_simple_wps_array) {
        return AgentWaypointsVersion_Version0;
    }
    if (all_complex_wps_array) {
        return AgentWaypointsVersion_Version1;
    }

    return AgentWaypointsVersion_Undefined;
}

QList<ScriptEngineIdType> Instagent::axn_ids_ordered(bool activated_only)
{
    if (activated_only) {
        QList<ScriptEngineIdType> temp;
        for (auto axnid : this->axn_ids_ordered_) {
            auto axn = axn_or_null(axnid);
            if (axn && axn->axnActivated()) {
                temp.append(axn->script_id());
            }
        }
        return temp;
    }
    return axn_ids_ordered_;
}

InstagentAxnScript *Instagent::axn_or_null(const ScriptEngineIdType &axnid)
{
    EASY_FUNCTION(profiler::colors::DarkBrown)
    QReadLocker locker(m_axns_mutex);
    return element_or_null(this->axns_, axnid);
}

InstagentAxnScript *Instagent::axn_or_null(const QString &axnKeyword)
{
    EASY_FUNCTION(profiler::colors::DarkBrown)
    QReadLocker locker(m_axns_mutex);
#if 1
    return element_by_keyword_or_null(this->axns_, [&axnKeyword](const std::unordered_map<ScriptEngineIdType, InstagentAxnScript*>::value_type &vt){
        return  vt.second && vt.second->axnActivated() && vt.second->axnKeyword() == axnKeyword;
    });
#else
    auto itor = std::find_if(this->axns_.begin(),
                             this->axns_.end(),[&axnKeyword](const std::unordered_map<ScriptEngineIdType, InstagentAxnScript*>::value_type &vt){
                                 return  vt.second && vt.second->axnActivated() && vt.second->axnKeyword() == axnKeyword;
                             });
    if(itor != this->axns_.end())
    {
        return itor->second;
    }
    return nullptr;
#endif
}

void Instagent::do_action(const ScriptEngineIdType &axnid)
{
    if (!runtimecontrol::mayMutate(QString::number(instagent_id()))) return;
    EASY_FUNCTION(profiler::colors::DarkBrown)
    auto axn = this->axn_or_null(axnid);
    if (axn)
    {
        axn->reevaluate();
        if(m_action_exec_trigger_callback)
        {
            m_action_exec_trigger_callback(this->instagent_id(), axn);
        }
    }
}

void Instagent::do_action(const QString &axnKeyword)
{
    if (!runtimecontrol::mayMutate(QString::number(instagent_id()))) return;
    auto axn = this->axn_or_null(axnKeyword);
    if (axn)
    {
        axn->reevaluate();
        if(m_action_exec_trigger_callback)
        {
            m_action_exec_trigger_callback(this->instagent_id(), axn);
        }
    }
}

void Instagent::do_action_ex(const QString &axnKeyword, const QJsonObject &paramsjo)
{
    if (!runtimecontrol::mayMutate(QString::number(instagent_id()))) return;
    auto axn = this->axn_or_null(axnKeyword);
    if (axn)
    {
        qDebug()<< "deal agent action++++++ "<<axnKeyword<<" "<< paramsjo;
        axn->update_variables(paramsjo);
        axn->reevaluate();
        if(m_action_exec_trigger_callback)
        {
            m_action_exec_trigger_callback(this->instagent_id(), axn);
        }
    }
}

InstagentVariablePool *Instagent::varpool() const
{
    return varpool_;
}

void Instagent::___script_init_share_variable__(InstagentScriptBase* pscript)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        auto bind_space_to_script = [&](const QString& spacename)
        {
            QReadLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
            if (m_pStateEvaluatorSpaceManager)
            {
                StateEvaluatorSpace* pStateEvaluatorSpace = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
                if (pStateEvaluatorSpace)
                {
                    EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
                    if (ptr)
                    {
                        if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE == pStateEvaluatorSpace->getEvaluatorType())
                        {
                            NUMERICAL_TYPE* dptr = reinterpret_cast<NUMERICAL_TYPE*>(ptr);
                            if (dptr)
                            {
                                pscript->insert_variable_by_default(spacename, dptr);
                            }
                        }
                        else if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING == pStateEvaluatorSpace->getEvaluatorType())
                        {
                            STRING_TYPE* dptr = reinterpret_cast<STRING_TYPE*>(ptr);
                            if (dptr)
                            {
                                pscript->insert_variable_by_default(spacename, dptr);
                            }
                        }
                    }
                }
            }
        };

        EvaluatorKeys keys;
        bind_space_to_script(keys.key_fbb_alon);
        bind_space_to_script(keys.key_fbb_alat);
        bind_space_to_script(keys.key_fbb_ahgt);
        bind_space_to_script(keys.key_fbb_aref);
        bind_space_to_script(keys.key_fbb_asimtime);
        bind_space_to_script(keys.key_fbb_aid);
        bind_space_to_script(keys.key_fbb_abdist);
        bind_space_to_script(keys.key_fbb_usage);
        bind_space_to_script(keys.key_fbb_modsig);
        bind_space_to_script(keys.key_fbb_field);

        bind_space_to_script(keys.key_fbb_poi_key);
        bind_space_to_script(keys.key_fbb_bid);
        bind_space_to_script(keys.key_fbb_blon);
        bind_space_to_script(keys.key_fbb_blat);
        bind_space_to_script(keys.key_fbb_bhgt);
        bind_space_to_script(keys.key_fbb_bref);
        bind_space_to_script(keys.key_fbb_bsimtime);

        bind_space_to_script(keys.key_fbb_event_type);
        bind_space_to_script(keys.key_fbb_event_timestamp);
        bind_space_to_script(keys.key_fbb_a_sensingid);
        bind_space_to_script(keys.key_fbb_self_id);
        bind_space_to_script(keys.key_fbb_self_iffcode);
        bind_space_to_script(keys.key_fbb_a_iffcode);
        bind_space_to_script(keys.key_fbb_b_iffcode);
        bind_space_to_script(keys.key_fbb_sensorulidType);
        bind_space_to_script(keys.key_fbb_entityulidType);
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

void Instagent::___script_init_share_function__(InstagentScriptBase* pscript)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QReadLocker locker(&m_pExprtkScriptFunctionPool_mutex);
        pscript->add_function_ptr(m_pExprtkScriptFunctionPool);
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

void Instagent::___axns_script_init_axn_vardefaults__(InstagentAxnScript *pscript)
{
    pscript->update_vardef_defaults();
}



InstagentVariableDefs *Instagent::vardefs() const
{
    return vardefs_;
}

bool Instagent::operatable()
{
    QReadLocker locker(&m_operatable_mutex);
    return operatable_;
}

void Instagent::set_operatable(bool newOperatable)
{
    QWriteLocker locker(&m_operatable_mutex);
    operatable_ = newOperatable;
}

bool Instagent::missionable()
{
    QReadLocker locker(&m_missionable_mutex);
    return missionable_;
}

void Instagent::set_missionable(bool newMissionable)
{
    QWriteLocker locker(&m_missionable_mutex);
    missionable_ = newMissionable;
}

double Instagent::speed()
{
    QReadLocker locker(&m_spdpk_mutex);
    return spdpk_.speed_rt();
}

double Instagent::speed_last_nonzero()
{
    QReadLocker locker(&m_spdpk_mutex);
    return spdpk_.speed_last_nonzero();
}

bool Instagent::collision_warning_valid()
{
    QReadLocker locker(&m_collision_warning_mutex);
    return collision_warning_valid_;
}

double Instagent::collision_warning_distance()
{
    QReadLocker locker(&m_collision_warning_mutex);
    if (!collision_warning_valid_) {
        return -1.0;
    }
    return collision_warning_distance_m_;
}

double Instagent::collision_warning_azimuth()
{
    QReadLocker locker(&m_collision_warning_mutex);
    if (!collision_warning_valid_) {
        return 0.0;
    }
    return collision_warning_azimuth_deg_;
}

void Instagent::update_collision_warning_info(bool valid, double distance_m, double azimuth_deg)
{
    QWriteLocker locker(&m_collision_warning_mutex);
    collision_warning_valid_ = valid;
    if (!valid) {
        collision_warning_distance_m_ = -1.0;
        collision_warning_azimuth_deg_ = 0.0;
        return;
    }
    collision_warning_distance_m_ = distance_m;
    collision_warning_azimuth_deg_ = azimuth_deg;
}

void Instagent::set_delay_trigger_speed(double newSpeed, quint32 delay_time_out_ms)
{
    if(m_delay_trigger_set_speed_event_func_callback)
    {
        auto agentid = agentId();
        m_delay_trigger_set_speed_event_func_callback(delay_time_out_ms, agentid, newSpeed,true);
    }
}

void Instagent::set_speed(double newSpeed)
{
    QWriteLocker locker(&m_spdpk_mutex);
    spdpk_.set_speed_expected(newSpeed);
}

void Instagent::set_delay_trigger_action(const QString &actionname, quint32 delay_time_out_ms)
{
    if(m_delay_trigger_set_action_func_callback)
    {
        auto agentid = agentId();
        m_delay_trigger_set_action_func_callback(delay_time_out_ms, agentid, actionname,true);
    }
}

void Instagent::set_dispatch_custom_msgframe(const INT32 &messagecode, const UINT64 &agentId, std::vector<std::tuple<UINT32, std::string, std::string> > &&elements)
{
    if(m_dispatch_custom_msgframe_callback)
    {
        m_dispatch_custom_msgframe_callback(messagecode, agentId, std::move(elements));
    }
}

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
void Instagent::updateEvaluatorSpace(const QString &statename, const QString &setval)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        //    QWriteLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
        if (m_pStateEvaluatorSpaceManager)
        {
            m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(statename, setval.toStdString());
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

void Instagent::updateEvaluatorSpace(const QString &statename, const double &setval)
{    
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

        //    QWriteLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
        if (m_pStateEvaluatorSpaceManager)
        {
            m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(statename, setval);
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
#endif

void Instagent::set_smds_modify_sig_func_callback(instagent_smds_modify_sig_func_callback _instagent_smds_modify_sig_func_callback)
{
    m_instagent_smds_modify_sig_func_callback = std::move(_instagent_smds_modify_sig_func_callback);
}

void Instagent::deal_smds_modify_sig_func_callback()
{
    if(m_instagent_smds_modify_sig_func_callback)
    {
        m_instagent_smds_modify_sig_func_callback(this);
    }
}


void Instagent::deal_sense_update_immediately_func_callback(const ifldmd::SensingMediaIdType &newModulation_sig)
{
    if(m_instagent_sense_update_immediately_func_callback)
    {
        m_instagent_sense_update_immediately_func_callback(this, newModulation_sig);
    }
}

void Instagent::set_sense_update_immediately_func_callback(instagent_sense_update_immediately_func_callback _instagent_sense_update_immediately_func_callback)
{
    m_instagent_sense_update_immediately_func_callback = std::move(_instagent_sense_update_immediately_func_callback);
}

void Instagent::set_delay_trigger_set_speed_event_func_callback(delay_trigger_set_speed_event_func_callback _delay_trigger_set_speed_event_func_callback)
{
    m_delay_trigger_set_speed_event_func_callback = std::move(_delay_trigger_set_speed_event_func_callback);
}

void Instagent::set_dispatch_custom_msgframe_callback(dispatch_custom_msgframe_callback _dispatch_custom_msgframe_callback)
{
    m_dispatch_custom_msgframe_callback = std::move(_dispatch_custom_msgframe_callback);
}

void Instagent::set_navigate_target_update_callback(navigate_target_update_callback _navigate_target_update_callback)
{
    m_navigate_target_update_callback = std::move(_navigate_target_update_callback);
}

void Instagent::set_delay_trigger_set_action_func_callback(delay_trigger_set_action_func_callback _delay_trigger_set_action_func_callback)
{
    m_delay_trigger_set_action_func_callback = std::move(_delay_trigger_set_action_func_callback);
}

void Instagent::set_agent_lifespan_clear_func_callback(agent_lifespan_clear_func_callback _agent_lifespan_clear_func_callback)
{
    m_agent_lifespan_clear_func_callback = std::move(_agent_lifespan_clear_func_callback);
}

void Instagent::set_agent_detach_callback(agent_detach_func_callback _agent_detach_func_callback)
{
    m_agent_detach_func_callback = std::move(_agent_detach_func_callback);
}

void Instagent::set_action_exec_trigger_callback(action_exec_trigger_callback _action_exec_trigger_callback)
{
    m_action_exec_trigger_callback = std::move(_action_exec_trigger_callback);
}

void Instagent::set_step_should_abort_func_callback(step_should_abort_func_callback _step_should_abort_func_callback)
{
    m_step_should_abort_func_callback = std::move(_step_should_abort_func_callback);
}



void Instagent::init_share_variable()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
        if (m_pStateEvaluatorSpaceManager)
        {
            m_pStateEvaluatorSpaceManager->init();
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

void Instagent::reset_share_variable()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        QWriteLocker locker(&m_pStateEvaluatorSpaceManager_mutex);
        if (m_pStateEvaluatorSpaceManager)
        {
            m_pStateEvaluatorSpaceManager->reset();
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


InstagentStopCondition *Instagent::stop_cond() const
{
    return stop_cond_;
}

IntelligenceBoard *Instagent::intelligenceboard_or_null()
{
    return this->ib_;
}

void Instagent::pause()
{
    this->set_speed(0.0);
}

void Instagent::resume()
{
    //    auto spdlst = this->speed_last_nonzero();
    //    set_delay_trigger_speed(spdlst,150.0);
    auto spdlst = this->speed_last_nonzero();
    this->set_speed(spdlst);
}

void Instagent::___init_ib___()
{
    if(this->ib_)
    {
        this->ib_->clear_resource();
    }
}

ifldmd::ModulationPack *Instagent::modpack()
{
    QReadLocker locker(&m_modpack_mutex);
    return modpack_;
}

InstagentFeatures *Instagent::features()
{
    QReadLocker locker(&m_features_mutex);
    return features_;
}

iagnt::Instagent *Instagent::mounting_parent()
{
    QReadLocker locker(&m_mounting_parent_mutex);
    return mounting_parent_;
}

Instagent *Instagent::prev_valid_mounting_parent()
{
    QReadLocker locker(&m_mounting_parent_mutex);
    return prev_valid_mounting_parent_;
}

void Instagent::set_mounting_parent(iagnt::Instagent *new_mounting_parent)
{
    if(mounting_parent_ != new_mounting_parent)
    {
        //从旧的父类的子级挂载列表中移除自身
        if(mounting_parent_)
        {
            mounting_parent_->set_mounting_childs(this->instagent_id(), nullptr);
        }
        //从新的父类的子级挂载列表中添加自身
        if(new_mounting_parent)
        {
            new_mounting_parent->set_mounting_childs(this->instagent_id(), this);
        }
    }

    {
        QWriteLocker locker(&m_mounting_parent_mutex);
        if(nullptr != mounting_parent_)
        {
            prev_valid_mounting_parent_ = mounting_parent_;
        }
        mounting_parent_ = new_mounting_parent;
    }
}

void Instagent::set_mounting_childs(AgentIdType new_mounting_child_agentid, iagnt::Instagent *new_mounting_child)
{
    QWriteLocker locker(&m_mounting_childs_mutex);
    auto itor = mounting_childs_.find(new_mounting_child_agentid);
    if(new_mounting_child == nullptr)
    {
        if(itor != mounting_childs_.end())
        {
            mounting_childs_.erase(itor);
        }
    }
    else
    {
        if(itor == mounting_childs_.end())
        {
            mounting_childs_.insert(std::make_pair(new_mounting_child_agentid, new_mounting_child));
        }
    }
}

Instagent *Instagent::get_mounting_child(AgentIdType new_mounting_child_agentid)
{
    QReadLocker locker(&m_mounting_childs_mutex);
    auto itor = mounting_childs_.find(new_mounting_child_agentid);
    if(itor != mounting_childs_.end())
    {
        return itor->second;
    }
    return nullptr;
}

std::vector<iagnt::AgentIdType> Instagent::get_mounting_childs()
{
    QReadLocker locker(&m_mounting_childs_mutex);
    std::vector<iagnt::AgentIdType> childs;
    childs.reserve(mounting_childs_.size());
    auto itor = mounting_childs_.begin();
    while(itor != mounting_childs_.end())
    {
        childs.push_back(itor->first);
        itor++;
    }
    return childs;
}

void Instagent::speed_package::set_speed_expected(double spd)
{
    // 记录速度为非零的状态，便于后续恢复速度
    //    if (fabs(spd) < EPSILON_12 && fabs(this->speed_expected_) > EPSILON_12)
    //    {
    //        this->speed_last_nonzero_ = this->speed_expected_;
    //    }
    if((fabs(spd) > EPSILON_12))
    {
        this->speed_last_nonzero_ = spd;
    }
    this->speed_expected_ = spd;
    this->speed_rt_update_time_ = QDateTime::currentMSecsSinceEpoch();
}

double Instagent::speed_package::speed_rt() const
{
    // temporarily using speed expected directly
    return this->speed_expected_;
}

double Instagent::speed_package::speed_last_nonzero() const
{
    return this->speed_last_nonzero_;
}



}
