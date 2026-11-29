#include "ParameterDef.h"
#include "frama.h"
//#include "AosKernelPlugin.h"
#include "AosKernelCommon.h"
#include "InterfaceItem.h"
#include "JsonSchemaValidator.h"

#include "FrameEngineCore.h"
#include "definitions/ParamValuePack.h"
#include "definitions/CheckSumSettings.h"
//#include "definitions/framedefs.h"
#include "definitions/fillers.h"

#include "aos_kernel_global_json_suffix.h"


//aos::ParameterDef::ParameterDef(aos::FrameDef *frame_def, QObject *parent)
//    : QObject(parent)
//    , frame_engine_(nullptr)
////    , frame_def_(frame_def)
//    , endianness_(aos::LittleEndian)
//    , sugar_(nullptr)
//    , validator_(new aos::JsonSchemaValidator(this))
//    , dynamic_significant_(false)

//{
//    this->init();
//}

aos::ParameterDef::ParameterDef(aos::FrameEngineCore *frame_engine, QObject *parent)
    : QObject (parent)
    , frame_engine_(frame_engine)
//    , frame_def_(nullptr)
    , sugar_(nullptr)
    , dynamic_significant_(false)
{
    this->init();
}

aos::ParameterDef::ParameterDef(const aos::ParameterDef &paramdef, QObject *parent)
    : QObject(parent)
    , frame_engine_(paramdef.frame_engine())
//    , frame_def_(paramdef.frame_def_)
    , endianness_(paramdef.endianness())
    , nameexport_(paramdef.nameexport())
    , name_(paramdef.name())
    , alias_(paramdef.alias())
    , note_(paramdef.note())
    , width_(paramdef.width())
    , dim_(paramdef.dim())
    , type_(paramdef.type())
    , unit_(paramdef.unit())
    , schema_(paramdef.schema())
    , dfltval_(paramdef.dfltval())
    , scale_(paramdef.scale())
    , order_(paramdef.order())
    , byte_enums_name_(paramdef.byte_enums_name())
    , sugar_(new aos::ParamSugar(paramdef.sugar()))
    , validator_(new JsonSchemaValidator(this))
    , dynamic_significant_(paramdef.dynamic_significant())
{

}

aos::ParameterDef &aos::ParameterDef::operator=(const aos::ParameterDef &paramdef)
{
    frame_engine_ = paramdef.frame_engine();
//    frame_def_ = paramdef.frame_def_;
    endianness_ = paramdef.endianness();
    nameexport_ = paramdef.nameexport();
    name_ = paramdef.name();
    alias_ = paramdef.alias();
    note_ = paramdef.note();
    width_ = paramdef.width();
    dim_ = paramdef.dim();
    type_ = paramdef.type();
    unit_ = paramdef.unit();
    schema_ = paramdef.schema();
    dfltval_ = paramdef.dfltval();
    scale_ = paramdef.scale();
    order_ = paramdef.order();
    byte_enums_name_ = paramdef.byte_enums_name();
    sugar_ = new aos::ParamSugar(paramdef.sugar());
    validator_ = new JsonSchemaValidator(this);
    dynamic_significant_ = paramdef.dynamic_significant();
    return * this;
}

void aos::ParameterDef::init()
{
    this->nameexport_ = QByteArray();
    this->width_ = aos::PARAMETER_DEFAULT_WIDTH;
    this->dim_ = aos::PARAMETER_DEFAULT_DIM;
    this->scale_ = aos::PARAMETER_DEFAULT_SCALE;
    this->order_ = aos::PARAMETER_DEFAULT_ORDER;
    this->byte_enums_name_ = aos::EMPTY_STR;
    this->sugar_ = new aos::ParamSugar(this);
    this->sugar()->set_param_name(this->name());
    this->sugar()->set_note(aos::FRAMA_FRAME_SUGAR_DEFAULT_NOTE);
    this->sugar()->set_schema(aos::AosKernelCommon::string_to_json_object("{}"));
}

bool aos::ParameterDef::dynamic_significant() const
{
    return dynamic_significant_;
}

void aos::ParameterDef::set_dynamic_significant(bool dynamic_significant)
{
    dynamic_significant_ = dynamic_significant;
}

QByteArray aos::ParameterDef::nameexport() const
{
    return nameexport_;
}

void aos::ParameterDef::set_nameexport(const QByteArray &nameexport)
{
    nameexport_ = nameexport;
}

aos::Endianness aos::ParameterDef::endianness() const
{
    return endianness_;
}

void aos::ParameterDef::set_endianness(const aos::Endianness &endianness)
{
    endianness_ = endianness;
}

QJsonValue aos::ParameterDef::examplify(aos::FrameEngineCore *engine)
{
    /**
     *
     * 1. 如果是枚举型有2种处理方式
     *
     */
    if (byte_enum_set() != nullptr) {
        if (byte_enum_set()->by_bits()) {
            /**
             *
             * 1.1 如果是比特位枚举型，此时需要给出每个位的数组作为example
             *
             */
            QJsonArray bit_ja;
            int size = byte_enum_set()->bit_enum_bitmasks().size();
            for (int i = 0; i < size; ++i) {
                bit_ja.append(0); // bit位枚举直接取零值构建bit_ja即可
            }
            return bit_ja;
        } else {
            /**
             *
             * 1.2 如果是普通枚举型，此时需要提供第一个枚举型作为默认example值
             *
             */
            QByteArray keyedname = byte_enum_set()->get_byte_enum_by_default_or_1st_enum();
            aos::ByteEnum* be = byte_enum_set()->byte_enum_or_null(keyedname);
            if (be != nullptr) {
                return QString(be->bytes().toHex());
            } else {
                // 如果枚举值为空，则使用默认值
                QByteArray dftval = dfltval_or_zero_fill();
                return QString(dftval.toHex());
            }
        }
    } else {
        /**
         *
         * 2. 如果不是枚举型，则直接提取参数作为example数据
         * 2.1 如果不是变长度类型VariantSize，此时直接提取默认值或填充0作为返回
         */
        if (type() != aos::ParamDataVariantSize) {
            QByteArray dftval = dfltval_or_zero_fill();
            switch (type()) {
            case aos::ParamDataUINT8:
            case aos::ParamDataINT8: {
                qint8 i = aos::AosKernelCommon::to_value8(dftval);
                return i;
            }
            case aos::ParamDataUINT16:
            case aos::ParamDataINT16: {
                qint16 i = aos::AosKernelCommon::to_value16(dftval);
                return i;
            }
            case aos::ParamDataULONG32:
            case aos::ParamDataLONG32: {
                qint32 i = aos::AosKernelCommon::to_value32(dftval);
                return i;
            }
            case aos::ParamDataULONGLONG64:
            case aos::ParamDataLONGLONG64: {
                qint64 i = aos::AosKernelCommon::to_value64(dftval);
                return i;
            }
            case aos::ParamDataFLOAT32: {
                float f = 0.0;
                if (!dftval.isEmpty()) {
                    memcpy(&f, dftval.data(), sizeof(f));
                }
                return static_cast<double>(f);
            }
            case aos::ParamDataDOUBLE64: {
                double d = 0.0;
                if (!dftval.isEmpty()) {
                    memcpy(&d, dftval.data(), sizeof(d));
                }
                return d;
            }
            default: {
                if (this->sugar()->sugar_value_type() == aos::SugarValueString) {
                    QString orig;
                    return orig.leftJustified(width(), 'A');
                } else {
                    return QString(dftval.toHex());
                }
            }
            }
        } else {
            /**
             *
             * 2.2 如果是变长度类型VariantSize，此时需要构建filler相应的参数
             *
             */
            auto filler = engine->filler_by_target_or_null(this->name());
            if (filler != nullptr) {
                return filler->examplify(engine);
            } else {
                THROW_EXCEPTION_INFO(tr("Filler not set for current parameter as target.") + name())
            }
        }
    }
}

bool aos::ParameterDef::check_schema(QByteArray value, QString& error)
{
    // schema does not take effect when type is variant size
    if (type() == aos::ParamDataType::ParamDataVariantSize) {
        error.clear();
        return true;
    }

    // check if value input match schema
    if (this->schema().isEmpty()) {
        error.clear();
        return true;
    } else {
        auto width = value.size();
        if (width != this->width()) {
            error = tr("Width mismatch(input!=demand):") + QString("%1!=%2").arg(width).arg(this->width());
            return false;
        } else {
            auto jv = bytearray_to_jsonvalue(value);
            auto is_valid = validator_->validate_input(jv, error);
            if (is_valid) {
                error.clear();
            }
            return is_valid;
        }
    }
}

bool aos::ParameterDef::is_sugar_value_type_conflicting_enum_type()
{
    return
        this->byte_enum_set() != nullptr
        &&
        this->sugar()->sugar_value_type() != aos::SugarValueHexVar;
}

QJsonValue aos::ParameterDef::bytearray_to_jsonvalue(QByteArray ba)
{
    if (aos::ParamDataTypeHelper::is_int_type(type())) {
        return aos::AosKernelCommon::bytearray_to_int32(ba);
    } else if (aos::ParamDataTypeHelper::is_float_type(type())) {
        return static_cast<double>(aos::AosKernelCommon::bytearray_to_float(ba));
    } else if (aos::ParamDataTypeHelper::is_double_type(type())) {
        return aos::AosKernelCommon::bytearray_to_double(ba);
    } else if (aos::ParamDataTypeHelper::is_variant_type(type())) {
        auto sgrtyp = sugar()->sugar_value_type();
        if(sgrtyp == aos::SugarValueHexVar) {
            return QString(ba.toHex());
        } else {
            return QString(ba);
        }
    } else {
        return QString(ba);
    }
}

aos::ParamSugar *aos::ParameterDef::sugar() const
{
    return sugar_;
}

void aos::ParameterDef::set_sugar(aos::ParamSugar *sugar)
{
    sugar_ = sugar;
}

QByteArray aos::ParameterDef::to_bytearray(int i)
{
    switch (type()) {
    case aos::ParamDataINT8: {qint8 ix = static_cast<qint8>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataINT16: {qint16 ix = static_cast<qint16>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataLONG32: {qint32 ix = static_cast<qint32>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataLONGLONG64: {qint64 ix = static_cast<qint64>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataUINT8: {quint8 ix = static_cast<quint8>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataUINT16: {quint16 ix = static_cast<quint16>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataULONG32: {quint32 ix = static_cast<quint32>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataULONGLONG64: {quint64 ix = static_cast<quint64>(i); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataFLOAT32: {float f = static_cast<float>(i); return QByteArray(reinterpret_cast<char*>(&f), sizeof (f));}
    case aos::ParamDataDOUBLE64: {double d = static_cast<double>(i); return QByteArray(reinterpret_cast<char*>(&d), sizeof (d));}
    case aos::ParamDataVARIANT8:
    case aos::ParamDataVARIANT16:
    case aos::ParamDataVARIANT24:
    case aos::ParamDataVARIANT32:
    case aos::ParamDataVARIANT40:
    case aos::ParamDataVARIANT48:
    case aos::ParamDataVARIANT56:
    case aos::ParamDataVARIANT64:
    case aos::ParamDataVARIANT72:
    case aos::ParamDataVARIANT80:
    case aos::ParamDataVARIANT128:
    case aos::ParamDataVARIANT256:
    case aos::ParamDataVARIANT512:
    case aos::ParamDataReserve16Bytes:
    case aos::ParamDataReserve32Bytes:
    case aos::ParamDataReserve64Bytes:
    case aos::ParamDataReserve128Bytes:
    case aos::ParamDataReserve256Bytes:
    case aos::ParamDataReserve512Bytes:
    case aos::ParamData010xBytes:
    case aos::ParamData020xBytes:
    case aos::ParamData030xBytes:
    case aos::ParamData040xBytes:
    case aos::ParamData050xBytes:
    case aos::ParamData060xBytes:
    case aos::ParamData070xBytes:
    case aos::ParamData080xBytes:
    case aos::ParamData090xBytes:
    case aos::ParamData100xBytes:
    case aos::ParamDataConstantBytes:
    default: {
        return QByteArray(width(), 0);
    }
    }
}

QByteArray aos::ParameterDef::to_bytearray(double d)
{
    switch (type()) {
    case aos::ParamDataINT8: {qint8 ix = static_cast<qint8>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataINT16: {qint16 ix = static_cast<qint16>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataLONG32: {qint32 ix = static_cast<qint32>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataLONGLONG64: {qint64 ix = static_cast<qint64>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataUINT8: {quint8 ix = static_cast<quint8>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataUINT16: {quint16 ix = static_cast<quint16>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataULONG32: {quint32 ix = static_cast<quint32>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataULONGLONG64: {quint64 ix = static_cast<quint64>(d); return QByteArray(reinterpret_cast<char*>(&ix), sizeof (ix));}
    case aos::ParamDataFLOAT32: {float f = static_cast<float>(d); return QByteArray(reinterpret_cast<char*>(&f), sizeof (f));}
    case aos::ParamDataDOUBLE64: {return QByteArray(reinterpret_cast<char*>(&d), sizeof (d));}
    case aos::ParamDataVARIANT8:
    case aos::ParamDataVARIANT16:
    case aos::ParamDataVARIANT24:
    case aos::ParamDataVARIANT32:
    case aos::ParamDataVARIANT40:
    case aos::ParamDataVARIANT48:
    case aos::ParamDataVARIANT56:
    case aos::ParamDataVARIANT64:
    case aos::ParamDataVARIANT72:
    case aos::ParamDataVARIANT80:
    case aos::ParamDataVARIANT128:
    case aos::ParamDataVARIANT256:
    case aos::ParamDataVARIANT512:
    case aos::ParamDataReserve16Bytes:
    case aos::ParamDataReserve32Bytes:
    case aos::ParamDataReserve64Bytes:
    case aos::ParamDataReserve128Bytes:
    case aos::ParamDataReserve256Bytes:
    case aos::ParamDataReserve512Bytes:
    case aos::ParamData010xBytes:
    case aos::ParamData020xBytes:
    case aos::ParamData030xBytes:
    case aos::ParamData040xBytes:
    case aos::ParamData050xBytes:
    case aos::ParamData060xBytes:
    case aos::ParamData070xBytes:
    case aos::ParamData080xBytes:
    case aos::ParamData090xBytes:
    case aos::ParamData100xBytes:
    case aos::ParamDataConstantBytes:
    default: {
        return QByteArray(width(), 0);
    }
    }
}

void aos::ParameterDef::set_frame_engine(FrameEngineCore *frame_engine)
{
    frame_engine_ = frame_engine;
}

aos::FrameEngineCore *aos::ParameterDef::frame_engine() const
{
    return frame_engine_;
}

void aos::ParameterDef::from_json(QJsonObject qjo)
{
    this->nameexport_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_NAME_EXPORT].toString().toUtf8();
    this->name_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_NAME].toString().toUtf8();
    this->note_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_NOTE].toString();
    this->width_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_WIDTH].toInt();
    QString type = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_TYPE].toString();
    this->type_ = GET_STRUCT_INSTANCE(aos::string_to_param_data_type).value(type);
    this->unit_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_UNIT].toString();
    this->dfltval_ = QByteArray::fromHex(qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_DFLTVAL].toString().toUtf8());
    auto schema_w_suffix = GET_QSTRING_FROM_CONST_CHAR_PTR(aos::FRAMA_FRAME_SEGMENT_PARAMETERS_SCHEMA) + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::json_object_string_suffix);
    if (qjo.contains(aos::FRAMA_FRAME_SEGMENT_PARAMETERS_SCHEMA)) {
        this->schema_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_SCHEMA].toObject();
    } else if (qjo.contains(schema_w_suffix)) {
        auto sjos = qjo[schema_w_suffix].toString();
        this->schema_ = aos::AosKernelCommon::string_to_json_object(sjos);
    } else {
        this->schema_ = QJsonObject();
    }
    this->dynamic_significant_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_DYNSIGNIFICANT].toBool(false);

    this->scale_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_SCALE].toDouble();
    this->order_ = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_ORDER].toInt();
    this->endianness_ = static_cast<aos::Endianness>(qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_ENDIANNESS].toInt());
    if (qjo.contains(aos::FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS)) {
        QJsonObject bejo = qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS].toObject();
        if (!bejo.isEmpty()) {
            this->byte_enums_name_ = bejo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS_NAME].toString().toUtf8();
        }
    }
    Q_ASSERT(this->sugar_ != nullptr);
    QJsonObject sugar_jo = qjo[aos::FRAMA_FRAME_PAYLOAD_SUGAR].toObject();
    this->sugar_->from_json(sugar_jo);
}

void aos::ParameterDef::to_json(QJsonObject &jo)
{
    QJsonObject qjo;
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_NAME_EXPORT]    = QString(this->nameexport());
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_NAME]           = QString(this->name());
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_NOTE]           = this->note();
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_WIDTH]          = this->width_original();
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_TYPE]           = GET_STRUCT_INSTANCE(aos::param_data_type_to_string).value(this->type());
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_UNIT]           = this->unit();
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_SCHEMA]         = this->schema();
    qjo[GET_QSTRING_FROM_CONST_CHAR_PTR(aos::FRAMA_FRAME_SEGMENT_PARAMETERS_SCHEMA) + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::json_object_string_suffix)] = aos::AosKernelCommon::json_object_to_string(this->schema());
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_DYNSIGNIFICANT] = this->dynamic_significant();
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_DFLTVAL]        = QString(this->dfltval_.toHex());
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_SCALE]          = this->scale();
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_ORDER]          = this->order();
    qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_ENDIANNESS]     = this->endianness();
    if (byte_enums_name_ != aos::EMPTY_STR) {
        QJsonObject bejo;
        bejo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS_NAME] = QString(this->byte_enums_name());
        qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS] = bejo;
    } else {
        qjo[aos::FRAMA_FRAME_SEGMENT_PARAMETERS_BYTE_ENUMS] = QJsonObject();
    }
    Q_ASSERT(this->sugar_ != nullptr);
    QJsonObject sugar_jo;
    if (this->sugar_->param_name().isEmpty()) {
        this->sugar()->set_param_name(this->name());
    }
    if (this->sugar_->note().isEmpty()) {
        this->sugar()->set_note(this->note());
    }
    this->sugar_->to_json(sugar_jo);
    qjo[aos::FRAMA_FRAME_PAYLOAD_SUGAR] = sugar_jo;
    jo = qjo;
}

QByteArray aos::ParameterDef::dfltval() const
{
    return this->dfltval_;
}


int aos::ParameterDefEx::param_index() const
{
    return param_index_;
}

void aos::ParameterDefEx::set_param_index(int param_index)
{
    param_index_ = param_index;
}

aos::ParameterDef *aos::ParameterDefEx::pdef() const
{
    return pdef_;
}

void aos::ParameterDefEx::set_pdef(aos::ParameterDef *pdef)
{
    pdef_ = pdef;
}

int aos::ParameterDefEx::width(QByteArray framehex, aos::FrameEngineCore *engine)
{
    return pdef()->width_by_frame(framehex, engine);
}

aos::ParameterDefEx::ParameterDefEx(aos::ParameterDef *pdef, QObject *parent)
    : QObject (parent)
    , pdef_(pdef)
    , byte_start_index_(aos::PARAMETER_DEFAULT_INDEX)
    , param_index_(aos::PARAMETER_DEFAULT_INDEX)
{

}

void aos::ParameterDefEx::from_json(QJsonObject qjo)
{
    this->pdef()->from_json(qjo);
    this->byte_start_index_ = qjo[aos::FRAMA_PDEFEX_BYTE_START_INDEX].toInt();
    this->param_index_ = qjo[aos::FRAMA_PDEFEX_PARAM_INDEX].toInt();
}

void aos::ParameterDefEx::to_json(QJsonObject &qjo)
{
    this->pdef()->to_json(qjo);
    qjo[aos::FRAMA_PDEFEX_BYTE_START_INDEX] = this->byte_start_index();
    qjo[aos::FRAMA_PDEFEX_PARAM_INDEX] = this->param_index();
}

int aos::ParameterDefEx::byte_start_index() const
{
    return byte_start_index_;
}

void aos::ParameterDefEx::set_byte_start_index(int byte_start_index)
{
    byte_start_index_ = byte_start_index;
}

QByteArray aos::ParameterDef::alias() const
{
    return alias_;
}

void aos::ParameterDef::set_alias(const QByteArray &alias)
{
    alias_ = alias;
}

QString aos::ParameterDef::display_default_value() const
{
    switch (type()) {
    case aos::ParamDataINT8:
    case aos::ParamDataINT16:
    case aos::ParamDataLONG32:
    case aos::ParamDataLONGLONG64:
    case aos::ParamDataUINT8:
    case aos::ParamDataUINT16:
    case aos::ParamDataULONG32:
    case aos::ParamDataULONGLONG64: {
        qint64 i = 0;
        memcpy(&i, this->dfltval().data(), this->width());
        return QString::number(i);
    }
    case aos::ParamDataFLOAT32:
    {
        float f = 0.0;
        memcpy(&f, this->dfltval().data(), sizeof(f));
        return QString::number(static_cast<double>(f));
    }
    case aos::ParamDataDOUBLE64: {
        double d = 0.0;
        memcpy(&d, this->dfltval().data(), sizeof(d));
        return QString::number(d);
    }
    case aos::ParamDataVARIANT8:
    case aos::ParamDataVARIANT16:
    case aos::ParamDataVARIANT24:
    case aos::ParamDataVARIANT32:
    case aos::ParamDataVARIANT40:
    case aos::ParamDataVARIANT48:
    case aos::ParamDataVARIANT56:
    case aos::ParamDataVARIANT64:
    case aos::ParamDataVARIANT72:
    case aos::ParamDataVARIANT80:
    case aos::ParamDataVARIANT128:
    case aos::ParamDataVARIANT256:
    case aos::ParamDataVARIANT512:
    case aos::ParamDataReserve16Bytes:
    case aos::ParamDataReserve32Bytes:
    case aos::ParamDataReserve64Bytes:
    case aos::ParamDataReserve128Bytes:
    case aos::ParamDataReserve256Bytes:
    case aos::ParamDataReserve512Bytes:
    case aos::ParamData010xBytes:
    case aos::ParamData020xBytes:
    case aos::ParamData030xBytes:
    case aos::ParamData040xBytes:
    case aos::ParamData050xBytes:
    case aos::ParamData060xBytes:
    case aos::ParamData070xBytes:
    case aos::ParamData080xBytes:
    case aos::ParamData090xBytes:
    case aos::ParamData100xBytes:
    case aos::ParamDataConstantBytes:
    default: {
        return QString(this->dfltval().toHex());
    }
    }
}

QString aos::ParameterDef::display()
{
    return QString("%1/%2").arg(QString(name())).arg(note());
}

QByteArray aos::ParameterDef::dfltval_or_zero_fill()
{
    if (!this->dfltval().isEmpty()) {
        return this->dfltval();
    } else {
        return QByteArray(this->width(), 0);
    }
}

QJsonValue aos::ParameterDef::dfltval_to_jsonvalue()
{
    switch (type()) {
    case aos::ParamDataINT8:
    case aos::ParamDataINT16:
    case aos::ParamDataLONG32:
    case aos::ParamDataLONGLONG64:
    case aos::ParamDataUINT8:
    case aos::ParamDataUINT16:
    case aos::ParamDataULONG32:
    case aos::ParamDataULONGLONG64: {
        if (this->width() <= 0) return 0;
        qint64 i = 0;
        memcpy(&i, this->dfltval().data(), static_cast<size_t>(this->width()));
        return QJsonValue(i);
    }
    case aos::ParamDataFLOAT32:
    {
        float f = 0.0;
        memcpy(&f, this->dfltval().data(), sizeof(f));
        return QJsonValue(static_cast<qint64>(f));
    }
    case aos::ParamDataDOUBLE64: {
        double d = 0.0;
        memcpy(&d, this->dfltval().data(), sizeof(d));
        return QJsonValue(static_cast<qint64>(d));
    }
    case aos::ParamDataVARIANT8:
    case aos::ParamDataVARIANT16:
    case aos::ParamDataVARIANT24:
    case aos::ParamDataVARIANT32:
    case aos::ParamDataVARIANT40:
    case aos::ParamDataVARIANT48:
    case aos::ParamDataVARIANT56:
    case aos::ParamDataVARIANT64:
    case aos::ParamDataVARIANT72:
    case aos::ParamDataVARIANT80:
    case aos::ParamDataVARIANT128:
    case aos::ParamDataVARIANT256:
    case aos::ParamDataVARIANT512:
    case aos::ParamDataReserve16Bytes:
    case aos::ParamDataReserve32Bytes:
    case aos::ParamDataReserve64Bytes:
    case aos::ParamDataReserve128Bytes:
    case aos::ParamDataReserve256Bytes:
    case aos::ParamDataReserve512Bytes:
    case aos::ParamData010xBytes:
    case aos::ParamData020xBytes:
    case aos::ParamData030xBytes:
    case aos::ParamData040xBytes:
    case aos::ParamData050xBytes:
    case aos::ParamData060xBytes:
    case aos::ParamData070xBytes:
    case aos::ParamData080xBytes:
    case aos::ParamData090xBytes:
    case aos::ParamData100xBytes:
    case aos::ParamDataConstantBytes:
    default: {
        return QJsonValue(QString(dfltval_or_zero_fill()));
    }
    }
}

qint64 aos::ParameterDef::dfltval_to_int()
{
    switch (type()) {
    case aos::ParamDataINT8:
    case aos::ParamDataINT16:
    case aos::ParamDataLONG32:
    case aos::ParamDataLONGLONG64:
    case aos::ParamDataUINT8:
    case aos::ParamDataUINT16:
    case aos::ParamDataULONG32:
    case aos::ParamDataULONGLONG64: {
        if (this->width() <= 0) return 0;
        qint64 i = 0;
        memcpy(&i, this->dfltval().data(), static_cast<size_t>(this->width()));
        return i;
    }
    case aos::ParamDataFLOAT32:
    {
        float f = 0.0;
        memcpy(&f, this->dfltval().data(), sizeof(f));
        return static_cast<qint64>(f);
    }
    case aos::ParamDataDOUBLE64: {
        double d = 0.0;
        memcpy(&d, this->dfltval().data(), sizeof(d));
        return static_cast<qint64>(d);
    }
    case aos::ParamDataVARIANT8:
    case aos::ParamDataVARIANT16:
    case aos::ParamDataVARIANT24:
    case aos::ParamDataVARIANT32:
    case aos::ParamDataVARIANT40:
    case aos::ParamDataVARIANT48:
    case aos::ParamDataVARIANT56:
    case aos::ParamDataVARIANT64:
    case aos::ParamDataVARIANT72:
    case aos::ParamDataVARIANT80:
    case aos::ParamDataVARIANT128:
    case aos::ParamDataVARIANT256:
    case aos::ParamDataVARIANT512:
    case aos::ParamDataReserve16Bytes:
    case aos::ParamDataReserve32Bytes:
    case aos::ParamDataReserve64Bytes:
    case aos::ParamDataReserve128Bytes:
    case aos::ParamDataReserve256Bytes:
    case aos::ParamDataReserve512Bytes:
    case aos::ParamData010xBytes:
    case aos::ParamData020xBytes:
    case aos::ParamData030xBytes:
    case aos::ParamData040xBytes:
    case aos::ParamData050xBytes:
    case aos::ParamData060xBytes:
    case aos::ParamData070xBytes:
    case aos::ParamData080xBytes:
    case aos::ParamData090xBytes:
    case aos::ParamData100xBytes:
    case aos::ParamDataConstantBytes:
    default: {
        return 0;
    }
    }
}

double aos::ParameterDef::dfltval_to_double()
{
    switch (type()) {
    case aos::ParamDataINT8:
    case aos::ParamDataINT16:
    case aos::ParamDataLONG32:
    case aos::ParamDataLONGLONG64:
    case aos::ParamDataUINT8:
    case aos::ParamDataUINT16:
    case aos::ParamDataULONG32:
    case aos::ParamDataULONGLONG64: {
        if (this->width() <= 0) return 0;
        qint64 i = 0;
        memcpy(&i, this->dfltval().data(), static_cast<size_t>(this->width()));
        return static_cast<double>(i);
    }
    case aos::ParamDataFLOAT32:
    {
        float f = 0.0;
        memcpy(&f, this->dfltval().data(), sizeof(f));
        return static_cast<double>(f);
    }
    case aos::ParamDataDOUBLE64: {
        double d = 0.0;
        memcpy(&d, this->dfltval().data(), sizeof(d));
        return d;
    }
    case aos::ParamDataVARIANT8:
    case aos::ParamDataVARIANT16:
    case aos::ParamDataVARIANT24:
    case aos::ParamDataVARIANT32:
    case aos::ParamDataVARIANT40:
    case aos::ParamDataVARIANT48:
    case aos::ParamDataVARIANT56:
    case aos::ParamDataVARIANT64:
    case aos::ParamDataVARIANT72:
    case aos::ParamDataVARIANT80:
    case aos::ParamDataVARIANT128:
    case aos::ParamDataVARIANT256:
    case aos::ParamDataVARIANT512:
    case aos::ParamDataReserve16Bytes:
    case aos::ParamDataReserve32Bytes:
    case aos::ParamDataReserve64Bytes:
    case aos::ParamDataReserve128Bytes:
    case aos::ParamDataReserve256Bytes:
    case aos::ParamDataReserve512Bytes:
    case aos::ParamData010xBytes:
    case aos::ParamData020xBytes:
    case aos::ParamData030xBytes:
    case aos::ParamData040xBytes:
    case aos::ParamData050xBytes:
    case aos::ParamData060xBytes:
    case aos::ParamData070xBytes:
    case aos::ParamData080xBytes:
    case aos::ParamData090xBytes:
    case aos::ParamData100xBytes:
    case aos::ParamDataConstantBytes:
    default: {
        return 0;
    }
    }
}

void aos::ParameterDef::set_default_value(const QString &value)
{
    switch (type()) {
    case aos::ParamDataINT8: {
        bool ok = false;
        qint8 i = static_cast<qint8>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataINT16: {
        bool ok = false;
        qint16 i = static_cast<qint16>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataLONG32: {
        bool ok = false;
        qint32 i = static_cast<qint32>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataLONGLONG64: {
        bool ok = false;
        qint64 i = static_cast<qint64>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataUINT8: {
        bool ok = false;
        quint8 i = static_cast<quint8>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataUINT16: {
        bool ok = false;
        quint16 i = static_cast<quint16>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataULONG32: {
        bool ok = false;
        quint32 i = static_cast<quint32>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        quint32 i0 = 0;
        memcpy(&i0, dft.data(), sizeof (i0));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataULONGLONG64: {
        bool ok = false;
        quint64 i = static_cast<quint64>(value.toInt(&ok));
        if (!ok) {
            i = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&i), sizeof (i));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataFLOAT32: {
        bool ok = false;
        float f = value.toFloat(&ok);
        if (!ok) {
            f = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&f), sizeof (f));
        float f0 = 0.0;
        memcpy(&f0, dft.data(), sizeof (f0));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataDOUBLE64: {
        bool ok = false;
        double d = value.toDouble(&ok);
        if (!ok) {
            d = 0;
        }
        QByteArray dft(reinterpret_cast<const char *>(&d), sizeof (d));
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataVARIANT8:
    case aos::ParamDataVARIANT16:
    case aos::ParamDataVARIANT24:
    case aos::ParamDataVARIANT32:
    case aos::ParamDataVARIANT40:
    case aos::ParamDataVARIANT48:
    case aos::ParamDataVARIANT56:
    case aos::ParamDataVARIANT64:
    case aos::ParamDataVARIANT72:
    case aos::ParamDataVARIANT80:
    case aos::ParamDataVARIANT128:
    case aos::ParamDataVARIANT256:
    case aos::ParamDataVARIANT512:
    case aos::ParamDataReserve16Bytes:
    case aos::ParamDataReserve32Bytes:
    case aos::ParamDataReserve64Bytes:
    case aos::ParamDataReserve128Bytes:
    case aos::ParamDataReserve256Bytes:
    case aos::ParamDataReserve512Bytes:
    case aos::ParamData010xBytes:
    case aos::ParamData020xBytes:
    case aos::ParamData030xBytes:
    case aos::ParamData040xBytes:
    case aos::ParamData050xBytes:
    case aos::ParamData060xBytes:
    case aos::ParamData070xBytes:
    case aos::ParamData080xBytes:
    case aos::ParamData090xBytes:
    case aos::ParamData100xBytes:
    case aos::ParamDataConstantBytes:
    default: {
        QByteArray dft;
        bool ok = false;
        int i = value.toInt(&ok);
        if (ok && i == 0) {
            // to integer good and zero
            dft = QByteArray(this->width(), 0);
        } else {
            // to integer good, but not zero
            // convert to zero failed
            dft = QByteArray::fromHex(value.toUtf8());
            if (dft.size() != width()) {
                dft = dft.leftJustified(width(), 0);
            }
        }
        this->dfltval_ = dft;
        break;
    }
    case aos::ParamDataVariantSize: {
        this->dfltval_ = QByteArray();
        break;
    }
    }
}

int aos::ParameterDef::dim() const
{
    return dim_;
}

void aos::ParameterDef::set_dim(int dim)
{
    dim_ = dim;
}

int aos::ParameterDef::order() const
{
    return order_;
}

void aos::ParameterDef::set_order(int order)
{
    order_ = order;
}

void aos::ParameterDef::set_byte_enums_name(const QByteArray &byte_enums_name)
{
    byte_enums_name_ = byte_enums_name;
}

void aos::ParameterDef::set_scale(double scale)
{
    scale_ = scale;
}

aos::ByteEnumSet *aos::ParameterDef::byte_enum_set()
{
//    return this->frame_def_ == nullptr ? this->frame_engine_->enum_one_or_null(this->byte_enums_name())
//                                       : this->frame_def_->enum_one_or_null(this->byte_enums_name());
    return this->frame_engine_->enum_one_or_null(this->byte_enums_name());
}

QString aos::ParameterDef::explain(const QByteArray &value)
{
    if (this->byte_enum_set() != nullptr) {
        return this->byte_enum_set()->explain(value);
    } else {
        return this->note();
    }
}

QByteArrayList aos::ParameterDef::byte_enum_set_values()
{
    aos::ByteEnumSet * bes = byte_enum_set();
    if (bes != nullptr) {
        if (bes->by_bits()) {
            return QByteArrayList();
        } else {
            return bes->byte_enum_keys();
        }
    } else {
        return QByteArrayList();
    }
}

QByteArray aos::ParameterDef::enum_or_default_value()
{
    aos::ByteEnumSet * bes = byte_enum_set();
    if (bes == nullptr) {
        if (this->dfltval().isNull()) {
            QByteArray ba(this->width(), 0);
            return ba;
        } else {
            return this->dfltval();
        }
    } else {
        return byte_enum_set()->get_byte_enum_by_default_or_1st_enum();
    }
}

void aos::ParameterDef::set_schema(const QJsonObject &schema)
{
    schema_ = schema;
}

void aos::ParameterDef::set_unit(const QString &unit)
{
    unit_ = unit;
}

void aos::ParameterDef::set_type(const aos::ParamDataType &type)
{
    type_ = type;
}

void aos::ParameterDef::set_width(int width)
{
    width_ = width;
}

void aos::ParameterDef::set_note(const QString &note)
{
    note_ = note;
}

void aos::ParameterDef::set_name(const QByteArray &name)
{
    name_ = name;
}

QByteArray aos::ParameterDef::byte_enums_name() const
{
    return byte_enums_name_;
}

double aos::ParameterDef::scale() const
{
    return scale_;
}

QJsonObject aos::ParameterDef::schema() const
{
    return schema_;
}

QString aos::ParameterDef::unit() const
{
    return unit_;
}

aos::ParamDataType aos::ParameterDef::type() const
{
    return type_;
}

//int aos::ParameterDef::width(aos::ParamValuePack* ppvp, aos::FrameDef* fdef, aos::FrameEngineCore* engine) const
//{
//    auto using_framedef = [&ppvp, this](aos::FrameDef* fdef) {
//        auto filler = fdef->general()->filler_by_target_param_or_null(this->name());
//        if (filler != nullptr) {
//            if (ppvp == nullptr) {
//                return filler->width(fdef);
//            } else {
//                return filler->width(ppvp, fdef);
//            }
//        } else {
//            THROW_EXCEPTION_INFO("Filler not defined with name `" + this->name() + "`")
//        }
//    };

//    auto using_frameeng = [&ppvp, this](aos::FrameEngineCore* engine) {
//        auto filler = engine->filler_by_target_or_null(this->name());
//        if (filler != nullptr) {
//            if (ppvp == nullptr) {
//                return filler->width(engine);
//            } else {
//                return filler->width(ppvp, engine);
//            }
//        }else {
//            THROW_EXCEPTION_INFO("Filler not defined with name `" + this->name() + "`")
//        }
//    };


//    if (type() != aos::ParamDataVariantSize) {
//        return width_;
//    } else if (nullptr != fdef) {
//        return using_framedef(fdef);
//    } else if (engine != nullptr) {
//        return using_frameeng(engine);
//    } else if (this->frame_def_ != nullptr) {
//        return using_framedef(this->frame_def_);
//    } else if (this->frame_engine_ != nullptr) {
//        return using_frameeng(this->frame_engine_);
//    }
//    THROW_EXCEPTION_INFO("Bad Width Inferrence. Width is not avaiable for Variant Sized Parameter.")
//}

int aos::ParameterDef::width(aos::ParamValuePack* ppvp, aos::FrameEngineCore* engine) const
{

    auto using_frameeng = [&ppvp, this](aos::FrameEngineCore* engine) {
        auto filler = engine->filler_by_target_or_null(this->name());
        if (filler != nullptr) {
            if (ppvp == nullptr) {
                return filler->width(engine);
            } else {
                return filler->width(ppvp, engine);
            }
        }else {
            THROW_EXCEPTION_INFO("Filler not defined with name `" + this->name() + "`")
        }
    };


    if (type() != aos::ParamDataVariantSize) {
        return width_;
    } else if (engine != nullptr) {
        return using_frameeng(engine);
    } else if (this->frame_engine_ != nullptr) {
        return using_frameeng(this->frame_engine_);
    }
    THROW_EXCEPTION_INFO("Bad Width Inferrence. Width is not avaiable for Variant Sized Parameter.")
}

int aos::ParameterDef::width_by_frame(QByteArray framehex, aos::FrameEngineCore *engine) const
{
    auto using_frameeng = [&framehex, this](aos::FrameEngineCore* engine) {
        auto filler = engine->filler_by_target_or_null(this->name());
        if (filler != nullptr) {
            return filler->width(framehex, engine);
        } else {
            THROW_EXCEPTION_INFO("Filler not defined with name `" + this->name() + "`")
        }
    };

    if (type() != aos::ParamDataVariantSize) {
        return width_;
    } else if (engine != nullptr) {
        return using_frameeng(engine);
    } else if (this->frame_engine_ != nullptr) {
        return using_frameeng(this->frame_engine_);
    }
    THROW_EXCEPTION_INFO("Bad Width Inferrence. Width is not avaiable for Variant Sized Parameter.")
}

int aos::ParameterDef::width_original() const
{
    return this->width_;
}

QString aos::ParameterDef::note() const
{
    return note_;
}

QByteArray aos::ParameterDef::name() const
{
    return name_;
}

