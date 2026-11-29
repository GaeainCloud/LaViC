#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableView>
#include "listviewwgt.h"

#include "GaeaComm.h"
#include "proto/protoc/CommStackFrameElement.pb.h"
#include "proto/protoc/DebugInfo.pb.h"


#include <qtpropertybrowser.h>
#include <qtpropertymanager.h>
#include <qtvariantproperty.h>
#include <qttreepropertybrowser.h>


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE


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


struct tagTable
{
    QTableView *m_tableView_;
    MyTableModel *m_model_;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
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

    void subscribe_debuginfos_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::DebugInfo::msg_Debug_Info_Array *pData);

private:
    void sensingconnections_display();
    void targetinfomation_display();
    void edgeinfomation_display();
    void targethandinginfomation_display();
    void agents_display();
    void simparams_display();
    void iffcode_display();
    void frametext_display();

    tagTable * append_debugtable(const UINT64& agentid);
    tagTable * get_debugtable(const UINT64& agentid);

signals:
    void update_sensingconnections_sig(const gaeacomm::SensingConnection& src);
    void update_targetinfomation_sig(const gaeacomm::TargetInformationBase_ex& src);
    void update_edgeinfomation_sig(const gaeacomm::EdgeInformation& src);
    void update_targethanding_sig(const TARGETHANDING_KEY& src);
    void update_agent_sig(const UINT64& src);
    void update_simparams_sig();
    void update_iffcode_sig(const std::string& src);
    void update_frametext_sig(const QString &agentIdSnd,
                              const QString &agentIdRcv,
                              const QString &cmmstkUsage,
                              const QString &engineKeyedName,
                              const QString &frameHexTxt,
                              const QString &frameHexTxtori);
    void update_debug_sig(const INT32& messagecode,
                          const UINT64& agentid,
                          const UINT64& timestamp,
                          const double &sim_time,
                          const QString& doeconfigsig,
                          const QString& doeinstsignature,
                          const QString& contentstr,
                          QHash<QString, QString> contentmap);

    void update_debug_sig_ex(::msg::DebugInfo::msg_Debug_Info_Array* messagecode);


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

    void update_debug_slot_ex(msg::DebugInfo::msg_Debug_Info_Array *data);

    void update_debug_slot(const INT32& messagecode,
                           const UINT64& agentid,
                           const UINT64& timestamp,
                           const double &sim_time,
                           const QString& doeconfigsig,
                           const QString& doeinstsignature,
                           const QString& contentstr,
                           QHash<QString, QString> contentmap);

    void select_row_slot(const QModelIndex &index);
    void currentChanged_slot(int index);
private:
    Ui::MainWindow *ui;
private:

    void append_property(QVector<QtVariantProperty *> &_property_dic,
                         QStringList &headerlabels,
                         QtVariantProperty *groupItem,
                         const QString& title);

    void update_debuginf_property(const UINT64& agentid, const int &_messagecode);
private:
    QTableView *m_tableView_sensingconnections;
    MyTableModel *m_model_sensinconnections;

    QVector<QtVariantProperty *> m_property_sensingconnections;

    QTableView *m_tableView_targetinfomation;
    MyTableModel *m_model_targetinfomation;
    QVector<QtVariantProperty *> m_property_targetinfomation;

    QTableView *m_tableView_edgeinfomation;
    MyTableModel *m_model_edgeinfomation;
    QVector<QtVariantProperty *> m_property_edgeinfomation;

    QTableView *m_tableView_targethanding;
    MyTableModel *m_model_targethanding;
    DataSrcItemDelegate *m_pDataSrcItemDelegate_targethanding;
    QVector<QtVariantProperty *> m_property_targethanding;


    QTableView *m_tableView_agent;
    MyTableModel *m_model_agent;
    DataSrcItemDelegate *m_pDataSrcItemDelegate_agent;
    QVector<QtVariantProperty *> m_property_agent;


    QTableView *m_tableView_simparam;
    MyTableModel *m_model_simparam;
    QVector<QtVariantProperty *> m_property_simparam;


    QTableView *m_tableView_iffcode;
    MyTableModel *m_model_iffcode;
    DataSrcItemDelegate *m_pDataSrcItemDelegate_iffcode;
    QVector<QtVariantProperty *> m_property_iffcode;


    QTableView *m_tableView_frametext;
    MyTableModel *m_model_frametext;
    DataSrcItemDelegate *m_pDataSrcItemDelegate_frametext;
    QVector<QtVariantProperty *> m_property_frametext;


    QTabWidget *m_tabWidget;
    std::unordered_map<EVENT_KEY_TYPE, UINT32> m_dataindex_sensingconnections;

    std::unordered_map<TARGET_KEY, UINT32> m_dataindex_targetinformation;

    std::unordered_map<EDGE_KEY, UINT32> m_dataindex_edgeinformation;

    std::unordered_map<TARGETHANDING_KEY, UINT32> m_dataindex_targethandings;
    std::unordered_map<UINT64, UINT32> m_dataindex_agents;
    std::unordered_map<std::string, UINT32> m_dataindex_iffcodes;

    std::unordered_map<FRAMETEXT_KEY_TYPE, UINT32> m_dataindex_frametext;


    COMM_CHANNEL_INFO m_subscribe_channel_comm_stack_recv_from_commclusterservice;


    COMM_CHANNEL_INFO m_subscribe_channel_debug_infos;


    std::unordered_map<UINT64, tagTable> m_debugtables;
    QVector<QtVariantProperty *> m_property_debug;

    QtTreePropertyBrowser * m_pQtTreePropertyBrowser;


    QtVariantPropertyManager *m_pVarManager;
    std::unordered_map<int,std::unordered_map<QString, QtVariantProperty*>> m_property_dic;

    QtVariantProperty * m_debug_groupitem1;
    QtVariantProperty * m_debug_groupitem2;
    QtVariantProperty * m_debug_groupitem3;

    std::unordered_map<int, std::tuple<UINT64,QWidget*>> m_debug_wgt;
    std::unordered_map<UINT64,std::unordered_map<int, QHash<QString, QString>>> m_debug_infomap;


    UINT64 m_show_debug_agentid;

    QWidget* m_cur_select_tableview;
    std::unordered_map<QWidget* ,std::tuple<int, QtVariantProperty *>> m_select_row;
};
#endif // MAINWINDOW_H
