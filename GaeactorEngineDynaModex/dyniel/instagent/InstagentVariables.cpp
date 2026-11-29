#include "InstagentVariables.h"
#include "I18nLabel.h"
#include "InstagentGlobals.h"
#include "InstagentCommon.h"

namespace iagnt {

InstagentOneVariableDef::InstagentOneVariableDef(QObject *parent)
    : QObject(nullptr)
    , i18Label_(new iagnt::I18nLabel(nullptr))
{

}

InstagentOneVariableDef::~InstagentOneVariableDef()
{
    if(i18Label_)
    {
        i18Label_->deleteLater();
    }
}

void InstagentOneVariableDef::from_json(const QJsonObject &jo)
{
    iagnt::InstagentVarsKeys c;
    this->varSig_     =     jo[c.key_varSig]    .toString();
    this->varKeyword_ =     jo[c.key_varKeyword]    .toString();
    this->varName_ =        jo[c.key_varName]       .toString();
    this->varNameI18n_ =    jo[c.key_varNameI18n]   .toString();
    this->varType_ =        vardefname2type[jo[c.key_varType]       .toString()];
    this->stdCode_ =        jo[c.key_stdCode]       .toString();
    this->varSchema_ =      jo[c.key_varSchema]     .toString();
    this->i18Label_->from_json(jo[c.key_i18nLabels] .toObject());
    this->m_access = jo[c.key_access].toInt();
    this->decorator_ =      jo[c.key_varDecorator].toString();
    this->decoratorSettings_ = iagnt::InstagentCommon::string_to_json_object(jo[c.key_varDecoratorSettings].toString());

    _load_variant(jo);
}

void InstagentOneVariableDef::to_json(QJsonObject &jo)
{
    iagnt::InstagentVarsKeys c;
    jo[c.key_varSig]        = this->varSig_;
    jo[c.key_varKeyword]    = this->varKeyword_;
    jo[c.key_varName]       = this->varName_;
    jo[c.key_varNameI18n]   = this->varNameI18n_;
    jo[c.key_varType]       = vardeftype2name[this->varType_];
    jo[c.key_stdCode]       = this->stdCode_;
    jo[c.key_varDefault]    = this->varDefault_;
    jo[c.key_varSchema]     = this->varSchema_;
    jo[c.key_access] = this->m_access;
    jo[c.key_varDecorator]  = this->decorator_;
    jo[c.key_varDecoratorSettings] = iagnt::InstagentCommon::json_object_to_string(this->decoratorSettings_);
    this->i18Label_->to_json(jo);

    _save_variant(jo);
}

QString InstagentOneVariableDef::varSig() const
{
    return varSig_;
}

QString InstagentOneVariableDef::varKeyword() const
{
    return varKeyword_;
}

void InstagentOneVariableDef::setVarKeyword(const QString &newVarKeyword)
{
    varKeyword_ = newVarKeyword;
}

QString InstagentOneVariableDef::varName() const
{
    return varName_;
}

void InstagentOneVariableDef::setVarName(const QString &newVarName)
{
    varName_ = newVarName;
}

QString InstagentOneVariableDef::varNameI18n() const
{
    return varNameI18n_;
}

void InstagentOneVariableDef::setVarNameI18n(const QString &newVarNameI18n)
{
    varNameI18n_ = newVarNameI18n;
}

AgentVardefType InstagentOneVariableDef::varType() const
{
    return varType_;
}

void InstagentOneVariableDef::setVarType(const AgentVardefType &newVarType)
{
    varType_ = newVarType;
}

QString InstagentOneVariableDef::stdCode() const
{
    return stdCode_;
}

void InstagentOneVariableDef::setStdCode(const QString &newStdCode)
{
    stdCode_ = newStdCode;
}

QString InstagentOneVariableDef::varDefault() const
{
    return iagnt::InstagentCommon::json_array_to_string(this->varDefault_);
}

void InstagentOneVariableDef::setVarDefault(const QString &newVarDefault)
{
    varDefault_ = iagnt::InstagentCommon::string_to_json_array(newVarDefault);
}

QJsonArray& InstagentOneVariableDef::varDefaultRawRef()
{
    return this->varDefault_;
}

QString InstagentOneVariableDef::varSchema() const
{
    return varSchema_;
}

void InstagentOneVariableDef::setVarSchema(const QString &newVarSchema)
{
    varSchema_ = newVarSchema;
}

int32_t InstagentOneVariableDef::access() const
{
    return m_access;
}

void InstagentOneVariableDef::setAccess(const int32_t& newAccess)
{
    m_access = newAccess;
}

void InstagentOneVariableDef::_load_variant(const QJsonObject &jo)
{
    iagnt::InstagentVarsKeys c;
    this->varDefault_ =  jo[c.key_varDefault].toArray();
}

void InstagentOneVariableDef::_save_variant(QJsonObject &jo)
{
    iagnt::InstagentVarsKeys c;
    jo[c.key_varDefault] = this->varDefault_;
}

QJsonObject InstagentOneVariableDef::decoratorSettings() const
{
    return decoratorSettings_;
}

void InstagentOneVariableDef::setDecoratorSettings(const QJsonObject &newDecoratorSettings)
{
    decoratorSettings_ = newDecoratorSettings;
}

QString InstagentOneVariableDef::decorator() const
{
    return decorator_;
}

void InstagentOneVariableDef::setDecorator(const QString &newDecorator)
{
    decorator_ = newDecorator;
}


InstagentVariableDefs::InstagentVariableDefs(QObject *parent)
    : QObject(nullptr)
{

}

InstagentVariableDefs::~InstagentVariableDefs()
{
    clear_resource();
}

QStringList InstagentVariableDefs::varkeywords() const
{
    return varkeywords_;
}

InstagentOneVariableDef *InstagentVariableDefs::vardef_or_null(const QString& varkeyword)
{
    if (this->vardefs_.contains(varkeyword)) {
        return this->vardefs_.value(varkeyword);
    } else {
        return nullptr;
    }
}

QJsonObject InstagentVariableDefs::examplify()
{
    return QJsonObject();
}

bool InstagentVariableDefs::has_vardef(const QString &varkeyword)
{
    return this->vardefs_.contains(varkeyword);
}

bool InstagentVariableDefs::insert_vardef(InstagentOneVariableDef *vardef)
{
    if (vardef == nullptr) return false;
    if (this->varkeywords_.contains(vardef->varKeyword())) return false;
    if (!this->vardefs_.contains(vardef->varKeyword())) {
        this->vardefs_.insert(vardef->varKeyword(), vardef);
        this->varkeywords_.append(vardef->varKeyword());
        return true;
    } else {
        return false;
    }
}

bool InstagentVariableDefs::remove_vardef(const QString &varkeyword)
{
    if (this->varkeywords_.contains(varkeyword)) {
        this->varkeywords_.removeAll(varkeyword);
        this->vardefs_[varkeyword]->deleteLater();
        this->vardefs_.remove(varkeyword);
        return true;
    } else {
        return false;
    }
}

void InstagentVariableDefs::from_json(const QJsonObject &jo)
{
    this->varkeywords_.clear();
    DELETELATER_CONTAINER_MAP(this->vardefs_);
    this->vardefs_.clear();
    iagnt::InstagentKeys c;
    auto varsja = jo[c.key_vardefs].toArray();
    for (auto iv = 0, nv = varsja.size(); iv < nv; ++iv) {
        auto varjo = varsja.at(iv).toObject();
        auto vardef = new iagnt::InstagentOneVariableDef(nullptr);
        vardef->from_json(varjo);
//        this->vardefs_.insert(vardef->varSig(), vardef);
        //20240808 varsig暂时放弃
        this->vardefs_.insert(vardef->varKeyword(), vardef);
        this->varkeywords_.append(vardef->varKeyword());
    }
}

void InstagentVariableDefs::to_json(QJsonObject &jo)
{
    iagnt::InstagentKeys c;
    QJsonArray varsja;
    for (auto varkeyword : this->varkeywords_) {
        auto vardef = this->vardefs_.value(varkeyword);
        QJsonObject varjo;
        vardef->to_json(varjo);
        varsja.append(varjo);
    }
    jo[c.key_vardefs] = varsja;
}

void InstagentVariableDefs::clear_resource()
{
    DELETELATER_CONTAINER_MAP(this->vardefs_);
}


}
