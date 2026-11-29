#include "DynielConfigs.h"

dyncfgs::DynielConfigs::DynielConfigs()
    : DynielConfigsBasic() {}

void dyncfgs::DynielConfigs::from_json(const QJsonObject &j) {
    DynielConfigsBasic::from_json(j);
    KeysBaics c;
    auto mssnjo = j[c.cnst_missions].toObject();
    this->missions_.from_json(mssnjo);
    auto fja = j[c.cnst_functions].toArray();
    for (auto i = 0, n = fja.size(); i < n; ++i) {
        auto fjo = fja.at(i).toObject();
        DynCfgFunction f;
        f.from_json(fjo);
        this->functions_.insert(f.keyedname_, f);
    }
    auto mdja = j[c.cnst_modes].toArray();
    for (auto j = 0, n = mdja.size(); j < n; ++j) {
        auto mdjo = mdja.at(j).toObject();
        DynCfgMode m;
        m.from_json(mdjo);
        this->modes_.insert(m.mode_name_, m);
    }
}

void dyncfgs::DynielConfigs::to_json(QJsonObject &j) {
    DynielConfigsBasic::to_json(j);
    KeysBaics c;
    QJsonObject mssnjo;
    this->missions_.to_json(mssnjo);
    j[c.cnst_missions] = mssnjo;
    QJsonArray fja;
    for (auto key : this->functions_.keys_ordered()) {
        auto ok = false;
        auto& f = this->functions_.value(key, ok);
        if (ok) {
            QJsonObject fjo;
            f.to_json(fjo);
            fja.append(fjo);
        }
    }
    j[c.cnst_functions] = fja;
    QJsonArray mdja;
    for (auto key : this->modes_.keys_ordered()) {
        auto ok = false;
        auto& md = this->modes_.value(key, ok);
        if (ok) {
            QJsonObject mdjo;
            md.to_json(mdjo);
            mdja.append(mdjo);
        }
    }
    j[c.cnst_modes] = mdja;
}

dyncfgs::DynielConfigsBasic::DynielConfigsBasic()
     {}

void dyncfgs::DynielConfigsBasic::from_json(const QJsonObject &j) {
    KeysBaics c;
    auto      gjo = j[c.cnst_general_settings].toObject();
    this->general_settings.from_json(gjo);
    auto sjo = j[c.cnst_server_settings].toObject();
    this->server_settings.from_json(sjo);
    auto staja = j[c.cnst_states].toArray();
    for (auto is = 0, ns = staja.size(); is < ns; ++is) {
        auto        stajo = staja[is].toObject();
        DynCfgState s;
        s.from_json(stajo);
        this->states.insert(s.name_, s);
    }
    auto cja = j[c.cnst_connectors].toArray();
    for (auto ic = 0, nc = cja.size(); ic < nc; ++ic) {
        auto            cnnjo = cja[ic].toObject();
        DynCfgConnector c;
        c.from_json(cnnjo);
        this->connectors.insert(c.keyedname_, c);
    }
}

void dyncfgs::DynielConfigsBasic::to_json(QJsonObject &j) {
    KeysBaics   c;
    QJsonObject gjo;
    this->general_settings.to_json(gjo);
    j[c.cnst_general_settings] = gjo;
    QJsonObject sjo;
    this->server_settings.to_json(sjo);
    j[c.cnst_server_settings] = sjo;
    QJsonArray staja;
    for (auto key : this->states.keys_ordered()) {
        auto  ok = false;
        auto &sta = this->states.value(key, ok);
        if (ok) {
            QJsonObject stajo;
            sta.to_json(stajo);
            staja.append(stajo);
        }
    }
    j[c.cnst_states] = staja;

    QJsonArray cnnja;
    for (auto key : this->connectors.keys_ordered()) {
        auto  ok = false;
        auto &cnn = this->connectors.value(key, ok);
        if (ok) {
            QJsonObject cnnjo;
            cnn.to_json(cnnjo);
            cnnja.append(cnnjo);
        }
    }
    j[c.cnst_connectors] = cnnja;
}

dyncfgs::DynCfgMissionAction::DynCfgMissionAction()
{

}

void dyncfgs::DynCfgMissionAction::from_json(const QJsonObject &j) {
    KeysMissions c;
    this->actions_ = dynmssn::CommonHelpers::jsonarray2stringlist(
        j.value(c.cnst_actions).toArray());
    this->wptype_ = j.value(c.cnst_type).toString();
}

void dyncfgs::DynCfgMissionAction::to_json(QJsonObject &j) {
    KeysMissions c;
    j[c.cnst_type] = this->wptype_;
    j[c.cnst_actions] =
        dynmssn::CommonHelpers::stringlist2jsonarray(this->actions_);
}

dyncfgs::DynCfgMissions::DynCfgMissions()
{

}

void dyncfgs::DynCfgMissions::from_json(const QJsonObject &j) {
    KeysMissions c;
    this->mpxdef_ = j.value(c.cnst_mpxdef).toString();
    this->mode_id_0_ = j.value(c.cnst_mode_id0).toInt();
    this->max_courses_ = j.value(c.cnst_max_courses).toInt();
    this->major_course_index_ = j.value(c.cnst_major_course_index).toInt();
    auto maja = j.value(c.cnst_mpxaxns).toArray();
    for (auto i = 0, nja = maja.size(); i < nja; ++i) {
        auto                majo = maja.at(i).toObject();
        DynCfgMissionAction a;
        a.from_json(majo);
        mpxaxns.insert(a.wptype_, a);
    }
}

void dyncfgs::DynCfgMissions::to_json(QJsonObject &j) {
    KeysMissions c;
    j[c.cnst_mpxdef] = this->mpxdef_;
    j[c.cnst_mode_id0] = this->mode_id_0_;
    j[c.cnst_max_courses] = this->max_courses_;
    j[c.cnst_major_course_index] = this->major_course_index_;
    QJsonArray maja;
    for (auto key : this->mpxaxns.keys_ordered()) {
        auto  ok = false;
        auto &v = this->mpxaxns.value(key, ok);
        if (ok) {
            QJsonObject majo;
            v.to_json(majo);
            maja.append(majo);
        }
    }
    j[c.cnst_mpxaxns] = maja;
}

dyncfgs::DynCfgGeneralSettings::DynCfgGeneralSettings()
     {}

void dyncfgs::DynCfgGeneralSettings::from_json(const QJsonObject &j) {
    KeysGeneralSettings c;
    this->engine_ = j.value(c.cnst_engine).toString();
    this->name_ = j.value(c.cnst_name).toString();
    this->signature_ = j.value(c.cnst_signature).toString();
}

void dyncfgs::DynCfgGeneralSettings::to_json(QJsonObject &j) {
    KeysGeneralSettings c;
    j[c.cnst_engine] = this->engine_;
    j[c.cnst_name] = this->name_;
    j[c.cnst_signature] = this->signature_;
}

dyncfgs::DynCfgFunctionFrameProc::DynCfgFunctionFrameProc()
{

}

void dyncfgs::DynCfgFunctionFrameProc::from_json(const QJsonObject &j) {
    KeysFunctions c;
    this->state_ = j[c.cnst_frameprox_state].toString();
    this->msgkey_ = j[c.cnst_frameprox_msgkey].toString();
    this->ping_ = dynmssn::CommonHelpers::jsonarray2stringlist(
        j[c.cnst_frameprox_ping].toArray());
    this->pong_ = dynmssn::CommonHelpers::jsonarray2stringlist(
        j[c.cnst_frameprox_pong].toArray());
}

void dyncfgs::DynCfgFunctionFrameProc::to_json(QJsonObject &j) {
    KeysFunctions c;
    j[c.cnst_frameprox_state] = this->state_;
    j[c.cnst_frameprox_msgkey] = this->msgkey_;
    j[c.cnst_frameprox_ping] =
        dynmssn::CommonHelpers::stringlist2jsonarray(this->ping_);
    j[c.cnst_frameprox_pong] =
        dynmssn::CommonHelpers::stringlist2jsonarray(this->pong_);
}

dyncfgs::DynCfgFunction::DynCfgFunction()
{

}

void dyncfgs::DynCfgFunction::from_json(const QJsonObject &j) {
    KeysFunctions c;
    this->keyedname_ = j[c.cnst_keyedname].toString();
    this->type_ = j[c.cnst_type].toString();
    this->msgkeys_ = dynmssn::CommonHelpers::jsonarray2stringlist(
        j[c.cnst_msgkeys].toArray());
    this->caches_ = dynmssn::CommonHelpers::jsonarray2stringlist(
        j[c.cnst_caches].toArray());
    auto tvja = j[c.cnst_tempvars].toArray();
    for (auto i = 0, n = tvja.size(); i < n; ++i) {
        auto        tvjo = tvja[i].toObject();
        DynCfgState s;
        s.from_json(tvjo);
        this->tmpvars_.insert(s.name_, s);
    }
    auto fpxja = j[c.cnst_frameprox].toArray();
    for (auto j = 0, n = fpxja.size(); j < n; ++j) {
        auto                    fpxjo = fpxja[j].toObject();
        DynCfgFunctionFrameProc fpx;
        fpx.from_json(fpxjo);
        this->frameprox_.insert(fpx.state_, fpx);
    }
}

void dyncfgs::DynCfgFunction::to_json(QJsonObject &j) {
    KeysFunctions c;
    j[c.cnst_keyedname] = this->keyedname_;
    j[c.cnst_type] = this->type_;
    j[c.cnst_msgkeys] =
        dynmssn::CommonHelpers::stringlist2jsonarray(this->msgkeys_);
    j[c.cnst_caches] =
        dynmssn::CommonHelpers::stringlist2jsonarray(this->caches_);

    QJsonArray tvja;
    for (auto key : this->tmpvars_.keys_ordered()) {
        auto  ok = false;
        auto &tv = this->tmpvars_.value(key, ok);
        if (ok) {
            QJsonObject tvjo;
            tv.to_json(tvjo);
            tvja.append(tvjo);
        }
    }
    j[c.cnst_tempvars] = tvja;

    QJsonArray fpxja;
    for (auto key : this->frameprox_.keys_ordered()) {
        auto  ok = false;
        auto &fpx = this->frameprox_.value(key, ok);
        if (ok) {
            QJsonObject fpxjo;
            fpx.to_json(fpxjo);
            fpxja.append(fpxjo);
        }
    }
    j[c.cnst_frameprox] = fpxja;
}

dyncfgs::DynCfgMode::DynCfgMode()
{

}

dyncfgs::DynCfgMode::DynCfgMode(const dyncfgs::DynCfgMode &c)
    : mode_name_(c.mode_name_)
    , mode_id_(c.mode_id_)
    , bind_functions_(c.bind_functions_)
{

}

dyncfgs::DynCfgMode &dyncfgs::DynCfgMode::operator=(const dyncfgs::DynCfgMode &c)
{
    this->mode_name_ = c.mode_name_;
    this->mode_id_ = c.mode_id_;
    this->bind_functions_ = c.bind_functions_;
    return *this;
}

void dyncfgs::DynCfgMode::from_json(const QJsonObject &j) {
    KeysModes c;
    this->mode_name_ = j[c.cnst_modename].toString();
    this->mode_id_ = j[c.cnst_modeid].toInt();
    this->bind_functions_ = dynmssn::CommonHelpers::jsonarray2stringlist(
        j[c.cnst_bind_functions].toArray());
}

void dyncfgs::DynCfgMode::to_json(QJsonObject &j) {
    KeysModes c;
    j[c.cnst_modename] = this->mode_name_;
    j[c.cnst_modeid] = this->mode_id_;
    j[c.cnst_bind_functions] =
        dynmssn::CommonHelpers::stringlist2jsonarray(this->bind_functions_);
}

dyncfgs::DynCfgServerSettings::DynCfgServerSettings()
{

}

dyncfgs::DynCfgState::DynCfgState()
{

}

void dyncfgs::DynCfgState::from_json(const QJsonObject &j)
{
    KeysStates c;
    this->name_ = j[c.cnst_name].toString();
    this->type_ = j[c.cnst_type].toString();
    this->etype_ = c.name2type[this->type_];
}

void dyncfgs::DynCfgState::to_json(QJsonObject &j)
{
    KeysStates c;
    j[c.cnst_name] = this->name_;
    j[c.cnst_type] = this->type_;
}

dyncfgs::DynCfgConnector::DynCfgConnector()
{

}

void dyncfgs::DynCfgConnector::from_json(const QJsonObject &j)
{
    KeysConnectors c;
    this->keyedname_ = j[c.cnst_keyedname].toString();
    this->slx_index_type_ = j[c.cnst_slx_index_type].toInt();
    this->slx_index_ = j[c.cnst_slx_index].toInt();
    this->slx_alias_ = j[c.cnst_slx_alias].toString();
}

void dyncfgs::DynCfgConnector::to_json(QJsonObject &j)
{
    KeysConnectors c;
    j[c.cnst_keyedname] = this->keyedname_;
    j[c.cnst_slx_index_type] = this->slx_index_type_;
    j[c.cnst_slx_index] = this->slx_index_;
    j[c.cnst_slx_alias] = this->slx_alias_;
}

void dyncfgs::DynCfgServerSettings::from_json(const QJsonObject &j)
{
    KeysServerSettings c;
    this->server_port_ = j[c.cnst_server_port].toInt();
    this->tick_min_interval_ = j[c.cnst_tick_min_interval].toInt();
    this->dynamic_model_path_ = j[c.cnst_dynamic_model_path].toString();
}

void dyncfgs::DynCfgServerSettings::to_json(QJsonObject &j)
{
    KeysServerSettings c;
    j[c.cnst_server_port] = this->server_port_;
    j[c.cnst_tick_min_interval] = this->tick_min_interval_;
    j[c.cnst_dynamic_model_path] = this->dynamic_model_path_;
}
