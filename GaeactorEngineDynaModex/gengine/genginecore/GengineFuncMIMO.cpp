#include "GengineFuncMIMO.h"
#include <QMap>
#include <QJsonArray>

#include "GengineCommon.h"

gng::GengineFuncMIMO::GengineFuncMIMO() {
    reset();

    symbol_table_.add_function("get_frame_str", get_frame_str_);
    symbol_table_.add_function("get_frame_int", get_frame_int_);
    symbol_table_.add_function("get_frame_2int_vec", get_frame_2int_vec_);
    symbol_table_.add_function("get_frame_3int_vec", get_frame_3int_vec_);
    symbol_table_.add_function("get_frame_4int_vec", get_frame_4int_vec_);
    symbol_table_.add_function("get_frame_5int_vec", get_frame_5int_vec_);

    symbol_table_.add_function("set_frame_by_hex", set_frame_by_hex_);

    context_id_ = GengineCommon::generate_random_positive_uint64();
    while(gng::GengineFuncContext::has_context_id(context_id_)) {
        context_id_ = GengineCommon::generate_random_positive_uint64();
    }
    std::cout <<"context id: " << context_id_ << std::endl;
}

void gng::GengineFuncMIMO::set_functions_context(const QString &engine_keyed_name)
{
    if (engine_keyed_name.isEmpty()) {
        return;
    }
    gng::GengineFuncContext::init_context_content(context_id(), engine_keyed_name);

    get_frame_str_.set_mimo_context_id(context_id_);
    get_frame_int_.set_mimo_context_id(context_id_);
    get_frame_2int_vec_.set_mimo_context_id(context_id_);
    get_frame_3int_vec_.set_mimo_context_id(context_id_);
    get_frame_4int_vec_.set_mimo_context_id(context_id_);
    get_frame_5int_vec_.set_mimo_context_id(context_id_);
    set_frame_by_hex_.set_mimo_context_id(context_id_);
}

QJsonObject gng::GengineFuncMIMO::dump_evaluator_variables()
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    QJsonObject rdoubles;
    for (auto var : this->var_pool_unordered) {
        rdoubles.insert(var.first, QJsonValue(var.second));
    }
    QJsonObject rstrings;
    for (auto var : this->str_pool_unordered) {
        rstrings.insert(var.first, QJsonValue(QString::fromStdString(var.second)));
    }
#else
    QJsonObject rdoubles;    
    for (auto var : this->var_pool_) {
        rdoubles.insert(QString::fromStdString(var.first), QJsonValue(var.second));
    }
    QJsonObject rstrings;
    for (auto var : this->str_pool_) {
        rstrings.insert(QString::fromStdString(var.first), QJsonValue(QString::fromStdString(var.second)));
    }
#endif
#else
    QJsonObject rdoubles;
    {
        QHash<QString, double>::iterator itor = var_pool_hash.begin();
        while(itor != var_pool_hash.end())
        {
            rdoubles.insert(itor.key(), QJsonValue(itor.value()));
            itor++;
        }
    }

    QJsonObject rstrings;
    {
        QHash<QString,std::string >::iterator itor_str = str_pool_hash.begin();
        while(itor_str != str_pool_hash.end())
        {
            rstrings.insert(itor_str.key(), QJsonValue(QString::fromStdString(itor_str.value())));
            itor_str++;
        }
    }
#endif
    QJsonObject rvecs;
    for (auto var : this->vec_pool_) {
        auto v = this->vec_pool_[var.first];
        QJsonArray jv;
        for (auto d : v) {
            jv.append(d);
        }
        rvecs.insert(QString::fromStdString(var.first), jv);
    }
    QJsonObject rjo;
    rjo["numbers"] = rdoubles;
    rjo["strings"] = rstrings;
    rjo["vectors"] = rvecs;
    return rjo;

}

void gng::GengineFuncMIMO::reset() {
    QMutexLocker locker(&expression_mutex);
    expression_.release();
    symbol_table_.clear();
}

bool gng::GengineFuncMIMO::has_variable(const std::string &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    return this->var_pool_unordered.find(QString::fromStdString(var_name)) != var_pool_unordered.end();
#else
    return this->var_pool_.find(var_name) != var_pool_.end();
#endif

#else
    bool ret = false;
    QHash<QString, double>::const_iterator const_itor  = var_pool_hash.constFind(QString::fromStdString(var_name));
    if(const_itor != var_pool_hash.constEnd())
    {
        ret = true;
    }
    return ret;
#endif
}

bool gng::GengineFuncMIMO::has_variable_qstring(const QString &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    return this->var_pool_unordered.find(var_name) != var_pool_unordered.end();
#else
    return this->var_pool_.find(var_name.toStdString()) != var_pool_.end();
#endif


#else
    bool ret = false;
    QHash<QString, double>::const_iterator const_itor  = var_pool_hash.constFind(var_name);
    if(const_itor != var_pool_hash.constEnd())
    {
        ret = true;
    }
    return ret;
#endif
}

bool gng::GengineFuncMIMO::has_variable_and_get_variable_qstring(const QString &var_name, double &retval)
{
    bool ret = false;
    retval = 1E-12;
#ifdef USING_STD
#ifdef USING_STD_HASH
    auto cstitor = this->var_pool_unordered.find(var_name);
    if(cstitor != var_pool_unordered.cend())
    {
        ret = true;
        retval = cstitor->second;
    }
#else
    auto cstitor = this->var_pool_.find(var_name.toStdString());
    if(cstitor != var_pool_.cend())
    {
        ret = true;
        retval = cstitor->second;
    }
#endif

#else
    QHash<QString, double>::const_iterator const_itor  = var_pool_hash.constFind(var_name);
    if(const_itor != var_pool_hash.constEnd())
    {
        ret = true;
        retval = const_itor.value();
    }
#endif
    return ret;
}


bool gng::GengineFuncMIMO::has_vector(const std::string &var_name)
{
    return this->vec_pool_.find(var_name) != vec_pool_.end();
}

bool gng::GengineFuncMIMO::has_string(const std::string &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    return this->str_pool_unordered.find(QString::fromStdString(var_name)) != str_pool_unordered.end();
#else
    return this->str_pool_.find(var_name) != str_pool_.end();
#endif
#else
    return str_pool_hash.constFind(QString(var_name.c_str())) != str_pool_hash.constEnd();
#endif

}

bool gng::GengineFuncMIMO::has_string_qstring(const QString &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    return this->str_pool_unordered.find(var_name) != str_pool_unordered.end();
#else
    return this->str_pool_.find(var_name.toStdString()) != str_pool_.end();
#endif
#else
    return str_pool_hash.constFind(var_name) != str_pool_hash.constEnd();
#endif
}

bool gng::GengineFuncMIMO::has_string_and_get_string_qstring(const QString &var_name, QString &retval)
{

    bool ret = false;
    retval = "";
#ifdef USING_STD
#ifdef USING_STD_HASH
    auto cstitor = this->str_pool_unordered.find(var_name);
    if(cstitor != str_pool_unordered.cend())
    {
        ret = true;
        retval = QString::fromStdString(cstitor->second);
    }
#else
    auto cstitor = this->str_pool_.find(var_name.toStdString());
    if(cstitor != str_pool_.cend())
    {
        ret = true;
        retval = QString::fromStdString(cstitor->second);
    }
#endif
#else
    QHash<QString,std::string>::iterator itor_str  = str_pool_hash.find(var_name);
    if(itor_str != str_pool_hash.end())
    {
        ret = true;
        retval = QString::fromStdString(itor_str.value());
    }
#endif
    return ret;
}

void gng::GengineFuncMIMO::add_variable(const std::string &var_name, const double x)
{
    QMutexLocker locker(&var_pool_hash_mutex);
#ifdef USING_STD
#ifdef USING_STD_HASH
    QString strtmp = QString::fromStdString(var_name);
    var_pool_unordered[strtmp] = x;
    // attention here
    symbol_table_.add_variable(var_name, var_pool_unordered[strtmp]);
#else
    var_pool_[var_name] = x;
    // attention here
    symbol_table_.add_variable(var_name, var_pool_[var_name]);
#endif
#else
    var_pool_hash[QString::fromStdString(var_name)] = x;
    // attention here
    symbol_table_.add_variable(var_name, var_pool_hash[QString::fromStdString(var_name)]);
#endif
    progressor_ = CODE_STREAM_SYMBOLS;
}

void gng::GengineFuncMIMO::add_variable(const std::string &var_name, const std::string& s)
{
    QMutexLocker locker(&str_pool_hash_mutex);
#ifdef USING_STD
#ifdef USING_STD_HASH
    QString strtmp = QString::fromStdString(var_name);
    str_pool_unordered[strtmp] = s;
    // attention here
    symbol_table_.add_stringvar(var_name, str_pool_unordered[strtmp]);
#else
    str_pool_[var_name] = s;
    symbol_table_.add_stringvar(var_name, str_pool_[var_name]);
#endif
#else
    str_pool_hash[QString::fromStdString(var_name)] = s;
    // attention here
    symbol_table_.add_stringvar(var_name, str_pool_hash[QString::fromStdString(var_name)]);
#endif
    progressor_ = CODE_STREAM_SYMBOLS;
}

void gng::GengineFuncMIMO::add_vector(const std::string &vecname, std::vector<double> v)
{
    if (v.size() == 0) {
        v = std::vector<double>(2);
    }
    vec_pool_[vecname] = v;
    auto& vref = vec_pool_[vecname];
    exprtk::vector_view<double> view(vref.data(), vref.size());
    symbol_table_.add_vector(vecname, view);
    progressor_ = CODE_STREAM_SYMBOLS;
}

void gng::GengineFuncMIMO::update_variable(const std::string &var_name, const double x)
{
    QMutexLocker locker(&var_pool_hash_mutex);
#ifdef USING_STD
#ifdef USING_STD_HASH
    QString strtmp = QString::fromStdString(var_name);
    var_pool_unordered[strtmp] = x;
#else
    var_pool_[var_name] = x;
#endif

#else
    var_pool_hash[QString::fromStdString(var_name)] = x;
#endif
}

void gng::GengineFuncMIMO::update_variable_qstring(const QString &var_name, const double x)
{
    QMutexLocker locker(&var_pool_hash_mutex);
#ifdef USING_STD
#ifdef USING_STD_HASH
    var_pool_unordered[var_name] = x;
#else
    var_pool_[var_name.toStdString()] = x;
#endif

#else
    var_pool_hash[var_name] = x;
#endif
}

void gng::GengineFuncMIMO::update_variable(const std::string &var_name, const std::string& s)
{
    QMutexLocker locker(&str_pool_hash_mutex);
#ifdef USING_STD
#ifdef USING_STD_HASH
    QString strtmp = QString::fromStdString(var_name);
    str_pool_unordered[strtmp] = s;
#else
    str_pool_[var_name] = s;
#endif

#else
    QString strtmp = QString::fromStdString(var_name);
    str_pool_hash[strtmp] = s;
#endif
}

void gng::GengineFuncMIMO::update_variable_qstring(const QString &var_name, const QString& s)
{
    QMutexLocker locker(&str_pool_hash_mutex);
#ifdef USING_STD
#ifdef USING_STD_HASH
    str_pool_unordered[var_name] = s.toStdString();
#else
    str_pool_[var_name.toStdString()] = s.toStdString();
#endif
#else
    str_pool_hash[var_name] =  s.toStdString();
#endif
}

void gng::GengineFuncMIMO::update_vector(const std::string &vecname, std::vector<double> v)
{
    if (v.size() == 0) {
        v = std::vector<double>(2);
    }
    auto& vref = vec_pool_[vecname];
    exprtk::vector_view<double> view(vref.data(), vref.size());
    view.rebase(v.data());
}

double gng::GengineFuncMIMO::get_variable(const std::string &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    auto cstitor = this->var_pool_unordered.find(QString::fromStdString(var_name));
    if(cstitor != var_pool_unordered.cend())
    {
        return cstitor->second;
    }
    else {
        return 1E-12;
    }
#else
    auto cstitor = this->var_pool_.find(var_name);
    if(cstitor != var_pool_.cend())
    {
        return cstitor->second;
    }
    else {
        return 1E-12;
    }
#endif
#else
    double ret = 1E-12;
    QHash<QString, double>::const_iterator const_itor  = var_pool_hash.constFind(QString::fromStdString(var_name));
    if(const_itor != var_pool_hash.constEnd())
    {
        ret = const_itor.value();
    }
    return ret;
#endif
}

double gng::GengineFuncMIMO::get_variable_qstring(const QString &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    auto cstitor = this->var_pool_unordered.find(var_name);
    if(cstitor != var_pool_unordered.cend())
    {
        return cstitor->second;
    }
    else {
        return 1E-12;
    }
#else
    auto cstitor = this->var_pool_.find(var_name.toStdString());
    if(cstitor != var_pool_.cend())
    {
        return cstitor->second;
    }
    else {
        return 1E-12;
    }
#endif
#else
    double ret = 1E-12;
    QHash<QString, double>::const_iterator const_itor  = var_pool_hash.constFind(var_name);
    if(const_itor != var_pool_hash.constEnd())
    {
        ret = const_itor.value();
    }
    return ret;
#endif
}

std::string gng::GengineFuncMIMO::get_variable_str(const std::string &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    auto cstitor = this->str_pool_unordered.find(QString::fromStdString(var_name));
    if(cstitor != str_pool_unordered.cend())
    {
        return cstitor->second;
    }
    else {
        return "";
    }
#else
    auto cstitor = this->str_pool_.find(var_name);
    if(cstitor != str_pool_.cend())
    {
        return cstitor->second;
    }
    else {
        return "";
    }
#endif
#else
    std::string ret = "";
    QHash<QString, std::string>::const_iterator const_itor  = str_pool_hash.constFind(QString::fromStdString(var_name));
    if(const_itor != str_pool_hash.constEnd())
    {
        ret = const_itor.value();
    }
    return ret;
#endif
}

QString gng::GengineFuncMIMO::get_variable_str_qstring(const QString &var_name)
{
#ifdef USING_STD
#ifdef USING_STD_HASH
    auto cstitor = this->str_pool_unordered.find(var_name);
    if(cstitor != str_pool_unordered.cend())
    {
        return QString::fromStdString(cstitor->second);
    }
    else {
        return "";
    }
#else
    auto cstitor = this->str_pool_.find(var_name.toStdString());
    if(cstitor != str_pool_.cend())
    {
        return QString::fromStdString(cstitor->second);
    }
    else {
        return "";
    }
#endif
#else
    QString ret = "";
    QHash<QString, std::string>::iterator itor_str  = str_pool_hash.find(var_name);
    if(itor_str != str_pool_hash.end())
    {
        ret =QString::fromStdString( itor_str.value());
    }
    return ret;
#endif
}

std::vector<double> gng::GengineFuncMIMO::get_variable_vec(const std::string &vec_name)
{
    if (vec_pool_.find(vec_name) != vec_pool_.end()) {
        return vec_pool_[vec_name];
    } else {
        return std::vector<double>();
    }
}

void gng::GengineFuncMIMO::set_expression(const std::string &expr) {
    this->expression_string_ = expr;
}

bool gng::GengineFuncMIMO::engage(const QString& engine_keyed_name, QString* error) {

    set_functions_context(engine_keyed_name);

    symbol_table_.add_constants();
    QMutexLocker locker(&expression_mutex);
    expression_.register_symbol_table(symbol_table_);
    bool parse_result = parser_.compile(expression_string_, expression_);
    if (!parse_result)
    {
        QString err;
        QTextStream ss(&err);
        ss << QString::fromStdString(parser_.error())
           << ("\tExpression: \n")
           << QString::fromStdString(expression_string_)
           << "\n";

        std::stringstream ss0;
        for (std::size_t i = 0; i < parser_.error_count(); ++i)
        {
            error_t error = parser_.get_error(i);

            ss0 << " \n------------"
                << " \nError: " << i
                << " \nPosition: " << error.token.position
                << " \nType: [" << exprtk::parser_error::to_str(error.mode) << "]"
                << " \nMsg: " << error.diagnostic
                << " \nExpression: " << expression_string_;

        }
        err += QString::fromStdString(ss0.str());
        std::cout << err.toStdString() << std::endl;
        if (error != nullptr) {
            *error = err;
        }
        return false;
    } else {
        if (error != nullptr) {
            *error = QString("");
        }
        return true;
    }
}

void gng::GengineFuncMIMO::evaluate() {
    QMutexLocker locker(&expression_mutex);
    expression_.value();
}




namespace gng {
quint64 GengineFuncMIMO::context_id() const
{
    return context_id_;
}

}
