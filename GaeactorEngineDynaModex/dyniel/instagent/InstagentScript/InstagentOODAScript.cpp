#include "InstagentOODAScript.h"
#include "InstagentCommon.h"
#include "../InstagentOodaChainLog.h"
#include "script/AgentHandle.h"

namespace {
QString describe_json_value_type(const QJsonValue& value)
{
    if(value.isUndefined()) return QStringLiteral("undefined");
    if(value.isNull()) return QStringLiteral("null");
    if(value.isBool()) return QStringLiteral("bool");
    if(value.isDouble()) return QStringLiteral("number");
    if(value.isString()) return QStringLiteral("string");
    if(value.isArray()) return QStringLiteral("array");
    if(value.isObject()) return QStringLiteral("object");
    return QStringLiteral("unknown");
}

QString describe_json_value(const QJsonValue& value)
{
    if(value.isUndefined()) return QStringLiteral("undefined");
    if(value.isNull()) return QStringLiteral("null");
    if(value.isBool()) return value.toBool() ? QStringLiteral("true") : QStringLiteral("false");
    if(value.isDouble()) return QString::number(value.toDouble());
    if(value.isString()) return value.toString();
    if(value.isArray()) return QStringLiteral("array");
    if(value.isObject()) return QStringLiteral("object");
    return QStringLiteral("unknown");
}
}

namespace iagnt {
InstagentOODAScript::InstagentOODAScript(QObject *parent)
    : InstagentScriptBase{parent}
{

}

InstagentOODAScript::~InstagentOODAScript()
{

}


void InstagentOODAScript::from_json(const QJsonObject &jo)
{
    InstagentScriptBase::from_json(jo);
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    this->script()->set_script_id(this->script_id());
    this->script()->set_script_keyword(QString("oodaindex_%1").arg(jo.value("oodaindex").toInt()));
#endif
    InstagentOODAKeys c;
    this->oodaVersion_ = jo[c.key_oodaVersion].toInt(1);
    const QJsonValue activated_value = jo[c.key_oodaActivated];
    this->oodaActivated_ = activated_value.toBool();
    this->oodaUsageFilter_ = static_cast<ifldmd::WAVE_PTY_USAGE_TYPE>(jo[c.key_oodaUsageFilter].toInt(0));
    auto scrptja = jo[c.key_oodaScript].toArray();
    this->oodaScript_ = iagnt::InstagentCommon::json_array_to_stringlist(scrptja);
    auto scrpttlkja = jo[c.key_scriptTalk].toArray();
    this->scriptTalk_ = iagnt::InstagentCommon::json_array_to_stringlist(scrpttlkja);
    if(!this->oodaScript_.empty())
    {
        validexpression.clear();
//        qDebug()<<oodaScript_;
        for(auto item:this->oodaScript_)
        {
            validexpression += item;
            validexpression += "\n";
        }
    }
    iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("ooda_script_load"),
                                              QStringLiteral("script=%1 active_key=%2 active_type=%3 active_raw=%4 parsed_active=%5 filter=%6 script_lines=%7 expr_chars=%8")
                                                  .arg(this->script_id())
                                                  .arg(jo.contains(c.key_oodaActivated) ? 1 : 0)
                                                  .arg(describe_json_value_type(activated_value))
                                                  .arg(describe_json_value(activated_value))
                                                  .arg(this->oodaActivated_ ? 1 : 0)
                                                  .arg(static_cast<int>(this->oodaUsageFilter_))
                                                  .arg(this->oodaScript_.size())
                                                  .arg(validexpression.size()));
}

void InstagentOODAScript::to_json(QJsonObject &tjo)
{
    QJsonObject jo;
    InstagentScriptBase::to_json(jo);
    InstagentOODAKeys c;
    jo[c.key_oodaVersion] = this->oodaVersion_;
    jo[c.key_oodaUsageFilter] = this->oodaUsageFilter_;
    jo[c.key_oodaActivated] = this->oodaActivated_;
    jo[c.key_oodaScript] = iagnt::InstagentCommon::stringlist_to_json_array(this->oodaScript_);
    jo[c.key_scriptTalk] = iagnt::InstagentCommon::stringlist_to_json_array(this->scriptTalk_);
    tjo = jo;
}

void InstagentOODAScript::init(const QString &expression)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

        this->script()->reset();

#if 0
        this->script()->set_expression(expression.trimmed().isEmpty()
            ? this->oodaScript_.join("\n")
            : expression);
#else
        if (expression.trimmed().isEmpty())
        {
            this->script()->set_expression(validexpression);
        }
        else
        {
            this->script()->set_expression(expression);
        }
#endif
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
}

bool InstagentOODAScript::engage(iagnt::Instagent* agent, QStringList &error)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        const auto good = this->script()->engage(error);
        set_well_engaged(good);
        iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("ooda_script_engage"),
                                                  QStringLiteral("script=%1 activated=%2 filter=%3 good=%4 expr_chars=%5 errors=%6")
                                                      .arg(this->script_id())
                                                      .arg(this->oodaActivated_ ? 1 : 0)
                                                      .arg(static_cast<int>(this->oodaUsageFilter_))
                                                      .arg(good ? 1 : 0)
                                                      .arg(validexpression.size())
                                                      .arg(error.join(QStringLiteral("|"))));
        return good;
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        return true;
    }
    break;
    default:
        break;
    }
    return true;
}

void InstagentOODAScript::reevaluate()
{
    if (well_engaged()) {

        switch (InstagentScriptBase::get_script_version())
        {
        case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
            this->script()->evaluate();
#endif
        }
        break;
        case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
        {
            if (m_AgentScript)
            {
                auto pscript = m_AgentScript->getChaiScript(VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_OODA, script_id());
                if (pscript.has_value() && pscript.value() && pscript.value()->script_activated())
                {
                    pscript.value()->Evaluate();
                }
            }
            //if (m_reevaluate_callback)
            //{
            //    m_reevaluate_callback(script_id(), this);
            //}
        }
        break;
        default:
            break;
        }
    }
    else
    {
        std::cout<<"engaged have some error"<<std::endl;
    }
}

ifldmd::WAVE_PTY_USAGE_TYPE InstagentOODAScript::getOodaUsageFilter() const
{
    return oodaUsageFilter_;
}

bool InstagentOODAScript::oodaActivated() const
{
    return oodaActivated_;
}

QStringList InstagentOODAScript::scriptTalk() const
{
    return scriptTalk_;
}

void InstagentOODAScript::setScriptTalk(const QStringList &newScriptTalk)
{
    scriptTalk_ = newScriptTalk;
}

QString InstagentOODAScript::expression()
{
    return validexpression;
}

}
