#include "cgntviff_transponder.h"
#include "GaeaComm.h"
cgntviff_transponder::cgntviff_transponder(QObject *parent)
    : cgntv::CognitiveIFFBase(parent)
{
    load_config_from_json(this->plugin_name());
    load_evidences();
}

cgntviff_transponder::~cgntviff_transponder()
{
}

cgntv::CognitiveIFFBase *cgntviff_transponder::create_plugin(QObject *parent)
{
    cgntviff_transponder* t(new cgntviff_transponder(parent));
    return t;
}

cgntv::CognitiveIFFResultType cgntviff_transponder::assess_iff_result(const quint64 &agent_a_id,
                                                                      const QString& target_fusion_id,
                                                                      QStringList &evidences_in_support,
                                                                      QStringList &evidences_against,
                                                                      QStringList &assumptions)
{
    QString evidence_passed = "IFF Query Passed.";
    QString evidence_failed = "IFF Query Failed.";
    QString evidence_Unknown = "IFF Query Unknown.";


#ifdef USING_TRANS_BY_ECAL
    int headsize = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
    auto targethandinglist = target_fusion_id.mid(headsize, target_fusion_id.size() - headsize).split("_");
    std::optional<gaeacomm::E_THREAT_STATUS>  bthreat = gaeacomm::GaeaComm::getInstance().conn_channel().getTargetHandingThreadStatus(targethandinglist.at(0).toULongLong(), targethandinglist.at(1).toULongLong());
#else
    // check the
    std::optional<gaeacomm::E_THREAT_STATUS> bthreat = gaeacomm::GaeaComm::getInstance().conn_graph().get_handing_id_key_threat_status(target_fusion_id);
#endif

    if(bthreat.has_value())
    {
        if(bthreat.value() == gaeacomm::E_THREAT_STATUS_THREAT)
        {
            evidences_in_support.push_back(evidence_failed);
            return cgntv::CognitiveIFF_THREAT;
        }
        else if(bthreat.value() == gaeacomm::E_THREAT_STATUS_NOTHREAT)
        {
            evidences_in_support.push_back(evidence_passed);
            return cgntv::CognitiveIFF_NONTHREAT;
        }
        else if(bthreat.value() == gaeacomm::E_THREAT_STATUS_UNKNOWN)
        {
            evidences_in_support.push_back(evidence_Unknown);
            return cgntv::CognitiveIFF_UNKNOWN;
        }
    }

    return cgntv::CognitiveIFF_UNKNOWN;
}

QString cgntviff_transponder::plugin_name()
{
    return native_plugin_name_;
}
