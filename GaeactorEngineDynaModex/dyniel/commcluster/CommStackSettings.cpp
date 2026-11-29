#include "CommStackSettings.h"
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include "CommClusterCommon.h"

namespace cmmstk {

CommStackSettings::CommStackSettings(QObject *parent)
    : QObject{nullptr}
{

}

CommStackSettings::~CommStackSettings()
{

}

CommStackSettings::CommStackSettings(const CommStackSettings &other)
{
    if(this == &other)
        return;

    usage = other.usage;
    bindActions = other.bindActions;
    bindActionData_ = other.bindActionData_;
    refFrameMappingEngines = other.refFrameMappingEngines;

    refFrameMappings  = other.refFrameMappings;
    comStackLayerSignatures = other.comStackLayerSignatures;
    comStackLayers = other.comStackLayers;
}

CommStackSettings &CommStackSettings::operator =(const CommStackSettings &other)
{
    if(this == &other)
        return *this;

    usage = other.usage;
    bindActions = other.bindActions;
    bindActionData_ = other.bindActionData_;
    refFrameMappingEngines = other.refFrameMappingEngines;

    refFrameMappings  = other.refFrameMappings;
    comStackLayerSignatures = other.comStackLayerSignatures;
    comStackLayers = other.comStackLayers;
    return *this;
}

bool CommStackSettings::operator == (const CommStackSettings &other)
{
    if(this == &other)
        return true;

    return ((usage == other.usage) &&
            (bindActions == other.bindActions) &&
            (bindActionData_ == other.bindActionData_) &&
            (refFrameMappingEngines == other.refFrameMappingEngines) &&
            (refFrameMappings  == other.refFrameMappings) &&
            (comStackLayerSignatures == other.comStackLayerSignatures) &&
            (comStackLayers == other.comStackLayers));
}

bool CommStackSettings::operator != (const CommStackSettings &other)
{
    if(this == &other)
        return false;
    return !((usage == other.usage) &&
            (bindActions == other.bindActions) &&
            (bindActionData_ == other.bindActionData_) &&
            (refFrameMappingEngines == other.refFrameMappingEngines) &&
            (refFrameMappings  == other.refFrameMappings) &&
            (comStackLayerSignatures == other.comStackLayerSignatures) &&
            (comStackLayers == other.comStackLayers));
}

void CommStackSettings::from_json(const QJsonObject &jo)
{
    /**
     {
        "usage" : "General",
        "refFrameMappings" : [
            {
                "refFrameEngine" : "FRAME_mathphys_model_protocol__R9M2F",
                "mappings" : [
                    {
                        "varKeyword" : "surfaceCoherent",
                        "frameParamName" : "PARAM_surface_coherent"
                    }
                ]
            }
        ],
        "bindActions" : [
            {
                "actionTriggerMsgkey" : "0035",
                "actionTriggerCondition" : "",
                "actionKeyword" : "some-action-keyword"
            }
        ],
        "comStackLayers" : [
            {
                "layerSignature" : "app_R9M2F",
                "pluginName" : "",
                "pluginSettings" : {}
            },
            {
                "layerSignature" : "tsf_R9M2F",
                "pluginName" : "",
                "pluginSettings" : {}
            },
            {
                "layerSignature" : "nwk_R9M2F",
                "pluginName" : "",
                "pluginSettings" : {}
            },
            {
                "layerSignature" : "dlk_R9M2F",
                "pluginName" : "",
                "pluginSettings" : {}
            }
        ],
        "layerMetrics" : {}
    }
    */

    if (jo.contains("usage") && jo["usage"].isString()) {
        usage = jo["usage"].toString();
    }
    bindActions.clear();
    bindActionEngineMsgkeys_.clear();
    if (jo.contains("bindActions") && jo["bindActions"].isArray()) {
        auto bindActionsJa = jo["bindActions"].toArray();
        for (auto bindAction : bindActionsJa) {
            if (bindAction.isObject()) {
                auto bindActionObj = bindAction.toObject();
                if (bindActionObj.contains("actionKeyword") && bindActionObj["actionKeyword"].isString()) {
                    auto actionKeyword = bindActionObj["actionKeyword"].toString();
                    bindActions.append(actionKeyword);
                    if (bindActionObj.contains("actionTriggerMsgkey") && bindActionObj["actionTriggerMsgkey"].isString() &&
                        bindActionObj.contains("actionTriggerCondition") && bindActionObj["actionTriggerCondition"].isString()) {
                        auto actionTriggerMsgkey = bindActionObj["actionTriggerMsgkey"].toString();
                        auto actionTriggerEngine = bindActionObj["actionTriggerFrameEngine"].toString();
                        auto actionTriggerCondition = bindActionObj["actionTriggerCondition"].toString();
                        bindActionData_[actionKeyword] = qMakePair(actionTriggerMsgkey, actionTriggerCondition);

                        QString actionKeywordEx = QString("%1/%2").arg(actionTriggerEngine).arg(actionTriggerMsgkey);
                        bindActionEngineMsgkeys_.insert(actionKeywordEx, qMakePair(actionTriggerCondition, actionKeyword));
                    }
                }
            }
        }
    }

    refFrameMappingEngines.clear();
    if (jo.contains("refFrameMappings") && jo["refFrameMappings"].isArray()) {
        auto refFrameMappingsJa = jo["refFrameMappings"].toArray();
        for (auto refFrameMapping : refFrameMappingsJa) {
            if (refFrameMapping.isObject()) {
                auto refFrameMappingObj = refFrameMapping.toObject();
                if (refFrameMappingObj.contains("refFrameEngine") && refFrameMappingObj["refFrameEngine"].isString()) {
                    auto refFrameEngine = refFrameMappingObj["refFrameEngine"].toString();
                    auto refFrameMsgkey = refFrameMappingObj["refFrameMsgkey"].toString();
                    //to do
                    if (refFrameMappingObj.contains("mappings") && refFrameMappingObj["mappings"].isArray()) {
                        auto mappings = refFrameMappingObj["mappings"].toArray();
                        for (auto mapping : mappings) {
                            if (mapping.isObject()) {
                                auto mappingObj = mapping.toObject();
                                if (mappingObj.contains("varKeyword") && mappingObj["varKeyword"].isString() &&
                                    mappingObj.contains("frameParamName") && mappingObj["frameParamName"].isString() &&
                                    mappingObj.contains("varArrayIndex")) {
                                    auto varKeyword = mappingObj["varKeyword"].toString();
                                    auto frameParamName = mappingObj["frameParamName"].toString();
                                    auto varArrayIndex = mappingObj["varArrayIndex"].toInt();
                                    refFrameMappings[refFrameEngine][varKeyword][varArrayIndex] = frameParamName;
                                    refFrameMappingEngines.append(refFrameEngine);
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    comStackLayers.clear();
    comStackLayerSignatures.clear();
    if (jo.contains("comStackLayers") && jo["comStackLayers"].isArray()) {
        auto comStackLayersJa = jo["comStackLayers"].toArray();
        for (auto comStackLayer : comStackLayersJa) {
            if (comStackLayer.isObject()) {
                auto comStackLayerObj = comStackLayer.toObject();
                if (comStackLayerObj.contains("layerSignature") && comStackLayerObj["layerSignature"].isString()) {
                    auto layerSignature = comStackLayerObj["layerSignature"].toString();
                    if (comStackLayerObj.contains("pluginName") && comStackLayerObj["pluginName"].isString() &&
                        comStackLayerObj.contains("pluginSettings") && comStackLayerObj["pluginSettings"].isString()) {
                        auto pluginName = comStackLayerObj["pluginName"].toString();
                        auto pluginSettingsStr = comStackLayerObj["pluginSettings"].toString();
                        auto pluginSettings = cmmstk::CommClusterCommon::string_to_jsonobject(pluginSettingsStr);
                        comStackLayers[layerSignature] = qMakePair(pluginName, pluginSettings);
                        comStackLayerSignatures.append(layerSignature);
                    }
                }
            }
        }
    }
}
void CommStackSettings::to_json(QJsonObject &jo)
{

    jo["usage"] = usage;

    {
        // update bind actions
        QJsonArray bindActionsJa;
        for (auto bindAction : bindActions) {
            QJsonObject bindActionObj;
            bindActionObj["actionKeyword"] = bindAction;
            // add msgkey and trigger
            if (bindActionData_.contains(bindAction)) {
                auto actionData = bindActionData_[bindAction];
                bindActionObj["actionTriggerMsgkey"] = actionData.first;
                bindActionObj["actionTriggerCondition"] = actionData.second;
            }
            bindActionsJa.append(bindActionObj);
        }
        jo["bindActions"] = bindActionsJa;
    }
    
    QJsonArray refFrameMappingsArray;
    for (auto refFrameEngine : refFrameMappingEngines) {
        QJsonObject refFrameMappingObj;
        refFrameMappingObj["refFrameEngine"] = refFrameEngine;
        QJsonArray mappingsArray;
        for (auto varKeyword : refFrameMappings[refFrameEngine].keys())
        {
            auto indexmap = refFrameMappings[refFrameEngine][varKeyword];
            for(auto varArrayIndex:indexmap.keys())
            {
                QJsonObject mappingObj;
                mappingObj["varKeyword"] = varKeyword;
                mappingObj["frameParamName"] = indexmap[varArrayIndex];
                mappingObj["varArrayIndex"] = varArrayIndex;
                mappingsArray.append(mappingObj);
            }
        }
        refFrameMappingObj["mappings"] = mappingsArray;
        refFrameMappingsArray.append(refFrameMappingObj);
    }
    jo["refFrameMappings"] = refFrameMappingsArray;

    QJsonArray comStackLayersArray;
    for (auto layerSignature : comStackLayerSignatures) {
        QJsonObject comStackLayerObj;
        comStackLayerObj["layerSignature"] = layerSignature;
        comStackLayerObj["pluginName"] = comStackLayers[layerSignature].first;
        comStackLayerObj["pluginSettings"] = cmmstk::CommClusterCommon::jsonobject_to_string(comStackLayers[layerSignature].second);
        comStackLayersArray.append(comStackLayerObj);
    }
    jo["comStackLayers"] = comStackLayersArray;
}
}
