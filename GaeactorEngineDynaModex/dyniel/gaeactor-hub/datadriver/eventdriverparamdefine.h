#ifndef EVENTPARAMDEF_H
#define EVENTPARAMDEF_H
#include "base_define.h"

#include <QString>
#include <QReadWriteLock>
#include "Instagent.h"
#include "../transmittool.h"
#include <optional>
#include "eventdriverEx.h"
#include "runningmodeconfig.h"
#include "./proto/protoc/CustomTransInfo.pb.h"

#define E_EVENT_PARAM_TYPE_TRIGGER_STEP (1)
#define E_EVENT_PARAM_TYPE_TRIGGER_HEART_BEAT (2)
#define E_EVENT_PARAM_TYPE_TRIGGER_ACTION (3)
#define E_EVENT_PARAM_TYPE_PTR_OBJ (4)
#define E_EVENT_PARAM_TYPE_TRIGGER_RUNTIME (5)
#define E_EVENT_PARAM_TYPE_SET_SPEED (6)
#define E_EVENT_PARAM_TYPE_ACTION_CALLBACK (7)

namespace eventparam
{

////////////////////////////////////////////////////////////////////////////////////////

class event_param_trigger_step: public event_param_base
{
public:
    event_param_trigger_step()
        :m_iTimeout(0)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_STEP;
    };

    event_param_trigger_step(TIMESTAMP_TYPE _iTimeout)
        :m_iTimeout(_iTimeout)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_STEP;
    };
public:
    TIMESTAMP_TYPE m_iTimeout;
};

////////////////////////////////////////////////////////////////////////////////////////

class event_param_trigger_heart_beat: public event_param_base
{
public:
    event_param_trigger_heart_beat()
        :m_iTimeout(0)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_HEART_BEAT;
    };

    event_param_trigger_heart_beat(TIMESTAMP_TYPE _iTimeout)
        :m_iTimeout(_iTimeout)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_HEART_BEAT;
    };
public:
    TIMESTAMP_TYPE m_iTimeout;
};


class event_param_trigger_action: public event_param_base
{
public:
    event_param_trigger_action()
        :m_iTimeout(0)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_ACTION;
    };

    event_param_trigger_action(TIMESTAMP_TYPE _iTimeout)
        :m_iTimeout(_iTimeout)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_ACTION;
    };
public:
    TIMESTAMP_TYPE m_iTimeout;
};

////////////////////////////////////////////////////////////////////////////////////////

class event_param_ptr_obj: public event_param_base
{
public:
    event_param_ptr_obj()
        :m_pObject(nullptr)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
    event_param_ptr_obj(void * _pObject)
        :m_pObject(_pObject)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
public:
    void* m_pObject;
};

////////////////////////////////////////////////////////////////////////////////////////

class event_param_tirgger_runtime: public event_param_base
{
public:
    event_param_tirgger_runtime()
        :m_eventid(0),
        m_agentid(0),
        m_patternAgentsid(""),
        m_timestampstart(0),
        m_iTimeout(0)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_RUNTIME;
    };

    event_param_tirgger_runtime(UINT64 _eventid,
                                UINT64 _agentid,
                                QString _patternAgentsid,
                                TIMESTAMP_TYPE _timestampstart,
                                TIMESTAMP_TYPE _iTimeout)
        :m_eventid(_eventid),
        m_agentid(_agentid),
        m_patternAgentsid(_patternAgentsid),
        m_timestampstart(_timestampstart),
        m_iTimeout(_iTimeout)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_TRIGGER_RUNTIME;
    };
public:
    UINT64 m_eventid;
    UINT64 m_agentid;
    QString m_patternAgentsid;
    TIMESTAMP_TYPE m_timestampstart;
    TIMESTAMP_TYPE m_iTimeout;
};

////////////////////////////////////////////////////////////////////////////////////////

class event_param_set_speed: public event_param_base
{
public:
    event_param_set_speed()
        :m_agentid(0),
        m_setspeed(0.0)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_SET_SPEED;
    };

    event_param_set_speed(UINT64 _agentid,
                          double _setspeed)
        :m_agentid(_agentid),
        m_setspeed(_setspeed)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_SET_SPEED;
    };
public:
    UINT64 m_agentid;
    double m_setspeed;
};

////////////////////////////////////////////////////////////////////////////////////////

class event_param_action_call: public event_param_base
{
public:
    event_param_action_call()
        :m_agentid(0),
        m_actionscriptid(0),
        m_actionkeyword(""),
        m_triggertype(""),
        m_triggertimeout(0),
        m_registertimestamp(0),
        m_pInstagentAxnScript(nullptr)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_ACTION_CALLBACK;
    };

    event_param_action_call(UINT64 _agentid,
                            UINT64 _actionscriptid,
                            QString _actionkeyword,
                            QString _triggertype,
                            INT32 _triggertimeout,
                            TIMESTAMP_TYPE _registertimestamp,
                            iagnt::InstagentAxnScript *_pInstagentAxnScript)
        :m_agentid(_agentid),
        m_actionscriptid(_actionscriptid),
        m_actionkeyword(_actionkeyword),
        m_triggertype(_triggertype),
        m_triggertimeout(_triggertimeout),
        m_registertimestamp(_registertimestamp),
        m_pInstagentAxnScript(_pInstagentAxnScript)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_ACTION_CALLBACK;
    };
public:
    UINT64 m_agentid;
    UINT64 m_actionscriptid;
    QString m_actionkeyword;
    QString m_triggertype;
    INT32 m_triggertimeout;
    TIMESTAMP_TYPE m_registertimestamp;
    iagnt::InstagentAxnScript *m_pInstagentAxnScript;
};

}



//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct tagExperimentConfig
{
    std::string m_original_config;
    QJsonObject m_original_obj;

    std::string doeInstSignature;
    std::string attachedDoEConfigSig;

    struct tagVarSample
    {
        std::string varSelectionSig;
        std::vector<std::string> varSampleValue;
    };

    struct tagInputVarSelection
    {
        std::string agentVarType;
        std::string paramName;
        std::string paramPath;
        INT32 samplingBottom;
        INT32 samplingTop;
        std::string samplingDist;
        bool active;
        tagVarSample* m_ptagVarSample;
    };

    std::unordered_map<std::string, tagInputVarSelection> m_InputVarSelections;
    std::unordered_map<UINT64, std::list<tagInputVarSelection*>> m_agent_InputVarSelections;
    std::unordered_map<std::string, tagVarSample> m_varSamples;
};

struct tagVarPattern
{
    std::unordered_map<QString, std::vector<std::string> *> m_var_param;
};


struct tagAgentKeyPattern
{
    std::unordered_map<QString,tagVarPattern> m_agentkey_var;
};

struct tagIndexPattern
{
    std::unordered_map<UINT32,tagVarPattern> m_index_var;
};


struct tagAgentRuntimePattern
{
    tagIndexPattern _patterndataparamsMap;
    tagAgentKeyPattern _agentdataparamsMap;
};


struct tagTimelineitem{
    struct tagEventAgent
    {
        UINT64 eventid;
        UINT64 agentid;
        QString patternAgentsid;
        TIMESTAMP_TYPE timestampstart;
        TIMESTAMP_TYPE iTimeout;
    };
    QList<tagEventAgent> eventidlist;
    QJsonObject eventtimelineinfo;
    tagTimelineitem() {}
};

struct agentInstanceDataInfo
{
    INT32 m_patternIndex;
    QString agentKey;
    QJsonObject m_agentData;
};

struct patternDataInfo
{
    patternDataInfo():patterndatasig("")
        {
        };
    QString patterndatasig;

    std::vector<QJsonObject> m_list_patternAgents;
    std::vector<QJsonObject> m_list_timelines;

    std::unordered_map<UINT64, agentInstanceDataInfo> patternAgents;
    std::unordered_map<UINT64, INT32> timelines;
};

struct agentDataInfo
{
    agentDataInfo()
        :agentkey("")
        {

        };
    QString agentkey;
    QJsonObject m_agentData;
};

struct DoeInstPatternDataInfo
{
    std::unordered_map<QString, patternDataInfo> m_patternDatas;
};

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct tagInstancePatternRuntimeInfo{
    QString m_patterndatasig;
    QString m_agentkey;
    const QJsonObject * m_pUsingPatternData;
    const QJsonObject * m_pUsingPatternTimelines;

    const QJsonObject * m_pUsingAgentData;
};

class AgentRuntimeData
{
public:
    AgentRuntimeData()
    {
        m_default_using_pattern = "default";
        m_doeInstSignaturestr = m_default_using_pattern;
        m_doeConfigSigstr = m_default_using_pattern;

        {
            QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
            ////////////////////////////////////////////////////////////////////////////////////////////
            if(m_doeInstPatternDataInfos.find(m_default_using_pattern) == m_doeInstPatternDataInfos.end())
            {
                m_doeInstPatternDataInfos.insert(std::make_pair(m_default_using_pattern, DoeInstPatternDataInfo()));
            }
        }
    }

    std::optional<QJsonObject> getAgentData(const QString& agentkey)
    {
        QReadLocker locker(&m_agentDatasMutex);
        auto itor = m_agentDatas.find(agentkey);
        if(itor != m_agentDatas.end())
        {
            return itor->second.m_agentData;
        }
        return std::nullopt;
    }

    void appendNewPatternData(const QString& patterndatasig, patternDataInfo &&_patternInfo,std::string &&_jsonstr)
    {
        auto _patternInfo_itor=_patternInfo.patternAgents.begin();
        while(_patternInfo_itor != _patternInfo.patternAgents.end())
        {
            agentInstanceDataInfo& _agentInstanceDataInfo = _patternInfo_itor->second;
            {
                QReadLocker locker(&m_agentDatasMutex);
                auto itor = m_agentDatas.find(_agentInstanceDataInfo.agentKey);
                if(itor != m_agentDatas.end())
                {
                    _agentInstanceDataInfo.m_agentData = itor->second.m_agentData;
                }
            }
            _patternInfo_itor++;
        }
        {
            QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
            ////////////////////////////////////////////////////////////////////////////////////////////
            auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.begin();
            while (_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
            {
                std::unordered_map<QString, patternDataInfo> & pDefault = _doeInstPatternDataInfos_itor->second.m_patternDatas;
                auto itor = pDefault.find(patterndatasig);
                if(itor != pDefault.end())
                {
                    itor->second = /*std::move*/(_patternInfo);
                }
                else
                {
                    pDefault.insert(std::make_pair(patterndatasig, /*std::move*/(_patternInfo)));
                }
                std::cout<<_doeInstPatternDataInfos_itor->first.toStdString()<<" init add "<<patterndatasig.toStdString()<<std::endl;
                _doeInstPatternDataInfos_itor++;
            }
        }

        {
            QWriteLocker locker(&m_patternDatasMutex);
            auto _patternDatasJsonstr_itor = m_patternDatasJsonstr.find(patterndatasig);
            if(_patternDatasJsonstr_itor != m_patternDatasJsonstr.end())
            {
                _patternDatasJsonstr_itor->second = std::move(_jsonstr);
            }
            else
            {
                m_patternDatasJsonstr.insert(std::make_pair(patterndatasig, std::move(_jsonstr)));
            }
        }
        update_using_pattern_data();
    }


    void appendNewAgentData(const QString& agentkey, agentDataInfo &&_agentDataInfo,std::string &&_jsonstr)
    {
        {
            QWriteLocker locker(&m_agentDatasMutex);

            auto itor = m_agentDatas.find(agentkey);
            if(itor != m_agentDatas.end())
            {
                itor->second = std::move(_agentDataInfo);
            }
            else
            {
                m_agentDatas.insert(std::make_pair(agentkey, std::move(_agentDataInfo)));
            }

            auto _agentDatasJsonstr_itor = m_agentDatasJsonstr.find(agentkey);
            if(_agentDatasJsonstr_itor != m_agentDatasJsonstr.end())
            {
                _agentDatasJsonstr_itor->second = std::move(_jsonstr);
            }
            else
            {
                m_agentDatasJsonstr.insert(std::make_pair(agentkey, std::move(_jsonstr)));
            }
        }

        {
            QReadLocker locker(&m_agentDatasMutex);
            auto itor = m_agentDatas.find(agentkey);
            if(itor != m_agentDatas.end())
            {
                updateAgentInstAgentData(agentkey,itor->second.m_agentData);
            }
        }

        update_using_pattern_data();
    }

    void update_using_pattern(const QString& doeConfigSigstr,const QString& doeInstSignaturestr)
    {
        {
            QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
            m_doeConfigSigstr = doeConfigSigstr;
            m_doeInstSignaturestr = doeInstSignaturestr;
            ////////////////////////////////////////////////////////////////////////////////////////////
            auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(m_doeInstSignaturestr);
            if(_doeInstPatternDataInfos_itor == m_doeInstPatternDataInfos.end())
            {
                m_doeInstPatternDataInfos.insert(std::make_pair(m_doeInstSignaturestr, m_doeInstPatternDataInfos.at(m_default_using_pattern)));
            }
            else
            {
#if 0
                DoeInstPatternDataInfo& _DoeInstPatternDataInfo = _doeInstPatternDataInfos_itor->second;
                DoeInstPatternDataInfo& _default_DoeInstPatternDataInfo = m_doeInstPatternDataInfos.at(m_default_using_pattern);
                auto _default_DoeInstPatternDataInfo_itor = _default_DoeInstPatternDataInfo.m_patternDatas.begin();
                while(_default_DoeInstPatternDataInfo_itor != _default_DoeInstPatternDataInfo.m_patternDatas.end())
                {
                    auto _DoeInstPatternDataInfo_itor = std::find_if(_DoeInstPatternDataInfo.m_patternDatas.begin(),
                                                                     _DoeInstPatternDataInfo.m_patternDatas.end(),[&](const std::unordered_map<QString, patternDataInfo>::value_type &vt){
                                                                         return vt.first ==  _default_DoeInstPatternDataInfo_itor->first;
                                                                     });
                    if(_DoeInstPatternDataInfo_itor == _DoeInstPatternDataInfo.m_patternDatas.end())
                    {
                        std::cout<<" update_using_pattern append "<<_default_DoeInstPatternDataInfo_itor->first.toStdString()<<std::endl;
                        _DoeInstPatternDataInfo.m_patternDatas.insert(std::make_pair(_default_DoeInstPatternDataInfo_itor->first, _default_DoeInstPatternDataInfo_itor->second));
                    }
                    else
                    {
                        std::cout<<" update_using_pattern update "<<_DoeInstPatternDataInfo_itor->first.toStdString()<<std::endl;
                        _DoeInstPatternDataInfo_itor->second = _default_DoeInstPatternDataInfo_itor->second;
                    }
                    _default_DoeInstPatternDataInfo_itor++;
                }
#else \
    // _doeInstPatternDataInfos_itor->second = m_doeInstPatternDataInfos.at(m_default_using_pattern);
#endif
            }
        }
        update_using_pattern_data();
    }

    void update_using_pattern_from_default(const QString& doeConfigSigstr,const QString& doeInstSignaturestr)
    {
        {
            QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
            m_doeConfigSigstr = doeConfigSigstr;
            m_doeInstSignaturestr = doeInstSignaturestr;
            ////////////////////////////////////////////////////////////////////////////////////////////
            auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(m_doeInstSignaturestr);
            if(_doeInstPatternDataInfos_itor == m_doeInstPatternDataInfos.end())
            {
                m_doeInstPatternDataInfos.insert(std::make_pair(m_doeInstSignaturestr, m_doeInstPatternDataInfos.at(m_default_using_pattern)));
            }
            else
            {
#if 0
                DoeInstPatternDataInfo& _DoeInstPatternDataInfo = _doeInstPatternDataInfos_itor->second;
                DoeInstPatternDataInfo& _default_DoeInstPatternDataInfo = m_doeInstPatternDataInfos.at(m_default_using_pattern);
                auto _default_DoeInstPatternDataInfo_itor = _default_DoeInstPatternDataInfo.m_patternDatas.begin();
                while(_default_DoeInstPatternDataInfo_itor != _default_DoeInstPatternDataInfo.m_patternDatas.end())
                {
                    auto _DoeInstPatternDataInfo_itor = std::find_if(_DoeInstPatternDataInfo.m_patternDatas.begin(),
                                                                     _DoeInstPatternDataInfo.m_patternDatas.end(),[&](const std::unordered_map<QString, patternDataInfo>::value_type &vt){
                                                                         return vt.first ==  _default_DoeInstPatternDataInfo_itor->first;
                                                                     });
                    if(_DoeInstPatternDataInfo_itor == _DoeInstPatternDataInfo.m_patternDatas.end())
                    {
                        _DoeInstPatternDataInfo.m_patternDatas.insert(std::make_pair(_default_DoeInstPatternDataInfo_itor->first, _default_DoeInstPatternDataInfo_itor->second));
                    }
                    else
                    {
                        _DoeInstPatternDataInfo_itor->second = _default_DoeInstPatternDataInfo_itor->second;
                    }
                    _default_DoeInstPatternDataInfo_itor++;
                }
#else
                _doeInstPatternDataInfos_itor->second = m_doeInstPatternDataInfos.at(m_default_using_pattern);
#endif
            }
        }
        update_using_pattern_data();
    }

    bool getTargetRunningData(const UINT64 &agentid,
                              const QString& patterndatasig,
                              QJsonObject &usingpatterndata,
                              QJsonObject &uisngagentdata,
                              QString &agentkey)
    {
        QReadLocker _instance_PatternRuntimeDatamutexlocker(&m_instance_PatternRuntimeDatamutex);
        auto itor = this->m_instance_PatternRuntimeData.find(agentid);
        if(itor != this->m_instance_PatternRuntimeData.end())
        {
            tagInstancePatternRuntimeInfo &_tagInstancePatternRuntimeInfo = itor->second;
            if(_tagInstancePatternRuntimeInfo.m_patterndatasig != patterndatasig ||
                _tagInstancePatternRuntimeInfo.m_pUsingPatternData == nullptr ||
                _tagInstancePatternRuntimeInfo.m_pUsingAgentData == nullptr ||
                _tagInstancePatternRuntimeInfo.m_agentkey.isEmpty())
            {
                return false;
            }
            agentkey = _tagInstancePatternRuntimeInfo.m_agentkey;
            usingpatterndata = *_tagInstancePatternRuntimeInfo.m_pUsingPatternData;
            uisngagentdata = *_tagInstancePatternRuntimeInfo.m_pUsingAgentData;
        }
        return true;
    }

    std::vector<patternDataInfo> getAllUsingPatternInfos()
    {
        std::vector<patternDataInfo> _usingpatterninfos;
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(m_doeInstSignaturestr);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &_patternInfos = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            _usingpatterninfos.reserve(_patternInfos.size());
            for(auto _patternInfos_itor = _patternInfos.begin();_patternInfos_itor != _patternInfos.end();_patternInfos_itor++)
            {
                _usingpatterninfos.push_back(_patternInfos_itor->second);
            }
        }
        return _usingpatterninfos;
    }

    std::optional<patternDataInfo> getTargetUsingPatterInfo(const QString& patternsig)
    {
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(m_doeInstSignaturestr);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &_patternInfos = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto _patternInfos_itor = _patternInfos.find(patternsig);
            if(_patternInfos_itor != _patternInfos.end())
            {
                return _patternInfos_itor->second;
            }
        }
        return std::nullopt;
    }

    void update_using_pattern_data()
    {
        {
            QWriteLocker _instance_PatternRuntimeDatamutexlocker(&m_instance_PatternRuntimeDatamutex);
            this->m_instance_PatternRuntimeData.clear();
        }
        QReadLocker locker(&m_doeInstPatternDataInfosMutex);
        iagnt::InstagentKeys c;
        ////////////////////////////////////////////////////////////////////////////////////////////

        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(m_doeInstSignaturestr);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &using_patternInfo = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto using_patternInfo_itor = using_patternInfo.begin();
            while(using_patternInfo_itor != using_patternInfo.end())
            {
                QString patterndatasig = using_patternInfo_itor->first;
                const patternDataInfo &using_patternInfo = using_patternInfo_itor->second;
                auto _patternAgents_itor = using_patternInfo.patternAgents.begin();
                while (_patternAgents_itor != using_patternInfo.patternAgents.end())
                {
                    auto &agentinstanceid = _patternAgents_itor->first;
                    auto _pUsingPatternData = &using_patternInfo.m_list_patternAgents[_patternAgents_itor->second.m_patternIndex];
                    auto agentkey = _pUsingPatternData->value(c.key_agentKey).toString();

                    const QJsonObject * _pUsingPatternTimelines = nullptr;
                    const QJsonObject * _pUsingAgentData = &_patternAgents_itor->second.m_agentData;


                    auto _timelines_itor = using_patternInfo.timelines.find(agentinstanceid);
                    if(_timelines_itor != using_patternInfo.timelines.end() &&
                        (_timelines_itor->second >= 0 && _timelines_itor->second < using_patternInfo.m_list_timelines.size()))
                    {
                        _pUsingPatternTimelines = &using_patternInfo.m_list_timelines[_timelines_itor->second];
                    }

                    {
                        QWriteLocker _instance_PatternRuntimeDatamutexlocker(&m_instance_PatternRuntimeDatamutex);

                        auto _patternRuntimedatas_itor = this->m_instance_PatternRuntimeData.find(agentinstanceid);
                        if(_patternRuntimedatas_itor != this->m_instance_PatternRuntimeData.end())
                        {
                            _patternRuntimedatas_itor->second.m_patterndatasig = patterndatasig;
                            _patternRuntimedatas_itor->second.m_pUsingPatternData = _pUsingPatternData;
                            _patternRuntimedatas_itor->second.m_pUsingPatternTimelines = _pUsingPatternTimelines;
                            _patternRuntimedatas_itor->second.m_pUsingAgentData = _pUsingAgentData;

                        }
                        else
                        {
                            tagInstancePatternRuntimeInfo _tagInstancePatternRuntimeInfo{patterndatasig, std::move(agentkey), _pUsingPatternData, _pUsingPatternTimelines,_pUsingAgentData};
                            this->m_instance_PatternRuntimeData.insert(std::make_pair(agentinstanceid, std::move(_tagInstancePatternRuntimeInfo)));
                        }
                    }
                    _patternAgents_itor++;
                }
                using_patternInfo_itor++;
            }
        }
    }

    std::optional<QString> getpatterndatasig(const UINT64 &agentid)
    {
        QWriteLocker locker(&m_instance_PatternRuntimeDatamutex);
        if(m_instance_PatternRuntimeData.find(agentid) != m_instance_PatternRuntimeData.end())
        {
            return m_instance_PatternRuntimeData.at(agentid).m_patterndatasig;
        }
        return std::nullopt;
    }

    std::optional<QString> getAgentKey(const UINT64 &agentid)
    {
        QWriteLocker locker(&m_instance_PatternRuntimeDatamutex);
        if(m_instance_PatternRuntimeData.find(agentid) != m_instance_PatternRuntimeData.end())
        {
            return m_instance_PatternRuntimeData.at(agentid).m_agentkey;
        }
        return std::nullopt;
    }

    std::optional<std::string> getPatternDataJsonstr(const QString &patterndatasig)
    {
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);

        if(m_patternDatasJsonstr.find(patterndatasig) != m_patternDatasJsonstr.end())
        {
            return m_patternDatasJsonstr.at(patterndatasig);
        }
        return std::nullopt;
    }

    std::optional<std::string> getAgentDataStr(const QString &agentkey)
    {
        QWriteLocker locker(&m_agentDatasMutex);
        if(m_agentDatasJsonstr.find(agentkey) != m_agentDatasJsonstr.end())
        {
            return m_agentDatasJsonstr.at(agentkey);
        }
        return std::nullopt;
    }

    std::optional<patternDataInfo> getDoeInstPatternInfos(const QString& doeInstSignature,const QString& patterndatasig)
    {
        QReadLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(doeInstSignature);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &patterndatas = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto patterndatas_itor = patterndatas.find(patterndatasig);
            if(patterndatas_itor != patterndatas.end())
            {
                return patterndatas_itor->second;
            }
        }
        return std::nullopt;
    }

    bool updateDoeInstPatternInfos(const QString& doeInstSignature,const QString& patterndatasig, patternDataInfo&& _patternInfo)
    {
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(doeInstSignature);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &patterndatas = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto patterndatas_itor = patterndatas.find(patterndatasig);
            if(patterndatas_itor != patterndatas.end())
            {
                patterndatas_itor->second = std::move(_patternInfo);
                return true;
            }
        }
        return false;
    }

    std::optional<QJsonObject> getDoeInstPatternData(const QString& doeInstSignature,const QString& patterndatasig, const INT32& index)
    {
        QReadLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(doeInstSignature);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &patterndatas = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto patterndatas_itor = patterndatas.find(patterndatasig);
            if(patterndatas_itor != patterndatas.end())
            {
                if(index >= 0 && index < patterndatas_itor->second.m_list_patternAgents.size())
                {
                    return patterndatas_itor->second.m_list_patternAgents[index];
                }
            }
        }
        return std::nullopt;
    }

    std::unordered_map<QString,DoeInstPatternDataInfo> getDoeInstPatternDataInfos()
    {
        QReadLocker locker(&m_doeInstPatternDataInfosMutex);
        return m_doeInstPatternDataInfos;
    }

    std::optional<DoeInstPatternDataInfo> getDoeInstPatternDataInfo(const QString& doeInstSignature)
    {
        QReadLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(doeInstSignature);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            return _doeInstPatternDataInfos_itor->second;
        }
        return std::nullopt;
    }

    bool updateDoeInstPatternData(const QString& doeInstSignature,const QString& patterndatasig, const INT32& index, QJsonObject&& _patternInfo)
    {
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(doeInstSignature);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &patterndatas = _doeInstPatternDataInfos_itor->second.m_patternDatas;

            auto patterndatas_itor = patterndatas.find(patterndatasig);
            if(patterndatas_itor != patterndatas.end())
            {
                if(index >= 0 && index < patterndatas_itor->second.m_list_patternAgents.size())
                {
                    patterndatas_itor->second.m_list_patternAgents[index] = std::move(_patternInfo);
                    return true;
                }
            }
        }
        return false;
    }

    bool updateDoeInstAgentData(const QString& doeInstSignature,const QString& patterndatasig,const QString& agentkey, QJsonObject&& _agentdata)
    {
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(doeInstSignature);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &_patternDataInfo = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto _patternDataInfo_itor = _patternDataInfo.find(patterndatasig);
            if(_patternDataInfo_itor != _patternDataInfo.end())
            {
                auto _patternAgents_itor = std::find_if(_patternDataInfo_itor->second.patternAgents.begin(),
                                                        _patternDataInfo_itor->second.patternAgents.end(),[&](const std::unordered_map<UINT64, agentInstanceDataInfo>::value_type &vt){
                                                            return vt.second.agentKey == agentkey;
                                                        });
                if(_patternAgents_itor != _patternDataInfo_itor->second.patternAgents.end())
                {
                    _patternAgents_itor->second.m_agentData = std::move(_agentdata);
                }
                return true;
            }
        }
        return false;
    }


    bool updateAgentInstAgentData(const QString& agentkey, const QJsonObject& _agentdata)
    {
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.begin();
        while(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &_patternDataInfo = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto _patternDataInfo_itor = _patternDataInfo.begin();
            while(_patternDataInfo_itor != _patternDataInfo.end())
            {
                auto _patternAgents_itor = std::find_if(_patternDataInfo_itor->second.patternAgents.begin(),
                                                        _patternDataInfo_itor->second.patternAgents.end(),[&](const std::unordered_map<UINT64, agentInstanceDataInfo>::value_type &vt){
                                                            return vt.second.agentKey == agentkey;
                                                        });
                if(_patternAgents_itor != _patternDataInfo_itor->second.patternAgents.end())
                {
                    _patternAgents_itor->second.m_agentData = _agentdata;
                }
                _patternDataInfo_itor++;
            }
            _doeInstPatternDataInfos_itor++;
        }
        return false;
    }

    bool updateDoeInstAgentData(const QString& doeInstSignature,const QString& patterndatasig,const UINT64& agentinstanceid, QJsonObject&& _agentdata)
    {
        QWriteLocker locker(&m_doeInstPatternDataInfosMutex);
        ////////////////////////////////////////////////////////////////////////////////////////////
        auto _doeInstPatternDataInfos_itor = m_doeInstPatternDataInfos.find(doeInstSignature);
        if(_doeInstPatternDataInfos_itor != m_doeInstPatternDataInfos.end())
        {
            std::unordered_map<QString, patternDataInfo> &_patternDataInfo = _doeInstPatternDataInfos_itor->second.m_patternDatas;
            auto _patternDataInfo_itor = _patternDataInfo.find(patterndatasig);
            if(_patternDataInfo_itor != _patternDataInfo.end())
            {
                auto _patternAgents_itor = _patternDataInfo_itor->second.patternAgents.find(agentinstanceid);
                if(_patternAgents_itor != _patternDataInfo_itor->second.patternAgents.end())
                {
                    _patternAgents_itor->second.m_agentData = std::move(_agentdata);
                }
                return true;
            }
        }
        return false;
    }

    const QString& getDoeConfigSig() const
    {
        return m_doeConfigSigstr;
    }

    const QString& getDoeInstSignature() const
    {
        return m_doeInstSignaturestr;
    }
private:

    QReadWriteLock m_agentDatasMutex;
    std::unordered_map<QString,std::string> m_agentDatasJsonstr;
    std::unordered_map<QString, agentDataInfo> m_agentDatas;

    QReadWriteLock m_patternDatasMutex;
    std::unordered_map<QString,std::string> m_patternDatasJsonstr;

    QReadWriteLock m_doeInstPatternDataInfosMutex;
    std::unordered_map<QString,DoeInstPatternDataInfo> m_doeInstPatternDataInfos;


    QString m_doeConfigSigstr;
    QString m_doeInstSignaturestr;
    QString m_default_using_pattern;
    QReadWriteLock m_instance_PatternRuntimeDatamutex;
    std::unordered_map<UINT64, tagInstancePatternRuntimeInfo> m_instance_PatternRuntimeData;
};

///////////////////////////////////////////////////////////////////////////////////////////////////

struct tagCriterions
{
    struct tagCriterionsExpr
    {
        QString m_criterionKeyword;
        QString m_criterionAgentId;
        QString m_criterionAgentLabel;
        QString m_criterionAgentFileters;
        QString m_criterionType;
        QStringList m_criterionVariables;
        QString m_criterionExpr;
        bool bValid;
    };

    struct tagCriterionsSummary
    {
        QString m_criterionSummaryExpr;
    };


    std::vector<tagCriterionsExpr> m_enteringcriterionsExpr;
    tagCriterionsSummary m_enteringcriterionsSummary;

    std::vector<tagCriterionsExpr> m_exitingcriterionsExpr;
    tagCriterionsSummary m_exitingcriterionsSummary;

    struct tagAgentsCriterionsListExpr
    {
        std::list<tagCriterions::tagCriterionsExpr* > criterionsExprsList;
        std::set<UINT64> usingAgents;
    };

    struct tagCriterionsAgentsExpr
    {
        tagCriterions::tagCriterionsExpr* criterionsExpr;
        std::set<UINT64> usingAgents;
    };

    std::unordered_map<QString, tagAgentsCriterionsListExpr>m_agent_enteringcriterions;
    std::unordered_map<QString, tagCriterionsAgentsExpr>m_enteringcriterions_agent;
    std::unordered_map<QString, tagAgentsCriterionsListExpr>m_agent_exitingcriterions;
    std::unordered_map<QString, tagCriterionsAgentsExpr>m_exitingcriterions_agent;
};

struct tagScenarioLifecycleCtrls
{
    QString m_sostepSig;
    tagCriterions m_criterions;

};
///////////////////////////////////////////////////////////////////////////////////////////////////
struct tagDdoctrinesItem
{
    QString doctSignature;
    UINT64 doctOwnerAgentId;
    QJsonObject doctrinesobj;
};

struct tagDdoctrines
{
    std::unordered_map<QString, tagDdoctrinesItem> m_doctrineitems;
    struct tagDdoctrines_ptr
    {
        QString doctSignature;
        QJsonObject *doctrinesobj_ptr;
    };
    std::unordered_map<UINT64, std::vector<tagDdoctrines_ptr>> m_agent_doctrines;
};


struct tagmodelAbstracted
{
    UINT64 abstProfileKeyword;
    UINT32 abstProfileFrame;
    UINT32 abstHeightResolution;
    UINT32 abstProfileResolution;
    std::vector<double> abstHeights;
    std::vector<LAT_LNG> abstProfileCarteXY;
    std::vector<std::vector<LAT_LNG>> abstProfileLonLat;
    tagmodelAbstracted() {}
};

enum E_GEOTYPE
{
    E_GEOTYPE_POINT,
    E_GEOTYPE_LINE,
    E_GEOTYPE_POLYGON,
    E_GEOTYPE_MULITPOLYGON,
    E_GEOTYPE_MULITPOINT,
    E_GEOTYPE_MULITLINE
};

enum E_POITYPE
{
    E_POITYPE_NORMAL,
    E_POITYPE_RES
};

struct  tagGeoJsonInfo
{
    E_GEOTYPE type;
    std::vector<std::vector<LAT_LNG>> coordinates;
};

struct GeoJsonInfos
{
    E_POITYPE poitype;
    E_GEOTYPE type;
    LAT_LNG centerpt;
    int poiFrame;
    QString poiKey;
    QString poiKeyword;
    QString poiName;
    QString poiNameI18n;
    QStringList poiLabels;
    uint64_t poiid;
    QHash <QString , tagGeoJsonInfo> subItem;

    bool bNeedUpdate;
    GeoJsonInfos()
    {
    }
};

enum E_POI_RES_STATUS_TYPE
{
    E_POI_RES_STATUS_TYPE_FREE,
    E_POI_RES_STATUS_TYPE_LOCKED
};

struct poi_res_sim_timestamp{
    double sim_timestamp;
};

struct poi_res_status{
    LAT_LNG pos;
    std::unordered_map<QPair<UINT64,UINT64>, poi_res_sim_timestamp> m_subresoccupyagaentInfo;
};

struct PoiResInfos
{
    E_POI_RES_STATUS_TYPE statustype;
    QString res_poikeyword;
    UINT64 poiid;
    std::unordered_map <uint64_t, poi_res_status> m_subreses;
    std::list<QPair<UINT64,UINT64>> m_occupyAgentqueue;
    QPair<UINT64,UINT64> m_lst;
    std::unordered_map<QPair<UINT64,UINT64>, std::unordered_map<UINT64,poi_res_sim_timestamp>> m_agent_using_res_status;
    PoiResInfos()
    {
        statustype = E_POI_RES_STATUS_TYPE_FREE;
    }

    void update_subres_to_agent_record_list(const TYPE_ULID& subres_entityulid, const QPair<TYPE_ULID,TYPE_ULID>& agent_sensingmeid_pair, const double& sim_timestamp)
    {
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        //记录更新资源poi标记点 的 被agent感知域发现的状态，新增资源poi标记点 被哪些agent感知域添加发现事件
        auto subreses_itor = this->m_subreses.find(subres_entityulid);
        if(subreses_itor != this->m_subreses.end())
        {
            auto &_subresoccupyagaentInfo = subreses_itor->second.m_subresoccupyagaentInfo;
            auto _occupyInfo_itor = _subresoccupyagaentInfo.find(agent_sensingmeid_pair);
            if(_occupyInfo_itor != _subresoccupyagaentInfo.end())
            {
                _occupyInfo_itor->second.sim_timestamp = sim_timestamp;
            }
            else
            {
                _subresoccupyagaentInfo.insert(std::make_pair(agent_sensingmeid_pair, poi_res_sim_timestamp{sim_timestamp}));
            }
        }
    }

    void update_agent_to_subres_record_list(const TYPE_ULID& subres_entityulid, const QPair<TYPE_ULID,TYPE_ULID>& agent_sensingmeid_pair, const double& sim_timestamp)
    {
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        //同时新增记录agent感知域发现的该资源poi标记点 的列表，因为一个资源poi存在多个标记点，因此此处新增记录agent感知域发现的该资源poi标记点 的列表
        auto _agent_using_res_status_itor = this->m_agent_using_res_status.find(agent_sensingmeid_pair);
        if(_agent_using_res_status_itor != this->m_agent_using_res_status.end())
        {
            std::unordered_map<UINT64,poi_res_sim_timestamp> & res_tiem = _agent_using_res_status_itor->second;
            if(res_tiem.find(subres_entityulid) != res_tiem.end())
            {
                res_tiem.at(subres_entityulid).sim_timestamp = sim_timestamp;
            }
            else
            {
                res_tiem.insert(std::make_pair(subres_entityulid, poi_res_sim_timestamp{sim_timestamp}));
            }
        }
        else
        {
            std::unordered_map<UINT64,poi_res_sim_timestamp> res_tiem;
            res_tiem.insert(std::make_pair(subres_entityulid, poi_res_sim_timestamp{sim_timestamp}));
            this->m_agent_using_res_status.insert(std::make_pair(agent_sensingmeid_pair, std::move(res_tiem)));
        }
    }

    void remove_subres_to_agent_record_list(const TYPE_ULID& subres_entityulid, const QPair<TYPE_ULID,TYPE_ULID>& agent_sensingmeid_pair)
    {
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        //记录更新资源poi标记点 的 被agent感知域发现的状态，移除资源poi标记点 被哪些agent感知域移除发现事件
        auto subreses_itor = this->m_subreses.find(subres_entityulid);
        if(subreses_itor != this->m_subreses.end())
        {
            auto &_subresoccupyagaentInfo = subreses_itor->second.m_subresoccupyagaentInfo;
            auto _occupyInfo_itor = _subresoccupyagaentInfo.find(agent_sensingmeid_pair);
            if(_occupyInfo_itor != _subresoccupyagaentInfo.end())
            {
                _subresoccupyagaentInfo.erase(agent_sensingmeid_pair);
            }
        }
    }

    void remove_agent_to_subres_record_list(const TYPE_ULID& subres_entityulid, const QPair<TYPE_ULID,TYPE_ULID>& agent_sensingmeid_pair)
    {
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        //同时移除记录agent感知域发现的该资源poi标记点 的列表，因为一个资源poi存在多个标记点，因此此处移除记录agent感知域发现的该资源poi标记点 的列表
        auto _agent_using_res_status_itor = this->m_agent_using_res_status.find(agent_sensingmeid_pair);
        if(_agent_using_res_status_itor != this->m_agent_using_res_status.end())
        {
            std::unordered_map<UINT64,poi_res_sim_timestamp> & res_tiem = _agent_using_res_status_itor->second;
            auto res_tiem_itor = res_tiem.find(subres_entityulid);
            if(res_tiem_itor != res_tiem.end())
            {
                res_tiem.erase(res_tiem_itor);
            }

            //当agent感知域未存在发现该资源poi的任何标记点时，移除该资源poi 的 该agent感知域的记录列表
            if(res_tiem.empty())
            {
                this->m_agent_using_res_status.erase(_agent_using_res_status_itor);
            }
        }
    }

    bool is_agent_detect_pos_res(const QPair<TYPE_ULID,TYPE_ULID>& agent_sensingmeid_pair)
    {
        bool bAgent_subres_Detected = false;
        auto _res_using_status_itor = this->m_agent_using_res_status.find(agent_sensingmeid_pair);
        if(_res_using_status_itor != this->m_agent_using_res_status.end())
        {
            bAgent_subres_Detected = true;
        }

        bool bsubres_Agent_Detected = false;
        auto subreses_itor = this->m_subreses.begin();
        while(subreses_itor != this->m_subreses.end())
        {
            auto &_subresoccupyagaentInfo = subreses_itor->second.m_subresoccupyagaentInfo;
            auto _occupyInfo_itor = _subresoccupyagaentInfo.find(agent_sensingmeid_pair);
            if(_occupyInfo_itor != _subresoccupyagaentInfo.end())
            {
                bsubres_Agent_Detected = true;
                break;
            }
            subreses_itor++;
        }
        return bAgent_subres_Detected | bsubres_Agent_Detected;
    }

};


struct modelAbstractedInfo{
    modelAbstractedInfo(){};
    modelAbstractedInfo(const modelAbstractedInfo& other)
    {
        if(this == &other)
        {
            return;
        }
        m_lsthexidxlist = other.m_lsthexidxlist;
        m_lstpolygon = other.m_lstpolygon;
        m_lstsensor_direction_pitch = std::move(other.m_lstsensor_direction_azimuth);
        m_lstsensor_direction_azimuth = std::move(other.m_lstsensor_direction_azimuth);
        m_lstUpdateTimeStamp = other.m_lstUpdateTimeStamp;
    };

    modelAbstractedInfo(modelAbstractedInfo&& other)
    {
        if(this == &other)
        {
            return;
        }
        m_lsthexidxlist = std::move(other.m_lsthexidxlist);
        m_lstpolygon = std::move(other.m_lstpolygon);
        m_lstsensor_direction_pitch = std::move(other.m_lstsensor_direction_azimuth);
        m_lstsensor_direction_azimuth = std::move(other.m_lstsensor_direction_azimuth);
        m_lstUpdateTimeStamp = std::move(other.m_lstUpdateTimeStamp);
    };

    modelAbstractedInfo& operator=(const modelAbstractedInfo& other)
    {
        if(this == &other)
        {
            return *this;
        }
        m_lsthexidxlist = other.m_lsthexidxlist;
        m_lstpolygon = other.m_lstpolygon;
        m_lstsensor_direction_pitch = std::move(other.m_lstsensor_direction_azimuth);
        m_lstsensor_direction_azimuth = std::move(other.m_lstsensor_direction_azimuth);
        m_lstUpdateTimeStamp = other.m_lstUpdateTimeStamp;
        return *this;
    };

    modelAbstractedInfo& operator=(modelAbstractedInfo&& other)
    {
        if(this == &other)
        {
            return *this;
        }
        m_lsthexidxlist = std::move(other.m_lsthexidxlist);
        m_lstpolygon = std::move(other.m_lstpolygon);
        m_lstsensor_direction_pitch = std::move(other.m_lstsensor_direction_azimuth);
        m_lstsensor_direction_azimuth = std::move(other.m_lstsensor_direction_azimuth);
        m_lstUpdateTimeStamp = std::move(other.m_lstUpdateTimeStamp);
        return *this;
    };

    void setData(HEXIDX_ARRAY&& _lstHexidxlist, std::vector<transdata_param_seq_polygon>&& _lstpolygon, double &&_lstsensor_direction_pitch, double &&_lstsensor_direction_azimuth)
    {
        QWriteLocker locker(&m_data_mutex);
        m_lsthexidxlist = std::move(_lstHexidxlist);
        m_lstpolygon = std::move(_lstpolygon);
        m_lstsensor_direction_pitch = std::move(_lstsensor_direction_pitch);
        m_lstsensor_direction_azimuth = std::move(_lstsensor_direction_azimuth);
    };

    void getData(HEXIDX_ARRAY& _lstHexidxlist, std::vector<transdata_param_seq_polygon>& _lstpolygon, double &_lstsensor_direction_pitch, double &_lstsensor_direction_azimuth)
    {
        QWriteLocker locker(&m_data_mutex);
        _lstHexidxlist = std::move(m_lsthexidxlist);
        _lstpolygon = std::move(m_lstpolygon);
        _lstsensor_direction_pitch = std::move(m_lstsensor_direction_pitch);
        _lstsensor_direction_azimuth = std::move(m_lstsensor_direction_azimuth);
    };

    void clear()
    {
        QWriteLocker locker(&m_data_mutex);
        m_lsthexidxlist.clear();
        m_lstpolygon.clear();
    };

    void isNeedUpdate(TransTool *_pTransTool, const HEXIDX_ARRAY &h3indexlist,
                      const TYPE_ULID& instagentid,
                      const TYPE_ULID& sensingmedia_modsig_id,
                      const UINT16& field_media_id,
                      const TYPE_ULID& modsig_id,
                      const double& lat,
                      const double& lon,
                      const uint8_t &usage_type,
                      const int &slient_time_gap)
    {

        QWriteLocker locker(&m_data_mutex);
        bool bUpdate = false;
        if(h3indexlist.empty())
        {
            if(!this->m_lsthexidxlist.empty())
            {
                bUpdate = true;
            }
        }
        else
        {
            if(!this->m_lsthexidxlist.empty() && h3indexlist != this->m_lsthexidxlist)
            {
                bUpdate = true;
            }
        }

        if(bUpdate)
        {
            _pTransTool->transmitSensorData(instagentid,
                                            sensingmedia_modsig_id,
                                            field_media_id,
                                            modsig_id,
                                            lat,
                                            lon,
                                            m_lsthexidxlist,
                                            m_lstpolygon,
                                            m_lstsensor_direction_pitch,
                                            m_lstsensor_direction_azimuth,
                                            nullptr,
                                            usage_type,
                                            slient_time_gap,
                                            nullptr);

            m_lsthexidxlist.clear();
            m_lstpolygon.clear();
        }
    }
    TIMESTAMP_TYPE m_lstUpdateTimeStamp;
private:
    QReadWriteLock m_data_mutex;
    HEXIDX_ARRAY m_lsthexidxlist;
    std::vector<transdata_param_seq_polygon> m_lstpolygon;
    double m_lstsensor_direction_pitch = 0;
    double m_lstsensor_direction_azimuth = 0;
};

enum E_CONFLICT_TYPE:UINT8
{
    E_CONFLICT_TYPE_UNKOWN,
    E_CONFLICT_TYPE_NEED_DEAL,
    E_CONFLICT_TYPE_DEALED
};
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


#include "basedatadriver.h"
#include "httpserver/dto/AgentDto.hpp"
enum E_EVENT_PROCESS_TYPE
{
    E_EVENT_PROCESS_TYPE_EVENT,
    E_EVENT_PROCESS_TYPE_ACTION,
    E_EVENT_PROCESS_TYPE_CRITERION,
    E_EVENT_PROCESS_TYPE_ACTION_MANAGER,
    E_EVENT_PROCESS_TYPE_SCRIPT,
    E_EVENT_PROCESS_TYPE_SCRIPT_ACTION,
    E_EVENT_PROCESS_TYPE_HTTP_INPUT,
    E_EVENT_PROCESS_TYPE_HEARTBEAT,
    E_EVENT_PROCESS_TYPE_COMMSNR,
    E_EVENT_PROCESS_TYPE_REFRESHEDGE,
    E_EVENT_PROCESS_TYPE_SIMPARAMS,
    E_EVENT_PROCESS_TYPE_COMMSTACKSENDFRAME,
    E_EVENT_PROCESS_TYPE_PATTERNCREATEINSTANCE,
    E_EVENT_PROCESS_TYPE_PATTERNCREATEINSTANCE_EX,
    E_EVENT_PROCESS_TYPE_OODA_UPDATE,
    E_EVENT_PROCESS_TYPE_COSTOMMSGFRAME,
    E_EVENT_PROCESS_TYPE_ECALPUBLISH_COSTOMMSG,
    E_EVENT_PROCESS_TYPE_ECAL_PUBLISH,
    E_EVENT_PROCESS_TYPE_ECAL_COMMSTACK_FRAME,
    E_EVENT_PROCESS_TYPE_SYNCBINARYDATA,
};

struct tagEventProcessItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    UINT64 instagent_id;
    EVENT_KEY_TYPE eventtitle;
    BaseDataDriver::tagEventItem  eventitem;
    /////////////////////////////////////////////////////
    eventparam::event_param_action_call m_actionparam;
    /////////////////////////////////////////////////////
    UINT64 event_id;
    eventparam::event_param_set_speed pset_speed;
};


#pragma pack(1)
struct tagEventDealItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    UINT64 instagent_id;
    EVENT_KEY_TYPE eventtitle;
    BaseDataDriver::tagEventItem  eventitem;
};
#pragma pack()

struct tagEventHttpInputItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    E_DATA_TYPE eDataType;
    QJsonObject inputjsonobj;
    std::string inputjsonstr;
    UINT64 agentid;
    UINT64 http_actioncmd_seq = 0;
};

struct tagEventHeartBeatItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    TIMESTAMP_TYPE m_iTimeout;
};

struct tagEventPatternCreateInstanceItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    QString patternsig;
    UINT64 agentid;
    QJsonObject usingpatterndata;
    QJsonObject uisngagentdata;
    QString agentkey;
};


struct tagEventCommStackSendFrameItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    QString agentIdSnd;
    QString agentIdRcv;
    QString cmmstkUsage;
    QString engineKeyedName;
    QString frameHexTxt;
    uint64_t i_frame_timestamp;
    float ber;
    float fer;
};


struct tagEventCostomMsgFrameItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    INT32 messagecode;
    UINT64 agentId;
    std::vector<std::tuple<UINT32, std::string, std::string>> elements;

    msg::CustomTransInfo::msg_Agent_Trans_Array m_custom_info;
};

struct tagEventEcalFrameItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
};

#endif // EVENTDRIVER_H
