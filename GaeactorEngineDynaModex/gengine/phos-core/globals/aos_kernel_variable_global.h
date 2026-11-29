#ifndef AOS_KERNEL_VARIABLE_GLOBAL_H
#define AOS_KERNEL_VARIABLE_GLOBAL_H

#include <QString>
#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

enum VariableType {
    VARIABLE_INTEGER = 0,
    VARIABLE_NUMBER = 1,
    VARIABLE_STRING = 2,
    VARIABLE_BOOL = 3,
    VARIABLE_BYTES = 4,
    VARIABLE_MISSION_POINTS = 99,
    VARIABLE_BINFILE = 100,
    VARIABLE_ASCIIFILE = 101,
    VARIABLE_PX4_FIRMWARE_IMAGE = 102,
    VARIABLE_CSVFILE = 103,
    VARIABLE_UNDEFINED = 999999
};

struct VariableTypeHelper : public QMap<VariableType, QString>
{
    VariableTypeHelper()
    {
        operator[](VARIABLE_INTEGER)            = "Integer";
        operator[](VARIABLE_NUMBER)             = "Number";
        operator[](VARIABLE_STRING)             = "String";
        operator[](VARIABLE_BOOL)               = "Boolean";
        operator[](VARIABLE_BYTES)              = "Bytes";
        operator[](VARIABLE_MISSION_POINTS)     = "MissionPoints";
        operator[](VARIABLE_BINFILE)            = "BinaryFile";
        operator[](VARIABLE_ASCIIFILE)          = "ASCIIFile";
        operator[](VARIABLE_PX4_FIRMWARE_IMAGE) = "PX4 Firmware Image";
        operator[](VARIABLE_CSVFILE)            = "CSVFile";
        operator[](VARIABLE_UNDEFINED)          = "---Undefined---";
    }

    static bool is_file_type(const VariableType& type) {
        return type == VARIABLE_BINFILE
               || type == VARIABLE_ASCIIFILE
               || type == VARIABLE_PX4_FIRMWARE_IMAGE
               || type == VARIABLE_CSVFILE
            ;
    }

    static bool is_number_type(const VariableType& type) {
        return type == VARIABLE_INTEGER
               || type == VARIABLE_NUMBER
            ;
    }

    static QList<VariableType> list()
    {
        QList<VariableType> l;
        l
            << VARIABLE_INTEGER
            << VARIABLE_NUMBER
            << VARIABLE_STRING
            << VARIABLE_BOOL
            << VARIABLE_BYTES
            << VARIABLE_MISSION_POINTS
            << VARIABLE_BINFILE
            << VARIABLE_ASCIIFILE
            << VARIABLE_PX4_FIRMWARE_IMAGE
            << VARIABLE_CSVFILE
            << VARIABLE_UNDEFINED
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VariableTypeHelper , variable_type_to_name)

enum ImageDataInJSONType {

    ImageDataInJSONRaw = 0,
    ImageDataInJSONBase64 = 1

};

struct ImageDataInJSONNameTypeHelper : public QMap<QString, ImageDataInJSONType>
{
    ImageDataInJSONNameTypeHelper()
    {
        operator[]("Raw") = aos::ImageDataInJSONRaw;
        operator[]("Base64") = aos::ImageDataInJSONBase64;
    }

    static QStringList list()
    {
        QStringList l;
        l
            << "Raw"
            << "Base64"
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(ImageDataInJSONNameTypeHelper , image_data_in_json_name2type_helper)


struct ImageDataInJSONTypeNameHelper : public QMap<ImageDataInJSONType, QString>
{
    ImageDataInJSONTypeNameHelper()
    {
        operator[](aos::ImageDataInJSONRaw) = "Raw";
        operator[](aos::ImageDataInJSONBase64) = "Base64";
    }

    static QList<aos::ImageDataInJSONType> list()
    {
        QList<aos::ImageDataInJSONType> l;
        l
            << aos::ImageDataInJSONRaw
            << aos::ImageDataInJSONBase64
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(ImageDataInJSONTypeNameHelper , image_data_in_json_type2name_helper)


enum VariableAccessOptions {

    VariableAccessUndefined = 0,
    VariableAccessReadable = 1,
    VariableAccessWritable = 2,
    VariableAccessSelectable = 4,
    VariableAccessCycled = 8,
    VariableAccessSpinnable = 16
};

enum VariableAccessComboOptions {

    VariableAccessComboNone = VariableAccessUndefined, // 0, vain label
    VariableAccessComboLabel = VariableAccessReadable, // 1, readonly label
    VariableAccessComboInput = VariableAccessReadable + VariableAccessWritable, // 3, input
    VariableAccessComboSelect = VariableAccessReadable + VariableAccessSelectable,  // 5, combobox
    VariableAccessComboInputSelect = VariableAccessReadable + VariableAccessWritable + VariableAccessSelectable, // 7 inputable combobox
    VariableAccessComboCycled = VariableAccessCycled,
    VariableAccessComboSpinnable = VariableAccessSpinnable + VariableAccessWritable
};

struct VariableAccessComboOptionsHelper : public QMap<VariableAccessComboOptions, QString>
{
    VariableAccessComboOptionsHelper()
    {
        operator[](VariableAccessComboNone) = "None";
        operator[](VariableAccessComboLabel) = "Label";
        operator[](VariableAccessComboInput) = "Input";
        operator[](VariableAccessComboSelect) = "Select";
        operator[](VariableAccessComboInputSelect) = "InputSelect";
        operator[](VariableAccessComboCycled) = "Cycled";
        operator[](VariableAccessComboSpinnable) = "Spinnable";
    }

    static QList<VariableAccessComboOptions> list()
    {
        QList<VariableAccessComboOptions> l;
        l
            << VariableAccessComboNone
            << VariableAccessComboLabel
            << VariableAccessComboInput
            << VariableAccessComboSelect
            << VariableAccessComboInputSelect
            << VariableAccessComboCycled
            << VariableAccessComboSpinnable
            ;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VariableAccessComboOptionsHelper , variable_access_combo_options_to_name)

DECLARE_CONSTANT_QSTRING(vardef_signature , "signature")
DECLARE_CONSTANT_QSTRING(vardef_name , "name")
DECLARE_CONSTANT_QSTRING(vardef_name_en , "nameEn")
DECLARE_CONSTANT_QSTRING(vardef_name_i18n , "nameI18n")
DECLARE_CONSTANT_QSTRING(vardef_note , "note")
DECLARE_CONSTANT_QSTRING(vardef_note_en , "noteEn")
DECLARE_CONSTANT_QSTRING(vardef_note_i18n , "noteI18n")
DECLARE_CONSTANT_QSTRING(vardef_type , "type")
DECLARE_CONSTANT_QSTRING(vardef_schema , "schema")
DECLARE_CONSTANT_QSTRING(vardef_default_value , "vardefault")
DECLARE_CONSTANT_QSTRING(vardef_unit , "unit")
DECLARE_CONSTANT_QSTRING(vardef_tosi , "toSI")
DECLARE_CONSTANT_QSTRING(vardef_access , "access") // 0: n/a, 1: readable, 2: writable, 4: selectable
DECLARE_CONSTANT_QSTRING(vardef_uri , "uri") // external data uri
DECLARE_CONSTANT_QSTRING(vardef_icon , "icon")
DECLARE_CONSTANT_QSTRING(vardef_options_uri , "optionsUri")
DECLARE_CONSTANT_QSTRING(vardef_options , "options")
DECLARE_CONSTANT_QSTRING(vardef_format , "format")
DECLARE_CONSTANT_QSTRING(vardef_consensus , "consensus")
DECLARE_CONSTANT_QSTRING(vardef_precision , "precision")
const int     vardef_precision_default = -1;
DECLARE_CONSTANT_QSTRING(vardef_extra_settings , "extraSettings")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_size , "sgmtsz")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_jsonkey , "jsonKey")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_jsonkey_default , "image")
const int     vardef_exstr_sgmt_size_default = 1024;
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_decompressor , "decompressor")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_decompressor_default , "zlib")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_jsonkey_imagesize , "jsonKeyImageSize")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_jsonkey_imagesize_default , "image_size")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_type , "sgmttype")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_bytes_width , "sgmtsz")
DECLARE_CONSTANT_QSTRING(vardef_exstr_sgmt_chars_width , "sgmtsz")

DECLARE_CONSTANT_QSTRING(vardef_exstr_csv_column_names , "csvColumnNames")

DECLARE_CONSTANT_QSTRING(vardef_bitmask_width , "bitmaskWidth")
DECLARE_CONSTANT_QSTRING(vardef_bitmasked_vardefs , "bitmaskedVardefs")
const int     vardef_bitmask_width_default = 0;
DECLARE_CONSTANT_QSTRING(vardef_bitmask , "bitmask")
DECLARE_CONSTANT_QSTRING(vardef_bitmask_vardef , "bitmaskVardef")

//DECLARE_CONSTANT_QSTRING(vardef_tablefunc     , "tfunc")
//DECLARE_CONSTANT_QSTRING(vardef_tablefunc_d   , "tfuncd")
//DECLARE_CONSTANT_QSTRING(vardef_tablefunc_n1  , "n1") //x1 variable name
//DECLARE_CONSTANT_QSTRING(vardef_tablefunc_n2  , "n2") //x2 variable name
//DECLARE_CONSTANT_QSTRING(vardef_tablefunc_x1  , "x1") //x1 value
//DECLARE_CONSTANT_QSTRING(vardef_tablefunc_x2  , "x2") //x2 value
//DECLARE_CONSTANT_QSTRING(vardef_tablefunc_y   , "y")  // y value
//DECLARE_CONSTANT_QSTRING(vardef_tablefunc_interp   , "i")  // interpolation method

DECLARE_CONSTANT_QSTRING(varopt_value , "value")
DECLARE_CONSTANT_QSTRING(varopt_note , "note")
DECLARE_CONSTANT_QSTRING(varopt_note_i18n , "noteI18n")
DECLARE_CONSTANT_QSTRING(varopt_order , "order")
DECLARE_CONSTANT_QSTRING(varopt_as_default , "asDefault")
DECLARE_CONSTANT_QSTRING(varopt_selectable , "selectable")

DECLARE_CONSTANT_QSTRING(vardef_cfg_signature , "signature")
DECLARE_CONSTANT_QSTRING(vardef_cfg_name , "cfgName")
DECLARE_CONSTANT_QSTRING(vardef_cfg_name_en , "cfgNameEn")
DECLARE_CONSTANT_QSTRING(vardef_cfg_name_i18n , "cfgNameI18n")
DECLARE_CONSTANT_QSTRING(vardef_cfg_icon , "cfgIcon") // icon alias
DECLARE_CONSTANT_QSTRING(vardef_vars , "vars")

DECLARE_CONSTANT_QSTRING(vardefpack_constraints , "vdpcnstrnts")
DECLARE_CONSTANT_QSTRING(vardefpack_constraint_dominant_varname , "dmntvar")
DECLARE_CONSTANT_QSTRING(vardefpack_constraint_support_varnames , "spptvars")
DECLARE_CONSTANT_QSTRING(vardefpack_constraint_expression , "expression")


DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints , "vdpSchmCnstrnts")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_dmnt_var , "vdpSchmDmntVar")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_sppt_vars , "vdpSchmSpptVars")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_expr , "vdpSchmExpr")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_sffx_min , "___min")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_sffx_min_exclusive , "___minexcl")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_sffx_max , "___max")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_sffx_max_exclusive , "___maxexcl")
DECLARE_CONSTANT_QSTRING(vardefpack_schm_constraints_sffx_mof , "___multipleOf")


DECLARE_CONSTANT_QSTRING(vardef_prefix , "vd_")
DECLARE_CONSTANT_QSTRING(vardefpack_prefix , "vdp_")

const int vardef_option_order_default = -99999;

DECLARE_CONSTANT_QSTRING(cnsnss_consensuses , "consensuses")
DECLARE_CONSTANT_QSTRING(cnsnss_name , "name")
DECLARE_CONSTANT_QSTRING(cnsnss_note , "note")
DECLARE_CONSTANT_QSTRING(cnsnss_note_i18n , "noteI18n")
DECLARE_CONSTANT_QSTRING(cnsnss_unit_si , "unitSI")
DECLARE_CONSTANT_QSTRING(cnsnss_name_regex , "^cnsnss_[a-z0-9_]+$")
DECLARE_CONSTANT_QSTRING(cnsnss_value_name , "name")
DECLARE_CONSTANT_QSTRING(cnsnss_value_value , "value")

DECLARE_CONSTANT_QSTRING(varpack_details_vdp , "vdp")
DECLARE_CONSTANT_QSTRING(varpack_defails_vars , "vars")

DECLARE_CONSTANT_QSTRING(vardef_schema_type , "type")
DECLARE_CONSTANT_QSTRING(vardef_schema_number , "number")
DECLARE_CONSTANT_QSTRING(vardef_schema_minexcl , "exclusiveMinimum")
DECLARE_CONSTANT_QSTRING(vardef_schema_maxexcl , "exclusiveMaximum")
DECLARE_CONSTANT_QSTRING(vardef_schema_min , "minimum")
DECLARE_CONSTANT_QSTRING(vardef_schema_max , "maximum")
DECLARE_CONSTANT_QSTRING(vardef_schema_multiple_of , "multipleOf")

struct VarDefPackSchemaSuffixKeyWordMap : public QMap<QString, QString> {

    VarDefPackSchemaSuffixKeyWordMap() {
        operator[](vardefpack_schm_constraints_sffx_min) = vardef_schema_min;
        operator[](vardefpack_schm_constraints_sffx_max) = vardef_schema_max;
        operator[](vardefpack_schm_constraints_sffx_min_exclusive) = vardef_schema_minexcl;
        operator[](vardefpack_schm_constraints_sffx_max_exclusive) = vardef_schema_maxexcl;
        operator[](vardefpack_schm_constraints_sffx_mof) = vardef_schema_multiple_of;
    }

};

DECLARE_CONSTANT_STRUCT_TYPEDEF(VarDefPackSchemaSuffixKeyWordMap , vdp_schema_sffx_keyword_map)



}
#endif // AOS_KERNEL_VARIABLE_GLOBAL_H
