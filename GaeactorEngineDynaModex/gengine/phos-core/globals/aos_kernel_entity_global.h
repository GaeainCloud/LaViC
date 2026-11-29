#ifndef AOS_KERNEL_PRODUCT_GLOBAL_H
#define AOS_KERNEL_PRODUCT_GLOBAL_H

#include <QMap>
#include <QStringList>
#include <QPair>
#include <QSet>
#include <QList>
#include "aos_kernel_global_base.h"

namespace aos {

enum EntityFamilyType {

    ENTFMLY_EVTOL = 0,
    ENTFMLY_MSSNSYS = 1

};

struct EntityFamilyTypeToName : public QMap<EntityFamilyType, QString>
{
    EntityFamilyTypeToName()
    {
        operator[](ENTFMLY_EVTOL) = "eVTOL";
        operator[](ENTFMLY_MSSNSYS) = "MissionSystem";
    }

    static QList<EntityFamilyType> list()
    {
        QList<EntityFamilyType> l;
        l << ENTFMLY_EVTOL
          << ENTFMLY_MSSNSYS
            ;
        return l;
    }
};

struct EntityFamilyNameToType : public QMap<QString, EntityFamilyType>
{
    EntityFamilyNameToType()
    {
        operator[]("eVTOL") = aos::ENTFMLY_EVTOL;
        operator[]("MissionSystem") = aos::ENTFMLY_MSSNSYS;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(EntityFamilyTypeToName , entity_family_type_to_name)
DECLARE_CONSTANT_STRUCT_TYPEDEF(EntityFamilyNameToType , entity_family_name_to_type)

DECLARE_CONSTANT_QSTRING(ents , "entities")
DECLARE_CONSTANT_QSTRING(ent_signature , "signature")
DECLARE_CONSTANT_QSTRING(ent_kernelkey , "kernelKey")
DECLARE_CONSTANT_QSTRING(ent_categories , "categories")
DECLARE_CONSTANT_QSTRING(ent_entity_family_name , "entityFamilyName")
DECLARE_CONSTANT_QSTRING(ent_entity_name , "entityName")
DECLARE_CONSTANT_QSTRING(ent_cfg_item_name , "cfgItemName")
DECLARE_CONSTANT_QSTRING(ent_cfg_item_name_i18n , "cfgItemNameI18n")
DECLARE_CONSTANT_QSTRING(ent_cfg_item_abbr , "cfgItemAbbr")
DECLARE_CONSTANT_QSTRING(ent_batch_name , "batchName")
DECLARE_CONSTANT_QSTRING(ent_brand , "brand")
DECLARE_CONSTANT_QSTRING(ent_features_i18n , "features")
DECLARE_CONSTANT_QSTRING(ent_features_en , "featuresEn")
DECLARE_CONSTANT_QSTRING(ent_parameters , "parameters")
DECLARE_CONSTANT_QSTRING(ent_parent_ents , "parentEntities")
DECLARE_CONSTANT_QSTRING(ent_ent_env_lppr_plgns , "entityEnvrionmentLipperPlugins")
DECLARE_CONSTANT_QSTRING(ent_mnt_pnts , "mntPnts")
DECLARE_CONSTANT_QSTRING(ent_flight_code , "flightCode")
DECLARE_CONSTANT_QSTRING(ent_flight_type , "flightType")
DECLARE_CONSTANT_QSTRING(ent_flight_node , "flightNode")
DECLARE_CONSTANT_QSTRING(ent_agent_code , "agentCode")
DECLARE_CONSTANT_QSTRING(ent_datastream , "dataStream")

DECLARE_CONSTANT_QSTRING(entcats , "entityCategories")
DECLARE_CONSTANT_QSTRING(entcat_signature , "signature")
DECLARE_CONSTANT_QSTRING(entcat_name , "name")
DECLARE_CONSTANT_QSTRING(entcat_name_i18n , "namei18n")
DECLARE_CONSTANT_QSTRING(entcat_category , "category")
DECLARE_CONSTANT_QSTRING(entcat_icon , "icon")

DECLARE_CONSTANT_QSTRING(entity_keycfgvars , "keycfgvars")
DECLARE_CONSTANT_QSTRING(entity_keycfgvars_name , "name")
DECLARE_CONSTANT_QSTRING(entity_keycfgvars_name_general , "general")
DECLARE_CONSTANT_QSTRING(entity_keycfgvars_vardefs , "vardefs")

DECLARE_CONSTANT_QSTRING(ent_params_image , "image")
DECLARE_CONSTANT_QSTRING(ent_params_thumbnail , "thumbnail")
DECLARE_CONSTANT_QSTRING(ent_params_map_icon , "mapIcon")
DECLARE_CONSTANT_QSTRING(ent_params_description_i18n , "description")
DECLARE_CONSTANT_QSTRING(ent_params_description_en , "descriptionEn")
DECLARE_CONSTANT_QSTRING(ent_params_payload_sig , "payloadSig")
DECLARE_CONSTANT_QSTRING(ent_params_configvars , "varDefPacks")
DECLARE_CONSTANT_QSTRING(ent_params_layout_json_text , "layoutJsonText")
DECLARE_CONSTANT_QSTRING(ent_params_knl_cmptbl_vsns , "kernelCompatibleVersions")

DECLARE_CONSTANT_QSTRING(ent_rels , "relations")
DECLARE_CONSTANT_QSTRING(ent_rel_a_sig , "sigA")
DECLARE_CONSTANT_QSTRING(ent_rel_b_sig , "sigB")
DECLARE_CONSTANT_QSTRING(ent_rel_ectype , "ectype")
DECLARE_CONSTANT_QSTRING(ent_rel_lipper_plugins_a2b , "lpprPlgnA2B")
DECLARE_CONSTANT_QSTRING(ent_rel_lipper_plugins_b2a , "lpprPlgnB2A")
DECLARE_CONSTANT_QSTRING(ent_rel_sgg , "sugg")
DECLARE_CONSTANT_QSTRING(ent_rel_sgg_note , "suggNote")
DECLARE_CONSTANT_QSTRING(ent_rel_sgg_note_i18n , "suggNoteI18n")

DECLARE_CONSTANT_QSTRING(ent_rel_inst_idsn_a , "idsnA")
DECLARE_CONSTANT_QSTRING(ent_rel_inst_idsn_b , "idsnB")
DECLARE_CONSTANT_QSTRING(ent_rel_inst_actsig_a , "actSigA")
DECLARE_CONSTANT_QSTRING(ent_rel_inst_actsig_b , "actSigB")

DECLARE_CONSTANT_QSTRING(relinst_relations , "relations")

DECLARE_CONSTANT_QSTRING(allow_to_build , "allowToBuild")

DECLARE_CONSTANT_QSTRING(snapshot_for_cituestream          , "snapshotForCitueStream")
DECLARE_CONSTANT_QSTRING(snapshot_mpxdefpacks              , "snapshotMpxDefPacks")
DECLARE_CONSTANT_QSTRING(snapshot_entities                 , "snapshotEntities")
DECLARE_CONSTANT_QSTRING(snapshot_entity_categories        , "snapshotEntityCategories")
DECLARE_CONSTANT_QSTRING(snapshot_entity_relations         , "snapshotEntityRelations")


typedef QPair<QString, QString> EntityRelationPairKeyType;

struct EntityRelationPairKeyBuilder {

public:

    static EntityRelationPairKeyType build_pairkey(const QSet<QString>& set) {
        EntityRelationPairKeyType r;
        auto list = set.toList();
        std::sort(list.begin(), list.end());
        assert(list.size() == 2);
        r.first = list.first();
        r.second = list.last();
        return r;
    }

    static QString build_pairkey_str(EntityRelationPairKeyType pairkey) {
        return QString("%1&&%2").arg(pairkey.first).arg(pairkey.second);
    }

    static EntityRelationPairKeyType extract_pairkey_from_string(const QString& s) {
        auto parts = s.split("&&", QString::SkipEmptyParts);
        assert(parts.size() == 2);
        return qMakePair(parts.first(), parts.last());
    }
};

enum EntityCompatibilityType {

    EntityCompatibilityDetectable = 0,
    EntityCompatibilityCommunicatable = 1

};

struct EntityCompatibilityTypeToName : public QMap<EntityCompatibilityType, QString>
{
    EntityCompatibilityTypeToName()
    {
        operator[](EntityCompatibilityDetectable)     = "Detectable";
        operator[](EntityCompatibilityCommunicatable) = "Communicatable";
    }

    static QList<EntityCompatibilityType> list()
    {
        QList<EntityCompatibilityType> l;
        l << EntityCompatibilityDetectable
          << EntityCompatibilityCommunicatable
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(EntityCompatibilityTypeToName , entity_compatibility_type_to_name)

}

#endif // AOS_KERNEL_PRODUCT_GLOBAL_H
