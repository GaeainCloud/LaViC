#include "CommStack.h"
#include "CommClusterCommon.h"
#include "CommClusterFactory.h"

#define DELETELATER_CONTAINER_UNORDER_MAP(_CONTAINER) \
{\
        auto itor = _CONTAINER.begin();\
        while(itor != _CONTAINER.end())\
    {\
            if(itor->second)\
        {\
                delete itor->second;\
                /*itor->second->deleteLater();*/\
        }\
            itor++;\
    }\
        _CONTAINER.clear();\
}

namespace cmmstk {

CommStack::CommStack(QObject *parent)
    : QObject{parent}
    ,m_comm_stack_frame_to_send_callback(nullptr)
    ,m_comm_stack_frame_to_route_callback(nullptr)
{

}

CommStack::~CommStack()
{
    DELETELATER_CONTAINER_UNORDER_MAP(this->layers_application_);
    DELETELATER_CONTAINER_UNORDER_MAP(this->layers_transfer_);
    DELETELATER_CONTAINER_UNORDER_MAP(this->layers_network_);
    DELETELATER_CONTAINER_UNORDER_MAP(this->layers_datalink_);

    this->layerapp_signatures_.clear();
    this->layertsf_signatures_.clear();
    this->layernwk_signatures_.clear();
    this->layerdlk_signatures_.clear();
}

void CommStack::from_json(const QJsonObject& jo) {
    this->comm_stack_settings_.from_json(jo);
    this->layerapp_signatures_.clear();
    this->layertsf_signatures_.clear();
    this->layernwk_signatures_.clear();
    this->layerdlk_signatures_.clear();
    for (auto layerSignature : this->comm_stack_settings_.comStackLayerSignatures) {

        // get layer
        auto layer = this->comm_stack_settings_.comStackLayers[layerSignature];

        // get layer plugin name
        auto layerPluginName = layer.first;
        auto layerSettings = layer.second;
        auto layerType = cmmstk::CommClusterCommon::get_plugin_type(layerPluginName);
        // e.g. layerType = "cmmstk1dlk"
        if (layerType == "cmmstk1dlk") {
            //std::cout<<"create "<<layerPluginName.toStdString()<<std::endl;
            auto layerDatalink = CommClusterFactory::build_cmmstk1dlk_or_null(layerPluginName);
            layerDatalink->initialize();
            layerDatalink->setSettings(layerSettings);
            layerDatalink->bind_comm_stack(this);
            this->layers_datalink_.insert(std::make_pair(layerSignature, layerDatalink));
            this->layerdlk_signatures_.append(layerSignature);
        } else if (layerType == "cmmstk2nwk") {
            //std::cout<<"create "<<layerPluginName.toStdString()<<std::endl;
            auto layerNetwork = CommClusterFactory::build_cmmstk2nwk_or_null(layerPluginName);
            layerNetwork->initialize();
            layerNetwork->setSettings(layerSettings);
            layerNetwork->bind_comm_stack(this);
            this->layers_network_.insert(std::make_pair(layerSignature, layerNetwork));
            this->layernwk_signatures_.append(layerSignature);
        } else if (layerType == "cmmstk3tsf") {
            //std::cout<<"create "<<layerPluginName.toStdString()<<std::endl;
            auto layerTransfer = CommClusterFactory::build_cmmstk3tsf_or_null(layerPluginName);
            layerTransfer->initialize();
            layerTransfer->setSettings(layerSettings);
            layerTransfer->bind_comm_stack(this);
            this->layers_transfer_.insert(std::make_pair(layerSignature, layerTransfer));
            this->layertsf_signatures_.append(layerSignature);
        } else if (layerType == "cmmstk4app") {
            //std::cout<<"create "<<layerPluginName.toStdString()<<std::endl;
            auto layerApplication = CommClusterFactory::build_cmmstk4app_or_null(layerPluginName);
            layerApplication->initialize();
            layerApplication->setSettings(layerSettings);
            layerApplication->bind_comm_stack(this);
            this->layers_application_.insert(std::make_pair(layerSignature, layerApplication));
            this->layerapp_signatures_.append(layerSignature);
        }

    }
}

void CommStack::to_json(QJsonObject& jo) {
    this->comm_stack_settings_.to_json(jo);

    QJsonArray comStackLayersJa;
    for (auto layerapp_signature : this->layerapp_signatures_) {
        auto layerapp = this->layers_application_[layerapp_signature];
        auto layerappPluginName = layerapp->plugin_name();
        auto layerappSettings = layerapp->settings();
        QJsonObject layerobject;
        layerobject["layerSignature"] = layerapp_signature;
        layerobject["pluginName"] = layerappPluginName;
        layerobject["pluginSettings"] = aos::AosKernelCommon::json_object_to_string(layerappSettings);
        comStackLayersJa.append(layerobject);
    }
    for (auto layertsf_signature : this->layertsf_signatures_) {
        auto layertsf = this->layers_transfer_[layertsf_signature];
        auto layertsfPluginName = layertsf->plugin_name();
        auto layertsfSettings = layertsf->settings();
        QJsonObject layerobject;
        layerobject["layerSignature"] = layertsf_signature;
        layerobject["pluginName"] = layertsfPluginName;
        layerobject["pluginSettings"] = aos::AosKernelCommon::json_object_to_string(layertsfSettings);
        comStackLayersJa.append(layerobject);
    }
    for (auto layernwk_signature : this->layernwk_signatures_) {
        auto layernwk = this->layers_network_[layernwk_signature];
        auto layernwkPluginName = layernwk->plugin_name();
        auto layernwkSettings = layernwk->settings();
        QJsonObject layerobject;
        layerobject["layerSignature"] = layernwk_signature;
        layerobject["pluginName"] = layernwkPluginName;
        layerobject["pluginSettings"] = aos::AosKernelCommon::json_object_to_string(layernwkSettings);
        comStackLayersJa.append(layerobject);
    }
    for (auto layerdlk_signature : this->layerdlk_signatures_) {
        auto layerdlk = this->layers_datalink_[layerdlk_signature];
        auto layerdlkPluginName = layerdlk->plugin_name();
        auto layerdlkSettings = layerdlk->settings();
        QJsonObject layerobject;
        layerobject["layerSignature"] = layerdlk_signature;
        layerobject["pluginName"] = layerdlkPluginName;
        layerobject["pluginSettings"] = aos::AosKernelCommon::json_object_to_string(layerdlkSettings);
        comStackLayersJa.append(layerobject);
    }
    jo["comStackLayers"] = comStackLayersJa;
    
}

CommStackAgentIdType CommStack::comm_stack_agent_id() const
{
    return comm_stack_agent_id_;
}

void CommStack::set_comm_stack_agent_id(const CommStackAgentIdType &newComm_stack_agent_id)
{
    comm_stack_agent_id_ = newComm_stack_agent_id;
}

CommStackUsage CommStack::comm_stack_usage() const
{
    return comm_stack_usage_;
}

void CommStack::set_comm_stack_usage(CommStackUsage newComm_stack_usage)
{
    comm_stack_usage_ = newComm_stack_usage;
}

void CommStack::enqueue_app2datalink_from_agent(const CommStackFrameElement &frameElement)
{
    app2datalink_frame_queue.enqueue(frameElement);
}

void CommStack::enqueue_nwk2datalink_from_commstk(const CommStackFrameElement &frameElement)
{
    nwk2datalink_frame_queue.enqueue(frameElement);
}

void CommStack::enqueue_datalink2app_among_commstks(const CommStackFrameElement &frameElement)
{
    datalink2app_frame_queue.enqueue(frameElement);
}

void CommStack::enqueue_datalink2nwk_among_commstks(const CommStackFrameElement &frameElement)
{
    datalink2nwk_frame_queue.enqueue(frameElement);
}

void CommStack::process_app2datalink_frame_queue()
{
    auto qsz = this->app2datalink_frame_queue.size_approx();
    if (qsz == 0) {
        return;
    }
    cmmstk::CommStackFrameElement tempItem;
    this->app2datalink_frame_queue.try_dequeue(tempItem);
    CommStackMetrics metrics;

    // layer result
    CommStackEventType cmmstk_event;

    // loop on all layers_application_
    for (auto layerapp_signature : this->layerapp_signatures_) {
        auto layerapp_itor = this->layers_application_.find(layerapp_signature);
        if(layerapp_itor != this->layers_application_.end() && layerapp_itor->second)
        {
            cmmstk_event = layerapp_itor->second->process_app2datalink(&tempItem, &metrics);
            if (cmmstk_event == CommStackAppError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_transfer_
    for (auto layertsf_signature : this->layertsf_signatures_) {
        auto layertsf_itor = this->layers_transfer_.find(layertsf_signature);
        if(layertsf_itor != this->layers_transfer_.end() && layertsf_itor->second)
        {
            cmmstk_event = layertsf_itor->second->process_app2datalink(&tempItem, &metrics);
            if (cmmstk_event == CommStackTsfError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_network_
    for (auto layernwk_signature : this->layernwk_signatures_) {
        auto layernwk_itor = this->layers_network_.find(layernwk_signature);
        if(layernwk_itor != this->layers_network_.end() && layernwk_itor->second)
        {
            cmmstk_event = layernwk_itor->second->process_app2datalink(&tempItem, &metrics);
            if (cmmstk_event == CommStackNwkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_datalink_
    for (auto layerdlk_signature : this->layerdlk_signatures_) {
        auto layerdlk_itor = this->layers_datalink_.find(layerdlk_signature);
        if(layerdlk_itor != this->layers_datalink_.end() && layerdlk_itor->second)
        {
            cmmstk_event = layerdlk_itor->second->process_app2datalink(&tempItem, &metrics);
            if (cmmstk_event == CommStackDlkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // Now it is ready to send the frame to the target comm stack by IPC
    // TODO:
    // send tempItem to target comm stack w.r.t. the target agentId

    commStackRoute2Agent(tempItem);
}

void CommStack::process_datalink2app_frame_queue()
{
    auto qsz = this->datalink2app_frame_queue.size_approx();
    if (qsz == 0) {
        return;
    }
    cmmstk::CommStackFrameElement tempItem;
    this->datalink2app_frame_queue.try_dequeue(tempItem);
    CommStackMetrics metrics;

    // layer result
    CommStackEventType cmmstk_event;

    // loop on all layers_datalink_ in reverse order
    // because the frame is from the bottom layer
    for (auto isig = this->layerdlk_signatures_.rbegin(); isig != this->layerdlk_signatures_.rend(); ++isig) {
        auto layerdlk_signature = *isig;
        auto layerdlk_itor = this->layers_datalink_.find(layerdlk_signature);
        if(layerdlk_itor != this->layers_datalink_.end() && layerdlk_itor->second)
        {
            cmmstk_event = layerdlk_itor->second->process_datalink2app(&tempItem, &metrics);
            if (cmmstk_event == CommStackDlkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_network_ in reverse order
    // because the frame is from the bottom layer
    for (auto isig = this->layernwk_signatures_.rbegin(); isig != this->layernwk_signatures_.rend(); ++isig) {
        auto layernwk_signature = *isig;
        auto layernwk_itor = this->layers_network_.find(layernwk_signature);
        if(layernwk_itor != this->layers_network_.end() && layernwk_itor->second)
        {
            cmmstk_event = layernwk_itor->second->process_datalink2app(&tempItem, &metrics);
            if (cmmstk_event == CommStackNwkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_transfer_ in reverse order
    // because the frame is from the bottom layer
    for (auto isig = this->layertsf_signatures_.rbegin(); isig != this->layertsf_signatures_.rend(); ++isig) {
        auto layertsf_signature = *isig;
        auto layertsf_itor = this->layers_transfer_.find(layertsf_signature);
        if(layertsf_itor != this->layers_transfer_.end() && layertsf_itor->second)
        {
            cmmstk_event = layertsf_itor->second->process_datalink2app(&tempItem, &metrics);
            if (cmmstk_event == CommStackTsfError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_application_ in reverse order
    // because the frame is from the bottom layer
    for (auto isig = this->layerapp_signatures_.rbegin(); isig != this->layerapp_signatures_.rend(); ++isig) {
        auto layerapp_signature = *isig;
        auto layerapp_itor = this->layers_application_.find(layerapp_signature);
        if(layerapp_itor != this->layers_application_.end() && layerapp_itor->second)
        {
            cmmstk_event = layerapp_itor->second->process_datalink2app(&tempItem, &metrics);
            if (cmmstk_event == CommStackAppError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // Now it is ready to send the frame to the target comm stack by IPC
    commStackSend2Agent(tempItem);
}

void CommStack::process_nwk2datalink_frame_queue()
{
    auto qsz = this->nwk2datalink_frame_queue.size_approx();
    if (qsz == 0) {
        return;
    }
    cmmstk::CommStackFrameElement tempItem;
    this->nwk2datalink_frame_queue.try_dequeue(tempItem);
    CommStackMetrics metrics;

    // layer result
    CommStackEventType cmmstk_event;

    // loop on all layers_network_
    for (auto layernwk_signature : this->layernwk_signatures_) {
        auto layernwk_itor = this->layers_network_.find(layernwk_signature);
        if(layernwk_itor != this->layers_network_.end() && layernwk_itor->second)
        {
            cmmstk_event = layernwk_itor->second->process_app2datalink(&tempItem, &metrics);
            if (cmmstk_event == CommStackNwkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_datalink_
    for (auto layerdlk_signature : this->layerdlk_signatures_) {
        auto layerdlk_itor = this->layers_datalink_.find(layerdlk_signature);
        if(layerdlk_itor != this->layers_datalink_.end() && layerdlk_itor->second)
        {
            cmmstk_event = layerdlk_itor->second->process_app2datalink(&tempItem, &metrics);
            if (cmmstk_event == CommStackDlkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // Now it is ready to send the frame to the target comm stack by IPC
    // TODO:
    // send tempItem to target comm stack w.r.t. the target agentId and enqueue the frame to datalink2nwk queue
    commStackRoute2Agent(tempItem);
}

void CommStack::process_datalink2nwk_frame_queue()
{
    auto qsz = this->datalink2app_frame_queue.size_approx();
    if (qsz == 0) {
        return;
    }
    cmmstk::CommStackFrameElement tempItem;
    this->datalink2app_frame_queue.try_dequeue(tempItem);
    {
        for(auto item : tempItem.toAgentId_toUsages)
        {
            // check if the target agent id equals current, enqueue the item to app2datalink queue
            auto targetAgentId = item.toAgentId;
            auto targetUsage   = item.toUsages;
            if (targetAgentId == this->comm_stack_agent_id_ && targetUsage == this->comm_stack_usage_) {
                // the network routing reached the destination comm stack, enqueue the frame to app2datalink queue
                this->datalink2app_frame_queue.enqueue(tempItem);
                return;
            }
        }

    }
    CommStackMetrics metrics;

    // layer result
    CommStackEventType cmmstk_event;

    // loop on all layers_datalink_ in reverse order
    // because the frame is from the bottom layer
    for (auto isig = this->layerdlk_signatures_.rbegin(); isig != this->layerdlk_signatures_.rend(); ++isig) {
        auto layerdlk_signature = *isig;
        auto layerdlk_itor = this->layers_datalink_.find(layerdlk_signature);
        if(layerdlk_itor != this->layers_datalink_.end() && layerdlk_itor->second)
        {
            cmmstk_event = layerdlk_itor->second->process_datalink2app(&tempItem, &metrics);
            if (cmmstk_event == CommStackDlkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // loop on all layers_network_ in reverse order
    // because the frame is from the bottom layer
    for (auto isig = this->layernwk_signatures_.rbegin(); isig != this->layernwk_signatures_.rend(); ++isig) {
        auto layernwk_signature = *isig;
        auto layernwk_itor = this->layers_network_.find(layernwk_signature);
        if(layernwk_itor != this->layers_network_.end() && layernwk_itor->second)
        {
            cmmstk_event = layernwk_itor->second->process_datalink2app(&tempItem, &metrics);
            if (cmmstk_event == CommStackNwkError) {
                // error handling
                return;
            }
        }
        else
        {
            // error handling
            return;
        }
    }

    // Now it is ready to send the frame to the target comm stack by IPC
    // the target comm stack will call `enqueue_nwk2datalink_from_commstk`
    commStackSend2Agent(tempItem);
}

void CommStack::commStackSend2Agent(const CommStackFrameElement &frameElement)
{
    // send the frame back to the comm stack corresponding agent
    // DONE:-commstack
    if(m_comm_stack_frame_to_send_callback)
    {
        m_comm_stack_frame_to_send_callback(frameElement);
    }
}

void CommStack::set_comm_stack_frame_to_send_callback(comm_stack_frame_to_send_callback _comm_stack_frame_to_send_callback)
{
    m_comm_stack_frame_to_send_callback = std::move(_comm_stack_frame_to_send_callback);
}

void CommStack::commStackRoute2Agent(const CommStackFrameElement &frameElement)
{
    // send the frame back to the comm stack corresponding agent
    // DONE:-commstack
    if(m_comm_stack_frame_to_route_callback)
    {
        m_comm_stack_frame_to_route_callback(frameElement);
    }
}

void CommStack::set_comm_stack_frame_to_route_callback(comm_stack_frame_to_route_callback _comm_stack_frame_to_route_callback)
{
    m_comm_stack_frame_to_route_callback = std::move(_comm_stack_frame_to_route_callback);
}

}

