#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#ifdef defined(Q_OS_LINUX)

#include <QObject>
#include <ncurses.h>
#include "ConsoleTable.h"
#include "GaeaComm.h"
#include "proto/protoc/CommStackFrameElement.pb.h"

typedef struct frametext_key_type
{
    TYPE_ULID sendid;
    TYPE_ULID recvid;
    std::string cmmstkUsage;
    std::string engineKeyedName;
}FRAMETEXT_KEY_TYPE;


namespace std {
template <>
struct hash<FRAMETEXT_KEY_TYPE> {
    size_t operator()(const FRAMETEXT_KEY_TYPE& p)const {
        return std::hash<TYPE_ULID>()(p.sendid)
               ^ (std::hash<TYPE_ULID>()(p.recvid))
               ^ (std::hash<std::string>()(p.cmmstkUsage))
               ^ (std::hash<std::string>()(p.engineKeyedName));
    }
};

template <>
struct equal_to<FRAMETEXT_KEY_TYPE> {
    bool operator()(const FRAMETEXT_KEY_TYPE& left, const FRAMETEXT_KEY_TYPE& right) const {
        return std::tie(left.sendid, left.recvid, left.cmmstkUsage, left.engineKeyedName) == std::tie(right.sendid, right.recvid, right.cmmstkUsage, right.engineKeyedName);
    }
};
};

class MainWindow
{
public:
    MainWindow();
    ~MainWindow();

    void change(int win);
    void init();

    void subscribe_updateSensingGraph_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection_array *pData);
    void subscribe_updateTargetInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pData);
    void subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation_array *pData);
    void subscribe_TargetHandingInformation_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pData);
    void subscribe_TargetHandingInformation_threatstatus_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pData);
    void subscribe_TargetHandingInformation_agentdetect_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pData);
    void subscribe_TargetHandingInformation_followagent_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pData);
    void subscribe_TargetHandingInformation_cognitiveplugin_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pData);

    void subscribe_Agent_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo_array *pData);
    void subscribe_Agent_location_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation_array *pData);


    void subscribe_updateSensingGraph_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection *pData);
    void subscribe_updateTargetInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase *pData);
    void subscribe_TargetHandingInformation_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pData);
    void subscribe_TargetHandingInformation_threatstatus_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pData);
    void subscribe_TargetHandingInformation_agentdetect_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pData);
    void subscribe_TargetHandingInformation_followagent_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pData);
    void subscribe_TargetHandingInformation_cognitiveplugin_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pData);
    void subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData);

    void subscribe_Agent_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo *pData);
    void subscribe_Agent_location_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation *pData);


    void subscribe_Simparams_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SimParams *pData);
    void subscribe_Iffcode_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_Iffcode *pData);

    void subscribe_frametext_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pData);


private:
    void sensingconnections_display();
    void targetinfomation_display();
    void edgeinfomation_display();
    void targethandinginfomation_display();
    void agents_display();
    void simparams_display();
    void iffcode_display();
    void frametext_display();

    void initwidgets();
private slots:
    void update_sensingconnections_slot(const gaeacomm::SensingConnection& src);
    void update_targetinfomation_slot(const gaeacomm::TargetInformationBase_ex& src);
    void update_edgeinfomation_slot(const gaeacomm::EdgeInformation& src);
    void update_targethanding_slot(const TARGETHANDING_KEY& src);
    void update_agent_slot(const UINT64& src);
    void update_simparams_slot();
    void update_iffcode_slot(const std::string& src);

    void update_frametext_slot(const QString &agentIdSnd,
                               const QString &agentIdRcv,
                               const QString &cmmstkUsage,
                               const QString &engineKeyedName,
                               const QString &frameHexTxt,
                               const QString &frameHexTxtori);

private:

    Window *m_win;
    ConsoleTable *m_model_sensinconnections;

    ConsoleTable *m_model_targetinfomation;

    ConsoleTable *m_model_edgeinfomation;

    ConsoleTable *m_model_targethanding;


    ConsoleTable *m_model_agent;


    ConsoleTable *m_model_simparam;


    ConsoleTable *m_model_iffcode;


    ConsoleTable *m_model_frametext;


    std::unordered_map<EVENT_KEY_TYPE, UINT32> m_dataindex_sensingconnections;

    std::unordered_map<TARGET_KEY, UINT32> m_dataindex_targetinformation;

    std::unordered_map<EDGE_KEY, UINT32> m_dataindex_edgeinformation;

    std::unordered_map<TARGETHANDING_KEY, UINT32> m_dataindex_targethandings;
    std::unordered_map<UINT64, UINT32> m_dataindex_agents;
    std::unordered_map<std::string, UINT32> m_dataindex_iffcodes;

    std::unordered_map<FRAMETEXT_KEY_TYPE, UINT32> m_dataindex_frametext;


    COMM_CHANNEL_INFO m_subscribe_channel_comm_stack_recv_from_commclusterservice;

    int m_show_table;

};
#endif
#endif // MAINWINDOW_H
