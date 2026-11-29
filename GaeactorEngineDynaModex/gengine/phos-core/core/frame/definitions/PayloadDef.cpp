#include "PayloadDef.h"
#include "ParamSugar.h"
#include "FrameDef.h"
#include "ParameterDef.h"

aos::PayloadDef::PayloadDef(aos::FrameDef *frame_def, QObject *parent)
    : FrameDefSegmentBase(frame_def, parent)
    , signature_(aos::AosKernelCommon::generate_signature())
{

}

void aos::PayloadDef::from_json(QJsonObject jo)
{
    FrameDefSegmentBase::from_json(jo);
    this->direction_ = static_cast<aos::PayloadDirection>(jo[aos::FRAMA_FRAME_PAYLOAD_DIRECTION].toInt());
    this->hot_param_name_ = jo[aos::FRAMA_FRAME_PAYLOAD_HOTPARAMNAME].toString().toUtf8();
    this->conditions_.clear();
    QJsonArray cond_ja = jo[aos::FRAMA_FRAME_PAYLOAD_CONDITIONS].toArray();
    for (int icj =0, ncj = cond_ja.size(); icj < ncj; ++icj) {
        QJsonObject cond_jo = cond_ja[icj].toObject();
        const QByteArray param_name = cond_jo[aos::FRAMA_FRAME_PAYLOAD_CONDITION_PARAM_NAME].toString().toUtf8();
        const QByteArray trigger_enum = QByteArray::fromHex(cond_jo[aos::FRAMA_FRAME_PAYLOAD_CONDITION_TRIGGER_ENUM].toString().toUtf8());
        this->conditions_.insert(param_name, trigger_enum);
    }

    this->sugarpiles_.clear();
    QJsonArray sgrpls_ja = jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILES].toArray();
    for (int isj = 0, nsj = sgrpls_ja.size(); isj < nsj; ++isj) {
        QJsonObject sgrpl_jo = sgrpls_ja[isj].toObject();
        aos::SugarPile* sp = new aos::SugarPile(this);
        sp->from_json(sgrpl_jo);
        this->sugarpiles_.insert(sp->name(), sp);
    }

    this->filler_names_.clear();
    QJsonArray filler_ja = jo[aos::FRAMA_FRAME_PAYLOAD_FILLERS].toArray();
    for (int ifj = 0, nfj = filler_ja.size(); ifj < nfj; ++ifj) {
        auto filler_name = filler_ja[ifj].toString().toUtf8();
        this->add_filler(filler_name);
    }
}

void aos::PayloadDef::to_json(QJsonObject &jo)
{
    FrameDefSegmentBase::to_json(jo);
    jo[aos::FRAMA_FRAME_PAYLOAD_DIRECTION] = static_cast<int>(this->direction());
    jo[aos::FRAMA_FRAME_PAYLOAD_HOTPARAMNAME] = QString(this->hot_param());
    QJsonArray cond_ja;
    aos::ParameterValueMapIterator iter(this->conditions_);
    while(iter.hasNext()) {
        iter.next();
        QJsonObject cond_jo;
        cond_jo[aos::FRAMA_FRAME_PAYLOAD_CONDITION_PARAM_NAME] = QString(iter.key());
        cond_jo[aos::FRAMA_FRAME_PAYLOAD_CONDITION_TRIGGER_ENUM] = QString(iter.value().toHex());
        cond_ja.append(cond_jo);
    }
    jo[aos::FRAMA_FRAME_PAYLOAD_CONDITIONS] = cond_ja;

    QJsonArray sgrpls_ja;
    QMapIterator<QByteArray, aos::SugarPile*> isg(this->sugarpiles_);
    while (isg.hasNext()) {
        isg.next();
        QJsonObject sgrpl_jo;
        isg.value()->to_json(sgrpl_jo);
        sgrpls_ja.append(sgrpl_jo);
    }
    jo[aos::FRAMA_FRAME_PAYLOAD_SUGAR_PILES] = sgrpls_ja;

    QJsonArray filler_ja;
    for (auto f : this->filler_names()) {
        filler_ja.append(QString(f));
    }
    jo[aos::FRAMA_FRAME_PAYLOAD_FILLERS] = filler_ja;
}



aos::PayloadDirection aos::PayloadDef::direction() const
{
    return direction_;
}

void aos::PayloadDef::set_direction(const aos::PayloadDirection &direction)
{
    direction_ = direction;
}

bool aos::PayloadDef::match_condition(const aos::ParameterValueMap& trial_val_map)
{
    bool result = true;
    ParameterValueMapIterator iter(this->conditions());
    while (iter.hasNext()) {
        iter.next();
        if (!trial_val_map.contains(iter.key())) return false;
        const QByteArray& candidate_trigger_value = trial_val_map.value(iter.key());
        const QByteArray& trigger_enum_value = iter.value();
        if (candidate_trigger_value != trigger_enum_value) {
            return false;
        }
    }
    return result;
}

bool aos::PayloadDef::has_condition(const QByteArray &keyed_param_name, const QByteArray &trigger_enum)
{
    return this->conditions_.contains(keyed_param_name) && this->conditions_[keyed_param_name] == trigger_enum;
}

bool aos::PayloadDef::has_condition(const QByteArray &keyed_param_name)
{
    return this->conditions_.contains(keyed_param_name);
}

QByteArrayList aos::PayloadDef::conditioned_params()
{
    return this->conditions_.keys();
}

QString aos::PayloadDef::condition_display(bool simplified)
{
    if (this->conditions_empty()) {
        return aos::EMPTY_CONDITION;
    }
    QString display;
    if (simplified) {
        aos::ParameterValueMapIterator iter(this->conditions_);
        while (iter.hasNext()) {
            iter.next();
            if (!display.isEmpty()) {
                display.append(",");
            }
            auto hex = iter.value();
            auto hexstr = QString(hex.toHex(aos::HEX_SEPARATOR) + aos::HEX_SIGN);
            display.append(QString("%1").arg(hexstr));
        }
    } else {
        aos::ParameterValueMapIterator iter(this->conditions_);
        while (iter.hasNext()) {
            iter.next();
            if (!display.isEmpty()) {
                display.append(",");
            }
            display.append(iter.key());
            display.append("=");
            auto hex = iter.value();
            auto dec = aos::AosKernelCommon::bytearray_to_int64(hex);
            auto hexstr = QString(hex.toHex(aos::HEX_SEPARATOR) + aos::HEX_SIGN);
            auto decstr = QString(QString::number(dec) + aos::DEC_SIGN);
            display.append(QString("%1[%2]").arg(hexstr).arg(decstr));
        }
    }

    return display;
}

QString aos::PayloadDef::select_display()
{
    return QString("%1 %2 %3").arg(condition_display()).arg(QString(name())).arg(note());
}

QString aos::PayloadDef::select_display_inverse()
{
    return QString("%1 %2 %3").arg(note()).arg(QString(name())).arg(condition_display());
}

QString aos::PayloadDef::signature() const
{
    return signature_;
}

bool aos::PayloadDef::conditions_empty()
{
    return this->conditions_.isEmpty();
}

aos::ParameterValueMap aos::PayloadDef::conditions() const
{
    return conditions_;
}

void aos::PayloadDef::set_conditions(const aos::ParameterValueMap &conditions)
{
    conditions_ = conditions;
}

QByteArray aos::PayloadDef::sorting_msgkey_pack() const
{
    QByteArray ba;
    for (auto condition : this->conditions_) {
        ba.append(condition);
    }
    return ba;
}

void aos::PayloadDef::add_sugar_pile(aos::SugarPile *sp)
{
    if (!this->sugarpiles_.contains(sp->name())) {
        this->sugarpiles_.insert(sp->name(), sp);
    }
}

void aos::PayloadDef::delete_sugar_pile(const QByteArray sp_name)
{
    if (this->sugarpiles_.contains(sp_name)) {
        this->sugarpiles_.remove(sp_name);
    }
}

aos::SugarPile *aos::PayloadDef::sugarpile_or_null(const QByteArray sp_name)
{
    if (this->sugarpiles_.contains(sp_name)) {
        return this->sugarpiles_.value(sp_name);
    } else {
        return nullptr;
    }
}

void aos::PayloadDef::rename_sugarpile(const QByteArray old_sp_name,
                                       const QByteArray new_sp_name)
{
    if (this->sugarpiles_.contains(old_sp_name)) {
        auto sp = this->sugarpiles_.value(old_sp_name);
        this->sugarpiles_[new_sp_name] = sp;
        this->sugarpiles_.remove(old_sp_name);
    }
}

QByteArray aos::PayloadDef::hot_param() const
{
    return hot_param_name_;
}

void aos::PayloadDef::set_hot_param(const QByteArray &hot_param)
{
    hot_param_name_ = hot_param;
}

void aos::PayloadDef::add_filler(QByteArray filler_name)
{
    if (!this->filler_names_.contains(filler_name)) {
        this->filler_names_.append(filler_name);
    }
}

void aos::PayloadDef::remove_filler(QByteArray filler_name)
{
    if (this->filler_names_.contains(filler_name)) {
        this->filler_names_.removeAll(filler_name);
    }
}

QByteArrayList aos::PayloadDef::filler_names() const
{
    return this->filler_names_;
}

void aos::PayloadDef::set_fillers(QByteArrayList filler_names)
{
    this->filler_names_ = filler_names;
}

void aos::PayloadDef::clear_fillers()
{
    this->filler_names_.clear();
}

bool aos::PayloadDef::is_using_fillers()
{
    return !this->filler_names_.isEmpty();
}

void aos::PayloadDef::rename_param(const QByteArray &from, const QByteArray &to)
{
    if (hot_param() == from) {
        set_hot_param(to);
    }

    this->rename_condition_param_name(from, to);
    // base class function rename
    this->rename_parameter_name(from, to);
}

void aos::PayloadDef::rename_condition_param_name(const QByteArray &from, const QByteArray &to)
{
    QByteArrayList removing_keys;
    QMapIterator<QByteArray, QByteArray> iter(this->conditions_);
    while (iter.hasNext()) {
        iter.next();
        auto key = iter.key();
        auto value = iter.value();
        if (key == from // key match
            && key != to // key varied
            && !conditions_.contains(to) // conditions param not duplicated
            && aos::AosKernelCommon::match_regex(aos::PARAM_NAME_REGEX, QString(to)) // key changed to a legal name
            ) {
            this->conditions_.insert(to, value);
            removing_keys.append(key);
        }
    }
    for (auto rkey : removing_keys) {
        this->conditions_.remove(rkey);
    }
}

int aos::PayloadDef::get_param_max_order()
{
    auto result = -99999;
    auto param_names = this->parameter_names();
    for (auto param_name : param_names) {
        auto paramdef = this->frame_def()->param_def_one_or_null(param_name);
        if (paramdef != nullptr && result < paramdef->order()) {
            result = paramdef->order();
        }
    }
    return result;
}

QMap<QByteArray, aos::SugarPile *> aos::PayloadDef::sugarpiles() const
{
    return sugarpiles_;
}
