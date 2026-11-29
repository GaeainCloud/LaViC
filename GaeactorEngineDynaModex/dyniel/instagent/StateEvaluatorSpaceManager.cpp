#include "StateEvaluatorSpaceManager.h"
#include "InstagentGlobals.h"
namespace iagnt {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
StateEvaluatorSpaceManager::StateEvaluatorSpaceManager(QObject *parent)
    :QObject(nullptr)
{
}

StateEvaluatorSpaceManager::~StateEvaluatorSpaceManager()
{
    clear();
}

void iagnt::StateEvaluatorSpaceManager::init()
{
    EvaluatorKeys keys;
    std::string str_default ="0";
    double d_default = 0.0;

    this->createSpaces(keys.key_fbb_alon, d_default);
    this->createSpaces(keys.key_fbb_alat, d_default);
    this->createSpaces(keys.key_fbb_ahgt, d_default);
    this->createSpaces(keys.key_fbb_abdist, d_default);
    this->createSpaces(keys.key_fbb_aref, str_default);
    this->createSpaces(keys.key_fbb_asimtime, d_default);
    this->createSpaces(keys.key_fbb_aid, str_default);
    this->createSpaces(keys.key_fbb_usage, str_default);
    this->createSpaces(keys.key_fbb_modsig, str_default);
    this->createSpaces(keys.key_fbb_field, str_default);

    this->createSpaces(keys.key_fbb_poi_key, str_default);
    this->createSpaces(keys.key_fbb_bid, str_default);

    this->createSpaces(keys.key_fbb_blon, d_default);
    this->createSpaces(keys.key_fbb_blat, d_default);
    this->createSpaces(keys.key_fbb_bhgt, d_default);
    this->createSpaces(keys.key_fbb_bref, str_default);
    this->createSpaces(keys.key_fbb_bsimtime, d_default);

    this->createSpaces(keys.key_fbb_event_type, d_default);
    this->createSpaces(keys.key_fbb_event_timestamp, d_default);

    this->createSpaces(keys.key_fbb_a_sensingid, str_default);

    this->createSpaces(keys.key_fbb_self_id, str_default);
    this->createSpaces(keys.key_fbb_self_iffcode, str_default);
    this->createSpaces(keys.key_fbb_a_iffcode, str_default);
    this->createSpaces(keys.key_fbb_b_iffcode, str_default);

    this->createSpaces(keys.key_fbb_sensorulidType, d_default);
    this->createSpaces(keys.key_fbb_entityulidType, d_default);
}

void StateEvaluatorSpaceManager::reset()
{
    EvaluatorKeys keys;
    std::string str_default ="0";
    double d_default = 0.0;

    this->updateEvaluatorSpace(keys.key_fbb_alon, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_alat, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_ahgt, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_abdist, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_aref, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_asimtime, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_aid, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_usage, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_modsig, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_field, str_default);

    this->updateEvaluatorSpace(keys.key_fbb_poi_key, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_bid, str_default);

    this->updateEvaluatorSpace(keys.key_fbb_blon, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_blat, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_bhgt, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_bref, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_bsimtime, d_default);

    this->updateEvaluatorSpace(keys.key_fbb_event_type, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_event_timestamp, d_default);

    this->updateEvaluatorSpace(keys.key_fbb_a_sensingid, str_default);

    this->updateEvaluatorSpace(keys.key_fbb_self_id, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_self_iffcode, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_a_iffcode, str_default);
    this->updateEvaluatorSpace(keys.key_fbb_b_iffcode, str_default);

    this->updateEvaluatorSpace(keys.key_fbb_sensorulidType, d_default);
    this->updateEvaluatorSpace(keys.key_fbb_entityulidType, d_default);
}

void StateEvaluatorSpaceManager::clear()
{
    QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
    auto itor = m_EvaluatorSpaceRefList.begin();
    while(itor != m_EvaluatorSpaceRefList.end())
    {
        StateEvaluatorSpace* pKernelStateEvaluatorSpace = std::get<0>(itor->second);
        if(pKernelStateEvaluatorSpace)
        {
            delete pKernelStateEvaluatorSpace;
        }
        itor++;
    }
    m_EvaluatorSpaceRefList.clear();
}

StateEvaluatorSpace *iagnt::StateEvaluatorSpaceManager::getEvaluatorSpaceRefPtr_or_null(const QString &statename)
{
    StateEvaluatorSpace * pEvaluatorSpacePtr = nullptr;
    QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
    if(m_EvaluatorSpaceRefList.find(statename) != m_EvaluatorSpaceRefList.end())
    {
        pEvaluatorSpacePtr = std::get<0>(m_EvaluatorSpaceRefList[statename]);
    }
    return pEvaluatorSpacePtr;
}

void StateEvaluatorSpaceManager::updateDataFromEvaluatorSpaceRefValid()
{
    QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
    auto itor = m_EvaluatorSpaceRefList.begin();
    while(itor != m_EvaluatorSpaceRefList.end())
    {
        StateEvaluatorSpace* pKernelStateEvaluatorSpace = std::get<0>(itor->second);
        if(pKernelStateEvaluatorSpace)
        {
            pKernelStateEvaluatorSpace->setValid(true);
        }
        itor++;
    }
}
#endif
}


