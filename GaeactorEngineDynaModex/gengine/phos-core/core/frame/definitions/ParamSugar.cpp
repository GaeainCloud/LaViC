#include "ParamSugar.h"
#include "frama.h"
#include "kernel/SeqSingleton.h"
//#include "kernel/InterKernelSharedMemoryAccessor.h"
#include "definitions/fillers.h"

#include "definitions/ParamValuePack.h"
#include "definitions/CheckSumSettings.h"
//#include "definitions/framedefs.h"

#include "LocalSeq.h"
#include "FrameEngineCore.h"

#include "aos_kernel_global_json_suffix.h"

aos::ParamSugar::ParamSugar(QObject *parent)
    : QObject(parent)
    , param_sugar_type_(aos::ParamSugarDummy)
    , localseq_(new aos::LocalSeq(this))
    , multiplier_(1.0)
    , sugar_value_type_(aos::SugarValueUndefined)
{

}

aos::ParamSugar::ParamSugar(const aos::ParamSugar *psgr, QObject *parent)
    : QObject(parent)
    , param_sugar_type_(psgr->param_sugar_type())
    , global_seq_(psgr->global_seq())
    , localseq_(new aos::LocalSeq(this))
    , value_extra_(psgr->value_extra())
    , multiplier_(1.0)
    , param_name_(psgr->param_name())
    , note_(psgr->note())
    , schema_(psgr->schema())
    , sugar_value_type_(sugar_value_type())
{

}

aos::ParamSugar &aos::ParamSugar::operator=(const aos::ParamSugar &psgr)
{
    this->param_sugar_type_ = psgr.param_sugar_type();
    this->global_seq_ = psgr.global_seq();
    this->localseq_ = new aos::LocalSeq(psgr.localseq_);
    this->value_extra_ = psgr.value_extra();
    this->multiplier_ = psgr.multiplier();
    this->param_name_ = psgr.param_name();
    this->note_ = psgr.note();
    this->schema_ = psgr.schema();
    this->sugar_value_type_ = psgr.sugar_value_type();
    return *this;
}

void aos::ParamSugar::from_json(QJsonObject jo)
{
    this->param_sugar_type_ = static_cast<aos::ParamSugarType>(jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_TYPE].toInt());
    this->global_seq_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_GLOBAL_SEQ].toBool(true);
    this->sugar_value_type_ = static_cast<aos::SugarValueType>(jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_VALUE_TYPE].toInt());
    double multiplier = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_MULTIPLIER].toDouble();
    this->multiplier_ = fabs(multiplier) < 1E-20 ? 1.0 : multiplier;
    this->value_extra_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_VALUE_EXTRA].toString();
    this->param_name_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PARAM_NAME].toString().toUtf8();
    this->note_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_NOTE].toString();
    this->schema_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_SCHEMA].toObject();
    auto schema_w_suffix = GET_QSTRING_FROM_CONST_CHAR_PTR(aos::FRAMA_FRAME_PAYLOAD_SUGAR_SCHEMA) + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::json_object_string_suffix);
    if (jo.contains(aos::FRAMA_FRAME_PAYLOAD_SUGAR_SCHEMA)) {
        this->schema_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_SCHEMA].toObject();
    } else if (jo.contains(schema_w_suffix)) {
        auto sjos = jo[schema_w_suffix].toString();
        this->schema_ = aos::AosKernelCommon::string_to_json_object(sjos);
    } else {
        this->schema_ = QJsonObject();
    }
}

void aos::ParamSugar::to_json(QJsonObject &tjo)
{
    QJsonObject jo;
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_TYPE] = static_cast<int>(this->param_sugar_type_);
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_GLOBAL_SEQ] = this->global_seq_;
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_VALUE_TYPE] = static_cast<int>(this->sugar_value_type_);
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_MULTIPLIER] = this->multiplier();
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_VALUE_EXTRA] = this->value_extra_;
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PARAM_NAME] = QString(this->param_name());
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_NOTE] = this->note();
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_SCHEMA] = this->schema();
    auto schema_w_suffix = GET_QSTRING_FROM_CONST_CHAR_PTR(aos::FRAMA_FRAME_PAYLOAD_SUGAR_SCHEMA) + GET_QSTRING_FROM_CONST_CHAR_PTR(aos::json_object_string_suffix);
    jo[schema_w_suffix] = aos::AosKernelCommon::json_object_to_string(this->schema());
    tjo = jo;
}

void aos::ParamSugar::to_user_interface(QJsonObject &jo, int param_index, aos::FrameEngineCore* engine)
{
    to_json(jo);
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_ENUM_SET] = this->build_enum_json(engine);
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PARAM_INDEX] = param_index;
}

aos::ParamSugarType aos::ParamSugar::param_sugar_type() const
{
    return param_sugar_type_;
}

void aos::ParamSugar::set_param_sugar_type(const aos::ParamSugarType &sugar_type)
{
    param_sugar_type_ = sugar_type;
}

QString aos::ParamSugar::value_extra() const
{
    return value_extra_;
}

void aos::ParamSugar::set_value_extra(const QString &value)
{
    value_extra_ = value;
}

QJsonObject aos::ParamSugar::schema() const
{
    return schema_;
}

void aos::ParamSugar::set_schema(const QJsonObject &schema)
{
    schema_ = schema;
}

QString aos::ParamSugar::display()
{
    return QString("%1%2")
        .arg(note())
        .arg(GET_STRUCT_INSTANCE(aos::param_sugar_type_to_string_abbr)[this->param_sugar_type()]);
}

QByteArray aos::ParamSugar::apply_user_sugar(QJsonValue jv, aos::FrameEngineCore *engine)
{
    aos::ParameterDef* pdef = engine->param_def_one_or_null(this->param_name());

    QByteArray buf;
    switch (jv.type()) {
    default:
    case QJsonValue::Bool:
    case QJsonValue::Null:
    case QJsonValue::Object: {
        // fill width with 0x00
        buf = QByteArray(pdef->width(), 0);
        break;
    }
    case QJsonValue::Array: {
        if (pdef->type() != aos::ParamDataVariantSize) {
            buf = QByteArray(pdef->width(), 0);
            // 用户输入数组数据，变化为报文二进制byte array
            if (pdef->byte_enum_set() != nullptr && pdef->byte_enum_set()->by_bits()) {
                // 正在使用比特位设定报文字节数据，将用户选择的比特位注意缩合成目标字节
                // 在Array中的每个值都是一个整数，与bitmask的match相映射
                QByteArrayList bitmasks = pdef->byte_enum_set()->bit_enum_bitmasks();
                QJsonArray jav = jv.toArray();

                // size mismatch, break with filled zeros
                if (bitmasks.size() != jav.size()) {
                    break;
                }

                buf = QByteArray(pdef->width(), 0);
                for (int ij = 0, nj = jav.size(); ij < nj; ++ij) {
                    int iv = jav[ij].toInt(0);
                    QByteArray value = aos::AosKernelCommon::to_bytearray(iv, pdef->width());
                    const QByteArray& bitmask = bitmasks.at(ij);
                    buf = aos::AosKernelCommon::bitmask_load(buf, bitmask, value);
                }
            }
        } else {
            // 使用filler构建buf数据
            auto filler = engine->filler_by_target_or_null(pdef->name());
            if (filler != nullptr) {
                buf = filler->apply_user_sugar(jv, engine);
            } else {
                THROW_EXCEPTION_INFO(tr("Variant sized parameter sugar not assigned any target filler.") + pdef->name())
            }
        }

        break;
    }
    case QJsonValue::Double: {
        if (this->sugar_value_type() == aos::SugarValueInteger) {
            // integer
            int i = aos::AosKernelCommon::jvd2i(jv);
            int m = static_cast<int>(multiplier());
            if (fabs(m) >1E-20) {
                i = i * m;
            }
            buf = pdef->to_bytearray(i);
            break;
        } else {
            // double
            double d = jv.toDouble(0.0);
            double m = multiplier();
            if (fabs(m) >1E-20) {
                d = d * m;
            }
            buf = pdef->to_bytearray(d);
            break;
        }
    }
    case QJsonValue::String: {
        if (sugar_value_type() == aos::SugarValueType::SugarValueHexVar) {
            buf = QByteArray::fromHex(jv.toString().toUtf8());
        } else {
			buf = QByteArray(pdef->width(), 0);
			auto bufTemp = jv.toString().toUtf8();
			memcpy(buf.data(), bufTemp.data(), bufTemp.size());
            // buf = jv.toString().toUtf8();
        }
        break;
    }
    }
//    // 端模式转换
//    if (pdef->width() > 1 && pdef->endianness() == aos::BigEndian) {
//        buf = aos::AosKernelCommon::reverse_bytearray(buf);
//    }
    return buf;
}

QByteArray aos::ParamSugar::apply_non_user_sugar(aos::FrameEngineCore *engine)
{
    aos::ParameterDef* pdef = engine->param_def_one_or_null(this->param_name());
    switch (param_sugar_type()) {
    case aos::ParamSugarSeq: {
        int width = pdef->width();
#if 0
        if (global_seq()) {
            auto ikshm_ok = false;
            auto gseqba = aos::InterKernelSharedMemoryAccessor::build_global_sequence(engine->keyed_name(),
                                                                                       width,
                                                                                       ikshm_ok);
            // using inter-kernel shared memory accessor first
            if (ikshm_ok) {
                return gseqba;
            }

            // switch width
            switch (width) {
            case 1: {
                quint8 seq = aos::SeqUint8Singleton::getInstance().increment();
                return aos::AosKernelCommon::to_bytearray(seq);
            }
            case 2: {
                quint16 seq = aos::SeqUint16Singleton::getInstance().increment();
                return aos::AosKernelCommon::to_bytearray(seq);
            }
            case 3: {
                quint16 seq = aos::SeqUint16Singleton::getInstance().increment();
                QByteArray ret = aos::AosKernelCommon::to_bytearray(seq);
                ret = ret.rightJustified(width, 0);
                return ret;
            }
            case 4: {
                quint32 seq = aos::SeqUint32Singleton::getInstance().increment();
                return aos::AosKernelCommon::to_bytearray(seq);
            }
            case 5:
            case 6:
            case 7: {
                quint32 seq = aos::SeqUint32Singleton::getInstance().increment();
                QByteArray ret = aos::AosKernelCommon::to_bytearray(seq);
                ret = ret.rightJustified(width, 0);
                return ret;
            }
            case 8: {
                quint64 seq = aos::SeqUint64Singleton::getInstance().increment();
                return aos::AosKernelCommon::to_bytearray(seq);
            }
            default: {
                quint64 seq = aos::SeqUint64Singleton::getInstance().increment();
                QByteArray ret = aos::AosKernelCommon::to_bytearray(seq);
                ret = ret.rightJustified(width, 0);
                return ret;
            }
            }
        } else {
            return localseq_->increment(width);
        }
#else
            return localseq_->increment(width);
#endif
    }
    case aos::ParamSugarConst: {
        switch (this->sugar_value_type()) {
        case aos::SugarValueInteger: {
            bool ok = false;
            int i = this->value_extra().toInt(&ok);
            return pdef->to_bytearray(i);
        }
        case aos::SugarValueNumber: {
            bool ok = false;
            double d = this->value_extra().toDouble(&ok);
            return pdef->to_bytearray(d);
        }
        default: {
            return QByteArray::fromHex(this->value_extra().toUtf8().left(pdef->width()));
        }
        }
    }
    case aos::ParamSugarDummy:
    case aos::ParamSugarUser:
    default: {
        return QByteArray();
    }
    }
}

aos::SugarValueType aos::ParamSugar::sugar_value_type() const
{
    return sugar_value_type_;
}

void aos::ParamSugar::set_sugar_value_type(const aos::SugarValueType &value_type)
{
    sugar_value_type_ = value_type;
}

double aos::ParamSugar::multiplier() const
{
    return multiplier_;
}

void aos::ParamSugar::set_multiplier(double multiplier)
{
    multiplier_ = multiplier;
}

QJsonObject aos::ParamSugar::build_enum_json(aos::FrameEngineCore *engine)
{
    aos::ParameterDef* pdef = engine->param_def_one_or_null(this->param_name());
    if (pdef != nullptr && pdef->byte_enum_set() != nullptr) {
        QJsonObject rjo;
        pdef->byte_enum_set()->to_json(rjo);
        return rjo;
    } else {
        return QJsonObject();
    }
}

bool aos::ParamSugar::global_seq() const
{
    return global_seq_;
}

void aos::ParamSugar::set_global_seq(bool global_seq)
{
    global_seq_ = global_seq;
}

QString aos::ParamSugar::note() const
{
    return note_;
}

void aos::ParamSugar::set_note(const QString &note)
{
    note_ = note;
}

QByteArray aos::ParamSugar::param_name() const
{
    return param_name_;
}

void aos::ParamSugar::set_param_name(const QByteArray &param_name)
{
    param_name_ = param_name;
}

QByteArray aos::SugarPile::name() const
{
    return name_;
}

void aos::SugarPile::set_name(const QByteArray &name)
{
    name_ = name;
}

QString aos::SugarPile::note() const
{
    return note_;
}

void aos::SugarPile::set_note(const QString &note)
{
    note_ = note;
}

void aos::SugarPile::add_sugar(aos::ParamSugar *ps)
{
    Q_ASSERT(!ps->param_name().isEmpty());
    if (!this->sugars_.contains(ps->param_name())) {
        this->sugars_.insert(ps->param_name(), ps);
    }
}

void aos::SugarPile::delete_sugar(QByteArray param_name)
{
    this->sugars_.remove(param_name);
}

aos::ParamSugar *aos::SugarPile::sugar_or_null(const QByteArray param_name) const
{
    return this->sugars_.contains(param_name) ? this->sugars_[param_name] : nullptr;
}

QMap<QByteArray, aos::ParamSugar *> aos::SugarPile::sugars() const
{
    return sugars_;
}

aos::SugarPile::SugarPile(QObject *parent)
    : QObject (parent)
{
    
}

void aos::SugarPile::from_json(QJsonObject jo)
{
    this->name_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILE_NAME].toString().toUtf8();
    this->note_ = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILE_NOTE].toString();
    QJsonArray sgrs = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILES].toArray();
    for (int ija = 0, nja = sgrs.size(); ija < nja; ++ija) {
        QJsonObject sgro = sgrs[ija].toObject();
        aos::ParamSugar* sgr = new aos::ParamSugar(this);
        sgr->from_json(sgro);
        this->sugars_.insert(sgr->param_name(), sgr);
    }
}

void aos::SugarPile::to_json(QJsonObject &jo)
{
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILE_NAME] = QString(this->name());
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILE_NOTE] = this->note();
    QJsonArray sgrs;
    QMapIterator<QByteArray, aos::ParamSugar*> isp(this->sugars_);
    while (isp.hasNext()) {
        isp.next();
        QJsonObject sgro;
        isp.value()->to_json(sgro);
        sgrs.append(sgro);
    }
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILES] = sgrs;
}
