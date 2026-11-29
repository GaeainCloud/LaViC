#ifndef DATABSESAVEMANAGER_EVALUATE_H
#define DATABSESAVEMANAGER_EVALUATE_H
#include <QMutex>

#include <list>
#include <string>
#include <unordered_map>
#include <QStringList>
#include "base_define.h"

#include "StateSpace.h"
#include "instagent_export_globals.h"
namespace VariablesSpace {
class DataBaseEvaluateManager;

struct tagSqlResultItem
{
    tagSqlResultItem();
    tagSqlResultItem(const tagSqlResultItem& other);
    tagSqlResultItem(tagSqlResultItem&& other);
    tagSqlResultItem& operator=(const tagSqlResultItem& other);
    bool operator==(const tagSqlResultItem& other) const;
    bool operator!=(const tagSqlResultItem& other) const;
    bool operator<(const tagSqlResultItem& other) const;
    std::string operator[](const std::string& key);
    std::string to_string() const;
    void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    std::unordered_map<std::string, std::string> result;
};

struct tagSqlExecItem
{
    std::string sql;
    DataBaseEvaluateManager * m_pDataBaseSaveManager;

    std::list<tagSqlResultItem> ret_val;
    tagSqlExecItem();
    tagSqlExecItem(const tagSqlExecItem& other);
    tagSqlExecItem(tagSqlExecItem&& other);
    tagSqlExecItem& operator=(const tagSqlExecItem& other);
    bool operator==(const tagSqlExecItem& other) const;
    bool operator!=(const tagSqlExecItem& other) const;
    bool operator<(const tagSqlExecItem& other) const;
    tagSqlResultItem& operator[](size_t i);
    int size() const;
    std::string to_string() const;
    void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
};

class INSTAGENT_EXPORT DataBaseEvaluateManager
{
public:
    static DataBaseEvaluateManager & getInstance();
    virtual ~DataBaseEvaluateManager();


    tagSqlExecItem exec_sql(const std::string& sqlstr);

    tagSqlExecItem sql_exec_get_target_agent_action_count(const QString &iffcode, const QString &actionkeyword);
    tagSqlExecItem sql_exec_get_target_agent_action_timestamp(const QString &iffcode, const QString &actionkeyword);
    tagSqlExecItem sql_exec_get_ooda_count(const QString &iffcode, const QStringList &oodatypes);
    tagSqlExecItem sql_exec_get_ooda_index(const QString &iffcode, const QStringList &oodatypes,int index = 1);

    tagSqlExecItem sql_exec_get_detect_times(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type_a = 2,int fbb_event_type_b = 1);

    tagSqlExecItem sql_exec_get_detect_totaltime(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type_a = 2,int fbb_event_type_b = 1);

    tagSqlExecItem sql_exec_get_detect_time_index(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type = 1,int index = 1);


    tagSqlExecItem sql_exec_get_detect_index_time_with_action(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage, const QString &iffcode, const QString &actionkeyword,int fbb_event_type = 1,int index = 1);
    tagSqlExecItem sql_exec_get_detect_index_time_with_ooda(const QString &iffcode_a,const QString &iffcode_b, const UINT8 &usage, const QString &iffcode, const QString &ooda_type,int fbb_event_type = 1,int index = 1);

    tagSqlExecItem sql_exec_get_action_action_intervaltime(const QString &iffcode_a, const QString &actionkeyword_a,const QString &iffcode_b, const QString &actionkeyword_b);

    tagSqlExecItem sql_exec_get_ooda_action_intervaltime(const QString &iffcode_a, const QStringList &oodatypes,const QString &iffcode_b, const QString &actionkeyword,int oodaindex = 1);
    tagSqlExecItem sql_exec_get_ooda_detectevent_intervaltime(const QString &iffcode_a, const QStringList &oodatypes,const QString &iffcode_m,const QString &iffcode_b, const UINT8 &usage,int fbb_event_type = 1,int oodaindex = 1,int detectindex = 1);
    tagSqlExecItem sql_exec_get_detectevent_action_intervaltime(const QString &iffcode_m,const QString &iffcode_n, const UINT8 &usage,const QString &iffcode_b, const QString &actionkeyword,int fbb_event_type = 1,int detectindex = 1);

    tagSqlExecItem sql_exec_get_detectevent_detectevent_intervaltime(const QString &iffcode_m_a,const QString &iffcode_n_a, const UINT8 &usage_a,const QString &iffcode_m_b,const QString &iffcode_n_b, const UINT8 &usage_b,int fbb_event_type_a = 1,int fbb_event_type_b = 1,int detectindex_a = 1,int detectindex_b = 1);
    tagSqlExecItem sql_exec_get_ooda_ooda_intervaltime(const QString &iffcode_a, const QStringList &oodatypes_a,const QString &iffcode_b, const QStringList &oodatypes_b,int oodaindex_a = 1,int oodaindex_b = 1);

private:

    DataBaseEvaluateManager();

    static int callback(void *NotUsed, int argc, char **argv, char **azColName);

    void exec_item(tagSqlExecItem &sqlitem);


    void sql_exec(tagSqlExecItem &sqlitem);

    void deal_sql_result(const tagSqlExecItem *psqlitem, const std::unordered_map<std::string,std::string>& val);
public:

    QMutex *m_sqlite_mutex;
};

};

#endif // DATABSESAVEMANAGER_H
