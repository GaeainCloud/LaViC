#ifndef ScriptEngineMIMOREF_H
#define ScriptEngineMIMOREF_H

#include <string>
#include <iostream>

#include <QTextStream>
#include <QMap>
#include <QHash>

#include "exprtk.hpp"

#include "instagent_export_globals.h"
#include "InstagentGlobals.h"

#include <QMutex>
#include <QReadWriteLock>
#include <QJsonObject>

#include <unordered_map>
#include <QString>

#include "ScriptEngineInterf.h"

#include "head_define.h"
/**
 *
 *
 * https://github.com/ArashPartow/exprtk/blob/master/readme.txt
 *
 *
 */

typedef quint32  EVALUATOR_UINT32_TYPE;
typedef qint32  EVALUATOR_INT32_TYPE;

namespace iagnt {
class ExprtkScriptFunctionPool;
class Instagent;
class INSTAGENT_EXPORT ScriptEngineMIMORef : public ScriptEngineInterf
{

protected:
    typedef exprtk::symbol_table<NUMERICAL_TYPE>      symbol_table_t;
    typedef exprtk::expression<NUMERICAL_TYPE>        expression_t;
    typedef exprtk::parser<NUMERICAL_TYPE>            parser_t;
    typedef exprtk::parser_error::type        error_t;



    std::string   expression_string_;
    symbol_table_t     symbol_table_;
    expression_t         expression_;
    QReadWriteLock *expression_mutex;
    parser_t                 parser_;

    QHash<QString, NUMERICAL_TYPE*> var_pool_hash;
    QMutex var_pool_hash_mutex;

    QHash<QString, STRING_TYPE*> str_pool_hash;
    QMutex str_pool_hash_mutex;

    QHash<QString, POSITION_TYPE*> position_pool_hash;
    QMutex position_pool_hash_mutex;

    QHash<QString, LOCATION_TYPE*> location_pool_hash;
    QMutex location_pool_hash_mutex;

    QHash<QString, WAYPOINT_TYPE*> waypoints_pool_hash;
    QMutex waypoints_pool_hash_mutex;

    std::unordered_map<std::string, std::vector<NUMERICAL_TYPE>*> vec_pool_;

    ExprtkScriptFunctionPool *m_pExprtkScriptFunctionPool;

    std::unordered_map<std::string, std::string> m_const_string;

    ScriptEngineIdType m_scriptid;
    QString m_script_keyword;
public:

    explicit ScriptEngineMIMORef();
    virtual ~ScriptEngineMIMORef();

    QJsonObject dump_evaluator_variables();

    void add_default_functions_variables();

    /**
     * @brief reset
     * 复位清空表达式，对象等待另一个需要计算的表达式初始化
     */
    virtual void reset() override;

    /**
     * @brief has_variable
     * 检查是否含有变量
     * @param var_name
     * @return
     */
    bool has_variable(const STRING_TYPE& var_name);
    virtual bool has_variable_qstring(const QString& var_name) override;
    bool has_variable_and_get_variable_qstring(const QString &var_name, double & retval);

    /**
     * @brief has_vector
     * 检查是否含有向量
     * @param var_name
     * @return
     */
    bool has_vector(const STRING_TYPE& var_name);

    /**
     * @brief has_string
     * 检查是否含有字符串变量
     * @param var_name
     * @return
     */
    bool has_string(const STRING_TYPE& var_name);
    virtual bool has_string_qstring(const QString& var_name) override;
    bool has_string_and_get_string_qstring(const QString& var_name, QString & retval);
    bool has_string_and_get_string(const QString& var_name, std::string & retval);
    //////////////////////////////////////////////////////////////////////////////////////////////////////////
    /**
     * @brief add_variable_qstring
     * 新建number参数
     * @param var_name
     * @param x
     */
    virtual void add_variable_qstring(const QString &var_name, double*& x) override;

    /**
     * @brief add_variable_qstring
     * 新建string参数
     * @param var_name
     * @param s
     */
    virtual void add_variable_qstring(const QString &var_name, std::string*& s) override;


    virtual void add_function_ptr(ExprtkScriptFunctionPool *ptr) override;


    template<class U>
    void add_variable_ptr(const QString &var_name, U*& ptr)
    {
        if (std::is_floating_point<U>::value
            ||
            std::is_integral<U>::value)
        {
            double * dptr = reinterpret_cast<double*>(ptr);
            if(dptr)
            {
                var_pool_hash[var_name] = ptr;
                // attention here
                symbol_table_.add_variable(var_name.toStdString(), *ptr);
            }
        }
    }
#ifdef WIN32
    template<>
    void add_variable_ptr<STRING_TYPE>(const QString &var_name, STRING_TYPE*& ptr)
#else
    void add_variable_ptr(const QString &var_name, STRING_TYPE*& ptr)
#endif

    {
        STRING_TYPE * sptr = reinterpret_cast<STRING_TYPE*>(ptr);
        if(sptr)
        {
            str_pool_hash[var_name] = ptr;
            // attention here
            symbol_table_.add_stringvar(var_name.toStdString(), *ptr);
        }
    }
    //////////////////////////////////////////////////////////////////////////////////////////////////////////

    /**
     * @brief add_vector 增加向量变量
     * @param vecname 向量变量名称
     * @param v, 注意vector不可为空，否则会添加失败
     */
    void add_vector(const STRING_TYPE& vecname, std::vector<NUMERICAL_TYPE>*& v);

    //////////////////////////////////////////////////////////////////////////////////////////////////////////

    virtual void add_positionvariable_qstring(const QString &var_name, POSITION_TYPE*& ptr) override;
    virtual POSITION_TYPE get_positionvariable_qstring(const QString &var_name) override;



    virtual void add_locationvariable_qstring(const QString &var_name, LOCATION_TYPE*& ptr) override;
    virtual LOCATION_TYPE get_locationvariable_qstring(const QString &var_name) override;


    virtual void add_waypointvariable_qstring(const QString &var_name, WAYPOINT_TYPE*& x) override;
    virtual WAYPOINT_TYPE get_waypointvariable_qstring(const QString &var_name) override;

    virtual void remove_variable_qstring(const QString &var_name, double*& x) override;
    virtual void remove_variable_qstring(const QString &var_name, std::string*& s) override;
    virtual void remove_positionvariable_qstring(const QString &var_name, POSITION_TYPE*& x) override;
    virtual void remove_locationvariable_qstring(const QString &var_name, LOCATION_TYPE*& x) override;
    virtual void remove_waypointvariable_qstring(const QString &var_name, WAYPOINT_TYPE*& x) override;
    /**
     * @brief get_variable 获得变量值
     * @param var_name
     * @return
     */
    double get_variable(const std::string &var_name);
    virtual double get_variable_qstring(const QString &var_name) override;

    /**
     * @brief get_variable_str 获得字符串变量值
     * @param var_name
     * @return
     */
    std::string get_variable_str(const std::string &var_name);
    QString get_variable_str_qstring(const QString &var_name) override;

    template<class U>
    U get_variable_qstring_ptr(const QString &var_name)
    {
        U ret;
        if (std::is_floating_point<U>::value
            ||
            std::is_integral<U>::value)
        {
            ret = EPSILON_12;
            QHash<QString, NUMERICAL_TYPE*>::const_iterator const_itor  = var_pool_hash.constFind(var_name);
            if(const_itor != var_pool_hash.constEnd())
            {
                double * ptr = const_itor.value();
                if(ptr)
                {
                    ret = static_cast<U>(*ptr);
                }
            }
        }
        return ret;
    }
#ifdef WIN32
    template<>
    STRING_TYPE get_variable_qstring_ptr<STRING_TYPE>(const QString &var_name)
#else
    STRING_TYPE get_variable_qstring_ptr(const QString &var_name)
#endif
    {
        STRING_TYPE ret;
        ret = STRING_TYPE("");
        QHash<QString, STRING_TYPE*>::iterator itor_str  = str_pool_hash.find(var_name);
        if(itor_str != str_pool_hash.end())
        {
            STRING_TYPE * ptr = itor_str.value();
            if(ptr)
            {
                ret = *ptr;
            }
        }
        return ret;
    }
    //////////////////////////////////////////////////////////////////////////////////////////////////////////

    /**
     * @brief get_variable_vec
     * 获得向量变量
     * @param vec_name
     * @return
     */
    std::vector<NUMERICAL_TYPE>*  get_variable_vec(const STRING_TYPE& vec_name);

    /**
     * @brief set_expression
     * 设定底层表达式
     * @param expr
     */
    virtual void set_expression(const QString& expr) override;

    /**
     * @brief engage
     * 在大规模调用表达式评价前首先使用engage注册和编译变量，然后在调用evaluate
     * @return
     */
    virtual bool engage(QStringList &error) override;

    /**
     * @brief evaluate
     * engage之后调用评价函数，获得计算结果
     * @return
     */
    virtual void evaluate() override;

    virtual void set_script_id(const uint64_t& _scriptid) override;
    virtual void set_script_keyword(const QString& _script_keyword) override;

};


}


#endif // ScriptEngineMIMORef_H
