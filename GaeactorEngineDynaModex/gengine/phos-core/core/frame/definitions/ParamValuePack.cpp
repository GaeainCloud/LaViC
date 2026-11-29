#include "ParamValuePack.h"
//#include "framedefs.h"
#include "ParameterDef.h"
#include "fillers.h"
#include "FrameEngineCore.h"
#include "CheckSumSettings.h"
#include "CheckSumBase.h"
#include "ParamSugar.h"

aos::ParamValuePack::ParamValuePack(QObject *parent): QObject(parent) {

}

void aos::ParamValuePack::merge(QByteArray key, QByteArray value, aos::Endianness e, bool overwrite)
{
    aos::AosKernelCommon::merge_map(this->value_map_, key, value, overwrite);
    aos::AosKernelCommon::merge_vec(this->param_names_, key);
    this->param_endianness_.insert(key, e);
}

//void aos::ParamValuePack::merge(aos::FrameDefSegmentBase *segment, bool overwirte)
//{
//    merge(segment->param_init_values(), segment->parameter_names(), segment->endianness(), overwirte);
//}

void aos::ParamValuePack::remove(QByteArrayList param_to_removes)
{
    for (QByteArray param_name : param_to_removes) {
        Q_ASSERT(
            value_map_.contains(param_name) && param_names_.contains(param_name)
            ||
            !value_map_.contains(param_name) && !param_names_.contains(param_name)
            );
        if (value_map_.contains(param_name)) {
            value_map_.remove(param_name);
        }
        if (param_names_.contains(param_name)) {
            param_names_.removeOne(param_name);
        }
    }
}

void aos::ParamValuePack::update(QByteArray param_name, QByteArray value)
{
    auto set_variant_sized_param_value = [&](const QByteArray param_name,
                                            const QByteArray value){
        value_map_[param_name] = value;
    };
    if (value_map_.contains(param_name)) {
        if (this->param_names_variant_sized_.contains(param_name)) {
            // variant sized parameter, update value in valuemap directly
            set_variant_sized_param_value(param_name, value);
        } else if (!value.isEmpty()) {
            // otherwise update value only if value is not empty
            int param_length = value_map_[param_name].length();
            if(value.length() < param_length) {
                value_map_[param_name].replace(0, value.length(), value);
            } else {
                value_map_[param_name].replace(0, param_length, value.data(), param_length);
            }
        }
    }
}

void aos::ParamValuePack::update(QByteArray param_name, int index, QByteArray value)
{

    if (value_map_.contains(param_name) && !value.isEmpty()) {

        int param_length = value_map_[param_name].length();
        if(value.length() < (param_length - index))
        {
            value_map_[param_name].replace(index,
                                           value.length(),
                                           value);
        }
        else
        {
            value_map_[param_name].replace(index,
                                           param_length - index,
                                           value.data(),
                                           param_length - index);
        }
    }
}

void aos::ParamValuePack::update_batch(QStringList values,
                                       QByteArray msgkey,
                                       aos::FrameEngineCore *engine)
{
    auto templt = engine->frame_template(msgkey);
    if (values.size() > templt.size()) {
        return;
    }
    auto index = 0;
    for (auto value : values) {
        auto pdefx = templt.at(index++);
        if (value.isEmpty()) continue;
        if (pdefx == nullptr) continue;
        auto pdef = pdefx->pdef();
        if (pdef == nullptr) continue;
        auto type = pdef->type();
        if (type == aos::ParamDataVariantSize) continue;
        if (aos::ParamDataTypeHelper::is_variant_type(type)) {
            auto sgrtype = pdef->sugar()->sugar_value_type();
            switch (sgrtype) {
            case aos::SugarValueString: {
                update(pdef->name(), value.toUtf8());
                break;
            }
            case aos::SugarValueHexVar: {
                update(pdef->name(), QByteArray::fromHex(value.toUtf8()));
                break;
            }
            default: {
                break;
            }
            }
        } else if (aos::ParamDataTypeHelper::is_int_type(type)) {
            auto oki = false;
            auto ivalue = value.toInt(&oki);
            if (oki) {
                auto width = pdef->width();
                update(pdef->name(), aos::AosKernelCommon::int_to_bytearray(ivalue, width));
            }
        } else if (aos::ParamDataTypeHelper::is_float_type(type)) {
            auto oki = false;
            auto fvalue = value.toFloat(&oki);
            if (oki) {
                update(pdef->name(), aos::AosKernelCommon::float_to_bytearray(fvalue));
            }
        } else if (aos::ParamDataTypeHelper::is_double_type(type)) {
            auto oki = false;
            auto dvalue = value.toDouble(&oki);
            if (oki) {
                update(pdef->name(), aos::AosKernelCommon::double_to_bytearray(dvalue));
            }
        }
    }
}

void aos::ParamValuePack::append_param_name_variant_sized(QByteArray param_name_variant_sized)
{
    if (!this->param_names_variant_sized_.contains(param_name_variant_sized)) {
        this->param_names_variant_sized_.append(param_name_variant_sized);
    }
}

aos::ParameterValueMap aos::ParamValuePack::value_map() const
{
    return value_map_;
}

//void aos::ParamValuePack::post_process(aos::FrameDef *fdef)
//{
//    sort(fdef);
//    update_start_byte_indices(fdef);

//    build_frame_w_endianness();
//    update_length_bytes_w_endianness(fdef);
//    checksum_bytes_w_endianness(fdef);
//}

void aos::ParamValuePack::post_process(const QByteArray& msgkey, aos::FrameEngineCore *fengine)
{
    update_start_byte_indices(msgkey, fengine);
    update_msgkeyed_param_values(msgkey, fengine);

    build_frame_w_endianness();
    update_length_bytes_w_endianness(fengine);
    checksum_bytes_w_endianness(msgkey, fengine);
}

bool aos::ParamValuePack::post_process(const QByteArray &framehexba,
                                       aos::FrameEngineCore *fengine,
                                       const QMap<QByteArray, QByteArray> &updates,
                                       QByteArray &framehexba_result)
{
    if (framehexba.isEmpty()) {
        return false;
    }
    auto tmp_framehexba = framehexba;

    auto mk = fengine->msgkey(framehexba);
    if(!fengine->has_frame_template(mk))
    {
        return false;
    }
    auto pdefxs = fengine->frame_template(mk);
    auto params_updates = updates.keys();
    QList<aos::ParamDataType> types_updates;
    auto parsed_values = fengine->reparse(framehexba, params_updates, types_updates);

    for (auto j = 0, n = params_updates.size(); j < n; ++j) {

        auto pdefx = fengine->param_defex_one_or_null(mk,params_updates.at(j));
        auto update_value = updates.value(params_updates.at(j));
        auto parsed_value = parsed_values.at(j);
        if (update_value.size() == parsed_value.size() && update_value != parsed_value) {
            auto istart = pdefx->byte_start_index();
            auto width = pdefx->width(framehexba, fengine);
            tmp_framehexba.replace(istart, width, update_value);
        }
    }

    auto checksums_ordered = fengine->checksums_ordered();

    // apply bytes checksums and update param value pack
    for (auto css : checksums_ordered) {

        auto matching_msgkeys = css->matching_msgkey();
        if (!matching_msgkeys.isEmpty() && !matching_msgkeys.contains(mk)) {
            continue;
        }

        auto param_checksummed = css->param_checksummed();
        int start_index = css->start_index();
        int end_index = css->end_index();
        aos::CheckSumBase* checker = css->get_checksum_plugin_or_null();
        if (checker == nullptr) continue;

        // 开始校验
        QByteArray crc_value;
        checker->checksum(start_index, end_index, tmp_framehexba, mk, crc_value);

        // 考虑端模式更新
        if (crc_value.size() > 1 && css->endianness() == aos::BigEndian) {
            crc_value = aos::AosKernelCommon::reverse_bytearray(crc_value);
        }

        auto pdefx = fengine->param_defex_one_or_null(mk, param_checksummed);
        auto pdef_start_index = pdefx->byte_start_index();
        auto pdef_width = pdefx->width(framehexba, fengine);

        if (crc_value.size() == pdef_width) {
            tmp_framehexba.replace(pdef_start_index, pdef_width, crc_value);
        }

    }

    framehexba_result = tmp_framehexba;

    return true;
}

QMap<QByteArray, QByteArray> aos::ParamValuePack::build_checksum_map(QMap<QByteArray, aos::CheckSumSettings *> css)
{
    QMap<QByteArray, QByteArray> map;
    QMapIterator<QByteArray, aos::CheckSumSettings*> iter(css);
    while (iter.hasNext()) {
        iter.next();
        QByteArray param_name = iter.key();
        QByteArray param_value = this->param_value(param_name);
        map.insert(param_name, param_value);
    }
    return map;
}

QMap<QByteArray, QByteArray> aos::ParamValuePack::build_filler_map(QMap<QByteArray, aos::Filler *> fillers)
{
    QMap<QByteArray, QByteArray> map;
    QMapIterator<QByteArray, aos::Filler*> iterf(fillers);
    while (iterf.hasNext()) {
        iterf.next();
        QByteArray param_name = iterf.value()->filler_target_param_name();
        if (this->value_map().contains(param_name)) {
            QByteArray param_value = this->param_value(param_name);
            map.insert(param_name, param_value);
        }
    }
    return map;
}

//void aos::ParamValuePack::sort(aos::FrameDef *fdef)
//{
//    auto sort_by_order = [&fdef](const QByteArray& pn1, const QByteArray& pn2) -> bool {
//        return fdef->param_def_one_or_null(pn1)->order() < fdef->param_def_one_or_null(pn2)->order();
//    };
//    std::sort(this->param_names_.begin(), this->param_names_.end(), sort_by_order);
//}

void aos::ParamValuePack::build_frame_w_endianness()
{
    this->tmp_frame_w_endianness_.clear();
    for (QByteArray param_name : this->param_names()) {
        QByteArray val = this->value_map_.value(param_name);
        // 考虑端模式更新
        if (val.size() != 1 && this->param_endianness_[param_name] == aos::BigEndian && !this->checksum_params_.contains(param_name)) {
            val = aos::AosKernelCommon::reverse_bytearray(val);
        }
        this->tmp_frame_w_endianness_.append(val);
    }
}

//void aos::ParamValuePack::checksum_bytes_w_endianness(aos::FrameDef *fdef)
//{
//    if (this->tmp_frame_w_endianness_.isEmpty()) return;

//    bool ok = false;
//    QVector<int> mis = msgkey_indices(fdef, ok);
//    if (!ok) {
//        return;
//    }

//    // build msgkey
//    QByteArray msgkey;
//    for (int imi = 0, nmi = mis.size(); imi < nmi; ++imi) {
//        msgkey.append(this->tmp_frame_w_endianness_.at(imi));
//    }

//    _checksum_bytes_core(msgkey, fdef->general()->checksums_ordered());
//}

//void aos::ParamValuePack::update_length_bytes_w_endianness(aos::FrameDef *fdef)
//{
//    update_payload_length_bytes(fdef->head()->payload_length_indices(),
//                                fdef->general()->payload_range_indices());
//    update_frame_length_bytes(fdef->head()->frame_length_indices());
//}

void aos::ParamValuePack::checksum_bytes_w_endianness(const QByteArray& msgkey, aos::FrameEngineCore *engine)
{
    _checksum_bytes_core(msgkey, engine->checksums_ordered());
}

void aos::ParamValuePack::update_length_bytes_w_endianness(aos::FrameEngineCore *fengine)
{
    update_payload_length_bytes(fengine->payload_length_indices(),
                                fengine->payload_range_indices());
    update_frame_length_bytes(fengine->frame_length_indices());
}

void aos::ParamValuePack::_checksum_bytes_core(const QByteArray &msgkey,
                                               QList<aos::CheckSumSettings *> checksums_ordered)
{
    if (this->tmp_frame_w_endianness_.isEmpty()) return;
    this->checksum_params_.clear();

    // apply bytes checksums and update param value pack
    for (auto css : checksums_ordered) {

        auto matching_msgkeys = css->matching_msgkey();
        if (!matching_msgkeys.isEmpty() && !matching_msgkeys.contains(msgkey)) {
            continue;
        }

        auto param_checksummed = css->param_checksummed();
        this->checksum_params_.append(param_checksummed);
        int start_index = css->start_index();
        int end_index = css->end_index();
        aos::CheckSumBase* checker = css->get_checksum_plugin_or_null();
        if (checker == nullptr) continue;

        // 开始校验
        QByteArray crc_value;
        checker->checksum(start_index, end_index, this->tmp_frame_w_endianness_, msgkey, crc_value);

        // 考虑端模式更新
        if (crc_value.size() > 1 && css->endianness() == aos::BigEndian) {
            crc_value = aos::AosKernelCommon::reverse_bytearray(crc_value);
        }

        // 更新校验
        this->update(param_checksummed, crc_value);

        // update the checksum value to frame
        auto checksum_byte_start_index = this->byte_start_index_by_param_name(param_checksummed);
        this->tmp_frame_w_endianness_.replace(checksum_byte_start_index, crc_value.size(), crc_value);

    }

}

//QVector<int> aos::ParamValuePack::msgkey_indices(aos::FrameDef *fdef, bool& ok)
//{
//    QVector<int> start_byte_indices = fdef->general()->stable_param_start_byte_indices();
//    QVector<int> res;
//    for (int start_byte_index : start_byte_indices) {
//        QByteArray param_name = param_name_by_byte_start_index(start_byte_index);
//        aos::ParameterDef* pdef = fdef->param_def_one_or_null(param_name);
//        if (pdef == nullptr) {
//            ok = false;
//            return QVector<int>();
//        }
//        int width = pdef->width();
//        for (int iw = 0; iw < width; ++iw) {
//            res.append(start_byte_index + iw);
//        }
//    }
//    ok = true;
//    return res;
//}



//void aos::ParamValuePack::update_start_byte_indices(aos::FrameDef *fdef)
//{
//    this->param_start_byte_indices_.clear();
//    int accu_index = 0;
//    for (int index = 0, npn = param_names_.size(); index < npn; ++index) {
//        QByteArray param_name = this->param_names_.at(index);
//        aos::ParameterDef* pdef = fdef->param_def_one_or_null(param_name);
//        int width = pdef->width(this, fdef, nullptr);
//        if (width <= 0) {
//            THROW_EXCEPTION_INFO(QObject::tr("The width is less or equals zero. "))
//        }
//        if (this->param_start_byte_indices_.contains(accu_index)) {
//            THROW_EXCEPTION_INFO(QObject::tr("The start byte index has already been added. ")
//                                 + QString::number(accu_index)
//                                 + QObject::tr("Filler should make length/width hint defaulted by non zero value."))
//        }
//        // 要保证一一映射，所以要防止参数名不存在
//        if (this->param_start_byte_indices_.keys(param_name).size() != 0) {
//            THROW_EXCEPTION_INFO(QObject::tr("The param name has already been added. ") + QString(param_name))
//        }
//        this->param_start_byte_indices_.insert(accu_index, param_name);
//        accu_index += width;
//    }
//}

void aos::ParamValuePack::update_start_byte_indices(const QByteArray &msgkey,
                                                    aos::FrameEngineCore *fengine)
{
    this->param_start_byte_indices_.clear();
    QVector<aos::ParameterDefEx*> pdefxs = fengine->frame_template(msgkey);
    for (aos::ParameterDefEx* pdefx : pdefxs) {
        this->param_start_byte_indices_.insert(pdefx->byte_start_index(), pdefx->pdef()->name());
    }
}

void aos::ParamValuePack::_update_length_bytes(QVector<int> length_indices, QVector<int> length_range)
{
    // range should be of size 2
    if (length_range.size() != 2) return;
    int start = length_range.at(0);
    int end = length_range.at(1);

    // start should be greater or equal 0
    if (start < 0) return;

    // tmp frame should be generated first
    if (this->tmp_frame_w_endianness().size() == 0) return;
    int frame_length = this->tmp_frame_w_endianness().size();

    // convert end to real end since end could be less than 0.
    int real_end = end < 0 ? frame_length + end : end;
    if (real_end < start) return;

    // 这个长度可能是报文长度，也可能是payload长度，根据调用本函数的上级函数的业务来确定
    int reference_length = (real_end - start + 1);

    // length indices should not be empty
    int len_idx_sz = length_indices.size();
    if (len_idx_sz == 0) return;

    QByteArray intba;
    switch (len_idx_sz) {
    case 1: {
        quint8 i = static_cast<quint8>(reference_length);
        intba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 2: {
        quint16 i = static_cast<quint16>(reference_length);
        intba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    case 3: {
        quint16 i = static_cast<quint16>(reference_length);
        char numberStr[3];
        memcpy(numberStr, &i, 3);
        intba = QByteArray(numberStr, sizeof (i));
        break;
    }
    case 4: {
        quint32 i = static_cast<quint32>(reference_length);
        intba = QByteArray(reinterpret_cast<const char*>(&i), sizeof (i));
        break;
    }
    default: {
        return;
    }
    }

    // 检查length_indices是连续自然数索引
    for (int i = 0, s = length_indices.at(0); i < len_idx_sz; ++i) {
        if (length_indices[i] - s != i) return;
    }

    // 搜索用于描述长度的参数
    for (int j = 0; j < len_idx_sz; ++j) {
        QByteArray param_name = this->param_name_by_byte_start_index(length_indices[j]);
        if (!param_name.isEmpty()) {
            // 更新参数列表，保持使用小端模式不转换
            this->update(param_name, intba);
            // 考虑端模式更新
            if (intba.size() > 1 && this->param_endianness_.contains(param_name) && this->param_endianness_[param_name] == aos::BigEndian) {
                intba = aos::AosKernelCommon::reverse_bytearray(intba);
            }
            // 搜索得到了不为空的参数，说明此时索引就是参数的起始索引
            auto param_byte_start_index = length_indices.at(j);
            // 将长度信息更新到报文中
            this->tmp_frame_w_endianness_.replace(param_byte_start_index, intba.size(), intba);
        }
    }
}

QMutex& aos::ParamValuePack::getMutex()
{
    return m_mutex;
}

void aos::ParamValuePack::update_payload_length_bytes(QVector<int> payload_length_indices,
                                                      QVector<int> payload_length_range)
{
    _update_length_bytes(payload_length_indices, payload_length_range);
}

void aos::ParamValuePack::update_frame_length_bytes(QVector<int> frame_length_indices)
{
    int plisz = frame_length_indices.size();
    if (plisz == 0) return;
    QVector<int> frame_length_range{0,-1}; // 从第一个字节到导数第一个字节（最后一个字节）
    _update_length_bytes(frame_length_indices, frame_length_range);
}

QByteArray aos::ParamValuePack::get_length_bytes(QVector<int> length_indices)
{
    int plisz = length_indices.size();
    if (plisz == 0) return QByteArray();
    QByteArray result;
    for (auto index : length_indices) {
        if (index < 0 || index >= this->tmp_frame_w_endianness_.size()) {
            return QByteArray();
        }
        auto byte = this->tmp_frame_w_endianness_.at(index);
        result.append(byte);
    }
    if (length_indices.size() > 0) {
        auto start_index = length_indices.first();
        auto param_name = this->param_name_by_byte_start_index(start_index);
        if (length_indices.size() > 1 // 起码多余一个字节
            && this->param_endianness_.contains(param_name) // 起码包含了参数的端模式描述
            && this->param_endianness_[param_name] == aos::BigEndian) { // 起码是大端模式
            result = aos::AosKernelCommon::reverse_bytearray(result); // 符合这些条件后，再进行端模式转换
        }
    }
    return result;
}

void aos::ParamValuePack::update_msgkeyed_param_values(const QByteArray &msgkey,
                                                       aos::FrameEngineCore *fengine)
{
    // 提取msgkey的组成部分
    QByteArrayList msgkey_parts = fengine->msgkey_parts(msgkey);
    // 提取msgkey组成部分字节的起始索引
    QVector<int> msgkey_byte_start_indices = fengine->msgkey_byte_start_indices();

    int idx = 0;
    for (QByteArray msgkey_part : msgkey_parts) {
        int byte_start_index = msgkey_byte_start_indices.at(idx);
        auto msgkeyed_param_name = param_name_by_byte_start_index(byte_start_index);
        if (!msgkeyed_param_name.isEmpty()) {
            this->update(msgkeyed_param_name, msgkey_part);
        }
        idx++;
    }
}


void aos::ParamValuePack::merge(aos::ParameterValueMap vm,
                                QVector<QByteArray> param_names,
                                aos::Endianness e,
                                bool overwrite)
{
    aos::ParameterValueMapIterator iter(vm);
    QSet<QByteArray> svm = vm.keys().toSet();
    QSet<QByteArray> spn = param_names.toList().toSet();
    if (svm != spn) {
        THROW_EXCEPTION_INFO(QObject::tr("ValueMap size violate the size of ParamNames"))
    }
    aos::AosKernelCommon::merge_map(this->value_map_, vm, overwrite);
    aos::AosKernelCommon::merge_vec(this->param_names_, param_names);
    for (QByteArray pn : param_names) {
        this->param_endianness_.insert(pn, e);
    }
}

QByteArray aos::ParamValuePack::tmp_frame_w_endianness() const
{
    return tmp_frame_w_endianness_;
}

void aos::ParamValuePack::clear()
{
    this->tmp_frame_w_endianness_.clear();
    this->value_map_.clear();
    this->param_names_.clear();
    this->param_names_variant_sized_.clear();
    this->param_start_byte_indices_.clear();
}

void aos::ParamValuePack::insert_start_byte_index(int index, QByteArray param_name)
{
    this->param_start_byte_indices_[index] = param_name;
}

QByteArray aos::ParamValuePack::param_name_by_byte_start_index(int start_byte_index)
{
    if(this->param_start_byte_indices_.contains(start_byte_index)) {
        return this->param_start_byte_indices_.value(start_byte_index);
    } else {
        return QByteArray();
    }
}

int aos::ParamValuePack::byte_start_index_by_param_name(QByteArray param_name)
{
    QList<int> keys = this->param_start_byte_indices_.keys(param_name);
    if (keys.size() == 1) {
        return keys.at(0);
    } else {
        THROW_EXCEPTION_INFO(QObject::tr("Empty or more than one start by index found.") + QString(param_name))
    }
}

void aos::ParamValuePack::dump_start_index_param_map()
{
    QMapIterator<int, QByteArray> iter(this->param_start_byte_indices_);
    while(iter.hasNext()) {
        iter.next();
        std::cout << "Index: " << iter.key() << "\t\t" << iter.value().toStdString() << std::endl;
    }
}

int aos::ParamValuePack::param_index_by_param_name(QByteArray param_name)
{
    return this->param_names_.indexOf(param_name);
}

QVector<QByteArray> aos::ParamValuePack::param_names()
{
    return param_names_;
}

QByteArray aos::ParamValuePack::param_name(int index)
{
    if (index < 0 || index >= this->param_names().size()) {
        return QByteArray();
    } else {
        return this->param_names().at(index);
    }
}

QByteArray aos::ParamValuePack::param_value(QByteArray param_name, bool apply_endianness)
{
    QByteArray ba = param_value(param_name);
    if (ba.size() > 1 && apply_endianness && this->param_endianness_[param_name] == aos::BigEndian) {
        ba = aos::AosKernelCommon::reverse_bytearray(ba);
    }
    return ba;
}

QByteArray aos::ParamValuePack::param_value(QByteArray param_name)
{
    if (this->value_map_.contains(param_name)) {
        return this->value_map_.value(param_name);
    } else {
        return QByteArray("");
    }
}

QByteArray aos::ParamValuePack::build_msgkey(QVector<int> stable_start_byte_indices)
{
    QByteArray msgkey;
    for (int stable_start_index : stable_start_byte_indices) {
        QByteArray param_name = param_name_by_byte_start_index(stable_start_index);
        QByteArray value = param_value(param_name);
        msgkey.append(value);
    }
    return msgkey;
}
