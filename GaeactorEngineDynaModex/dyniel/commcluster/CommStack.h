#ifndef COMMSTACK_H
#define COMMSTACK_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "CommClusterPlugins.h"
#include "CommStackGlobals.h"
#include "concurrentqueue.h"
#include "CommStackSettings.h"

#include "commcluster_export_globals.h"

namespace cmmstk {

typedef std::function<void (const cmmstk::CommStackFrameElement &)> comm_stack_frame_to_send_callback;

typedef std::function<void (const cmmstk::CommStackFrameElement &)> comm_stack_frame_to_route_callback;

class COMMCLUSTER_EXPORT CommStack : public QObject
{
    Q_OBJECT
public:
    explicit CommStack(QObject *parent = nullptr);
    virtual ~CommStack();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    CommStackAgentIdType comm_stack_agent_id() const;
    void set_comm_stack_agent_id(const CommStackAgentIdType &newComm_stack_agent_id);

    CommStackUsage comm_stack_usage() const;
    void set_comm_stack_usage(CommStackUsage newComm_stack_usage);

public:

    /**
     * @brief enqueue_app2datalink_from_agent
     * 协议栈外部从Agent发送来报文输入队列入口
     * @param frameElement
     */
    void enqueue_app2datalink_from_agent(const CommStackFrameElement& frameElement);

    /**
     * @brief enqueue_nwk2datalink_from_commstk
     * 协议栈外部从其他协议栈发送来报文输入队列入口
     * @param frameElement
     */
    void enqueue_nwk2datalink_from_commstk(const CommStackFrameElement& frameElement);

public:

    /**
     * @brief enqueue_datalink2app_among_commstks
     * 协议栈底层数据链路协议上浮目标到app进而发送转发给Agent的报文队列
     * @param frameElement
     */
    void enqueue_datalink2app_among_commstks(const CommStackFrameElement& frameElement);

    /**
     * @brief enqueue_datalink2nwk_among_commstks
     * 协议栈底层数据链路协议上浮目标到nwk进而发送转发给其他协议栈的报文队列
     * @param frameElement
     */
    void enqueue_datalink2nwk_among_commstks(const CommStackFrameElement& frameElement);

public:

    /**
     * @brief process_app2datalink_frame_queue
     * 将Agent发送来的应用层的报文传递给底层数据链路层，进而将链路层的报文传递给其他的CommStack
     */
    void process_app2datalink_frame_queue();

    /**
     * @brief process_datalink2app_frame_queue
     * 将从底层接收到的协议上浮到应用层交个Agent进一步处理
     */
    void process_datalink2app_frame_queue();

    /**
     * @brief process_nwk2datalink_frame_queue
     * 网络层到数据链路层直接路由处理
     */
    void process_nwk2datalink_frame_queue();
    void process_datalink2nwk_frame_queue();

public:

    void commStackSend2Agent(const CommStackFrameElement& frameElement);

    void set_comm_stack_frame_to_send_callback(comm_stack_frame_to_send_callback _comm_stack_frame_to_send_callback);


    void commStackRoute2Agent(const CommStackFrameElement& frameElement);
    void set_comm_stack_frame_to_route_callback(comm_stack_frame_to_route_callback _comm_stack_frame_to_route_callback);
private:

    /**
     * @brief comm_stack_agent_id_
     * 通常是通信协议栈的ID，一般与某一个agent的Id一致
     */
    CommStackAgentIdType comm_stack_agent_id_;

    /**
     * @brief comm_stack_usage_
     * 一个实例Agent可以有多个通信协议栈实例，共享同一个agentId，但是他们的协议栈端口不同
     */
    CommStackUsage comm_stack_usage_;

private:

    CommStackSettings comm_stack_settings_;

private:

    QStringList layerapp_signatures_;
    std::unordered_map<QString, CommStack4ApplicationBase*>  layers_application_;

    QStringList layertsf_signatures_;
    std::unordered_map<QString, CommStack3TransferBase*   >  layers_transfer_   ;

    QStringList layernwk_signatures_;
    std::unordered_map<QString, CommStack2NetworkBase*    >  layers_network_    ;

    QStringList layerdlk_signatures_;
    std::unordered_map<QString, CommStack1DataLinkBase*   >  layers_datalink_   ;

private:
    /**
     * @brief input_frame_queue
     * 输入帧队列，用于将应用层的数据逐步传输过数据链路层，然后将报文投递到目标Instagent的datalink的协议栈上
     *
     *   +--------------------------------+                    +--------------------------------+
     *   |           GaeactorHub          |                    |         GaeactorHub            |
     *   | commstack_send(<FRAME>)        |                    |    (<FRAME>)CommStackReceiver  |
     *   |                   |            |                    |            |                   |
     *   |                   |            |                    |            |                   |
     *   |                   |            |                    |            |                   |
     *   +-------------------|------------+                    +------------|-------------------+
     *                       |                                              |
     *                     [IPC]                                          [IPC]
     *                       |                                              ^
     *                       V                                              |
     *           +-----------+----------+                       +-----------+----------+
     *           |  CommClusterService  |                       |  CommClusterService  |
     *           +----------------------+                       +----------------------+
     *               <AgentId, Usage>                               <AgentId, Usage>
     *           ------ application -----                       ------ application -----
     *           -------- transfer ------                       -------- transfer ------
     *           -------- network -------                       -------- network -------
     *           -------- datalink ------                       -------- datalink ------
     *           ------------|-----------                       ------------|-----------
     *                       |                                              ^
     *                       V                                              |
     *            app2datalink_frame_queue                       datalink2app_frame_queue
     *                       |                                              ^
     *                       V                                              |
     *                       >>>>> --------------- IPC ---------------- >>>>>
     *                                 Inter Process Communications
     *
     */
    moodycamel::ConcurrentQueue<cmmstk::CommStackFrameElement> app2datalink_frame_queue;

    /**
     * @brief output_frame_queue
     * 输出帧队列，用于将数据链路层数据释放给应用层，然后在通过进程间通信传输出去给Agent
     * 示意图参见上面的路径图
     */
    moodycamel::ConcurrentQueue<cmmstk::CommStackFrameElement> datalink2app_frame_queue;

    /**
     * @brief nwk2datalink_frame_queue
     * 网络层到数据链路层路由逻辑
     */
    moodycamel::ConcurrentQueue<cmmstk::CommStackFrameElement> nwk2datalink_frame_queue;
    moodycamel::ConcurrentQueue<cmmstk::CommStackFrameElement> datalink2nwk_frame_queue;



    comm_stack_frame_to_send_callback m_comm_stack_frame_to_send_callback;

    comm_stack_frame_to_route_callback m_comm_stack_frame_to_route_callback;
};

}



#endif // COMMSTACK_H
