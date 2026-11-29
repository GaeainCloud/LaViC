#ifndef AGENT_H
#define AGENT_H

#include "Agent_global.h"
#include <QByteArray>
#include <QJsonObject>
#include <QObject>

#include <QList>
#include <QQueue>
#include <QString>

namespace agnt {

class AGENT_EXPORT Agent : public QObject
{
    Q_OBJECT
public:
    explicit Agent(QObject* parent);

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    QByteArray agentkey() const;
    void setAgentkey(const QByteArray &newAgentkey);

    int missionable() const;
    void setMissionable(int newMissionable);

    int operatable() const;
    void setOperatable(int newOperatable);

    /**
     * @brief checkStepExpression
     * @param exprtype
     * 0 - exprtk
     * 1 - lua
     * 2 - python
     * @param expression
     * @return empty string means no error
     */
    QString checkStepExpression(const int exprtype, const QString& expression);

    /**
     * @brief initStep
     * @param exprtype
     * 0 - exprtk
     * 1 - lua
     * 2 - python
     * @param expression
     */
    void initStep(const int exprtype, const QString& expression);
    virtual void stepfeedback(/*  Feedback data structure from Gaeactor(TM), A-alpha-B sending to B  */);
    virtual void step() = 0;

private:

    /**
     * @brief agentkey_
     * 所属实体中心实体ID，此ID标定了当前的Entity所属的实体类型
     */
    QByteArray agentkey_;

    QString agent_name_;
    QString agent_name_i18n_;


    /**
     * @brief missionable_
     * 0 - 表示不可运行任务
     * 1 - 表示可以执行任务，但是不可导引
     * 2 - 表示可以执行任务且可以导引
     */
    int missionable_ = 0;

    /**
     * @brief operatable_
     * 整数值
     * 0 - 表示不可互操作
     * 1 - 表示可以互操作
     */
    int operatable_ = 0;

protected:

    QQueue<QString> feedbackqueue_;



};

}



#endif // AGENT_H
