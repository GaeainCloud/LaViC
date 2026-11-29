#ifndef INSTAGENTOODASCRIPT_H
#define INSTAGENTOODASCRIPT_H

#include <QObject>
#include "InstagentGlobals.h"
#include "InstFieldMediaGlobals.h"
#include "InstagentScriptBase.h"

#include "instagent_export_globals.h"
namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};

namespace iagnt {

class ScriptEngineMIMO;
class INSTAGENT_EXPORT InstagentOODAScript : public InstagentScriptBase
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:
    explicit InstagentOODAScript(QObject *parent);
    virtual ~InstagentOODAScript();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    virtual void init(const QString& expression = QString());

    virtual bool engage(iagnt::Instagent* agent,
                        QStringList &error);

    virtual void reevaluate();

    ifldmd::WAVE_PTY_USAGE_TYPE getOodaUsageFilter() const;

    bool oodaActivated() const;

    QStringList scriptTalk() const;
    void setScriptTalk(const QStringList &newScriptTalk);

    QString expression();
private:

    /**
     * @brief oodaVersion_
     * OODA代码的版本
     */
    int oodaVersion_ = 1;

    /**
     * @brief activated_
     * 当前的OODA是否已经激活
     */
    bool oodaActivated_ = true;

    /**
     * @brief oodaUsageFilter
     * 提前过滤收到A-alpha-B的Gaeator释放波用途信息
     *
     */
    ifldmd::WAVE_PTY_USAGE_TYPE oodaUsageFilter_ = ifldmd::WAVE_PTY_USAGE_UNDEFINED;

    /**
     * @brief oodaScript
     * 表达式正式动作处理逻辑脚本
     */
    QStringList oodaScript_ = QStringList();


    /**
     * @brief wpsTalk_
     */
    QStringList scriptTalk_;


    QString validexpression;

};


}



#endif // INSTAGENTOODASCRIPT_H
