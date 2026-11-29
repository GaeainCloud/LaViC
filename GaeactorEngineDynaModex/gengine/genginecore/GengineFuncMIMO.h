#ifndef GengineFuncMIMO_H
#define GengineFuncMIMO_H

#include <string>
#include <iostream>

#include <QTextStream>
#include <QMap>
#include <QHash>

#include "exprtk.hpp"

#include <QMutex>
#include <QJsonObject>
#include "gengine_global.h"

#include <unordered_map>
#include <QString>

#include "get_frame_str.h"
#include "get_frame_int.h"
#include "get_frame_2int_vec.h"
#include "get_frame_3int_vec.h"
#include "get_frame_4int_vec.h"
#include "get_frame_5int_vec.h"
#include "set_frame_by_hex.h"

//#define USING_STD
#define USING_STD_HASH

#ifdef USING_STD
#ifdef USING_STD_HASH
    namespace std {
        template<> struct hash<QString> {
            std::size_t operator()(const QString& s) const noexcept {
                return (size_t)qHash(s);
            }
        };
    }
#endif
#endif

/**
 * https://github.com/ArashPartow/exprtk/blob/master/readme.txt
 */
namespace gng {

class GENGINE_EXPORT GengineFuncMIMO
{

protected:

    enum CODE_STREAM_PROGRESS{
        CODE_STREAM_CONSTS = 0,
        CODE_STREAM_SYMBOLS,
        CODE_STREAM_EXPRESSION
    };

    typedef exprtk::symbol_table<double>      symbol_table_t;
    typedef exprtk::expression<double>        expression_t;
    typedef exprtk::parser<double>            parser_t;
    typedef exprtk::parser_error::type        error_t;

    std::string   expression_string_;
    symbol_table_t     symbol_table_;
    expression_t         expression_;
    QMutex expression_mutex;
    parser_t                 parser_;
    CODE_STREAM_PROGRESS progressor_; // record the expression preparation progress
#ifdef USING_STD
    std::map<std::string, double> var_pool_;
#ifdef USING_STD_HASH
    std::unordered_map<QString, double> var_pool_unordered;
#endif
#endif
    QHash<QString, double> var_pool_hash;
    QMutex var_pool_hash_mutex;

#ifdef USING_STD
    std::map<std::string, std::string> str_pool_;
#ifdef USING_STD_HASH
    std::unordered_map<QString, std::string> str_pool_unordered;
#endif
#endif
    QHash<QString, std::string > str_pool_hash;
    QMutex str_pool_hash_mutex;

    std::map<std::string, std::vector<double>> vec_pool_;
    quint64 context_id_;

private:

    get_frame_str get_frame_str_;
    get_frame_int get_frame_int_;
    get_frame_2int_vec get_frame_2int_vec_;
    get_frame_3int_vec get_frame_3int_vec_;
    get_frame_4int_vec get_frame_4int_vec_;
    get_frame_5int_vec get_frame_5int_vec_;
    set_frame_by_hex set_frame_by_hex_;

public:

    explicit GengineFuncMIMO();
    virtual ~GengineFuncMIMO(){}

    QJsonObject dump_evaluator_variables();

    /**
     * @brief reset
     * 复位清空表达式，对象等待另一个需要计算的表达式初始化
     */
    void reset();

    /**
     * @brief has_variable
     * 检查是否含有变量
     * @param var_name
     * @return
     */
    bool has_variable(const std::string& var_name);
    bool has_variable_qstring(const QString& var_name);
    bool has_variable_and_get_variable_qstring(const QString &var_name, double & retval);

    /**
     * @brief has_vector
     * 检查是否含有向量
     * @param var_name
     * @return
     */
    bool has_vector(const std::string& var_name);

    /**
     * @brief has_string
     * 检查是否含有字符串变量
     * @param var_name
     * @return
     */
    bool has_string(const std::string& var_name);
    bool has_string_qstring(const QString& var_name);
    bool has_string_and_get_string_qstring(const QString& var_name, QString & retval);
    /**
     * @brief add_variable 添加变量
     * @param var_name 变量名
     * @param x 变量值
     */
    void add_variable(const std::string &var_name, const double x);

    /**
     * @brief add_variable 添加变量
     * @param var_name 变量名
     * @param s 变量值
     */
    void add_variable(const std::string &var_name, const std::string& s);

    /**
     * @brief update_variable 更新变量
     * @param var_name 变量名
     * @param x 变量值
     */
    void update_variable(const std::string &var_name, const double x);
    void update_variable_qstring(const QString &var_name, const double x);

    /**
     * @brief update_variable 更新变量
     * @param var_name 变量名
     * @param s 变量值
     */
    void update_variable(const std::string &var_name, const std::string& s);
    void update_variable_qstring(const QString &var_name, const QString& s);

    /**
     * @brief add_vector 增加向量变量
     * @param vecname 向量变量名称
     * @param v, 注意vector不可为空，否则会添加失败
     */
    void add_vector(const std::string& vecname, std::vector<double> v);

    /**
     * @brief update_vector 更新向量变量
     * @param vecname
     * @param v
     */
    void update_vector(const std::string& vecname, std::vector<double>v);

    /**
     * @brief get_variable 获得变量值
     * @param var_name
     * @return
     */
    double get_variable(const std::string &var_name);
    double get_variable_qstring(const QString &var_name);

    /**
     * @brief get_variable_str 获得字符串变量值
     * @param var_name
     * @return
     */
    std::string get_variable_str(const std::string &var_name);
    QString get_variable_str_qstring(const QString &var_name);
    /**
     * @brief get_variable_vec
     * 获得向量变量
     * @param vec_name
     * @return
     */
    std::vector<double> get_variable_vec(const std::string& vec_name);

    /**
     * @brief set_expression
     * 设定底层表达式
     * @param expr
     */
    void set_expression(const std::string& expr);

    /**
     * @brief engage
     * 在大规模调用表达式评价前首先使用engage注册和编译变量，然后在调用evaluate
     * @return
     */
    virtual bool engage(const QString& engine_keyed_name, QString* error = nullptr);

    /**
     * @brief evaluate
     * engage之后调用评价函数，获得计算结果
     * @return
     */
    void evaluate();

    void set_functions_context(const QString& engine_keyed_name);

    quint64 context_id() const;
};


}


#endif // GengineFuncMIMO_H
