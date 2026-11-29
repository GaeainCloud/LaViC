#ifndef SCRIPTENGINEINTERF_H
#define SCRIPTENGINEINTERF_H

#include <string>
#include <QString>

#include "exprtk.hpp"

#include "../StateEvaluatorSpace.h"
namespace iagnt {
class ExprtkScriptFunctionPool;
class Instagent;
class ScriptEngineInterf
{
public:
    ScriptEngineInterf();
    virtual ~ScriptEngineInterf();
    /**
     * @brief reset
     * 复位清空表达式，对象等待另一个需要计算的表达式初始化
     */
    virtual void reset() = 0;

    /**
     * @brief has_variable_qstring
     * 判断number类型参数是否存在
     * @param var_name
     * @return
     */
    virtual bool has_variable_qstring(const QString& var_name) = 0;

    /**
     * @brief has_string_qstring
     * 判断string类型参数是否存在
     * @param var_name
     * @return
     */
    virtual bool has_string_qstring(const QString& var_name) = 0;



    virtual void add_function_ptr(ExprtkScriptFunctionPool* ptr) = 0;
    /**
     * @brief add_variable_qstring
     * 新建number参数
     * @param var_name
     * @param x
     */
    virtual void add_variable_qstring(const QString &var_name, double*& x) = 0;

    /**
     * @brief add_variable_qstring
     * 新建string参数
     * @param var_name
     * @param s
     */
    virtual void add_variable_qstring(const QString &var_name, std::string*& s) = 0;

    /**
     * @brief get_variable_qstring
     * @param var_name
     * @return
     */
    virtual double get_variable_qstring(const QString &var_name) = 0;

    /**
     * @brief get_variable_str_qstring
     * @param var_name
     * @return
     */
    virtual QString get_variable_str_qstring(const QString &var_name) = 0;



    virtual void add_positionvariable_qstring(const QString &var_name, POSITION_TYPE*& x) = 0;
    virtual POSITION_TYPE get_positionvariable_qstring(const QString &var_name) = 0;



    virtual void add_locationvariable_qstring(const QString &var_name, LOCATION_TYPE*& x) = 0;
    virtual LOCATION_TYPE get_locationvariable_qstring(const QString &var_name) = 0;

    virtual void add_waypointvariable_qstring(const QString &var_name, WAYPOINT_TYPE*& x) = 0;
    virtual WAYPOINT_TYPE get_waypointvariable_qstring(const QString &var_name) = 0;


    virtual void remove_variable_qstring(const QString &var_name, double*& x) = 0;
    virtual void remove_variable_qstring(const QString &var_name, std::string*& s) = 0;
    virtual void remove_positionvariable_qstring(const QString &var_name, POSITION_TYPE*& x) = 0;
    virtual void remove_locationvariable_qstring(const QString &var_name, LOCATION_TYPE*& x) = 0;
    virtual void remove_waypointvariable_qstring(const QString &var_name, WAYPOINT_TYPE*& x) = 0;

    /**
     * @brief set_expression
     * 设定底层表达式
     * @param expr
     */
    virtual void set_expression(const QString& expr) = 0;

    /**
     * @brief engage
     * 在大规模调用表达式评价前首先使用engage注册和编译变量，然后在调用evaluate
     * @return
     */
    virtual bool engage(QStringList& error) = 0;

    /**
     * @brief evaluate
     * engage之后调用评价函数，获得计算结果
     * @return
     */
    virtual void evaluate() = 0;

    virtual void set_script_id(const uint64_t& _scriptid) = 0;
    virtual void set_script_keyword(const QString& _script_keyword) = 0;

};


}



#endif // SCRIPTENGINEINTERF_H
