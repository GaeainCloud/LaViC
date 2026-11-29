#include "FillerInferrerGeneral.h"
#include "FrameEngineCore.h"
#include "InterfaceItem.h"
#include "ParameterDef.h"
#include "ParamSugar.h"
#include "ParamValuePack.h"
//#include "FrameDef.h"

aos::InferrerGeneral::InferrerGeneral(QObject *parent)
    : Filler(parent)
{

}

void aos::InferrerGeneral::from_json(const QJsonObject &jo)
{
    aos::Filler::from_json(jo);
    this->filling_param_names_ = aos::AosKernelCommon::json_array_to_bytearraysimplelist(jo[aos::FRAMA_GENERAL_FILLER_AUX_PARAMS].toArray());
}

void aos::InferrerGeneral::to_json(QJsonObject &jo)
{
    aos::Filler::to_json(jo);
    jo[aos::FRAMA_GENERAL_FILLER_AUX_PARAMS] = aos::AosKernelCommon::bytearraysimplelist_to_json_array(this->filling_param_names_);
}

//int aos::InferrerGeneral::width(aos::ParamValuePack *ppvp, aos::FrameDef *fdef)
//{
//    auto hint_param_name = filler_hint_param();
//    auto complementary_param_names = filler_aux_params();

//    auto hint_param_value = ppvp->param_value(hint_param_name, false);
//    auto total_width = aos::AosKernelCommon::bytearray_to_int64(hint_param_value);

//    int complementary_width = 0;
//    for (auto complementary : complementary_param_names) {
//        auto pdef = fdef->param_def_one_or_null(complementary);
//        if (pdef->type() == aos::ParamDataVariantSize) {
//            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not added to a inferred filler."))
//        }
//        complementary_width += pdef->width();
//    }
//    return static_cast<int>(total_width - complementary_width);
//}

int aos::InferrerGeneral::width(aos::ParamValuePack *ppvp, aos::FrameEngineCore *engine)
{
    auto hint_param_name = filler_hint_param();
    auto complementary_param_names = filler_aux_params();

    auto hint_param_value = ppvp->param_value(hint_param_name, false);
    auto total_width = aos::AosKernelCommon::bytearray_to_int64(hint_param_value);

    int complementary_width = 0;
    for (auto complementary : complementary_param_names) {
        auto pdef = engine->param_def_one_or_null(complementary);
        if (pdef->type() == aos::ParamDataVariantSize) {
            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not added to a inferred filler."))
        }
        complementary_width += pdef->width();
    }
    return static_cast<int>(total_width - complementary_width);
}

int aos::InferrerGeneral::width(const QByteArray& framehex, aos::FrameEngineCore *engine)
{
    auto msgkey = engine->msgkey(framehex);
    auto frame_template = engine->frame_template(msgkey);

    auto hint_param_name = filler_hint_param();

    auto hint_param = engine->param_defex_one_or_null(msgkey, hint_param_name);
    auto hint_param_value = framehex.mid(hint_param->byte_start_index(), hint_param->pdef()->width());

    // 总宽度
    auto total_width = aos::AosKernelCommon::bytearray_to_int64(hint_param_value);

    // 占位定宽度参数列表
    int filling_param_width = 0;
    // 提取重复变量的循环节
    QByteArray default_cycle;
    auto cycle_params = this->filling_param_names_;
    for (auto cycle_param : cycle_params) {
        auto pdef = engine->param_def_one_or_null(cycle_param);
        if (pdef->type() != aos::ParamDataVariantSize) {
            filling_param_width += pdef->width();
        } else {
            THROW_EXCEPTION_INFO(tr("Filling inferred variant sized parameter is not allowed."))
        }
    }
    return static_cast<int>(total_width - filling_param_width);

}

//int aos::InferrerGeneral::width(aos::FrameDef *fdef)
//{
//    auto hint_param_name = filler_hint_param();
//    auto complementary_param_names = filler_aux_params();

//    auto hint_param = fdef->param_def_one_or_null(hint_param_name);
//    if (nullptr == hint_param) {
//        THROW_EXCEPTION_INFO(tr("Inferred filler hint parameter should be not be empty."))
//    }
//    auto total_width = hint_param->dfltval_to_int();

//    int complementary_width = 0;
//    for (auto complementary : complementary_param_names) {
//        auto pdef = fdef->param_def_one_or_null(complementary);
//        if (pdef->type() == aos::ParamDataVariantSize) {
//            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not added to a inferred filler."))
//        }
//        complementary_width += pdef->width();
//    }
//    return static_cast<int>(total_width - complementary_width);
//}

int aos::InferrerGeneral::width(aos::FrameEngineCore *engine)
{
    auto hint_param_name = filler_hint_param();
    auto complementary_param_names = filler_aux_params();

    auto hint_param = engine->param_def_one_or_null(hint_param_name);
    if (nullptr == hint_param) {
        THROW_EXCEPTION_INFO(tr("Inferred filler hint parameter should be not be empty."))
    }
    auto total_width = hint_param->dfltval_to_int();

    int complementary_width = 0;
    for (auto complementary : complementary_param_names) {
        auto pdef = engine->param_def_one_or_null(complementary);
        if (pdef->type() == aos::ParamDataVariantSize) {
            THROW_EXCEPTION_INFO(tr("Variant sized parameter could not added to a inferred filler."))
        }
        complementary_width += pdef->width();
    }
    return static_cast<int>(total_width - complementary_width);
}

QJsonValue aos::InferrerGeneral::examplify(aos::FrameEngineCore *engine)
{
    auto w = width(engine);
    return QString(QByteArray(w,0));
}

QJsonValue aos::InferrerGeneral::depict(int param_index, aos::FrameEngineCore *engine)
{
    auto tgt_param_name = this->filler_target_param_name();
    auto aux_param = engine->param_def_one_or_null(tgt_param_name);
    auto sgr = aux_param->sugar();
    QJsonObject sgr_jo;
    sgr->to_user_interface(sgr_jo, param_index, engine);
    return sgr_jo;
}

QByteArray aos::InferrerGeneral::apply_user_sugar(QJsonValue jv, aos::FrameEngineCore *engine)
{
    auto target_param = filler_target_param_name();
    auto pdef = engine->param_def_one_or_null(target_param);
    auto sgr = pdef->sugar();
    return sgr->apply_user_sugar(jv, engine);
}

void aos::InferrerGeneral::build_hint_target_segments(QByteArray framehex,
                                                      aos::FrameEngineCore *engine,
                                                      QByteArray& hint_segment,
                                                      QByteArray& target_segment)
{
    auto msgkey = engine->msgkey(framehex);
    auto frame_template = engine->frame_template(msgkey);

    auto hint_param_name = filler_hint_param();
    auto target_param_name = filler_target_param_name();

    auto hint_param = engine->param_defex_one_or_null(msgkey, hint_param_name);
    auto trgt_param = engine->param_defex_one_or_null(msgkey, target_param_name);

    auto hint_param_value = framehex.mid(hint_param->byte_start_index(), hint_param->pdef()->width());

    // 总宽度
    auto total_width = aos::AosKernelCommon::bytearray_to_int64(hint_param_value);

    hint_segment = hint_param_value;

    // 占位定宽度参数列表
    int filling_param_width = 0;
    // 提取重复变量的循环节
    QByteArray default_cycle;
    auto cycle_params = this->filling_param_names_;
    for (auto cycle_param : cycle_params) {
        auto pdef = engine->param_def_one_or_null(cycle_param);
        if (pdef->type() != aos::ParamDataVariantSize) {
            filling_param_width += pdef->width();
        } else {
            THROW_EXCEPTION_INFO(tr("Filling inferred variant sized parameter is not allowed."))
        }
    }
    int target_width = static_cast<int>(total_width - filling_param_width);

    target_segment.clear();
    target_segment = framehex.mid(trgt_param->byte_start_index(), target_width);

}


void aos::InferrerGeneral::init()
{

}

QByteArray aos::InferrerGeneral::default_value(aos::ParamValuePack* pvp, aos::FrameEngineCore* engine)
{
    auto target_width = width(pvp, engine);
    return QByteArray(target_width, '\0');
}

QJsonValue aos::InferrerGeneral::parse(const QByteArray &framehex, aos::FrameEngineCore *engine)
{
    auto msgkey = engine->msgkey(framehex);
    auto target_width = width(framehex, engine);
    auto pdefx = engine->param_defex_one_or_null(msgkey, filler_target_param_name());
    auto byte_start_index = pdefx->byte_start_index();
    auto ba = framehex.mid(byte_start_index, target_width);
    return QString(ba.toHex());
}

void aos::InferrerGeneral::interface(QList<aos::InterfaceItem *> &iitems,
                                     int depth0,
                                     int &index,
                                     QByteArray framehex,
                                     aos::FrameEngineCore *engine)
{
    auto msgkey = engine->msgkey(framehex);
    auto target_width = width(framehex, engine);
    auto pdefx = engine->param_defex_one_or_null(msgkey, filler_target_param_name());
    auto byte_start_index = pdefx->byte_start_index();
    auto iitem = new aos::InterfaceItem(engine);
    iitem->init(depth0, index, byte_start_index, target_width, pdefx->pdef());
    index++;
    iitems.append(iitem);
}

QByteArrayList aos::InferrerGeneral::filler_aux_params()
{
    return this->filling_param_names_;
}

void aos::InferrerGeneral::set_filling_aux_params(QByteArrayList bal)
{
    this->filling_param_names_ = bal;
}

void aos::InferrerGeneral::rename_parameters_in_filler(QByteArray fromba, QByteArray toba)
{
    aos::Filler::rename_parameters_in_filler(fromba, toba);
    for (auto i = 0, n = this->filling_param_names_.size(); i < n; ++i) {
        rename(this->filling_param_names_[i], fromba, toba);
    }
}
