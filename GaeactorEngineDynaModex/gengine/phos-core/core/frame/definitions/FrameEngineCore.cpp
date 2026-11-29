#include "FrameEngineCore.h"
#include "ParameterDef.h"
#include "CheckSumBase.h"
#include <algorithm>
#include "aos_kernel_global_kernel.h"
#include "aos_kernel_global_transfer_sugar.h"
#include "ParamValuePack.h"

#include "ParameterEnumSet.h"
#include "CheckSumSettings.h"
#include "Filler.h"
#include "FillerRepeater.h"
#include "FillerInferrerGeneral.h"
#include "ParamSugar.h"
#include "InterfaceItem.h"
#include "kernel/KernelEnginePool.h"
#include "core/frame/instances/ParameterParcel.h"

aos::FrameEngineCore::FrameEngineCore(QObject *parent)
    : QObject(parent)
    , tmp_ppvp_(new aos::ParamValuePack(this))

{

}

void aos::FrameEngineCore::from_json(QJsonObject jo)
{
    // keyed name
    this->keyed_name_ = jo[aos::FRAMA_ENGINE_KEYEDNAME].toString();
    this->note_ = jo[aos::FRAMA_ENGINE_NOTE].toString();

    // time stamp
    this->timestamp_of_lastmodified_ = jo[aos::FRAMA_ENGINE_TIMESTAMP].toInt();

    // msgkey byte indices
    this->msgkey_byte_indices_ =
            aos::AosKernelCommon::json_array_to_ints(jo[aos::FRAMA_ENGINE_MSGKEY_BYTE_INDICES].toArray()).toVector();
    // msgkey byte start indices
    this->msgkey_byte_start_indices_ =
            aos::AosKernelCommon::json_array_to_ints(jo[aos::FRAMA_ENGINE_MSGKEY_BYTE_START_INDICES].toArray()).toVector();
    this->payload_length_indices_ =
            aos::AosKernelCommon::json_array_to_ints(jo[aos::FRAMA_ENGINE_PAYLOAD_LENGTH_INDICES].toArray()).toVector();
    this->payload_range_indices_ =
            aos::AosKernelCommon::json_array_to_ints(jo[aos::FRAMA_ENGINE_PAYLOAD_RANGE_INDICES].toArray()).toVector();

    this->frame_length_fixed_ = jo[aos::FRAMA_ENGINE_FRAME_LENGTH_FIXED].toInt();
    this->frame_length_indices_ =
        aos::AosKernelCommon::json_array_to_ints(jo[aos::FRAMA_ENGINE_FRAME_LENGTH_INDICES].toArray()).toVector();

    // enums
    QJsonArray enum_ja = jo[aos::FRAMA_ENGINE_ENUMS].toArray();
    for (int iej = 0, nej = enum_ja.size(); iej < nej; ++iej) {
        QJsonObject ejo = enum_ja[iej].toObject();
        aos::ByteEnumSet* bes = new aos::ByteEnumSet(nullptr, this);
        bes->from_json(ejo);
        this->enum_sets_.insert(bes->name(), bes);
    }

    // checksums
    QJsonArray checksum_ja = jo[aos::FRAMA_ENGINE_CHECKSUMS].toArray();
    for (int icj = 0, ncj = checksum_ja.size(); icj < ncj; ++icj) {
        QJsonObject checksum_jo = checksum_ja[icj].toObject();
        aos::CheckSumSettings* css = new aos::CheckSumSettings(this);
        css->from_json(checksum_jo);
        this->add_checksum_settings(css);
    }

    // fillers
    QJsonArray filler_ja = jo[aos::FRAMA_ENGINE_FILLERS].toArray();
    for (int icj = 0, ncj = filler_ja.size(); icj < ncj; ++icj) {
        QJsonObject filler_jo = filler_ja[icj].toObject();
        auto type = aos::Filler::filler_type(filler_jo);
        switch (type) {
        case aos::FillerRepeater: {
            auto filler = new aos::Repeater(this);
            filler->from_json(filler_jo);
            this->fillers_.insert(filler->filler_name(), filler);
            break;
        }
        case aos::FillerInferrerGeneral: {
            auto filler = new aos::InferrerGeneral(this);
            filler->from_json(filler_jo);
            this->fillers_.insert(filler->filler_name(), filler);
            break;
        }
        }
    }

    // params
    QJsonArray pdef_ja = jo[aos::FRAMA_ENGINE_PARAMS].toArray();
    for (int ipj = 0, npj = pdef_ja.size(); ipj < npj; ++ipj) {
        QJsonObject pdef_jo = pdef_ja[ipj].toObject();
        aos::ParameterDef* pdef = new aos::ParameterDef(this, this);
        pdef->from_json(pdef_jo);
        this->param_defs_.insert(pdef->name(), pdef);
    }

    // frame templates
    QJsonArray ftmpl_ja = jo[aos::FRAMA_ENGINE_TMPLS].toArray();
    for (int ifj = 0, nfj = ftmpl_ja.size(); ifj < nfj; ++ifj) {
        QJsonObject ftmpl_jo = ftmpl_ja[ifj].toObject();

        // build msgkey
        const QByteArray msgkey = QByteArray::fromHex(ftmpl_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY].toString().toUtf8());
        const QString msgkey_note = ftmpl_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_NOTE].toString();
        QByteArrayList msgkey_fillers = aos::AosKernelCommon::json_array_to_bytearraysimplelist(ftmpl_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_FILLERS].toArray());

        // build param vector
        QJsonArray ftmpl_pdx_ja = ftmpl_jo[aos::FRAMA_ENGINE_TMPL_PARAM_SEQ].toArray();
        QVector<aos::ParameterDefEx*> pdxvec;

        for (int ipj = 0, npj = ftmpl_pdx_ja.size(); ipj < npj; ++ipj) {

            QByteArray pname;
            int byte_start_index;
            int param_index;
            auto ftmp_pdx_jv = ftmpl_pdx_ja.at(ipj);
            switch(ftmp_pdx_jv.type()) {
            case QJsonValue::Object: {
                QJsonObject ex_jo = ftmp_pdx_jv.toObject();
                pname = ex_jo[FRAMA_ENGINE_TMPL_PARAM_SEQ_NAME].toString().toUtf8();
                byte_start_index = ex_jo[FRAMA_ENGINE_TMPL_PARAM_SEQ_BYTE_INDEX].toInt();
                param_index = ex_jo[FRAMA_ENGINE_TMPL_PARAM_SEQ_PARAM_INDEX].toInt();
                break;
            }
            default:
            case QJsonValue::Array: {
                QJsonArray ex_ja = ftmp_pdx_jv.toArray();
                pname = ex_ja[FRAMA_ENGINE_TMPL_PARAM_DEFEX_NAME_INDEX].toString().toUtf8();
                byte_start_index = ex_ja[FRAMA_ENGINE_TMPL_PARAM_DEFEX_BYTE_START_INDEX_INDEX].toInt();
                param_index = ex_ja[FRAMA_ENGINE_TMPL_PARAM_DEFEX_PARAM_INDEX_INDEX].toInt();
                break;
            }
            }

            Q_ASSERT(this->param_defs_.contains(pname));
            aos::ParameterDef* pdef = this->param_defs_.value(pname);
            aos::ParameterDefEx* pdefx = new aos::ParameterDefEx(pdef, this);
            pdefx->set_byte_start_index(byte_start_index);
            pdefx->set_param_index(param_index);
            pdxvec.append(pdefx);
        }

        Q_ASSERT(!this->frame_templates_.contains(msgkey));
        this->frame_templates_.insert(msgkey, pdxvec);
        this->msgkey_notes_.insert(msgkey, msgkey_note);
        this->msgkey_fillers_.insert(msgkey, msgkey_fillers);
        {
            QByteArrayList msgkeyed_parts =
                    aos::AosKernelCommon::json_array_to_bytearrayhexlist(ftmpl_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_PARTS].toArray());
            this->msgkey_parts_.insert(msgkey, msgkeyed_parts);
        }
    }

    init_parcels();
    init_and_depict_user_interfaces(true);
}

void aos::FrameEngineCore::to_json(QJsonObject &jo)
{
    // keyed name
    jo[aos::FRAMA_ENGINE_KEYEDNAME] = this->keyed_name();
    jo[aos::FRAMA_ENGINE_NOTE] = this->note();

    // time stamp
    jo[aos::FRAMA_ENGINE_TIMESTAMP] = this->timestamp_of_lastmodified();

    // msgkey byte indices
    jo[aos::FRAMA_ENGINE_MSGKEY_BYTE_INDICES] =
            aos::AosKernelCommon::ints_to_json_array(this->msgkey_byte_indices().toList());

    // msgkey byte start indices
    jo[aos::FRAMA_ENGINE_MSGKEY_BYTE_START_INDICES] =
            aos::AosKernelCommon::ints_to_json_array(this->msgkey_byte_start_indices().toList());

    jo[aos::FRAMA_ENGINE_FRAME_LENGTH_FIXED] = this->frame_length_fixed_;
    jo[aos::FRAMA_ENGINE_PAYLOAD_LENGTH_INDICES] =
            aos::AosKernelCommon::ints_to_json_array(this->payload_length_indices().toList());
    jo[aos::FRAMA_ENGINE_PAYLOAD_RANGE_INDICES] =
            aos::AosKernelCommon::ints_to_json_array(this->payload_range_indices().toList());

    jo[aos::FRAMA_ENGINE_FRAME_LENGTH_INDICES] =
        aos::AosKernelCommon::ints_to_json_array(this->frame_length_indices().toList());

    // enums
    QJsonArray eja;
    QMapIterator<QByteArray, aos::ByteEnumSet*> eiter(this->enum_sets());
    while (eiter.hasNext()) {
        eiter.next();
        QJsonObject ejo;
        eiter.value()->to_json(ejo);
        eja.append(ejo);
    }

    jo[aos::FRAMA_ENGINE_ENUMS] = eja;

    // checksums
    QJsonArray checksum_ja;
    for (auto css : this->checksums_ordered()) {
        QJsonObject checksum_jo;
        css->to_json(checksum_jo);
        checksum_ja.append(checksum_jo);
    }

    // paramdefexes
    QJsonArray frm_tmpl_ja;  // ja for frame templates
    QJsonArray pdef_ja;  // ja for param defx
    QMap<QByteArray, aos::ParameterDefEx*> tmp_param_defx;
    QMapIterator<QByteArray, QVector<aos::ParameterDefEx*>> frm_tmpl_iter(this->frame_templates());

    QJsonObject frm_tmpl_map_jo;
    while (frm_tmpl_iter.hasNext()) {
        frm_tmpl_iter.next();
        QByteArray msgkey = frm_tmpl_iter.key();
        QVector<aos::ParameterDefEx*> pdefxs = frm_tmpl_iter.value();

        QJsonArray param_def_exts_ja;
        for (aos::ParameterDefEx* pdefx : pdefxs) {
            const QByteArray pname = pdefx->pdef()->name();

            // build jo for pdefx
            if (!tmp_param_defx.contains(pname)) {
                tmp_param_defx.insert(pname, pdefx);
                QJsonObject pdef_jo;
                pdefx->pdef()->to_json(pdef_jo);
                pdef_ja.append(pdef_jo);
            }
            // build jo for frame templates
//            QJsonArray ex_ja;
//            ex_ja.append(QString(pname));
//            ex_ja.append(pdefx->byte_start_index());
//            ex_ja.append(pdefx->param_index());
            QJsonObject ex_jo;
            ex_jo[aos::FRAMA_ENGINE_TMPL_PARAM_SEQ_NAME] = QString(pname);
            ex_jo[aos::FRAMA_ENGINE_TMPL_PARAM_SEQ_BYTE_INDEX] = pdefx->byte_start_index();
            ex_jo[aos::FRAMA_ENGINE_TMPL_PARAM_SEQ_PARAM_INDEX] = pdefx->param_index();
            param_def_exts_ja.append(ex_jo);
        }
        frm_tmpl_map_jo[aos::FRAMA_ENGINE_TMPL_PARAM_SEQ] = param_def_exts_ja;
        frm_tmpl_map_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY] = QString(msgkey.toHex());
        frm_tmpl_map_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_NOTE] = this->msgkey_note(msgkey);
        frm_tmpl_map_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_FILLERS] = aos::AosKernelCommon::bytearraysimplelist_to_json_array(this->msgkey_fillers(msgkey));
        {
            frm_tmpl_map_jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_PARTS] =
                    aos::AosKernelCommon::bytearrayhexlist_to_json_array(msgkey_parts(msgkey));
        }
        frm_tmpl_ja.append(frm_tmpl_map_jo);
    }

    // 导出filler相关的参数
    // fillers
    QJsonArray filler_ja;
    QMapIterator<QByteArray, aos::Filler*> iterf(this->fillers());
    QByteArrayList tmp_exported_filler_aux_params;
    while (iterf.hasNext()) {
        iterf.next();
        QJsonObject filler_jo;
        iterf.value()->to_json(filler_jo);
        filler_ja.append(filler_jo);

        // filler相关的参数也要一并导出,进一步补充pdef_ja
        auto filler_aux_params = iterf.value()->filler_aux_params();
        for (auto filler_aux_param : filler_aux_params) {
            if (!tmp_exported_filler_aux_params.contains(filler_aux_param)) {
                auto pdef = param_def_one_or_null(filler_aux_param);
                if (pdef == nullptr) continue;
                QJsonObject pjo;
                pdef->to_json(pjo);
                pdef_ja.append(pjo);
                tmp_exported_filler_aux_params.append(filler_aux_param);
            }
        }
    }

    jo[aos::FRAMA_ENGINE_TMPLS] = frm_tmpl_ja;
    jo[aos::FRAMA_ENGINE_PARAMS] = pdef_ja;
    jo[aos::FRAMA_ENGINE_CHECKSUMS] = checksum_ja;
    jo[aos::FRAMA_ENGINE_FILLERS] = filler_ja;

}

void aos::FrameEngineCore::preload_keyed_name(QJsonObject engine_jo,
                                              QString &keyed_name,
                                              qint64 &timestamp_of_lastmodified)
{
    keyed_name = engine_jo[aos::FRAMA_ENGINE_KEYEDNAME].toString();
    timestamp_of_lastmodified = engine_jo[aos::FRAMA_ENGINE_TIMESTAMP].toInt();
}

QJsonArray aos::FrameEngineCore::list_user_frame_templates()
{
    QJsonArray list;
    QMapIterator<QByteArray, QString> iter(this->msgkey_notes_);
    while (iter.hasNext()) {
        iter.next();
        QJsonObject jo;
        jo[aos::user_interface_msgkey] = QString(iter.key().toHex());
        jo[aos::user_interface_note] = iter.value();
        list.append(jo);
    }
    return list;
}

QJsonObject aos::FrameEngineCore::init_and_depict_user_interface(QByteArray msgkey, bool user_sugar_only)
{
    if (msgkey.isEmpty()) return QJsonObject();

    if (this->interface_jo_cache_map_.contains(msgkey)) {
        return this->interface_jo_cache_map_.value(msgkey);
    } else {

        QMap<QByteArray, aos::ParamSugar*> user_sugars;
        QMap<QByteArray, aos::ParamSugar*> default_sugars;

        // 工具函数，提取默认的参数糖和用户参数糖（参数糖分为四种，其中用户糖是需要用户输入参数的），用于后续修改
        auto build_sugar_lists = [this, &user_sugars, &default_sugars, &user_sugar_only](QByteArray msgkey){
            QVector<aos::ParameterDefEx*> tmpl = frame_template(msgkey);
            for (aos::ParameterDefEx* pdef : tmpl) {
                aos::ParamSugar* sgr = pdef->pdef()->sugar();
                // user_sugar_only，这里提取参数，user_sugar_only = false, 就会将所有类型的参数糖(包含用户参数糖的很多种参数糖)都增加到用户参数糖中
                // 在极特殊的调试环境下会将user_sugar_only = false，一般设定为 true
                if (!user_sugar_only || sgr->param_sugar_type() == aos::ParamSugarUser) {
                    user_sugars.insert(pdef->pdef()->name(), sgr);
                }
                default_sugars.insert(pdef->pdef()->name(), sgr);
            }
        };
        build_sugar_lists(msgkey);

        QJsonArray submodes_ja;
        //    if (submodes.size() == 0) {
        // 空的子模式列表，此时直接描述所有参数糖即可
        QJsonObject interface_jo;
        interface_jo[aos::user_interface_msgkey] = QString(msgkey.toHex());
        interface_jo[aos::user_interface_note] = msgkey_note(msgkey);
        interface_jo[aos::user_interface_submodes] = submodes_ja; // 空的子模式选项
        QJsonArray sgrs_ja;
        QList<aos::ParamSugar*> user_sugars_sorted = get_sugars_sorted(user_sugars);
        default_user_sugar_cache_map_.insert(msgkey, user_sugars_sorted);
        default_full_sugar_cache_map_.insert(msgkey, get_sugars_sorted(default_sugars));
        int param_index = 0;
        for (aos::ParamSugar* sugar : user_sugars_sorted) {
            auto param_name = sugar->param_name();
            auto filler = filler_by_target_or_null(param_name);
            if (filler == nullptr) {
                QJsonObject sgr_jo;
                sugar->to_user_interface(sgr_jo, param_index++, this);
                sgrs_ja.append(sgr_jo);
            } else {
                QJsonValue sgr_jv = filler->depict(param_index++, this);
                sgrs_ja.append(sgr_jv);
            }
        }
        QJsonArray container_ja;
        container_ja.append(sgrs_ja);
        interface_jo[aos::user_interface_sugars] = container_ja;

        this->interface_jo_cache_map_[msgkey] = interface_jo;
        return interface_jo;
    }


}

//bool aos::FrameEngineCore::are_submodes_empty(QByteArray msgkey)
//{
//    QJsonArray frame_submodes_ja = submodes_to_json_array(msgkey);
//    if (frame_submodes_ja.isEmpty()) return true;
//    bool all_empty = true;
//    for (int ifsj = 0, nfsj = frame_submodes_ja.size(); ifsj < nfsj; ++ifsj) {
//        QJsonObject frame_submode_jo = frame_submodes_ja[ifsj].toObject();
//        all_empty = all_empty && (frame_submode_jo[aos::user_interface_submodes].toArray().isEmpty());
//    }
//    return all_empty;
//}

void aos::FrameEngineCore::init_and_depict_user_interfaces(bool user_sugar_only)
{
    // 列表所有的msgkeys
    QByteArrayList msgkeys = this->msgkeys();

    // 遍历msgkey，使用每个msgkey提取submodes
    for (QByteArray msgkey : msgkeys) {
        // 获得submodes
        // 如果没有submodes，直接描述用户接口
//        if (are_submodes_empty(msgkey)) {
            init_and_depict_user_interface(msgkey, user_sugar_only);
//        } else {
//            QJsonArray frame_submodes_ja = submodes_to_json_array(msgkey);
//            // 如果submodes不为空，构造一个提取submodes的helper函数 extract_submode_list_of_single_dim
//            auto extract_submode_list_of_single_dim = [&frame_submodes_ja](int submode_dim_index){
//                QJsonObject mkp_jo = frame_submodes_ja[submode_dim_index].toObject();
//                QJsonArray submode_ja = mkp_jo[aos::user_interface_submodes].toArray();
//                QByteArrayList submodes;
//                for (int isj = 0, nsj = submode_ja.size(); isj < nsj; ++isj) {
//                    QJsonObject submode_jo = submode_ja[isj].toObject();
//                    QByteArray submode_name = submode_jo[aos::user_interface_name].toString().toUtf8();
//                    submodes.append(submode_name);
//                }
//                return submodes;
//            };

//            // 构建submodes的全因子组合(combinatorials)
//            // 构建维度1和维度2的submodes, 极少遇到维度超过2的submodes
//            QByteArrayList mkps = msgkey_parts(msgkey);
//            int submode_dim = mkps.size();
//            switch (submode_dim) {
//            case 1: {
//                // submode 维度 dimension == 1, msgkey == msgkey part
//                QByteArrayList submodedim1 = extract_submode_list_of_single_dim(0);
//                for (QByteArray submode : submodedim1) {
//                    // 初始化关键数据结构 submoded_full_sugar_cache_map_ and submoded_user_sugar_cache_map_
//                    init_and_depict_user_interface(msgkey, QByteArrayList() << submode, user_sugar_only);
//                }
//                break;
//            }
//            case 2: {
//                // submode 维度  dimension == 2
//                QByteArrayList submodedim1 = extract_submode_list_of_single_dim(0);
//                QByteArrayList submodedim2 = extract_submode_list_of_single_dim(1);
//                for (QByteArray submode1 : submodedim1) {
//                    for (QByteArray submode2 : submodedim2) {
//                        // 初始化关键数据结构 submoded_full_sugar_cache_map_ and submoded_user_sugar_cache_map_
//                        init_and_depict_user_interface(msgkey, QByteArrayList() << submode1 << submode2, user_sugar_only);
//                    }
//                }
//                break;
//            }
//            default: {
//                std::cout << "Frame submode dimension exceeds 2, which is not supported currently. " << std::endl;
//                break;
//            }
//            }
//        }
    }
}

QJsonObject aos::FrameEngineCore::examplify_user_interface(QByteArray msgkey, QByteArrayList submodes)
{
    QJsonObject interface_jo;
    interface_jo[aos::user_interface_msgkey] = QString(msgkey.toHex());
    interface_jo[aos::user_interface_submodes] = aos::AosKernelCommon::bytearraysimplelist_to_json_array(submodes);

    auto sgrs_ja = examplify_user_sugars(msgkey, submodes);

    QJsonArray container_ja;
    container_ja.append(sgrs_ja);
    interface_jo[aos::user_interface_parameters] = container_ja;
    return interface_jo;
}

QJsonArray aos::FrameEngineCore::examplify_user_sugars(QByteArray msgkey, QByteArrayList submodes)
{
    QList<aos::ParamSugar*> sgrs = get_active_user_sugar_list(msgkey, submodes);

    QJsonArray sgrs_ja;
    for (aos::ParamSugar* sugar : sgrs) {
        const QByteArray param_name = sugar->param_name();
        aos::ParameterDef* pdef = this->param_def_one_or_null(param_name);
        auto jv = pdef->examplify(this);
        sgrs_ja.append(jv);
    }

    return sgrs_ja;
}

QMap<QString, QJsonValue> aos::FrameEngineCore::examplify_user_sugars(QByteArray msgkey,
                                                                      QByteArrayList submodes,
                                                                      QStringList &params_ordered)
{
    QList<aos::ParamSugar*> sgrs = get_active_user_sugar_list(msgkey, submodes);

    QMap<QString, QJsonValue> result;
    for (aos::ParamSugar* sugar : sgrs) {
        const QByteArray param_name = sugar->param_name();
        aos::ParameterDef* pdef = this->param_def_one_or_null(param_name);
        auto jv = pdef->examplify(this);
        result.insert(param_name, jv);
        params_ordered.append(param_name);
    }

    return result;
}

QList<aos::InterfaceItem *> aos::FrameEngineCore::generate_interface_items(QByteArray framehex,
                                                                           QByteArray msgkey,
                                                                           QByteArrayList submodes)
{
    QList<aos::InterfaceItem *> list;

    if (msgkey.trimmed().isEmpty())  return list;

    if (framehex.trimmed().isEmpty()) {
        trial0(msgkey, tmp_ppvp_);
        tmp_ppvp_->post_process(msgkey, this);
        framehex = tmp_ppvp_->tmp_frame_w_endianness();
    }

    // 首先需要初始化并描述用户接口
    init_and_depict_user_interfaces(true);
    auto sgrs = get_active_user_sugar_list(msgkey, submodes);
    int index = 0;
    for (auto sgr : sgrs) {
        const QByteArray param_name = sgr->param_name();
        aos::ParameterDefEx* pdefx = this->param_defex_one_or_null(msgkey, param_name);
        auto filler = filler_by_target_or_null(param_name);
        if (filler == nullptr) {
            auto iitem = new aos::InterfaceItem(this);
            iitem->init(0, index, pdefx);
            list.append(iitem);
        } else {
            filler->interface(list, 0, index, framehex, this);
        }
        index++;
    }
    return list;
}

QJsonArray aos::FrameEngineCore::generate_interface_items_by_json(QByteArray frame, QByteArray msgkey, QByteArrayList submodes)
{
    QJsonArray result;
    auto iitems = generate_interface_items(frame, msgkey, submodes);
    for (auto iitem : iitems) {
        QJsonObject jo;
        iitem->to_json(jo);
        result.append(jo);
    }
    return result;
}

QByteArrayList aos::FrameEngineCore::generate_frames_against_msgkey(QJsonObject one_user_input,
                                                                    aos::ParamValuePack* ppvp,
                                                                    QByteArray& msgkey,
                                                                    aos::FrameEngineReturnType& retype,
                                                                    QString& error)
{
    QByteArrayList frames;
    // 返回msgkey
    msgkey = QByteArray::fromHex(one_user_input[aos::user_interface_msgkey].toString().toUtf8());
    QJsonArray container_ja = one_user_input[aos::user_interface_parameters].toArray();
    for (int icj = 0, ncj = container_ja.size(); icj < ncj; ++icj) {
        // 生成当前msgkey下的全部报文，报文数量与one_user_input中params的array大小一致        
        QByteArray framehex;
        {
            QMutexLocker locker(&ppvp->getMutex());
            retype = generate_frame_from_user_input(one_user_input, icj, ppvp, error);
            if (retype != aos::FrameEngineOk) return frames;
            framehex = ppvp->tmp_frame_w_endianness();
        }
        frames.append(framehex);
    }
    return frames;
}

QMap<QPair<QByteArray, int>, QByteArrayList> aos::FrameEngineCore::generate_frames(QJsonArray user_input_ja,
                                                                                   aos::ParamValuePack *ppvp,
                                                                                   aos::FrameEngineReturnType &retype,
                                                                                   QString& error)
{
    /**
     *  [ // e.g. user_input_ja
     *      {  // e.g. one_user_input
     *          "msgkey": "77",
     *          "params": [
     *              [
     *                  1,
     *                  1,
     *                  0,
     *                  0,
     *                  0,
     *                  0,
     *                  0
     *              ],  // e.g. generated frame 1
     *              [
     *                  1,
     *                  1,
     *                  0,
     *                  0,
     *                  0,
     *                  0,
     *                  0
     *              ],   // e.g. generated frame 2
     *              ...
     *          ],
     *          "staidx" : 0,
     *          "submodes": [
     *          ]
     *      },
     *      {
     *          "msgkey": "87",
     *          "params": [],
     *          "staidx" : 0
     *      }
     *  ]
     */
    QMap<QPair<QByteArray, int>, QByteArrayList> frames_map;
    for (int iuj = 0, nuj = user_input_ja.size(); iuj < nuj; ++iuj) {
        // one_user_input, with the same msgkey
        auto one_user_input = user_input_ja[iuj].toObject();
        QByteArray msgkey = QByteArray::fromHex(GET_QBYTEARRAY_FROM_CONST_CHAR_PTR(aos::dummy_req_key));
        // generated n frames by one_user_input
        auto frames = generate_frames_against_msgkey(one_user_input, ppvp, msgkey, retype, error);
        auto index = one_user_input[user_interface_msgkey_state_index].toInt(aos::user_interface_msgkey_state_index_default);
        if (retype != aos::FrameEngineOk) {
            return frames_map;
        }
        auto pairkey = qMakePair(msgkey, index);
        if (frames_map.contains(pairkey)) {
			//Q_ASSERT(0);
			retype = FrameEngineFrameGenerationInputJSONhasDuplicateMsgkeys;
			THROW_EXCEPTION_INFO(tr("Frame Generation Input JSON has duplicate msgkeys."))
			//return frames_map;
		}
        frames_map.insert(pairkey, frames);
    }
    return frames_map;
}

aos::FrameEngineReturnType aos::FrameEngineCore::generate_frame_from_user_input(QJsonObject user_input,
                                                                                int param_index,
                                                                                aos::ParamValuePack* ppvp,
                                                                                QString& error)
{
    QByteArray msgkey = QByteArray::fromHex(user_input[aos::user_interface_msgkey].toString().toUtf8());

    // get user sugars
    auto usr_sgrs = default_user_sugar_cache_map_.value(msgkey);
    auto full_sgrs = default_full_sugar_cache_map_.value(msgkey);

    // apply sugars
    QJsonArray container_ja = user_input[aos::user_interface_parameters].toArray();
    QJsonArray param_indexed_input_ja = container_ja[param_index].toArray();
    return generate_frame_from_user_input(msgkey,
                                          usr_sgrs,
                                          full_sgrs,
                                          param_indexed_input_ja,
                                          ppvp,
                                          error);

}

aos::FrameEngineReturnType aos::FrameEngineCore::generate_frame_from_user_input(QByteArray msgkey,
                                                                                QList<aos::ParamSugar*> usr_sgrs,
                                                                                QList<aos::ParamSugar*> full_sgrs,
                                                                                QJsonArray param_indexed_input_ja,
                                                                                aos::ParamValuePack *ppvp,
                                                                                QString& error)
{
    /**
     * e.g.
       {
            "msgkey" : "49",
            "submodes" : [],
            "params" : [
                ...,  // 对应param_index 0
                [
                    3,
                    30.5441606,
                    103.6412536,
                    449
                ],  // 对应param_index 1
                ...
            ]
       }
     *
     * param_indexed_input_ja 对应的 JsonArray 是
     * [
            3,
            30.5441606,
            103.6412536,
            449
        ]
     *
     */
    if (usr_sgrs.size() != param_indexed_input_ja.size()) {
        return aos::FrameEngineReturnType::FrameEngineUserInputSizeMismatchUserSugarSize;
    }

    // 初始化以msgkey为基础的报文数据包ppvp
    trial0(msgkey, ppvp);

    // 遍历用户参数糖输入
    QByteArrayList usr_sgr_param_names;
    for (int iusgr = 0, nusgr = param_indexed_input_ja.size(); iusgr < nusgr; ++iusgr) {
        QJsonValue raw_user_input_jv = param_indexed_input_ja.at(iusgr);
        aos::ParamSugar* usr_sgr = usr_sgrs.at(iusgr);
        // 第一步生效用户自定义参数糖
        QByteArray sugared_value = usr_sgr->apply_user_sugar(raw_user_input_jv, this);
        auto paramname = usr_sgr->param_name();
        auto pdef = param_def_one_or_null(paramname);
        if (!pdef->check_schema(sugared_value, error)) {
            return aos::FrameEngineReturnType::FrameEngineBadInputViolateSchema;
        }
        ppvp->update(usr_sgr->param_name(), sugared_value);
        usr_sgr_param_names.append(usr_sgr->param_name());
    }

    // 遍历默认参数糖（跳过用户参数糖）
    for (aos::ParamSugar* sgr : full_sgrs) {
        // 忽略用户指定的参数糖
        if (usr_sgr_param_names.contains(sgr->param_name())) continue;
        // 忽略哑参数糖（不生效的默认参数糖）
        if (sgr->param_sugar_type() == aos::ParamSugarType::ParamSugarDummy) continue;
        // 第二步生效非用户干预的参数糖
        QByteArray non_sugared_value = sgr->apply_non_user_sugar(this);
        if (!non_sugared_value.isEmpty()) {
            auto paramname = sgr->param_name();
            auto pdef = param_def_one_or_null(paramname);
            if (!pdef->check_schema(non_sugared_value, error)) {

            }
            ppvp->update(sgr->param_name(), non_sugared_value);
        }
    }

    // 报文后处理
    ppvp->post_process(msgkey, this);
    return aos::FrameEngineReturnType::FrameEngineOk;
}

//void aos::FrameEngineCore::init(aos::FrameEngineFactory *factory, aos::FrameDef *fdef)
//{
//    // update msgkey byte indices
//    this->set_msgkey_byte_indices(factory->msgkey_byte_indices());
//    this->set_msgkey_byte_start_indices(factory->msgkey_byte_start_indices());

//    // head and general
//    this->set_payload_length_indices(fdef->head()->payload_length_indices());
//    this->set_frame_length_fixed(fdef->general()->frame_length_fixed());
//    this->set_frame_length_indices(fdef->head()->frame_length_indices());
//    this->set_keyed_name(fdef->general()->name());
//    this->set_payload_range_indices(fdef->general()->payload_range_indices());

//    // fillers, templates and msgkeys, etc.
//    this->set_frame_templates(factory->frame_templates());
//    this->set_msgkey_notes(factory->msgkey_notes());
//    this->set_msgkey_parts(factory->msgkey_parts());
//    this->set_checksums(factory->checksums());
//    this->set_fillers(factory->fillers());
//    this->set_msgkey_fillers(factory->msgkey_fillers());

//    QList<aos::ByteEnumSet*> enum_sets = fdef->enum_sets();
//    for (aos::ByteEnumSet* e : enum_sets) {
//        const QByteArray name = e->name();
//        this->enum_sets_.insert(name, e);
//    }

//    /**
//     * 提取导出已经被编入template的参数更新到param_defs_，否则不更新
//     */
//    QMapIterator<QByteArray, QVector<aos::ParameterDefEx*>> fiter(this->frame_templates());
//    while(fiter.hasNext()) {
//        fiter.next();
//        QVector<aos::ParameterDefEx*> pdefxs = fiter.value();
//        for (aos::ParameterDefEx* pdefx : pdefxs) {
//            const QByteArray pname = pdefx->pdef()->name();
//            this->param_defs_.insert(pname, pdefx->pdef());
//        }
//    }

//    /**
//     * 提取filler关联的辅助参数，更新到param_defs_，否则不更新，这些参数可能并没有出现在template的参数列表中，但是确实已经在frame def中做了定义
//     */
//    QMapIterator<QByteArray, aos::Filler*> iterf(this->fillers());
//    while (iterf.hasNext()) {
//        iterf.next();
//        auto filler_aux = iterf.value();
//        auto fillers_aux_params = filler_aux->filler_aux_params();
//        for (auto filler_aux_param : fillers_aux_params) {
//            auto pdef = fdef->param_def_one_or_null(filler_aux_param);
//            if (pdef == nullptr) {
//                THROW_EXCEPTION_INFO(tr("Detected null pdef in filler auxiliary parameter list: ") + filler_aux->filler_name() + "@" + filler_aux_param);
//            }
//            this->param_defs_.insert(filler_aux_param, pdef);
//        }
//    }

//    init_parcels(fdef);
//}

void aos::FrameEngineCore::build_ppvp_by_default(const QByteArray msgkey,
                                                  aos::ParamValuePack *ppvp,
                                                  bool only_build_variant_sized_param)
{
    // 构建filler_target_param_name --> filler 的映射，方便通过目标参数名称查找相应的filler
    // 构建这个映射，与现有其他查找框架而言，可能有一些速度提升
    QMap<QByteArray, aos::Filler*> filler_target_filler_map;
    auto filler_names = msgkey_fillers(msgkey);
    for (auto filler_name : filler_names) {
        auto f = filler_or_null(filler_name);
        if (!f) {
            THROW_EXCEPTION_INFO(tr("Bad filler name detected:") + msgkey)
        }
        if (!f->filler_target_param_name().isEmpty()) {
            filler_target_filler_map.insert(f->filler_target_param_name(), f);
        }
    }
    QVector<aos::ParameterDefEx*> pdxs = this->frame_template(msgkey);
    for (aos::ParameterDefEx* pdx : pdxs) {
        auto pdef = pdx->pdef();
        QByteArray param_name = pdef->name();
        QByteArray defval;

        /**
         *
         *
         * only_build_variant_sized_param == true时，只有当前参数为变化宽度时，才可以更新
         *
         *
         */
        if (only_build_variant_sized_param && pdef->type() != aos::ParamDataVariantSize) continue;

        if (pdef->type() == aos::ParamDataVariantSize) {
            if (filler_target_filler_map.contains(param_name)) {
                // 提取确定目标的filler
                auto filler_targeted = filler_target_filler_map.value(param_name);
                // 根据当前ppvp中的数据，计算出filler目标参数数据的默认值
                defval = filler_targeted->default_value(ppvp, this);
            } else {
                THROW_EXCEPTION_INFO(tr("No targeted variant sized parameter assigned to msgkey:") + msgkey)
            }
        } else {
            defval = pdef->dfltval_or_zero_fill();
        }
        ppvp->merge(param_name, defval, pdef->endianness(), true);
        int start_byte_index = pdx->byte_start_index();
        ppvp->insert_start_byte_index(start_byte_index, param_name);
    }
}

void aos::FrameEngineCore::trial0(const QByteArray& msgkey, aos::ParamValuePack *ppvp)
{
    ppvp->clear();
    // 更新ppvp中的默认值，其中filler已经生效
    build_ppvp_by_default(msgkey, ppvp, false);
    QVector<aos::ParameterDefEx*> pdefxs = this->frame_template(msgkey);
    for (aos::ParameterDefEx* pdefx : pdefxs) {
        auto pdef = pdefx->pdef();
        const QByteArray param_name = pdef->name();
        if (pdef->type() != aos::ParamDataVariantSize) {
            // 只处理定长度的数据更新，变长度参数默认值已经生效
            ppvp->update(param_name, pdef->enum_or_default_value());
        } else {
            // add param name to variant sized list
            ppvp->append_param_name_variant_sized(param_name);
            auto filler = filler_by_target_or_null(param_name);
            if (filler != nullptr) {
                // variant sized parameter should have a filler
                auto defval = filler->default_value(ppvp, this);
                ppvp->update(param_name, defval);
            }

        }
    }
}

QMap<QByteArray, aos::ByteEnumSet *> aos::FrameEngineCore::enum_sets() const
{
    return enum_sets_;
}

void aos::FrameEngineCore::set_enum_sets(const QMap<QByteArray, aos::ByteEnumSet *> &enum_sets)
{
    enum_sets_ = enum_sets;
}

aos::ByteEnumSet *aos::FrameEngineCore::enum_one_or_null(const QByteArray &enum_name)
{
    if (this->enum_sets_.contains(enum_name)) {
        return this->enum_sets_.value(enum_name);
    } else {
        return nullptr;
    }
}

QVector<int> aos::FrameEngineCore::payload_length_indices() const
{
    return payload_length_indices_;
}

QVector<int> aos::FrameEngineCore::frame_length_indices() const
{
    return frame_length_indices_;
}

void aos::FrameEngineCore::set_payload_length_indices(const QVector<int> &payload_length_indices)
{
    payload_length_indices_ = payload_length_indices;
}

void aos::FrameEngineCore::set_frame_length_indices(const QVector<int> &frame_length_indices)
{
    frame_length_indices_ = frame_length_indices;
}

QMap<QByteArray, QVector<aos::ParameterDefEx *> > aos::FrameEngineCore::frame_templates() const
{
    return frame_templates_;
}

void aos::FrameEngineCore::set_frame_templates(const QMap<QByteArray, QVector<aos::ParameterDefEx *> > &frame_templates)
{
    frame_templates_ = frame_templates;
}

QVector<int> aos::FrameEngineCore::msgkey_byte_indices() const
{
    return msgkey_byte_indices_;
}

void aos::FrameEngineCore::set_msgkey_byte_indices(const QVector<int> &msgkey_byte_indices)
{
    msgkey_byte_indices_ = msgkey_byte_indices;
}

QByteArrayList aos::FrameEngineCore::msgkeys() const
{
    return this->frame_templates_.keys();
}

QByteArray aos::FrameEngineCore::msgkey_default()
{
    if (frame_templates_.size() == 0) {
        return QByteArray();
    } else {
        return this->frame_templates_.keys().first();
    }
}

void aos::FrameEngineCore::init_parcels()
{
    QByteArrayList mks = msgkeys();
    qDeleteAll(this->parcels_);
    this->parcels_.clear();
    for (QByteArray mk : mks) {
        aos::ParameterParcel* parcel = new aos::ParameterParcel(mk, this);
        parcel->init_caches(this);
        if (!this->parcels_.contains(mk)) {
            this->parcels_.insert(mk, parcel);
        } else {
            parcel->deleteLater();
        }
//        else {
//            THROW_EXCEPTION_INFO(tr("Parameter Parcel related msgkey is duplicated. ") + QString(mk.toHex(aos::HEX_SEPARATOR)));
//        }
    }
}

bool aos::FrameEngineCore::is_msgkey(QByteArray msgkey)
{
    return this->frame_templates_.contains(msgkey);
}

QVector<aos::ParameterDefEx*> aos::FrameEngineCore::frame_template(const QByteArray &msgkey) const
{
    if (this->frame_templates_.contains(msgkey)) {
        return this->frame_templates_.value(msgkey);
    } else {
        THROW_EXCEPTION_INFO(tr("Frame template by msgkey not found. ") + QString(msgkey.toHex(aos::HEX_SEPARATOR)))
    }
}

bool aos::FrameEngineCore::has_frame_template(const QByteArray &msgkey)
{
    return this->frame_templates_.contains(msgkey);
}

QList<aos::ParamSugar *> aos::FrameEngineCore::default_user_sugars(const QByteArray &msgkey) const
{
    if (this->default_user_sugar_cache_map_.contains(msgkey)) {
        return this->default_user_sugar_cache_map_.value(msgkey);
    } else {
        return QList<aos::ParamSugar *>();
    }
}

bool aos::FrameEngineCore::has_variant_size_parameter(const QByteArray &msgkey)
{
    const auto tmpl = get_frame_template(msgkey);
    auto iter = std::find_if(tmpl.begin(), tmpl.end(), [](aos::ParameterDefEx* pdx){ return pdx->pdef()->type() == aos::ParamDataVariantSize;});
    return iter != tmpl.end();
}

QMap<QByteArray, QString> aos::FrameEngineCore::msgkey_notes() const
{
    return msgkey_notes_;
}

void aos::FrameEngineCore::set_msgkey_notes(const QMap<QByteArray, QString> &msgkey_notes)
{
    msgkey_notes_ = msgkey_notes;
}

QString aos::FrameEngineCore::msgkey_note(const QByteArray &msgkey)
{
    if (this->msgkey_notes_.contains(msgkey)) {
        return this->msgkey_notes_.value(msgkey);
    } else {
        return QString(aos::EMPTY_STR);
    }
}

QString aos::FrameEngineCore::msgkeyedmode_note(const QByteArray &keyedmode)
{
    auto km = keyedmode;
    if (km.endsWith("/")) {
        km = km.remove(km.size() - 1, 1);
    }
    auto kmhex = QByteArray::fromHex(km);
    return msgkey_note(kmhex);
}

QMap<QByteArray, QMap<QByteArray, aos::CheckSumSettings *>> aos::FrameEngineCore::checksums() const
{
    return checksums_;
}

void aos::FrameEngineCore::set_checksums(const QMap<QByteArray, QMap<QByteArray, aos::CheckSumSettings *>> &checksums)
{
    checksums_ = checksums;
}

QMap<QByteArray, aos::CheckSumSettings *> aos::FrameEngineCore::checksums(QByteArray msgkey_filter) const
{
    QMap<QByteArray, aos::CheckSumSettings *> result;
    if (this->checksums_.contains(msgkey_filter)) {
        auto r0 = this->checksums_.value(msgkey_filter);
        auto r0params = r0.keys();
        for (auto r0param : r0params) {
            if (!result.contains(r0param)) {
                result.insert(r0param, r0[r0param]);
            }
        }
    }
    if (this->checksums_.contains(aos::msgkey_wildcard)) {
        auto rw = this->checksums_.value(aos::msgkey_wildcard);
        auto rwparams = rw.keys();
        for (auto rwparam : rwparams) {
            if (!result.contains(rwparam)) {
                result.insert(rwparam, rw[rwparam]);
            }
        }
    }
    return result;
}

QList<aos::CheckSumSettings *> aos::FrameEngineCore::checksums_ordered() const
{
    auto sorter = [](aos::CheckSumSettings * c1, aos::CheckSumSettings * c2){
        return c1->priority() < c2->priority();
    };

    auto cksmmaps = this->checksums_.values();
    QList<aos::CheckSumSettings *> cksms;
    for (auto cksmmap : cksmmaps) {
        cksms.append(cksmmap.values());
    }
    std::sort(cksms.begin(), cksms.end(), sorter);
    return cksms;
}

void aos::FrameEngineCore::add_checksum_settings(aos::CheckSumSettings *c)
{
    // if mathching msgkey is not empty
    if (c->matching_msgkey().isEmpty()) {
        // try to use msgkey wildcard
        if (this->checksums_.contains(aos::msgkey_wildcard)) {
            // if there is msgkey wildcard
            auto& submap = this->checksums_[msgkey_wildcard];
            // insert param with wildcard
            if (!submap.contains(c->param_checksummed())) {
                submap.insert(c->param_checksummed(), c);
            }
        } else {
            // if there is not wild card, build it and insert
            QMap<QByteArray, aos::CheckSumSettings*> submap;
            submap.insert(c->param_checksummed(), c);
            this->checksums_.insert(aos::msgkey_wildcard, submap);
        }
    } else {
        // if matching msgkey is not empty
        if (!this->checksums_.contains(c->matching_msgkey())) {
            // if not matching msgkey, build it and insert
            QMap<QByteArray, aos::CheckSumSettings*> submap;
            submap.insert(c->param_checksummed(), c);
            this->checksums_.insert(c->matching_msgkey(), submap);
        } else {
            // if there is matching msgkey, insert directly
            auto& submap = this->checksums_[c->matching_msgkey()];
            if (!submap.contains(c->param_checksummed())) {
                submap.insert(c->param_checksummed(), c);
            }
        }
    }
}

aos::ParameterDef *aos::FrameEngineCore::param_def_one_or_null(const QByteArray &name)
{
    if (this->param_defs_.contains(name)) {
        return this->param_defs_.value(name);
    } else {
        return nullptr;
    }
}

aos::ParameterDefEx *aos::FrameEngineCore::param_defex_one_or_null(const QByteArray &msgkey, const QByteArray &name)
{
    auto ftmplt = frame_template(msgkey);
    auto iter_pdx = std::find_if(ftmplt.begin(), ftmplt.end(), [&name](aos::ParameterDefEx* pdx){ return pdx->pdef()->name() == name;});
    if (iter_pdx != std::end(ftmplt)) {
        int param_index = static_cast<int>(std::distance(ftmplt.begin(), iter_pdx));
        return ftmplt.value(param_index);
    } else {
        return nullptr;
    }
}

QByteArrayList aos::FrameEngineCore::msgkey_parts(const QByteArray &msgkey)
{
    if (this->msgkey_parts_.contains(msgkey)) {
        return this->msgkey_parts_.value(msgkey);
    } else {
        return QByteArrayList();
    }
}

QMap<QByteArray, QByteArrayList> aos::FrameEngineCore::msgkey_parts() const
{
    return msgkey_parts_;
}

void aos::FrameEngineCore::set_msgkey_parts(const QMap<QByteArray, QByteArrayList> &msgkey_parts)
{
    msgkey_parts_ = msgkey_parts;
}


//QMap<QByteArray, aos::MsgkeyPartDetails*> aos::FrameEngineCore::msgkey_parts_submodes(const QByteArray &msgkey)
//{
//    if (this->msgkey_parts_submodes_map_.contains(msgkey)) {
//        return this->msgkey_parts_submodes_map_.value(msgkey);
//    } else {
//        QMap<QByteArray, aos::MsgkeyPartDetails*> t;
//        return t;
//    }
//}

//QByteArrayList aos::FrameEngineCore::msgkey_part_submodes(const QByteArray &msgkey, const QByteArray &msgkey_part)
//{
//    if (!this->msgkey_parts_submodes_map_.contains(msgkey)) {
//        return QByteArrayList();
//    }
//    if (!this->msgkey_parts_submodes_map_[msgkey].contains(msgkey_part)) {
//        return QByteArrayList();
//    }
//    return this->msgkey_parts_submodes_map_[msgkey][msgkey_part]->submodes();
//}

//QByteArrayList aos::FrameEngineCore::submodes_in_frame(QByteArray framehex)
//{
//    // TODO: 尚未将此函数彻底实施，根据需要择机实施
//    // 本函数主要完成的任务是从framehex中提取出来当前适用的子模式
//    Q_UNUSED(framehex)
//    return QByteArrayList();
//}

//QMap<QByteArray, QMap<QByteArray, aos::MsgkeyPartDetails*>> aos::FrameEngineCore::msgkey_parts_map() const
//{
//    return msgkey_parts_submodes_map_;
//}

//void aos::FrameEngineCore::set_msgkey_parts_map(const QMap<QByteArray, QMap<QByteArray, aos::MsgkeyPartDetails*>> &msgkey_parts_map)
//{
//    msgkey_parts_submodes_map_ = msgkey_parts_map;
//}

QVector<int> aos::FrameEngineCore::msgkey_byte_start_indices() const
{
    return msgkey_byte_start_indices_;
}

void aos::FrameEngineCore::set_msgkey_byte_start_indices(const QVector<int> &msgkey_byte_start_indices)
{
    msgkey_byte_start_indices_ = msgkey_byte_start_indices;
}

bool aos::FrameEngineCore::is_msgkey_byte_start_index(const int index)
{
    return this->msgkey_byte_start_indices_.contains(index);
}

bool aos::FrameEngineCore::is_frame_length_indices(const int index)
{
    return this->frame_length_indices_.contains(index);
}

bool aos::FrameEngineCore::is_payload_length_indices(const int index)
{
    return this->payload_length_indices_.contains(index);
}

QVector<int> aos::FrameEngineCore::payload_range_indices() const
{
    return payload_range_indices_;
}

void aos::FrameEngineCore::set_payload_range_indices(const QVector<int> &payload_range_indices)
{
    payload_range_indices_ = payload_range_indices;
}

bool aos::FrameEngineCore::is_checksum_param(const QByteArray msgkey, const QByteArray param_name)
{
    if (!this->checksums_.contains(msgkey)) {
        if (this->checksums_.contains(aos::msgkey_wildcard)) {
            return this->checksums_[aos::msgkey_wildcard].contains(param_name);
        } else {
            return false;
        }
    } else {
        // if using matching msgkey and has corresponding param name
        if (this->checksums_[msgkey].contains(param_name)) {
            return true;
        } else if (this->checksums_.contains(aos::msgkey_wildcard)) {
            // else check matching msgkey wildcard
            return this->checksums_[aos::msgkey_wildcard].contains(param_name);
        } else {
            return false;
        }
    }
}

void aos::FrameEngineCore::set_keyed_name(const QString &keyed_name)
{
    keyed_name_ = keyed_name;
}

qint64 aos::FrameEngineCore::timestamp_of_lastmodified() const
{
    return timestamp_of_lastmodified_;
}

void aos::FrameEngineCore::set_timestamp_of_lastmodified(const qint64 &timestamp_of_birth)
{
    timestamp_of_lastmodified_ = timestamp_of_birth;
}

QString aos::FrameEngineCore::keyed_name() const
{
    return keyed_name_;
}

QByteArray aos::FrameEngineCore::msgkey(const QByteArray &frame)
{
    QByteArray msgkey;
    for (int msgkey_index : this->msgkey_byte_indices_) {
        msgkey.append(frame[msgkey_index]);
    }
    return msgkey;
}

bool aos::FrameEngineCore::possessing_msgkey(const QByteArray &frame)
{
    int size = frame.size();
    for (int msgkey_index : this->msgkey_byte_indices_) {
        if (msgkey_index >= size) return false;
    }
    return true;
}

std::tuple<int, int, int, aos::ParamSugar*> aos::FrameEngineCore::get_sugared_param_and_bitmask_index(const QByteArray msgkey,
                                                                                                       QByteArrayList submodes,
                                                                                                       const QByteArray sgrd_param_name,
                                                                                                       const QByteArray bitmask)
{
    Q_UNUSED(submodes)
    auto sgr_tree = get_active_user_sugar_tree(msgkey);
    if (sgr_tree.isEmpty()) {
        return std::make_tuple(aos::transfer_sugar_user_output_param_default_index,
                               aos::transfer_sugar_user_output_param_default_index,
                               aos::transfer_sugar_user_output_param_default_index,
                               nullptr);
    }
    if (!QString(sgrd_param_name).contains(aos::transfer_sugar_user_output_param_name_separator)) {
        // if there is no sub param name affiliated
        // use normal search method
        auto sgrs = sgr_tree;
        auto iter_sgr = std::find_if(sgrs.begin(),
                                     sgrs.end(),
                                     [&sgrd_param_name](aos::ParamSugar* sgr){return sgr->param_name() == sgrd_param_name;});
        int param_index = static_cast<int>(std::distance(sgrs.begin(), iter_sgr));

        if (param_index < 0 || param_index >= sgrs.size() || sgrs.size() == 0) {
            return std::make_tuple(aos::transfer_sugar_user_output_param_default_index,
                                   aos::transfer_sugar_user_output_param_default_index,
                                   aos::transfer_sugar_user_output_param_default_index,
                                   nullptr);
        }
        if (bitmask.trimmed().isEmpty()) {
            return std::make_tuple(param_index,
                                   aos::transfer_sugar_user_output_param_default_index,
                                   aos::transfer_sugar_user_output_param_default_index,
                                   *iter_sgr);
        } else {
            auto pdef = param_def_one_or_null(sgrd_param_name);
            if (pdef->byte_enum_set() == nullptr || !pdef->byte_enum_set()->by_bits()) {
                return std::make_tuple(param_index,
                                       aos::transfer_sugar_user_output_param_default_index,
                                       aos::transfer_sugar_user_output_param_default_index,
                                       *iter_sgr);
            } else {
                auto bitmask_index = pdef->byte_enum_set()->bit_enum_index_by_bitmask(QByteArray::fromHex(bitmask));
                return std::make_tuple(param_index,
                                       aos::transfer_sugar_user_output_param_default_index,
                                       bitmask_index,
                                       *iter_sgr);
            }
        }
    } else {

        // split param name
        // e.g. sgrd_param_name is sth like PARAM_major/PARAM_minor
        //
        auto parts = QString(sgrd_param_name).split(aos::transfer_sugar_user_output_param_name_separator, QString::SkipEmptyParts);
        assert(parts.size() == 2);
        auto param_name_major = parts.at(0); // PARAM_major
        auto param_name_minor = parts.at(1); // PARAM_minor

        auto param_index = aos::transfer_sugar_user_output_param_default_index;
        auto param_subindex = aos::transfer_sugar_user_output_param_default_index;

        auto sgrs = sgr_tree;
        auto iter_sgr = std::find_if(sgrs.begin(),
                                     sgrs.end(),
                                     [&param_name_major](aos::ParamSugar* sgr){return sgr->param_name() == param_name_major;});
        param_index = static_cast<int>(std::distance(sgrs.begin(), iter_sgr));


        aos::ParamSugar* sgrmajor = *iter_sgr;
        auto subsgrs = sgrmajor->subsugars_transient;
        assert(!subsgrs.isEmpty());
        auto iter_subsgr = std::find_if(subsgrs.begin(),
                                     subsgrs.end(),
                                     [&param_name_minor](aos::ParamSugar* sgr){return sgr->param_name() == param_name_minor;});
        param_subindex = static_cast<int>(std::distance(subsgrs.begin(), iter_subsgr));

        if (param_index < 0 || param_index >= sgrs.size() || sgrs.size() == 0
            ||
            param_subindex < 0 || param_subindex >= subsgrs.size() || subsgrs.size() == 0) {
            return std::make_tuple(aos::transfer_sugar_user_output_param_default_index,
                                   aos::transfer_sugar_user_output_param_default_index,
                                   aos::transfer_sugar_user_output_param_default_index,
                                   nullptr);
        }

        if (bitmask.trimmed().isEmpty()) {
            return std::make_tuple(param_index,
                                   param_subindex,
                                   aos::transfer_sugar_user_output_param_default_index,
                                   *iter_subsgr);
        } else {
            auto pdef = param_def_one_or_null(param_name_minor.toUtf8());
            if (pdef->byte_enum_set() == nullptr || !pdef->byte_enum_set()->by_bits()) {
                return std::make_tuple(param_index,
                                       param_subindex,
                                       aos::transfer_sugar_user_output_param_default_index,
                                       *iter_subsgr);
            } else {
                auto bitmask_index = pdef->byte_enum_set()->bit_enum_index_by_bitmask(QByteArray::fromHex(bitmask));
                return std::make_tuple(param_index,
                                       param_subindex,
                                       bitmask_index,
                                       *iter_subsgr);
            }
        }

    }

}

QList<aos::ParamSugar *> aos::FrameEngineCore::get_active_user_sugar_list(const QByteArray msgkey, QByteArrayList submodes)
{
    QList<aos::ParamSugar*> sgrs;
    if (submodes.size() == 0) {
        sgrs = this->default_user_sugar_cache_map_.value(msgkey);
    }
    return sgrs;
}

QList<aos::ParamSugar *> aos::FrameEngineCore::get_sugars_sorted(const QMap<QByteArray, aos::ParamSugar *> &sugars)
{
    QList<aos::ParamSugar*> sgs = sugars.values();
    return get_sugars_sorted(sgs);
}

QList<aos::ParamSugar *> aos::FrameEngineCore::get_sugars_sorted(QList<aos::ParamSugar *> sugars)
{
    auto sort_by_order = [this](aos::ParamSugar* sg1, aos::ParamSugar* sg2) -> bool {
        aos::ParameterDef* p1 = this->param_def_one_or_null(sg1->param_name());
        aos::ParameterDef* p2 = this->param_def_one_or_null(sg2->param_name());
        if (p1 == nullptr || p2 == nullptr) return true;
        int o1 = p1->order();
        int o2 = p2->order();
        return o1 < o2;
    };
    std::sort(sugars.begin(), sugars.end(), sort_by_order);
    return sugars;
}

void aos::FrameEngineCore::set_frame_length_fixed(int frame_length_fixed)
{
    frame_length_fixed_ = frame_length_fixed;
}

QList<aos::ParamSugar *> aos::FrameEngineCore::get_active_user_sugar_list(const QByteArray msgkey)
{
    return get_active_user_sugar_list(msgkey, QByteArrayList());
}

QList<aos::ParamSugar*> aos::FrameEngineCore::get_active_user_sugar_tree(const QByteArray msgkey)
{
    QList<aos::ParamSugar *>  tree;
    auto sgr_roots = this->default_user_sugar_cache_map_.value(msgkey);
    // search param sugars in parameters
    for (auto sgr : sgr_roots) {

        // build tree roots
        tree.append(sgr);
        // get parameter name
        auto param_name = sgr->param_name();
        // get parameter definition
        auto pdef = this->param_def_one_or_null(param_name);

        // check variant size for deep filler contained parameters
        if (pdef != nullptr && pdef->type() == aos::ParamDataVariantSize) {

            // get filler
            auto filler = filler_by_target_or_null(param_name);
            // check filler and adapt repeater only
            if (filler != nullptr && filler->filler_type() == aos::FillerRepeater) {
                // get hints
                auto paramhints = filler->filler_aux_params();
                for (auto paramhint : paramhints) {
                    auto phdef = param_def_one_or_null(paramhint);
                    if (phdef != nullptr
                        && phdef->sugar() != nullptr
                        && phdef->sugar()->param_sugar_type() == aos::ParamSugarUser
                        && !sgr->subsugars_transient.contains(phdef->sugar())) {
                        // append the searched sugar as subsugars
                        sgr->subsugars_transient.append(phdef->sugar());
                    }
                }
            }
        }
    }
    return tree;
}

aos::FrameEngineCore *aos::FrameEngineCore::load_engine(QObject *parent, const QString &canonical_path)
{
    auto engine_src_path = QString("%1/engines/%2%3").arg(aos::AosKernelCommon::get_root_dir()).arg(canonical_path).arg(aos::engine_file_ext);
    if (QFileInfo(engine_src_path).exists()) {
        return aos::KernelEnginePool::instance()->load_engine(engine_src_path);
    } else {
        return nullptr;
    }
}


void aos::FrameEngineCore::load_engines()
{
    std::function<void (const QString&)> load_engine_dir = [&](const QString& path)
    {
        QDir timedir(path);
        timedir.setFilter(QDir::NoDotAndDotDot | QDir::AllEntries);
        QFileInfoList fileEntryListtime = timedir.entryInfoList();
        for (auto fileinfotime : fileEntryListtime)
        {
            if (fileinfotime.isDir())
            {
                QString  pluginsavedir = fileinfotime.absoluteFilePath();
                QString pluginsbasename = fileinfotime.baseName();
                load_engine_dir(pluginsavedir);
            }
            else if (fileinfotime.isFile())
            {
                QString suffixdst = "."+fileinfotime.completeSuffix();
                QString plugininstacebasename = fileinfotime.baseName();
                QString engine_src_path = fileinfotime.absoluteFilePath();
                if(suffixdst == ".engine.json")
                {
                    if (QFileInfo(engine_src_path).exists())
                    {
                        aos::KernelEnginePool::instance()->load_engine(engine_src_path);
                    }
                }
            }

        }
    };

    QString pluginsdir = QCoreApplication::applicationDirPath() + "/installer/engines";
    load_engine_dir(pluginsdir);
}

int aos::FrameEngineCore::frame_length_fixed() const
{
    return frame_length_fixed_;
}

QString aos::FrameEngineCore::note() const
{
    return note_;
}

void aos::FrameEngineCore::set_note(const QString &note)
{
    note_ = note;
}

QByteArray aos::FrameEngineCore::simple_frame_head()
{
    if (this->frame_templates_.isEmpty()) return QByteArray();
    auto bes = this->frame_templates_.first()[0]->pdef()->byte_enum_set();
    if (bes == nullptr) return QByteArray();
    return bes->byte_enum_by_default();
}

QByteArray aos::FrameEngineCore::simple_frame_payload(const QByteArray &frame)
{
    const auto& payload_hints = this->payload_range_indices_;
    const auto length = frame.size();
    const auto start_index = payload_hints.at(0);
    const auto end_index = aos::AosKernelCommon::get_real_index(payload_hints.at(1), length);
    return frame.mid(start_index, end_index - start_index + 1);
}

bool aos::FrameEngineCore::simple_framing_parameters(QByteArray &head,
                                                     int &frame_length,
                                                     int &frame_length_bytes_start_index,
                                                     int &frame_length_bytes_width)
{
    head = simple_frame_head();
    auto length_indices = this->frame_length_indices();
    if (length_indices.isEmpty()) {
        // fixed length
        auto template1st = frame_templates().first();
        frame_length = 0;
        for (auto pdefx : template1st) {
            frame_length += pdefx->pdef()->width();
        }
        frame_length_bytes_start_index = -1;
        frame_length_bytes_width = -1;
    } else {
        frame_length = -1;
        frame_length_bytes_start_index = length_indices.at(0);
        frame_length_bytes_width = length_indices.size();
    }
    return true;
}

bool aos::FrameEngineCore::simple_payload_update(QByteArray &trial0_frame, const QByteArray &payload, QString& error)
{
    auto frame_length = trial0_frame.size();
    const auto& payload_range = this->payload_range_indices();
    if (payload_range.size() != 2) {
        error = "payload range indices not set.";
        return false;
    }
    const auto& payload_start_index = payload_range.at(0);
    const auto& payload_end_index = aos::AosKernelCommon::get_real_index(payload_range[1], frame_length);
    const auto length = payload_end_index - payload_start_index + 1;
    if (length != payload.size()) {
        error = QString("%1%2%3%4")
                    .arg("Target frame payload length ")
                    .arg(length)
                    .arg(" is inconsistent with incoming payload size")
                    .arg(payload.size());
        return false;
    }
    memcpy(trial0_frame.data() + payload_start_index, payload.data(), static_cast<size_t>(length));
    if (!checksums().isEmpty() && !checksums()[aos::msgkey_wildcard].isEmpty()) {
        auto cksms = checksums().value(aos::msgkey_wildcard);
        auto css = cksms.first();
        const auto start_index = css->start_index();
        const auto end_index = css->end_index();
        auto checker = css->get_checksum_plugin_or_null();
        if (checker == nullptr) {
            return true;
        }

        QByteArray crc_value;
        checker->checksum(start_index, end_index, trial0_frame, QByteArray(), crc_value);

        // checksum sits at the very end of frame
        auto checksum_byte_start_index = trial0_frame.size() - crc_value.size();
        trial0_frame.replace(checksum_byte_start_index, crc_value.size(), crc_value);
    }
    return true;
}

QMap<QByteArray, QByteArrayList> aos::FrameEngineCore::msgkey_fillers() const
{
    return msgkey_fillers_;
}

void aos::FrameEngineCore::set_msgkey_fillers(const QMap<QByteArray, QByteArrayList> &msgkey_fillers)
{
    msgkey_fillers_ = msgkey_fillers;
}

QByteArrayList aos::FrameEngineCore::msgkey_fillers(const QByteArray &msgkey)
{
    if (this->msgkey_fillers_.contains(msgkey)) {
        return this->msgkey_fillers_.value(msgkey);
    } else {
        return QByteArrayList();
    }
}

bool aos::FrameEngineCore::is_filler_param_hint(const QByteArray &filler_param_hint)
{
    QMapIterator<QByteArray, aos::Filler*> iterf(this->fillers());
    while (iterf.hasNext()) {
        iterf.next();
        auto filler = iterf.value();
        if (filler->filler_hint_param() == filler_param_hint) return true;
    }
    return false;
}

bool aos::FrameEngineCore::is_filler_target_param(const QByteArray &filler_target_param)
{
    QMapIterator<QByteArray, aos::Filler*> iterf(this->fillers());
    while (iterf.hasNext()) {
        iterf.next();
        auto filler = iterf.value();
        if (filler->filler_target_param_name() == filler_target_param) return true;
    }
    return false;
}

QMap<QByteArray, aos::Filler *> aos::FrameEngineCore::fillers()
{
    return fillers_;
}

void aos::FrameEngineCore::set_fillers(const QMap<QByteArray, aos::Filler *> &fillers)
{
    fillers_ = fillers;
}

aos::Filler *aos::FrameEngineCore::filler_or_null(const QByteArray filler_name)
{
    if (this->fillers_.contains(filler_name)) {
        return fillers_.value(filler_name);
    } else {
        return nullptr;
    }
}

aos::Filler *aos::FrameEngineCore::filler_by_target_or_null(const QByteArray filler_target_param)
{
    QMapIterator<QByteArray, aos::Filler*> iterf(fillers_);
    while (iterf.hasNext()) {
        iterf.next();
        auto filler = iterf.value();
        if (filler->filler_target_param_name() == filler_target_param) return filler;
    }
    return nullptr;
}

QString aos::FrameEngineCore::canonical_name() const
{
    return canonical_name_;
}

void aos::FrameEngineCore::set_canonical_name(const QString &canonical_name)
{
    canonical_name_ = canonical_name;
}

void aos::FrameEngineCore::get_pdefs_in_order(const QByteArray msgkey,
                                          QList<aos::ParameterDef *> &pdefs)
{
    qDeleteAll(pdefs);
    pdefs.clear();
    QVector<aos::ParameterDefEx*> pdxs = this->frame_template(msgkey);
    for (aos::ParameterDefEx* pdx : pdxs) {
        pdx->pdef()->set_frame_engine(this);
        pdefs.append(pdx->pdef());
    }
}

bool aos::FrameEngineCore::checksum_simple_verify(const QByteArray &frame,
                                                  int checksum_start_index,
                                                  int checksum_width)
{
    // apply bytes checksums and update param value pack
    bool result = true;
    for (auto css : checksums_ordered()) {
        int start_index = css->start_index();
        int end_index = css->end_index();
        aos::CheckSumBase* checksum = css->get_checksum_plugin_or_null();
        if (checksum == nullptr) continue;
        QByteArray crc_value;
        result = result &&  checksum->verify(start_index, end_index, checksum_start_index, checksum_width, frame, QByteArray());
    }
    return result;
}

const QVector<QByteArray> &aos::FrameEngineCore::const_parcel(QByteArray msgkey) const
{
    return this->parcels_[msgkey]->cache();
}

QVector<QByteArray> &aos::FrameEngineCore::parcel(QByteArray msgkey)
{
    return this->parcels_[msgkey]->cache();
}

void aos::FrameEngineCore::_refresh_parcel(const QByteArray& msgkey, const QByteArray &frame)
{
#if 0
    QVector<aos::ParameterDefEx*> pdefs = get_frame_template(msgkey);
    for (aos::ParameterDefEx* pdefx : pdefs) {
        Q_ASSERT(pdefx->byte_start_index() != aos::PARAMETER_DEFAULT_INDEX);
        int byte_start_index = pdefx->byte_start_index();
        int width = pdefx->width(frame, this);
        int param_index = pdefx->param_index();
        QVector<QByteArray> & cache = this->parcel(msgkey);
        QByteArray cache0 = frame.mid(byte_start_index, width);
        if (cache0.size() != 1 && pdefx->pdef()->endianness() == aos::Endianness::BigEndian) {
            cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
        }
        cache[param_index] = cache0;
    }
#else
    QVector<aos::ParameterDefEx*> pdefs = get_frame_template(msgkey);
    QVector<QByteArray> &cache = this->parcel(msgkey);
    for (aos::ParameterDefEx* pdefx : pdefs) {
        Q_ASSERT(pdefx->byte_start_index() != aos::PARAMETER_DEFAULT_INDEX);
        int byte_start_index = pdefx->byte_start_index();
        int width = pdefx->width(frame, this);
        int param_index = pdefx->param_index();

        QByteArray cache0 = frame.mid(byte_start_index, width);
        if (cache0.size() != 1 && pdefx->pdef()->endianness() == aos::Endianness::BigEndian) {
            cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
        }
        if(param_index<cache.size())
        {
            cache[param_index] = cache0;
        }
    }
#endif
}

void aos::FrameEngineCore::_reparse_frame_to_json_array_core(QByteArray msgkey, const QByteArray &frame, QJsonArray &ja, bool user_only)
{
    Q_UNUSED(user_only)
    ja = QJsonArray();
    QVector<aos::ParameterDefEx*> pdefs = get_frame_template(msgkey);
    for (aos::ParameterDefEx* pdefx : pdefs) {
        Q_ASSERT(pdefx->byte_start_index() != aos::PARAMETER_DEFAULT_INDEX);
        aos::ParameterDef* pdef = pdefx->pdef();

        // 刷新显示UserSugar
        if (pdef->sugar()->param_sugar_type() != aos::ParamSugarUser) continue;

        // 参数起始字节索引
        int byte_start_index = pdefx->byte_start_index();
        int width = pdefx->width(frame, this);

        QByteArray cache0 = frame.mid(byte_start_index, width);
        if (cache0.size() != 1 && pdef->endianness() == aos::Endianness::BigEndian) {
            cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
        }

        auto filler = filler_by_target_or_null(pdef->name());
        if (pdef->byte_enum_set() != nullptr && pdef->byte_enum_set()->by_bits()) {
            // 当前cache0中存储着按位呈现意义的值，此时要把这些位的值一一解析出来
            QByteArrayList bitmasks = pdef->byte_enum_set()->bit_enum_bitmasks();
            QJsonArray bitmasked_ja;
            for (QByteArray bitmask : bitmasks) {
                if (cache0.isEmpty()) {
                    bitmasked_ja.append(aos::BITMASK_FAILED);
                } else {
                    int value = aos::AosKernelCommon::bitmask_extract(bitmask, cache0);
                    bitmasked_ja.append(value);
                }
            }
            ja.append(bitmasked_ja);
        } else if (filler != nullptr) {
            auto filler_ja = filler->parse(frame, this);
            ja.append(filler_ja);
        } else {
            cache_append_to_json_array(ja, cache0,
                                       pdef->type(),
                                       pdef->sugar()->sugar_value_type());
        }
    }
}

void aos::FrameEngineCore::cache_append_to_json_array(QJsonArray &ja,
                                                      QByteArray cache0,
                                                      const aos::ParamDataType &type,
                                                      const aos::SugarValueType& svtype)
{
    ja.append(cache_to_json_value(cache0, type, svtype));
}

QJsonValue aos::FrameEngineCore::cache_to_json_value(QByteArray cache0,
                                                     const aos::ParamDataType &type,
                                                     const aos::SugarValueType& sgrvaltype)
{
    if (sgrvaltype == aos::SugarValueHexVar) {
        return QString(cache0.toHex());
    }
    switch (type) {
    case aos::ParamDataINT8: {
        return static_cast<int>(aos::AosKernelCommon::to_value8(cache0));
    }
    case aos::ParamDataINT16: {
        return static_cast<int>(aos::AosKernelCommon::to_value16(cache0));
    }
    case aos::ParamDataLONG32: {
        return static_cast<int>(aos::AosKernelCommon::to_value32(cache0));
    }
    case aos::ParamDataLONGLONG64: {
        return static_cast<int>(aos::AosKernelCommon::to_value64(cache0));
    }
    case aos::ParamDataUINT8: {
        return static_cast<int>(aos::AosKernelCommon::to_valueu8(cache0));
    }
    case aos::ParamDataUINT16: {
        return static_cast<int>(aos::AosKernelCommon::to_valueu16(cache0));
    }
    case aos::ParamDataULONG32: {
        return static_cast<int>(aos::AosKernelCommon::to_valueu32(cache0));
    }
    case aos::ParamDataULONGLONG64: {
        return static_cast<int>(aos::AosKernelCommon::to_valueu64(cache0));
    }
    case aos::ParamDataFLOAT32: {
        return static_cast<double>(aos::AosKernelCommon::to_valuef(cache0));
    }
    case aos::ParamDataDOUBLE64: {
        return static_cast<double>(aos::AosKernelCommon::to_valued(cache0));
    }
    default: {
        if (sgrvaltype == aos::SugarValueString) {
            return QString(cache0);
        } else {
            return QString(cache0.toHex());
        }
    }
    }
}

QVector<QByteArray> aos::FrameEngineCore::reparse(const QByteArray &framehex)
{
    QByteArray msgkey = this->msgkey(framehex);

    Q_ASSERT((&(this->parcel(msgkey))) != nullptr);
    Q_ASSERT(!msgkey.isEmpty() && !msgkey.isNull());

#if 0
    this->_refresh_parcel(msgkey, framehex);
    return this->const_parcel(msgkey);
#else
    QVector<aos::ParameterDefEx*> pdefs = get_frame_template(msgkey);
    QVector<QByteArray> cache = this->parcel(msgkey);
    for (aos::ParameterDefEx* pdefx : pdefs) {
        Q_ASSERT(pdefx->byte_start_index() != aos::PARAMETER_DEFAULT_INDEX);
        int byte_start_index = pdefx->byte_start_index();
        int width = pdefx->width(framehex, this);
        int param_index = pdefx->param_index();

        QByteArray cache0 = framehex.mid(byte_start_index, width);
        if (cache0.size() != 1 && pdefx->pdef()->endianness() == aos::Endianness::BigEndian) {
            cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
        }
        if(param_index<cache.size())
        {
            cache[param_index] = cache0;
        }
    }
    return cache;
#endif
}

const QByteArray aos::FrameEngineCore::reparse(const QByteArray &framehex,
                                               const QByteArray &param,
                                               aos::ParamDataType& paramtype)
{
    QByteArray msgkey = this->msgkey(framehex);

    Q_ASSERT((&(this->parcel(msgkey))) != nullptr);
    Q_ASSERT(!msgkey.isEmpty() && !msgkey.isNull());


    QVector<aos::ParameterDefEx*> pdefxs = get_frame_template(msgkey);
    auto pdxiter = std::find_if(pdefxs.cbegin(),
                                pdefxs.cend(),
                                [param](aos::ParameterDefEx* pdefx){
                                    return pdefx->pdef()->name() == param;
                                }
                                );
    // find the parameter
    if (pdxiter != pdefxs.cend()) {
        auto pdefx = *pdxiter;
        paramtype = pdefx->pdef()->type();
        Q_ASSERT(pdefx->byte_start_index() != aos::PARAMETER_DEFAULT_INDEX);
        int byte_start_index = pdefx->byte_start_index();
        int width = pdefx->width(framehex, this);
        QByteArray cache0 = framehex.mid(byte_start_index, width);
        if (cache0.size() != 1 && pdefx->pdef()->endianness() == aos::Endianness::BigEndian) {
            cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
        }
        return cache0;
    } else {
        // parameter not found
        return QByteArray();
    }
}

const QByteArrayList aos::FrameEngineCore::reparse(const QByteArray &framehex,
                                                   const QByteArrayList &params,
                                                   QList<aos::ParamDataType> &paramtypes)
{
    QByteArrayList result;

    QByteArray msgkey = this->msgkey(framehex);

    Q_ASSERT((&(this->parcel(msgkey))) != nullptr);
    Q_ASSERT(!msgkey.isEmpty() && !msgkey.isNull());

    auto pdefxs = get_frame_template(msgkey);

    // keep the order to get the iterator list
    QList<aos::ParameterDefEx*> pdxparams;
    for (auto param : params) {
        auto pdxiter = std::find_if(pdefxs.cbegin(),
                                    pdefxs.cend(),
                                    [param](aos::ParameterDefEx* pdefx){
                                        return pdefx->pdef()->name() == param;
                                    }
                                    );

        // parameter not found
        if (pdxiter == pdefxs.cend()) {
            return result;
        }
        pdxparams.append(*pdxiter);
        paramtypes.append((*pdxiter)->pdef()->type());
    }

    // build result
    for (auto pdxparam : pdxparams) {
        Q_ASSERT(pdxparam->byte_start_index() != aos::PARAMETER_DEFAULT_INDEX);
        int byte_start_index = pdxparam->byte_start_index();
        int width = pdxparam->width(framehex, this);
        auto cache0 = framehex.mid(byte_start_index, width);
        if (cache0.size() != 1 && pdxparam->pdef()->endianness() == aos::Endianness::BigEndian) {
            cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
        }
        result.append(cache0);
    }

    return result;
}

const QList<QByteArrayList> aos::FrameEngineCore::reparse(const QByteArrayList &frameshex,
                                                          const QByteArrayList &params,
                                                          QList<aos::ParamDataType> &paramtypes)
{
    QList<QByteArrayList> result;
    if (frameshex.isEmpty()) {
        return result;
    }

    auto framehex0 = frameshex.at(0);
    QByteArray msgkey0 = this->msgkey(framehex0);

    Q_ASSERT((&(this->parcel(msgkey0))) != nullptr);
    Q_ASSERT(!msgkey0.isEmpty() && !msgkey0.isNull());

    for (auto framehex : frameshex) {
        auto msgkey = this->msgkey(framehex);

        // frames not consistent with msgkeys
        if (msgkey != msgkey0) {
            return result;
        }
    }

    auto pdefxs = get_frame_template(msgkey0);

    // keep the order to get the iterator list
    QList<aos::ParameterDefEx*> pdxparams;
    for (auto param : params) {
        auto pdxiter = std::find_if(pdefxs.cbegin(),
                                    pdefxs.cend(),
                                    [param](aos::ParameterDefEx* pdefx){
                                        return pdefx->pdef()->name() == param;
                                    }
                                    );

        // parameter not found
        if (pdxiter == pdefxs.cend()) {
            return result;
        }
        pdxparams.append(*pdxiter);
        paramtypes.append((*pdxiter)->pdef()->type());
    }

    // build result
    for (auto framehex : frameshex) {
        QByteArrayList rp;
        for (auto pdxparam : pdxparams) {
            Q_ASSERT(pdxparam->byte_start_index() != aos::PARAMETER_DEFAULT_INDEX);
            int byte_start_index = pdxparam->byte_start_index();
            int width = pdxparam->width(framehex, this);
            auto cache0 = framehex.mid(byte_start_index, width);
            if (cache0.size() != 1 && pdxparam->pdef()->endianness() == aos::Endianness::BigEndian) {
                cache0 = aos::AosKernelCommon::reverse_bytearray(cache0);
            }
            rp.append(cache0);
        }
        result.append(rp);
    }
    return result;
}

void aos::FrameEngineCore::_reparse_frame_to_json_array(const QByteArray &frame, QJsonArray &ja)
{
    //    aos::Profiler p;
    QByteArray msgkey = this->msgkey(frame);

    Q_ASSERT((&(this->parcel(msgkey))) != nullptr);
    Q_ASSERT(!msgkey.isEmpty() && !msgkey.isNull());

    _reparse_frame_to_json_array_core(msgkey, frame, ja, true);
}

aos::FrameEngineReturnType aos::FrameEngineCore::generate_user_output_by_frame(const QByteArray& framehex, QJsonObject& user_output)
{
    if (!possessing_msgkey(framehex)) {
        return aos::FrameEngineFrameIsTooShortToExtractMsgkey;
    }

    // 根据frame直接确定msgkey
    QByteArray mk = msgkey(framehex);
    // 获得msgkey的note
    QString note = msgkey_note(mk);
    user_output[aos::user_interface_msgkey] = QString(mk.toHex());
    user_output[aos::user_interface_note] = note;

    // 确认有mk相关的模板
    if (!has_frame_template(mk)) {
        return aos::FrameEngineUnknownMsgkey;
    }

    // 拿到模板
    QVector<aos::ParameterDefEx*> tmpl = frame_template(mk);

    // 拆解报文
    QVector<QByteArray> parsed_frm_segs = reparse(framehex);

    bool are_sgpls_empty = true;
//    // 确认有与mk一致的子模式
//    if (!this->submoded_user_sugar_cache_map_.contains(mk)) {
//        are_sgpls_empty = true;
//    } else {
//        // 拆解msgkey为msgkey_parts
//        QByteArrayList mkps = msgkey_parts(mk);
//        // 提取所有命中的子模式。注意：每一个msgkey的part都有可能命中一个子模式
//        QByteArrayList submodes;
//        for (QByteArray mkp : mkps) {
//            aos::MsgkeyPartDetails* mkpt_dtls = this->msgkey_parts_submodes_map_[mk][mkp];
//            // 提取一个msgkey part的细节，并检查是否有子模式
//            if (!mkpt_dtls->any_submodes()) {
//                are_sgpls_empty = true;
//                break;
//            }
//            // 提取获得热参数名
//            const QByteArray& hot_param_name = mkpt_dtls->hot_param_name();
//            if (hot_param_name.isEmpty()) {
//                // 如果没有热参数，则报文解析过程是普通的解析过程，不需要参数糖堆的参与
//                are_sgpls_empty = true;
//                break;
//            }

//            // 从报文中提取出热参数值
//            auto iter_hot = std::find_if(tmpl.begin(),
//                                         tmpl.end(),
//                                         [&hot_param_name](aos::ParameterDefEx* p){ return p->pdef()->name() == hot_param_name;});
//            int hot_param_index = std::distance(tmpl.begin(), iter_hot);
//            // 从热参数名称提取获得热参数值
//            QByteArray hot_param_value = parsed_frm_segs.at(hot_param_index);

//            // 热参数触发选出热参数对应的参数糖堆
//            aos::SugarPile* hot_sgpl = mkpt_dtls->sugarpile_triggered(hot_param_value);
//            if (hot_sgpl == nullptr) {
//                std::cout << "Empty sugarpile detected with hot param value (parsed from frame segment) : "
//                          << hot_param_value.toHex().toStdString()
//                          << std::endl;
//                break;
//            }
//            const QByteArray& submode = hot_sgpl->name();
//            submodes.append(submode);
//        }

//        // 子模式不为空（亦即糖堆不为空）
//        if (!are_sgpls_empty) {
//            // success get non empty sugar piles (submodes)
//            // extract the user sugars in submode, map and convert the data to user output
//            if (!this->submoded_full_sugar_cache_map_.contains(mk)
//                || !this->submoded_full_sugar_cache_map_[mk].contains(submodes)) {
//                return aos::FrameEngineMsgkeyOrSubmodesNotFound;
//            }
//            // full sugar has included all submoded usr sugars
//            QList<aos::ParamSugar*> full_sgrs = this->submoded_full_sugar_cache_map_[mk][submodes];
//            int size = tmpl.size();
//            if (full_sgrs.size() != size) {
//                return aos::FrameEngineSubModeFullSugarSizeMismacthTemplateSize;
//            }
//            QJsonArray output_ja;
//            for (int isgr = 0; isgr < size; isgr++) {
//                aos::ParamSugar* sgr = full_sgrs.at(isgr);
//                // 如果不是用户糖则不予解析
//                if (sgr->param_sugar_type() != aos::ParamSugarUser) continue;
//                aos::ParameterDef* pdef = tmpl.at(isgr)->pdef();
//                if (sgr->param_name() != pdef->name()) continue;
//                // get parsed value
//                QByteArray cache0 = parsed_frm_segs.at(isgr);
//                // convert the value
//                cache_append_to_json_array(output_ja, cache0, pdef->type(), sgr->sugar_value_type());
//            }
//            user_output[aos::user_interface_submodes] = aos::AosKernelCommon::bytearraysimplelist_to_json_array(submodes);

//            QJsonArray output_container_ja;
//            output_container_ja.append(output_ja);

//            user_output[aos::user_interface_parameters] = output_container_ja;
//            user_output[aos::user_interface_frame] = QString(framehex.toHex());
//            return aos::FrameEngineReturnType::FrameEngineOk;
//        }
//    }

    if (are_sgpls_empty) {
        // use default(empty) submodes
        user_output[aos::user_interface_submodes] = QJsonArray();
        QJsonArray output_frame_ja;
        _reparse_frame_to_json_array(framehex, output_frame_ja);

        QJsonArray output_container_ja;
        output_container_ja.append(output_frame_ja);

        user_output[aos::user_interface_parameters] = output_container_ja;
        user_output[aos::user_interface_frame] = QString(framehex.toHex());
        return aos::FrameEngineReturnType::FrameEngineOk;
    }
    return aos::FrameEngineReturnType::FrameEngineOk;
}

aos::FrameEngineReturnType aos::FrameEngineCore::generate_user_sugared_params_jsonarray_by_frame(QByteArray framehex,
                                                                                                 QJsonArray &one_params_ja)
{
    if (!possessing_msgkey(framehex)) {
        return aos::FrameEngineFrameIsTooShortToExtractMsgkey;
    }

    // 根据frame直接确定msgkey
    QByteArray mk = msgkey(framehex);
    // 获得msgkey的note
    QString note = msgkey_note(mk);

    // 确认有mk相关的模板
    if (!has_frame_template(mk)) {
        return aos::FrameEngineUnknownMsgkey;
    }

    // 拿到模板
    QVector<aos::ParameterDefEx*> tmpl = frame_template(mk);

    // 拆解报文
    QVector<QByteArray> parsed_frm_segs = reparse(framehex);

    bool are_sgpls_empty = true;
    // 确认有与mk一致的子模式
//    if (!this->submoded_user_sugar_cache_map_.contains(mk)) {
//        are_sgpls_empty = true;
//    } else {
//        // 拆解msgkey为msgkey_parts
//        QByteArrayList mkps = msgkey_parts(mk);
//        // 提取所有命中的子模式。注意：每一个msgkey的part都有可能命中一个子模式
//        QByteArrayList submodes;
//        for (QByteArray mkp : mkps) {
//            aos::MsgkeyPartDetails* mkpt_dtls = this->msgkey_parts_submodes_map_[mk][mkp];
//            // 提取一个msgkey part的细节，并检查是否有子模式
//            if (!mkpt_dtls->any_submodes()) {
//                are_sgpls_empty = true;
//                break;
//            }
//            // 提取获得热参数名
//            const QByteArray& hot_param_name = mkpt_dtls->hot_param_name();
//            if (hot_param_name.isEmpty()) {
//                // 如果没有热参数，则报文解析过程是普通的解析过程，不需要参数糖堆的参与
//                are_sgpls_empty = true;
//                break;
//            }

//            // 从报文中提取出热参数值
//            auto iter_hot = std::find_if(tmpl.begin(),
//                                         tmpl.end(),
//                                         [&hot_param_name](aos::ParameterDefEx* p){ return p->pdef()->name() == hot_param_name;});
//            int hot_param_index = std::distance(tmpl.begin(), iter_hot);
//            // 从热参数名称提取获得热参数值
//            QByteArray hot_param_value = parsed_frm_segs.at(hot_param_index);

//            // 热参数触发选出热参数对应的参数糖堆
//            aos::SugarPile* hot_sgpl = mkpt_dtls->sugarpile_triggered(hot_param_value);
//            if (hot_sgpl == nullptr) {
//                std::cout << "Empty sugarpile detected with hot param value (parsed from frame segment) : "
//                          << hot_param_value.toHex().toStdString()
//                          << std::endl;
//                break;
//            }
//            const QByteArray& submode = hot_sgpl->name();
//            submodes.append(submode);
//        }

//        // 子模式不为空（亦即糖堆不为空）
//        if (!are_sgpls_empty) {
//            // success get non empty sugar piles (submodes)
//            // extract the user sugars in submode, map and convert the data to user output
//            if (!this->submoded_full_sugar_cache_map_.contains(mk)
//                || !this->submoded_full_sugar_cache_map_[mk].contains(submodes)) {
//                return aos::FrameEngineMsgkeyOrSubmodesNotFound;
//            }
//            // full sugar has included all submoded usr sugars
//            QList<aos::ParamSugar*> full_sgrs = this->submoded_full_sugar_cache_map_[mk][submodes];
//            int size = tmpl.size();
//            if (full_sgrs.size() != size) {
//                return aos::FrameEngineSubModeFullSugarSizeMismacthTemplateSize;
//            }
//            for (int isgr = 0; isgr < size; isgr++) {
//                aos::ParamSugar* sgr = full_sgrs.at(isgr);
//                // 如果不是用户糖则不予解析
//                if (sgr->param_sugar_type() != aos::ParamSugarUser) continue;
//                aos::ParameterDef* pdef = tmpl.at(isgr)->pdef();
//                if (sgr->param_name() != pdef->name()) continue;
//                // get parsed value
//                QByteArray cache0 = parsed_frm_segs.at(isgr);
//                // convert the value
//                cache_append_to_json_array(one_params_ja, cache0, pdef->type(), sgr->sugar_value_type());
//            }

//            return aos::FrameEngineReturnType::FrameEngineOk;
//        }
//    }

    if (are_sgpls_empty) {
        // use default(empty) submodes
        _reparse_frame_to_json_array(framehex, one_params_ja);
        return aos::FrameEngineReturnType::FrameEngineOk;
    }
    return aos::FrameEngineReturnType::FrameEngineOk;

}

aos::FrameEngineReturnType aos::FrameEngineCore::generate_one_user_input_jo_by_frames(QByteArray msgkeyhexref,
                                                                                      int mk_state_index,
                                                                                      QByteArrayList frameshex,
                                                                                      QJsonObject &inputjo)
{
    QJsonArray paramsja;
    aos::FrameEngineReturnType rettype = aos::FrameEngineReturnType::FrameEngineOk;
    auto good_input = true;
    for (auto framehex : frameshex) {
        QJsonArray paramsja1;
        rettype = generate_user_sugared_params_jsonarray_by_frame(framehex, paramsja1);
        paramsja.append(paramsja1);
        auto msgkeyhex0 = this->msgkey(framehex);
        if (msgkeyhexref != msgkeyhex0) {
            good_input = false;
            continue;
        }
    }
    if (good_input) {
        inputjo[aos::user_interface_msgkey] = QString(msgkeyhexref.toHex());
    } else {
        inputjo[aos::user_interface_msgkey] = QString();
    }
    inputjo[aos::user_interface_msgkey_state_index] = mk_state_index;
    inputjo[aos::user_interface_parameters] = paramsja;
    inputjo[aos::user_interface_submodes] = QJsonArray();
    return rettype;
}

QVector<aos::ParameterDefEx*> aos::FrameEngineCore::get_frame_template(const QByteArray &msgkey) const
{
    if (this->frame_templates_.contains(msgkey)) {
        return this->frame_templates_.value(msgkey);
    } else {
//        THROW_EXCEPTION_INFO(tr("Frame template by msgkey not found. ") + QString(msgkey.toHex(aos::HEX_SEPARATOR)))
        //20240605 lj 存在解码错误的情况，不报异常
        return QVector<aos::ParameterDefEx*>();
    }
}


//QMap<QByteArray, aos::SugarPile *> aos::MsgkeyPartDetails::sugarpiles() const
//{
//    return sugarpiles_;
//}

//void aos::MsgkeyPartDetails::set_sugarpiles(const QMap<QByteArray, aos::SugarPile *> &sugarpiles)
//{
//    sugarpiles_ = sugarpiles;
//}

//QByteArrayList aos::MsgkeyPartDetails::submodes()
//{
//    return this->sugarpiles_.keys();
//}

//aos::SugarPile *aos::MsgkeyPartDetails::submode_or_null(QByteArray submode)
//{
//    if (this->sugarpiles_.contains(submode)) {
//        return this->sugarpiles_.value(submode);
//    } else {
//        return nullptr;
//    }
//}

//bool aos::MsgkeyPartDetails::has_submode(QByteArray submode)
//{
//    return this->sugarpiles_.contains(submode);
//}

//bool aos::MsgkeyPartDetails::any_submodes() const
//{
//    return !this->sugarpiles().isEmpty();
//}

//QByteArray aos::MsgkeyPartDetails::mk_part() const
//{
//    return mk_part_;
//}

//void aos::MsgkeyPartDetails::set_mk_part(const QByteArray &mk_part)
//{
//    mk_part_ = mk_part;
//}

//QByteArray aos::MsgkeyPartDetails::hot_param_name() const
//{
//    return hot_param_name_;
//}

//void aos::MsgkeyPartDetails::set_hot_param_name(const QByteArray &hot_param_name)
//{
//    hot_param_name_ = hot_param_name;
//}

//aos::SugarPile *aos::MsgkeyPartDetails::sugarpile_triggered(const QByteArray &hot_param_value_extra)
//{
//    QMapIterator<QByteArray, aos::SugarPile*> iter(this->sugarpiles_);
//    while (iter.hasNext()) {
//        iter.next();
//        aos::SugarPile* sgpl = iter.value();
//        const aos::ParamSugar* sgr = sgpl->sugar_or_null(hot_param_name());
//        if (sgr == nullptr) continue;
//        /**
//         *
//         * parsed hot param value (frame segment) is in hex, it should be converted to comparable value
//         *
//         */
//        switch (sgr->sugar_value_type()) {
//        default:
//        case aos::SugarValueHexVar:
//        case aos::SugarValueString: {
//            if (QByteArray::fromHex(sgr->value_extra().toUtf8()) == hot_param_value_extra) {
//                return sgpl;
//            } else {
//                return nullptr;
//            }
//        }
//        case aos::SugarValueNumber: {
//            if (aos::AosKernelCommon::hex_equal_number_str(hot_param_value_extra, sgr->value_extra())) {
//                return sgpl;
//            } else {
//                return nullptr;
//            }
//        }
//        case aos::SugarValueInteger: {
//            if (aos::AosKernelCommon::hex_equal_integer_str(hot_param_value_extra, sgr->value_extra())) {
//                return sgpl;
//            } else {
//                return nullptr;
//            }
//        }
//        }
//    }
//    return nullptr;
//}

//aos::MsgkeyPartDetails::MsgkeyPartDetails(QObject *parent)
//    : QObject (parent)
//{

//}

//void aos::MsgkeyPartDetails::from_json(QJsonObject jo)
//{
//    this->hot_param_name_ = jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_HOT_PARAM].toString().toUtf8();
//    this->mk_part_ = QByteArray::fromHex(jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_PART].toString().toUtf8());
//    QJsonArray sgrpls_ja = jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_SGRPLS].toArray();

//    for (int isj = 0, nsj = sgrpls_ja.size(); isj < nsj; ++isj) {
//        QJsonObject mkprt_sgrpl_jo = sgrpls_ja[isj].toObject();
//        aos::SugarPile* sgpl = new aos::SugarPile(this);
//        sgpl->from_json(mkprt_sgrpl_jo);
//        this->sugarpiles_.insert(sgpl->name(), sgpl);
//    }
//}

//void aos::MsgkeyPartDetails::to_json(QJsonObject &jo)
//{
//    jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_HOT_PARAM] = QString(hot_param_name());
//    jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_PART] = QString(mk_part().toHex());
//    QJsonArray sgrpls_ja;
//    QMapIterator<QByteArray, aos::SugarPile *> sgiter(sugarpiles());
//    while(sgiter.hasNext()) {
//        sgiter.next();
//        QJsonObject sgrpl_jo;
//        sgiter.value()->to_json(sgrpl_jo);
//        sgrpls_ja.append(sgrpl_jo);
//    }
//    jo[aos::FRAMA_ENGINE_TMPL_MSGKEY_SGRPLS] = sgrpls_ja;
//}

