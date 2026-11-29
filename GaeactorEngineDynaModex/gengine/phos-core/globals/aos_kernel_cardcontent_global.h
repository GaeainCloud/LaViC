#ifndef AOS_KERNEL_CARDCONTENT_GLOBAL_H
#define AOS_KERNEL_CARDCONTENT_GLOBAL_H

#include <QString>
#include <QJsonObject>
#include <QMap>
#include "aos_kernel_global_base.h"

namespace aos {

enum CardItemTree {
    CardItemTreeRoot,
    CardItemTreeLeaf
};

enum CardVisualType {
    CardUndefined           = -1,
    CardGeneral             = 0,    // general card with listed items
    CardHUD                 = 1,    // HUD card
    CardVideo               = 2,    // Video card
    CardFollowUp            = 3,    // FollowUp card
    CardStatusCard          = 4,    // Status card
    CardHeroDetails         = 5,    // Hero card
    CardBubbleMessage       = 6,    // Bubble Message card
    CardManualCheck         = 7,    // Manual Check card
    CardCalibration         = 8,    // Entity Calibration
    CardParamSettings       = 9,    // Parameter Settings
    CardMissions            = 10,   // Missions
    CardFirmware            = 11,   // Firmware
    CardStatusSnapshot      = 12,   // Status Snapshot
    CardBrief               = 13,   // Brief
    CardSharedVariables     = 14,   // Shared Variables
    CardRemoteFilesDownload = 15,   // Download Remote Files
    CardRemoteFilesUpload   = 16,   // Upload Remote Files
    CardEntityPartDriver    = 17,   // Entity Mechanical Part Driver
    CardRepackRawJSON       = 18,   // Repack Raw JSON
    CardAdvancedSettings    = 99999 // Advanced Settings
};

struct CardVisualTypeHelper : public QMap<CardVisualType, QString>
{
    CardVisualTypeHelper()
    {
        operator[](CardGeneral)             = "General";
        operator[](CardHUD)                 = "HUD";
        operator[](CardVideo)               = "Video";
        operator[](CardFollowUp)            = "FollowUp";
        operator[](CardStatusCard)          = "StatusCard";
        operator[](CardHeroDetails)         = "HeroDetails";
        operator[](CardBubbleMessage)       = "BubbleMessage";
        operator[](CardManualCheck)         = "ManualCheck";
        operator[](CardCalibration)         = "Calibration";
        operator[](CardParamSettings)       = "ParameterSettings";
        operator[](CardMissions)            = "Missions";
        operator[](CardFirmware)            = "Firmware";
        operator[](CardStatusSnapshot)      = "StatusSnapshot";
        operator[](CardBrief)               = "Brief";
        operator[](CardSharedVariables)     = "SharedVariables";
        operator[](CardRemoteFilesDownload) = "DownloadRemoteFiles";
        operator[](CardRemoteFilesUpload)   = "UploadRemoteFiles";
        operator[](CardEntityPartDriver)    = "EntityPartDriver";
        operator[](CardRepackRawJSON)       = "RepackRawJSON";
        operator[](CardAdvancedSettings)    = "AdvancedSettings";
    }

    static QList<CardVisualType> list()
    {
        QList<CardVisualType> l;
        l << CardGeneral
          << CardHUD
          << CardVideo
          << CardFollowUp
          << CardStatusCard
          << CardHeroDetails
          << CardBubbleMessage
          << CardManualCheck
          << CardCalibration
          << CardParamSettings
          << CardMissions
          << CardFirmware
          << CardStatusSnapshot
          << CardBrief
          << CardSharedVariables
          << CardRemoteFilesDownload
          << CardRemoteFilesUpload
          << CardEntityPartDriver
          << CardRepackRawJSON
          << CardAdvancedSettings
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CardVisualTypeHelper , card_content_visual_type_name)

enum CardContentGroup {
    CardContentGroupAll = 0,
    CardContentGroupCfg = 1,
    CardContentGroupSolo = 2,
    CardContentGroupSimplified = 3
};

struct CardContentGroupHelper : public QMap<CardContentGroup, QString>
{
    CardContentGroupHelper()
    {
        operator[](CardContentGroupAll) = "Overall";
        operator[](CardContentGroupCfg) = "Configuration";
        operator[](CardContentGroupSolo) = "Solo";
        operator[](CardContentGroupSimplified) = "Simplified";
    }

    static QList<CardContentGroup> list()
    {
        QList<CardContentGroup> l;
        l << CardContentGroupAll
          << CardContentGroupCfg
          << CardContentGroupSolo
          << CardContentGroupSimplified
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CardContentGroupHelper , card_content_group_type_name)

DECLARE_CONSTANT_QSTRING(card_item_icon_animation_prefix , "iconanim://")

enum CardItemIconAnimationPluginType {
    CardItemIconAnimationNone = 0,
    CardItemIconAnimationBatteryQuantity = 1,
    CardItemIconAnimationDatalinkSignalQuality = 2,
    CardItemIconAnimationWindDirection = 3,
    CardItemIconAnimationLockUnlock = 4,
    CardItemIconAnimationSatelliteSignal = 5,
    CardItemIconAnimationDeviceOnOff = 6,
    CardItemIconAnimationThrottle = 7,
    CardItemIconAnimationProgress = 8
};

struct CardItemIconAnimationPluginTypeHelper : public QMap<CardItemIconAnimationPluginType, QString>
{
    CardItemIconAnimationPluginTypeHelper()
    {
        operator[](CardItemIconAnimationNone) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "None";
        operator[](CardItemIconAnimationBatteryQuantity) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "BatteryQuantity";
        operator[](CardItemIconAnimationDatalinkSignalQuality) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "DatalinkSignalQuality";
        operator[](CardItemIconAnimationWindDirection) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "WindDirection";
        operator[](CardItemIconAnimationLockUnlock) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "LockUnlock";
        operator[](CardItemIconAnimationSatelliteSignal) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "SatelliteSignal";
        operator[](CardItemIconAnimationDeviceOnOff) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "DeviceOnOff";
        operator[](CardItemIconAnimationThrottle) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "Throttle";
        operator[](CardItemIconAnimationProgress) = GET_QSTRING_FROM_CONST_CHAR_PTR(card_item_icon_animation_prefix) + "Progress";
    }

    static QList<CardItemIconAnimationPluginType> list()
    {
        QList<CardItemIconAnimationPluginType> l;
        l << CardItemIconAnimationNone
          << CardItemIconAnimationBatteryQuantity
          << CardItemIconAnimationDatalinkSignalQuality
          << CardItemIconAnimationWindDirection
          << CardItemIconAnimationLockUnlock
          << CardItemIconAnimationSatelliteSignal
          << CardItemIconAnimationDeviceOnOff
          << CardItemIconAnimationThrottle
          << CardItemIconAnimationProgress
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CardItemIconAnimationPluginTypeHelper , card_item_icon_animation_type)


DECLARE_CONSTANT_QSTRING(cardcnt_title_en , "title")
DECLARE_CONSTANT_QSTRING(cardcnt_title_i18n , "titlei18n")
DECLARE_CONSTANT_QSTRING(cardcnt_title_icon , "icon")
DECLARE_CONSTANT_QSTRING(cardcnt_closable , "closable")
DECLARE_CONSTANT_QSTRING(cardcnt_visual_type , "vslType")
DECLARE_CONSTANT_QSTRING(cardcnt_general_settings , "settings")
DECLARE_CONSTANT_QSTRING(cardcnt_sig , "sig")
DECLARE_CONSTANT_QSTRING(cardcnt_csgr_bind , "csgrBnd")
DECLARE_CONSTANT_QSTRING(cardcnt_activated , "activated")
DECLARE_CONSTANT_QSTRING(cardcnt_csgr_cmd_json , "cmdJson")
DECLARE_CONSTANT_QSTRING(cardcnt_subtypename , "subtypename")
DECLARE_CONSTANT_QSTRING(cardcnt_activation_state , "activationState")

DECLARE_CONSTANT_QSTRING(cardcnt_items , "items")
DECLARE_CONSTANT_QSTRING(extra_settings , "extras")

DECLARE_CONSTANT_QSTRING(carditem_sig , "sig")
DECLARE_CONSTANT_QSTRING(carditem_def , "def")
DECLARE_CONSTANT_QSTRING(carditem_value , "value")
DECLARE_CONSTANT_QSTRING(carditem_items , "items")

DECLARE_CONSTANT_QSTRING(cardcnt_group , "grp")
DECLARE_CONSTANT_QSTRING(cardcnt_filter , "flt")

DECLARE_CONSTANT_QSTRING(card_uri_value_separator , "/")

struct CardContentItemPlugin {
    QString itemsigpath;
    QString pluginame;
};



}

#endif // AOS_KERNEL_CARDCONTENT_GLOBAL_H
