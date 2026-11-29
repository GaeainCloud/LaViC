#ifndef CognitiveIFFBASE_H
#define CognitiveIFFBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "CognitiveClusterCommon.h"
#include "CognitiveClusterGlobals.h"
#include "cognitivecluster_export_globals.h"
#include "CognitiveBase.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveIFFEvidence : public QObject{

    Q_OBJECT
public:

    explicit CognitiveIFFEvidence(QObject* parent);

    void from_json(const QJsonObject& json_obj);
    void to_json(QJsonObject& json_obj) const;

    QString evidence_signature() const;

    QString evidence_description() const;
    void setEvidence_description(const QString &newEvidence_description);

    QString evidence_description_i18n() const;
    void setEvidence_description_i18n(const QString &newEvidence_description_i18n);


private:

    QString evd_sig_;
    QString evidence_description_;
    QString evidence_description_i18n_;


};

class COGNITIVECLUSTER_EXPORT CognitiveIFFBase : public CognitiveBase
{
    Q_OBJECT
public:
    explicit CognitiveIFFBase(QObject *parent = nullptr);

    /**
     * @brief assess_iff_result
     * 评估敌我识别结果并给出基本假设
     * @param sensed_target_id, 感知目标ID
     * @param evidences_in_support, 给出支持结论的判据依据
     * @param evidences_against, 给出反对结论的盘踞依据
     * @param assumptions, 给出反对返回结论的判据依据
     * @return
     */
    virtual CognitiveIFFResultType assess_iff_result(const quint64& agent_a_id,
                                                     const QString& sensed_target_id,
                                                     QStringList& evidences_in_support,
                                                     QStringList& evidences_against,
                                                     QStringList& assumptions) = 0;

    CognitiveIFFEvidence *get_evidence_or_null(const QString& evdsig);

protected:

    void load_evidences();

protected:

    QHash<QString, CognitiveIFFEvidence*> evidences_;


};




}



#endif // CognitiveIFFBASE_H
