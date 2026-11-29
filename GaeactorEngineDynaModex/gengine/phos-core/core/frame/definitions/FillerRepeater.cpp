#include "FillerRepeater.h"
#include "InterfaceItem.h"
//#include "FrameDef.h"
#include "ParamValuePack.h"
#include "ParameterDef.h"
#include "FrameEngineCore.h"
#include "ParamSugar.h"

aos::Repeater::Repeater(QObject *parent)
    : Filler(parent)
{

}

void aos::Repeater::from_json(const QJsonObject &jo)
{
    aos::Filler::from_json(jo);
    this->repeater_cycle_param_names_ = aos::AosKernelCommon::json_array_to_bytearraysimplelist(jo[aos::FRAMA_GENERAL_FILLER_AUX_PARAMS].toArray());
}

void aos::Repeater::to_json(QJsonObject &jo)
{
    aos::Filler::to_json(jo);
    jo[aos::FRAMA_GENERAL_FILLER_AUX_PARAMS] = aos::AosKernelCommon::bytearraysimplelist_to_json_array(this->repeater_cycle_param_names_);
}

//int aos::Repeater::width(aos::ParamValuePack *ppvp, aos::FrameDef *fdef)
//{
//    auto cycles = _repeat_cycles(ppvp);
//    auto cycle_param_names = filler_aux_params();
//    int cycle_width = 0;
//    for (auto cycle : cycle_param_names) {
//        auto pdef = fdef->param_def_one_or_null(cycle);
//        if (pdef->type() == aos::ParamDataVariantSize) {
//            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not be added to a repeating filler."))
//        }
//        cycle_width += pdef->width();
//    }
//    return static_cast<int>(cycle_width * cycles);
//}

int aos::Repeater::width(aos::ParamValuePack *ppvp, aos::FrameEngineCore *engine)
{
    auto cycles = _repeat_cycles(ppvp);
    auto cycle_param_names = filler_aux_params();
    int cycle_width = 0;
    for (auto cycle : cycle_param_names) {
        auto pdef = engine->param_def_one_or_null(cycle);
        if (pdef->type() == aos::ParamDataVariantSize) {
            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not be added to a repeating filler."))
        }
        cycle_width += pdef->width();
    }
    return static_cast<int>(cycle_width * cycles);
}

int aos::Repeater::width(const QByteArray& framehex, aos::FrameEngineCore *engine)
{
    auto times = _repeat_cycles(framehex, engine);
    int cycle_width = 0;
    // 提取重复变量的循环节
    QByteArray default_cycle;
    auto cycle_param_names = this->filler_aux_params();
    for (auto cycle_param : cycle_param_names) {
        auto pdef = engine->param_def_one_or_null(cycle_param);
        if (pdef->type() != aos::ParamDataVariantSize) {
            cycle_width += pdef->width();
        } else {
            THROW_EXCEPTION_INFO(tr("Repeating a variant sized parameter is not allowed."))
        }
    }
    return static_cast<int>(cycle_width * times);
}

//int aos::Repeater::width(aos::FrameDef *fdef)
//{
//    auto times = _repeat_cycles(fdef);
//    int cycle_width = 0;
//    auto cycle_param_names = filler_aux_params();
//    for (auto cycle : cycle_param_names) {
//        auto pdef = fdef->param_def_one_or_null(cycle);
//        if (pdef->type() == aos::ParamDataVariantSize) {
//            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not be added to a repeating filler."))
//        }
//        cycle_width += pdef->width();
//    }
//    return static_cast<int>(cycle_width * times);
//}

int aos::Repeater::width(aos::FrameEngineCore *engine)
{
    auto times = _repeat_cycles(engine);
    int cycle_width = 0;
    auto cycle_param_names = filler_aux_params();
    for (auto cycle : cycle_param_names) {
        auto pdef = engine->param_def_one_or_null(cycle);
        if (pdef->type() == aos::ParamDataVariantSize) {
            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not be added to a repeating filler."))
        }
        cycle_width += pdef->width();
    }
    return static_cast<int>(cycle_width * times);
}

QJsonValue aos::Repeater::examplify(aos::FrameEngineCore *engine)
{
    auto times = _repeat_cycles(engine);

    QJsonArray cycle;
    for (auto aux : this->filler_aux_params()) {
        auto pdef = engine->param_def_one_or_null(aux);
        QJsonValue jv = pdef->examplify();
        cycle.append(jv);
    }
    QJsonArray result;
    for (int i = 0; i < times; ++i) {
        result.append(cycle);
    }
    return result;
}

QJsonValue aos::Repeater::depict(int param_index, aos::FrameEngineCore *engine)
{
    Q_UNUSED(param_index)
    QJsonArray result;
    QJsonArray cycle;
    auto aux_param_names = this->filler_aux_params();
    auto param_sub_index = 0;
    for (auto aux_param_name : aux_param_names) {
        auto aux_param = engine->param_def_one_or_null(aux_param_name);
        auto sgr = aux_param->sugar();
        QJsonObject sgr_jo;
        sgr->to_user_interface(sgr_jo, param_sub_index++, engine);
        cycle.append(sgr_jo);
    }
    result.append(cycle);
    return result;
}

QByteArray aos::Repeater::apply_user_sugar(QJsonValue plant, aos::FrameEngineCore *engine)
{
    /**
     *
     * 	局部变量
      plant	<4 个项>	QJsonValue (Array)
            [0]	<4 个项>	QJsonValue (Array)
                [0]	103675	QJsonValue (Number)
                [1]	30998	QJsonValue (Number)
                [2]	40090	QJsonValue (Number)
                [3]	1577542287.0	QJsonValue (Number)
            [1]	<4 个项>	QJsonValue (Array)
                [0]	103675	QJsonValue (Number)
                [1]	30998	QJsonValue (Number)
                [2]	40090	QJsonValue (Number)
                [3]	1577542287.0	QJsonValue (Number)
            [2]	<4 个项>	QJsonValue (Array)
                [0]	103675	QJsonValue (Number)
                [1]	30998	QJsonValue (Number)
                [2]	40090	QJsonValue (Number)
                [3]	1577542287.0	QJsonValue (Number)
            [3]	<4 个项>	QJsonValue (Array)
                [0]	103675	QJsonValue (Number)
                [1]	30998	QJsonValue (Number)
                [2]	40090	QJsonValue (Number)
                [3]	1577542287.0	QJsonValue (Number)
     *
     */
    Q_ASSERT(plant.isArray());
    auto plantja = plant.toArray();
    auto aux_params = filler_aux_params();
    QByteArray buf;
    for (int ijv = 0, njv = plantja.size(); ijv < njv; ++ijv) {
        auto ia = plantja[ijv].toArray(); // plant[ijv]
        int iap = 0;
        for (auto aux_param : aux_params) {
            QJsonValue sjv = ia[iap++];  // plant[ijv][iap]
            auto pdef = engine->param_def_one_or_null(aux_param);
            auto sgr = pdef->sugar();
            auto sbuf = sgr->apply_user_sugar(sjv, engine);
            buf.append(sbuf);
        }
    }
    return buf;
}

void aos::Repeater::build_hint_target_segments(QByteArray framehex,
                                               aos::FrameEngineCore *engine,
                                               QByteArray& hint_segment,
                                               QByteArray& target_segment)
{
    auto times = _repeat_cycles(framehex, engine);
    auto msgkey = engine->msgkey(framehex);

    switch (filler_hint_param_type()) {
    case aos::FillerHintFramaParam: {

        auto hint_param_name = filler_hint_param();
        auto hint_param = engine->param_defex_one_or_null(msgkey, hint_param_name);
        if (hint_param != nullptr) {
            auto hint_param_value = framehex.mid(hint_param->byte_start_index(), hint_param->pdef()->width());
            hint_segment = hint_param_value;
        } else {
            hint_segment = QByteArray();
        }
        break;
    }
    default: {
        hint_segment = QByteArray();
        break;
    }
    }

    int cycle_width = 0;
    // 提取重复变量的循环节
    QByteArray default_cycle;
    auto cycle_params = this->filler_aux_params();
    for (auto cycle_param : cycle_params) {
        auto pdef = engine->param_def_one_or_null(cycle_param);
        if (pdef->type() != aos::ParamDataVariantSize) {
            cycle_width += pdef->width();
        } else {
            THROW_EXCEPTION_INFO(tr("Repeating a variant sized parameter is not allowed."))
        }
    }
    int target_width = static_cast<int>(cycle_width * times);

    auto target_param_name = filler_target_param_name();
    auto trgt_param = engine->param_defex_one_or_null(msgkey, target_param_name);
    target_segment.clear();
    target_segment = framehex.mid(trgt_param->byte_start_index(), target_width);

}

void aos::Repeater::init()
{

}

QByteArray aos::Repeater::default_value(aos::ParamValuePack *ppvp, aos::FrameEngineCore *fengine)
{
    // 提取参数循环重复多少次
    auto times = _repeat_cycles(ppvp);

    // 提取重复变量的循环节
    QByteArray default_cycle;
    auto cycle_params = this->repeater_cycle_param_names_;
    for (auto cycle_param : cycle_params) {
        auto pdef = fengine->param_def_one_or_null(cycle_param);
        if (pdef->type() != aos::ParamDataVariantSize) {
            default_cycle.append(pdef->dfltval_or_zero_fill());
        } else {
            THROW_EXCEPTION_INFO(tr("Repeating a variant sized parameter is not allowed."))
        }
    }

    // 重复循环节
    return default_cycle.repeated(static_cast<int>(times));
}

QJsonValue aos::Repeater::parse(const QByteArray &framehex, aos::FrameEngineCore *engine)
{
    auto times = _repeat_cycles(framehex, engine);
    auto msgkey = engine->msgkey(framehex);

    QJsonArray result_ja;
    auto target_param_pdef = engine->param_defex_one_or_null(msgkey, filler_target_param_name());
    auto accumulated_index = target_param_pdef->byte_start_index();
    for (int iter = 0; iter < times; ++iter) {
        auto param_names = filler_aux_params();
        QJsonArray local_ja;
        for (auto param_name : param_names) {
            auto pdef = engine->param_def_one_or_null(param_name);
            Q_ASSERT(pdef != nullptr);
            auto width = pdef->width();
            auto byte_start_index = accumulated_index;

            // segmented cycled bytes in frame
            auto cache0 = framehex.mid(byte_start_index, width);
            auto sgr_val_type = aos::SugarValueUndefined;
            auto sgr = pdef->sugar();
            if (sgr != nullptr) {
                sgr_val_type = sgr->sugar_value_type();
            }

            if (cache0.size() > 1 && pdef->endianness() == aos::Endianness::BigEndian) {
                cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
            }
            engine->cache_append_to_json_array(local_ja,
                                               cache0,
                                               pdef->type(),
                                               sgr_val_type);

            accumulated_index += width;
        }
        result_ja.append(local_ja);
    }
    return result_ja;
}

void aos::Repeater::interface(QList<aos::InterfaceItem *> &iitems,
                              int depth0,
                              int &index,
                              QByteArray framehex,
                              aos::FrameEngineCore *engine)
{
    auto times = _repeat_cycles(framehex, engine);
    auto msgkey = engine->msgkey(framehex);
    auto target_param_pdef = engine->param_defex_one_or_null(msgkey, filler_target_param_name());
    auto accumulated_index = target_param_pdef->byte_start_index();
    for (int iter = 0; iter < times; ++iter) {
        auto param_names = filler_aux_params();
        for (auto param_name : param_names) {
            auto pdef = engine->param_def_one_or_null(param_name);
            Q_ASSERT(pdef != nullptr);
            auto width = pdef->width();
            auto byte_start_index = accumulated_index;

            auto iitem = new InterfaceItem(engine);
            iitem->init(depth0 + 2, index, byte_start_index, width, pdef);
            iitems.append(iitem);

            accumulated_index += width;
            index++;
        }
    }
}

QByteArrayList aos::Repeater::filler_aux_params()
{
    return this->repeater_cycle_param_names_;
}

void aos::Repeater::set_filling_aux_params(QByteArrayList bal)
{
    this->repeater_cycle_param_names_ = bal;
}

void aos::Repeater::rename_parameters_in_filler(QByteArray fromba, QByteArray toba)
{
    aos::Filler::rename_parameters_in_filler(fromba, toba);
    for (auto i = 0, n = this->repeater_cycle_param_names_.size(); i < n; ++i) {
        rename(this->repeater_cycle_param_names_[i], fromba, toba);
    }
}

int aos::Repeater::_repeat_cycles(aos::ParamValuePack *ppvp)
{
    switch (filler_hint_param_type()) {
    case aos::FillerHintFramaParam: {
        auto hint_param_value = ppvp->param_value(filler_hint_param(), false);
        auto times = aos::AosKernelCommon::bytearray_to_int64(hint_param_value);
        return static_cast<int>(times);
    }
    case aos::FillerHintConstCycle: {
        auto hint_param = filler_hint_param();
        return static_cast<int>(hint_param.toInt());
    }
    }
}

int aos::Repeater::_repeat_cycles(const QByteArray &framehex, aos::FrameEngineCore *engine)
{
    switch (filler_hint_param_type()) {
    case aos::FillerHintFramaParam: {
        auto msgkey = engine->msgkey(framehex);
        auto hint_param = filler_hint_param();
        auto hint_pdef = engine->param_defex_one_or_null(msgkey, hint_param);
        auto hint_param_value = framehex.mid(hint_pdef->byte_start_index(), hint_pdef->pdef()->width());
        if (hint_param_value.size() > 1 && hint_pdef->pdef()->endianness() == aos::BigEndian) {
            hint_param_value = aos::AosKernelCommon::reverse_bytearray(hint_param_value);
        }
        auto times = aos::AosKernelCommon::bytearray_to_int64(hint_param_value);
        return static_cast<int>(times);
    }
    case aos::FillerHintConstCycle: {
        auto hint_param = filler_hint_param();
        return static_cast<int>(hint_param.toInt());
    }
    }
}

int aos::Repeater::_repeat_cycles(aos::FrameEngineCore *engine)
{
    switch (filler_hint_param_type()) {
    case aos::FillerHintFramaParam: {
        auto hint_param = filler_hint_param();
        auto hint_pdef = engine->param_def_one_or_null(hint_param);
        if (nullptr == hint_pdef) {
            THROW_EXCEPTION_INFO(tr("Repeating filler hint parameter should be not be empty."))
        }
        if (hint_pdef->type() == aos::ParamDataVariantSize) {
            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not assigned as a hint for a repeating filler."))
        }
        auto times = hint_pdef->dfltval_to_int();
        if (0 >= times) {
            THROW_EXCEPTION_INFO(tr("Repeating filler hint parameter `DEFAULT` value should be a positive integer type. @") + hint_param)
        }
        return static_cast<int>(times);
    }
    case aos::FillerHintConstCycle: {
        auto hint_param = filler_hint_param();
        return static_cast<int>(hint_param.toInt());
    }
    }
}

//int aos::Repeater::_repeat_cycles(FrameDef *fdef)
//{
//    switch (filler_hint_param_type()) {
//    case aos::FillerHintFramaParam: {
//        auto hint_param = filler_hint_param();
//        auto hint_pdef = fdef->param_def_one_or_null(hint_param);
//        if (nullptr == hint_pdef) {
//            THROW_EXCEPTION_INFO(tr("Repeating filler hint parameter should be not be empty."))
//        }
//        if (hint_pdef->type() == aos::ParamDataVariantSize) {
//            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not assigned as a hint for a repeating filler."))
//        }
//        auto times = hint_pdef->dfltval_to_int();
//        if (0 >= times) {
//            THROW_EXCEPTION_INFO(tr("Repeating filler hint parameter `DEFAULT` value should be a positive integer type. @") + hint_param)
//        }
//        return static_cast<int>(times);
//    }
//    case aos::FillerHintConstCycle: {
//        auto hint_param = filler_hint_param();
//        return static_cast<int>(hint_param.toInt());
//    }
//    }
//}

