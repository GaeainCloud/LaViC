/*
 *
 *..................................................................................................
 *...............oooooo......oooooo..o.oooo....oooo..........................................oooo...
 *.............d8P'..`Y8b..d8P'....`Y8.`888....8P'...........................................`888...
 *.. .oooo....888......888.Y88bo........888..d8'......ooooo...oooo.d8b.ooo...oo......ooooo....888...
 *..`P..)88b..888......888..``Y8888o....88888I......d88'.`88b.`888''8P.`888P`Y88b..d88'.`88b..888...
 *....oP`888..888......888......``Y88b..888`88b.....888ooo888..888......888...888..888ooo888..888...
 *..d8(..888..`88b....d88'.oo......d8P..888..`88b...888.....o..888......888...888..888.....o..888...
 *..`Y888''8o..`Y8bood8P'..8''88888P'..o888o..o888o.`Y8bod8P'.d888b....o888o.o888o.`Y8bod8P'.o888o..
 *..................................................................................................
 *
 * This file is part of aOS-Kernel. aOS-Kernel is an pseudo OS kernel (Operating System kernel)
 * for Aossci(TM) Made Unmanned Systems.
 *
 * Copyright (C) Aossci, Inc - All Rights Reserved
 * Unauthorized copying of this file, via any medium is strictly prohibited
 * Proprietary and confidential
 * Written by Taylor in AOSSCI, Inc,. Jun 6, 2019
 *
 */

#ifndef AOS_KERNEL_GLOBAL_H
#define AOS_KERNEL_GLOBAL_H

#include "aos_kernel_global_common.h"
#include "aos_kernel_global_kernel.h"
#include "aos_kernel_global_instancebook.h"
#include "aos_kernel_global_frama.h"
#include "aos_kernel_global_mantle.h"

namespace aos
{

enum AosKernelIssueStatus
{
    PASS = 0,
    INFO,
    WARN,
    ERRO
};

//enum ParameterIOMode
//{
//    ReadOnly = 0,
//    WriteOnly = 1,
//    ReadWrite = 2
//};

//enum ModelMapperMode
//{
//    ModelMapperEager = 0,
//    ModelMapperLazy
//};

//struct ModelMapperModeHelper : public QMap<ModelMapperMode, QString>
//{
//    ModelMapperModeHelper()
//    {
//        operator[](ModelMapperEager) = "EAGER";
//        operator[](ModelMapperLazy) = "LAZY";
//    }
//};

//DECLARE_CONSTANT_STRUCT_TYPEDEF(ModelMapperModeHelper , model_mapper_mode_to_string)

//enum ModelMappingPlayType
//{
//    ModelMappingPlayRandomly = 0,
//    ModelMappingPlaySequentially,
//    ModelMappingPlayOnce
//};

//struct SyncFeedbackFrames {
//    qint64 timestamp;
//    aos::KernelInstanceSerialNumber idsn;
//    QString keyword;
//    QMap<QByteArray, QByteArray> frames;
//};

//enum ConfigVarType
//{
//    ConfigVarNumber = 0,
//    ConfigVarInteger = 1,
//    ConfigVarString = 2
//};

//struct ConfigVarTypeToName : public QMap<ConfigVarType, QString>
//{
//    // map command string to command enum option
//    ConfigVarTypeToName()
//    {
//        operator[](ConfigVarNumber) = "Number";
//        operator[](ConfigVarInteger) = "Integer";
//        operator[](ConfigVarString) = "String";
//    }

//    static QList<ConfigVarType> list()
//    {
//        QList<ConfigVarType> l;
//        l
//          << ConfigVarNumber
//          << ConfigVarInteger
//          << ConfigVarString
//            ;
//        return l;
//    }
//};

//DECLARE_CONSTANT_STRUCT_TYPEDEF(ConfigVarTypeToName , config_var_type_to_name)




/**
 * @brief 开始描述各类Json配置文件中的键关键字
 */

DECLARE_CONSTANT_QSTRING(installer_dir , "${installerDir}")
DECLARE_CONSTANT_QSTRING(current_dir , "${currentDir}")
const qint64 invalid_process_id = -1;
DECLARE_CONSTANT_QSTRING(selector_delimiter , ":")
DECLARE_CONSTANT_QSTRING(plugin_name_delimiter , "_")
DECLARE_CONSTANT_QBYTEARRAY(dummy_req_key , "ffff")

//const int TransitEventUserTypeOffset = 1;
//const int KERNEL_PORT_NUM_DEMANDED = 3;

DECLARE_CONSTANT_QSTRING(definition_file_ext , ".definition.json")
DECLARE_CONSTANT_QSTRING(engine_file_ext , ".engine.json")
DECLARE_CONSTANT_QSTRING(function_file_ext , ".function.json")
DECLARE_CONSTANT_QSTRING(kernel_file_ext , ".kernel.json")
DECLARE_CONSTANT_QSTRING(instance_book_file_ext , ".insbook.json")
DECLARE_CONSTANT_QSTRING(mantle_file_ext , ".mantle.json")
DECLARE_CONSTANT_QSTRING(cflx_file_ext , ".cflx.json")

DECLARE_CONSTANT_QSTRING(npc_file_wildcard , "*.npc.json")
DECLARE_CONSTANT_QSTRING(npc_file_ext , ".npc.json")

DECLARE_CONSTANT_QSTRING(npcbook_file_wildcard , "*.npcbook.json")
DECLARE_CONSTANT_QSTRING(npcbook_file_ext , ".npcbook.json")


DECLARE_CONSTANT_QSTRING(backend_file_wildcard , "*.backend.json")
DECLARE_CONSTANT_QSTRING(backend_file_ext , ".backend.json")

DECLARE_CONSTANT_QSTRING(exit_file_ext , ".exit")

DECLARE_CONSTANT_QSTRING(REGEX_MATCH_ANYTHING , "(.*?)")
DECLARE_CONSTANT_QSTRING(REGEX_NON_NEGATIVE_INT , "^\\d+$")
DECLARE_CONSTANT_QSTRING(KERNEL_STATE_REGEX , "^[a-z][a-z0-9_]+$")
DECLARE_CONSTANT_QSTRING(KERNEL_STATE_PACK_REGEX , "^[A-Z][a-zA-Z0-9_]+$")

DECLARE_CONSTANT_QSTRING(HEX_VALUE_REGEX , "^([0-9A-Fa-f]{2})+$")

DECLARE_CONSTANT_QSTRING(FUNCTOR_NAME_REGEX , "^(\\fctr_[a-z0-9_]+)+$")

DECLARE_CONSTANT_QSTRING(KERNEL_NAME_REGEX , "^KERNEL(\\_[a-z0-9_]+)+$")
DECLARE_CONSTANT_QSTRING(KERNEL_NAME_TYPE_PREFIX , "KERNEL_")

DECLARE_CONSTANT_QSTRING(FRAME_NAME_REGEX , "^FRAME(\\_[a-z0-9_]+)+$")
DECLARE_CONSTANT_QSTRING(FRAME_NAME_TYPE_PREFIX , "FRAME.")


DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_NAME , "name")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS , "configs")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_NOTES , "notes")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_INDEX , "index")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_PARENT , "parent")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_VTAG , "vtag")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_CORE , "core")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_CORE_BASEDONS , "basedOns")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_CORE_OBSERVEDBYS , "observedBys")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_CORE_PARAMETERS , "parameters")

// in use, donnot delete
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_FUNC_ALIAS , "funcAlias")
DECLARE_CONSTANT_QSTRING(PLUGIN_JSON_CONFIGS_CORE_SETTINGS , "settings")
DECLARE_CONSTANT_QSTRING(PLUGIN_AOSK_LINK_SIMPLE_FRAMING , "aosk_link_simple_framing")

DECLARE_CONSTANT_QSTRING(MAIN_JSON_NAMESPACE , "namespace")
DECLARE_CONSTANT_QSTRING(MAIN_JSON_FIRMNETWORKS , "firmnetworks")
DECLARE_CONSTANT_QSTRING(MAIN_JSON_FIRMNETWORKS_KEYEDNAME , "keyedname")
DECLARE_CONSTANT_QSTRING(MAIN_JSON_FIRMNETWORKS_SELECTOR , "selector")
DECLARE_CONSTANT_QSTRING(MAIN_JSON_FIRMNETWORKS_SETTINGS , "settings")



//DECLARE_CONSTANT_QSTRING(interf_depict_input , "inputs")
//DECLARE_CONSTANT_QSTRING(interf_depict_output , "outputs")
//DECLARE_CONSTANT_QSTRING(interf_depict_input_multiplicity , "isArray")

//DECLARE_CONSTANT_QSTRING(user_request_reqs , "reqs")
//DECLARE_CONSTANT_QSTRING(user_request_msgkey , "msgkey")
//DECLARE_CONSTANT_QSTRING(user_request_frame_seq , "seq")


DECLARE_CONSTANT_QSTRING(KERNEL_GENERAL_APPNAME , "GENERAL")

DECLARE_CONSTANT_QSTRING(KERNEL_PRFX , "KNL_")
//DECLARE_CONSTANT_QSTRING(IK_REQRES_PORT , "reqres")
//DECLARE_CONSTANT_QSTRING(IK_PLAYER_PORT , "player")
//DECLARE_CONSTANT_QSTRING(IK_STATUS_PORT , "status")

DECLARE_CONSTANT_QSTRING(MANTLE_PRFX , "MTL_")
//DECLARE_CONSTANT_QSTRING(IM_RECV_UDP_PORT , "recvUdpPort")
//DECLARE_CONSTANT_QSTRING(IM_SEND_UDP_PORT , "sendUdpPort")
//DECLARE_CONSTANT_QSTRING(IM_MODEL_PORT , "modelPort")

DECLARE_CONSTANT_QSTRING(CFLX_PRFX , "CFLX_")

} // namespace aos

#endif // AOS_KERNEL_GLOBAL_H
