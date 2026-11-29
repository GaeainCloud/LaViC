#ifndef AOS_KERNEL_CORE_GLOBAL_H
#define AOS_KERNEL_CORE_GLOBAL_H

#include <QMap>
#include <QList>
#include "aos_kernel_global_base.h"

namespace aos {

enum PluginType {  // 注意，顺序很重要，用于初始化对应的插件
    PluginFirmNetwork,
    PluginLink,
    PluginCheckSum,
    PluginTranslator,
    PluginSensingMedia,
    PluginQuickFunc,
    PluginMissionPopulator,
    PluginLipper,
    PluginCallingSugarPrecheck
};

enum BackEndSettingsOrder {
    BESFunctionName,
    BESFmnwkPluginName,
    BESFmnwkPlugingSettings,
    BESLnkPluginName,
    BESLnkPluginSettings
};


enum ValidationType {
    PluginConfigValidation = 0,
    MainConfigValidation
};

enum FramingStatus {
    FramingStatusNotSync = 0,
    FramingStatusHeadRead,
    FramingStatusLengthRead
};

struct PluginTypeTypeToName : public QMap<PluginType, QString>
{
    PluginTypeTypeToName() {
        operator [](PluginLink) = "link";
        operator [](PluginFirmNetwork) = "firmnetwork";
        operator [](PluginCheckSum) = "checksum";
        operator [](PluginTranslator) = "translator";
        operator [](PluginSensingMedia) = "sensingmedia";
        operator [](PluginQuickFunc) = "quickfunc";
        operator [](PluginMissionPopulator) = "missionpopulator";
        operator [](PluginLipper) = "lipper";
        operator [](PluginCallingSugarPrecheck) = "callingsugarprecheck";
    }
    ~PluginTypeTypeToName(){}
};

struct PluginTypeNameToType : public QMap<QString, PluginType>
{
    PluginTypeNameToType() {
        operator []("link") = PluginLink;
        operator []("firmnetwork") = PluginFirmNetwork;
        operator []("checksum") = PluginCheckSum;
        operator []("translator") = PluginTranslator;
        operator []("sensingmedia") = PluginSensingMedia;
        operator []("quickfunc") = PluginQuickFunc;
        operator []("missionpopulator") = PluginMissionPopulator;
        operator []("lipper") = PluginLipper;
        operator []("callingsugarprecheck") = PluginCallingSugarPrecheck;
    }
    ~PluginTypeNameToType(){}
};


struct PluginNextLevelHelper : public QMap<PluginType, QList<PluginType>>
{
    PluginNextLevelHelper() {
        operator [](PluginLink) = QList<PluginType>() << PluginFirmNetwork;
    }
    ~PluginNextLevelHelper(){}
};

enum FunctionTemplateType {

    FuncTmplRaw = 0,
    FuncTmplPlayer,
    FuncTmpl1Request1Reply,
    FuncTmpl1Request0Reply,
    FuncTmplnRequestnReply,
    FuncTmplnRequestnReplyForLoop
};

DECLARE_CONSTANT_STDSTRING(for_loop_i,"i")
DECLARE_CONSTANT_STDSTRING(for_loop_n,"n")

DECLARE_CONSTANT_QSTRING( BITMASK_FAILED, "ERR:BITMASK FAILED.")

enum KernelStateTransferType {

    KERNEL_STATE_TRSFR_DEFAULT = 0,
    KERNEL_STATE_TRSFR_CYCLED = 1

};

struct KernelStateTransferTypeToName : public QMap<KernelStateTransferType, QString>
{
    KernelStateTransferTypeToName() {
        operator [](KERNEL_STATE_TRSFR_DEFAULT) = "Default";
        operator [](KERNEL_STATE_TRSFR_CYCLED)  = "Cycled";
    }

    static QList<KernelStateTransferType> list()
    {
        QList<KernelStateTransferType> l;
        l << KERNEL_STATE_TRSFR_DEFAULT
          << KERNEL_STATE_TRSFR_CYCLED
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelStateTransferTypeToName , kernel_state_transfer_type_to_name)

DECLARE_CONSTANT_QSTRING(cmd_voucher,"vchr")

enum CallingSugarInputType {

    CallingSugarInputDefault                        = 0,     // default input by variable definition pack
    CallingSugarInputTrackPad                       = 10,    // track pad extract mouse trace to control
    CallingSugarInput8DirectionSoftKeyboard         = 20,    // 8 direction track softkeyboard key strokes to control
    CallingSugarInputPeripheralKeyboard             = 30,    // to indicate user use peripheral keyboard to interact
    CallingSugarInputOptionAutoShift                = 40     // to indicate user use peripheral keyboard to interact

};

struct CallingSugarInputTypeToName : public QMap<CallingSugarInputType, QString>
{
    CallingSugarInputTypeToName() {
        operator [](CallingSugarInputDefault)                   = "Default";
        operator [](CallingSugarInputTrackPad)                  = "TrackPad";
        operator [](CallingSugarInput8DirectionSoftKeyboard)    = "8Directional Soft Keyboard";
        operator [](CallingSugarInputPeripheralKeyboard)        = "Peripheral Keyboard";
        operator [](CallingSugarInputOptionAutoShift)           = "Option Auto Shift";
    }

    static QList<CallingSugarInputType> list()
    {
        QList<CallingSugarInputType> l;
        l << CallingSugarInputDefault
          << CallingSugarInputTrackPad
          << CallingSugarInput8DirectionSoftKeyboard
          << CallingSugarInputPeripheralKeyboard
          << CallingSugarInputOptionAutoShift
            ;
        return l;
    }

    static int index(CallingSugarInputType type) {
        return list().indexOf(type);
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CallingSugarInputTypeToName , calling_sugar_input_type_to_name)

DECLARE_CONSTANT_QSTRING( calling_group_signature,"signature")
DECLARE_CONSTANT_QSTRING( calling_group_name,"name")
DECLARE_CONSTANT_QSTRING( calling_group_name_en,"nameEn")
DECLARE_CONSTANT_QSTRING( calling_group_name_i18n,"nameI18n")
DECLARE_CONSTANT_QSTRING( calling_group_icon,"icon")
DECLARE_CONSTANT_QSTRING( calling_group_layout,"layout")
DECLARE_CONSTANT_QSTRING( calling_group_layout_jo,"layoutJson")
DECLARE_CONSTANT_QSTRING( calling_group_layout_dyntxt_en,"layoutDynTxtEn")
DECLARE_CONSTANT_QSTRING( calling_group_layout_dyntxt_i18n,"layoutDynTxtI18n")
DECLARE_CONSTANT_QSTRING( calling_group_activation_bind_state,"actBndSta")
DECLARE_CONSTANT_QSTRING( calling_group_order,"order")

DECLARE_CONSTANT_QSTRING( calling_group_use_dyntxt,"useDynTxt")
DECLARE_CONSTANT_QSTRING( calling_group_dyntxt,"dynTxt")
DECLARE_CONSTANT_QSTRING( calling_group_dyntxt_kstates,"dynTxtKstas")
DECLARE_CONSTANT_QSTRING( calling_group_dyntxt_en,"dynTxtEn")
DECLARE_CONSTANT_QSTRING( calling_group_dyntxt_i18n,"dynTxtI18n")

DECLARE_CONSTANT_QSTRING( calling_group_layout_name,"name")
DECLARE_CONSTANT_QSTRING( calling_group_layout_input_slots,"inputSlots")
DECLARE_CONSTANT_QSTRING( calling_group_layout_input_slot_action,"action")

DECLARE_CONSTANT_QSTRING( calling_sugar_cpsgrs_filter_funclabel , "funclabel")
DECLARE_CONSTANT_QSTRING( calling_sugar_cpsgrs_filter_callfreq , "callfreq")
const auto    calling_sugar_cpsgrs_filter_options = QStringList()
                                                 << calling_sugar_cpsgrs_filter_funclabel
                                                 << calling_sugar_cpsgrs_filter_callfreq
    ;
DECLARE_CONSTANT_QSTRING( calling_sugar_cpsgrs_filters ,"filters")
DECLARE_CONSTANT_QSTRING( calling_sugar_cpsgrs_filter,"filter")
DECLARE_CONSTANT_QSTRING( calling_sugar_cpsgrs_condition,"condition")
DECLARE_CONSTANT_QSTRING( calling_sugar_cpsgrs_condsep,"||")
DECLARE_CONSTANT_QSTRING( calling_sugar_cpsgrs_filtered_cpsgrsigs,"filteredCpsgrsigs")

DECLARE_CONSTANT_QSTRING( calling_sugar_grouping_cgrp,"cgrp")
DECLARE_CONSTANT_QSTRING( calling_sugar_grouping_cgrps,"cgrps")
DECLARE_CONSTANT_QSTRING( calling_sugar_grouping_input_slot_selected,"inputSlot")

DECLARE_CONSTANT_QSTRING( link_and_fnwk_splitter,"+++")
DECLARE_CONSTANT_QSTRING( link_and_fnwk_settings_splitter,"@@@")


typedef int CallingFuncLabel;
DECLARE_CONSTANT_QSTRING( calling_func_labels,"funcLabels")
DECLARE_CONSTANT_QSTRING( calling_func_label_name ,"name")
DECLARE_CONSTANT_QSTRING( calling_func_label_value ,"value")
DECLARE_CONSTANT_QSTRING( calling_func_label_display ,"display")
DECLARE_CONSTANT_QSTRING( calling_func_label_display_tr ,"displayTr")

typedef int CallingSugarCallingFreq;
DECLARE_CONSTANT_QSTRING( calling_sugar_calling_freqs,"callingFreqs")
DECLARE_CONSTANT_QSTRING( calling_sugar_calling_freq_name ,"name")
DECLARE_CONSTANT_QSTRING( calling_sugar_calling_freq_name_tr ,"nameTr")
DECLARE_CONSTANT_QSTRING( calling_sugar_calling_freq_value ,"value")

}

#endif // AOS_KERNEL_CORE_GLOBAL_H
