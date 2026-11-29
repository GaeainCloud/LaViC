#ifndef INSTAGENTSRELATION_H
#define INSTAGENTSRELATION_H

#include <QObject>
#include <QJsonObject>
#include "InstagentGlobals.h"
#include "instagent_export_globals.h"

namespace iagnt {

class InstagentsRelationOffset;
class INSTAGENT_EXPORT InstagentsRelation : public QObject
{
    Q_OBJECT
public:
    explicit InstagentsRelation(QObject *parent);
    virtual ~InstagentsRelation();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    QString parentPath() const;
    void setParentPath(const QString &newParentPath);

    QString agentkeyParent() const;
    void setAgentkeyParent(const QString &newAgentkeyParent);

    QString agentkeyChild() const;
    void setAgentkeyChild(const QString &newAgentkeyChild);

    QString assemblyKey() const;
    void setAssemblyKey(const QString &newAssemblyKey);

    QString assemblyName() const;
    void setAssemblyName(const QString &newAssemblyName);

    bool getDetachable() const;
    void setDetachable(bool newDetachable);

    bool getAttachable() const;
    void setAttachable(bool newAttachable);

    bool getByAssembled() const;
    void setByAssembled(bool newByAssembled);

    int getChildVolume() const;
    void setChildVolume(int newChildVolume);


    QString parentAgentKey() const;
    void setParentAgentKey(const QString &newParentAgentKey);

    QString childAgentKey() const;
    void setChildAgentKey(const QString &newChildAgentKey);

    QString asmKey() const;
    void setAsmKey(const QString &newAsmKey);

    QString asmName() const;
    void setAsmName(const QString &newAsmName);

    QString asmNameI18n() const;
    void setAsmNameI18n(const QString &newAsmNameI18n);

    QStringList childAgentOffsetKeysOrdered() const;

    InstagentsRelationOffset* childVolumeOffsetOrNull(const QString& childAgentOffsetKey) const;

    bool addChildVolumeOffset(InstagentsRelationOffset* offset);

    bool removeChildVolumeOffset(const QString& offsetkey);

private:

    // the assembly key
    QString asmKey_;

    // the assembly key
    QString asmName_;

    // the assembly key
    QString asmNameI18n_;

//    QString parentPath_;

    QString parentAgentKey_;
    QString  childAgentKey_;

    /**
     * @brief childVolume_
     * 如果子实例数量设定为<1，那么当前子实体的管理一定是通过无限子集实体来管理的，此时可以认为子实体不用实例化即可获得无限子实体
     * 如果子实体数量设定为1，那么当前子实体要按照实例来进行管理，可以对应一个具体的物理实物
     * 如果子实体数量大于1，那么当前子实体要按照批次进行管理，典型的此类管理方式就是炮弹或子弹，且此时的实例数量是有限的
     */
    int childVolume_ = -1;

    QStringList childAgentOffsetKeysOrdered_;

    QHash<QString, InstagentsRelationOffset*> childVolumeOffsets_;


    bool detachable_ = false;
    bool attachable_ = false;
    bool byAssembled_ = false;

};

class INSTAGENT_EXPORT InstagentsRelationOffset : public QObject
{
    Q_OBJECT
public:
    explicit InstagentsRelationOffset(InstagentsRelation* parentAsmRelation,
                                      QObject *parent);

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    QString subagentKeyword() const;
    void setSubagentKeyword(const QString &newAgentOffsetKeyword);

    void offset(double& ox0,
                double& oy0,
                double& oz0,
                double& oroll0,
                double& opitch0,
                double& oyaw0);

    void set_offset(const double ox0,
                    const double oy0,
                    const double oz0,
                    const double oroll0,
                    const double opitch0,
                    const double oyaw0);

    QString offsetKey() const;

    QString offsetName() const;
    void setOffsetName(const QString &newOffsetName);

    QString offsetNameI18n() const;
    void setOffsetNameI18n(const QString &newOffsetNameI18n);

    InstagentsRelation *parentAsmRelation() const;

private:

    InstagentsRelation* parent_asm_relation_ = nullptr;

    // the agent assembly offset keyword
    QString subagentKeyword_;

    QString offsetName_;
    QString offsetNameI18n_;

    // the agent assembly offset key
    QString offsetKey_;

    double offsetx0_;
    double offsety0_;
    double offsetz0_;

    double offsetroll0_;
    double offsetpitch0_;
    double offsetyaw0_;
};


}



#endif // INSTAGENTSRELATION_H
