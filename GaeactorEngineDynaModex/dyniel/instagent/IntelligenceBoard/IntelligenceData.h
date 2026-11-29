#ifndef INTELLIGENCEDATA_H
#define INTELLIGENCEDATA_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>

namespace iagnt {

class IntelligenceItem;
class IntelligenceDataPackage : public QObject {
    Q_OBJECT
public:
    explicit IntelligenceDataPackage(QObject *parent = nullptr);
    virtual ~IntelligenceDataPackage();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    QString iUsageVerb() const;
    void setIUsageVerb(const QString &newIUsageVerb);

    QJsonArray iPatchObjects() const;
    void setIPatchObjects(const QJsonArray &newIPatchObjects);

    QJsonArray getIMultimediaObjects() const;
    void setIMultimediaObjects(const QJsonArray &newIMultimediaObjects);

private:

    QString iUsageVerb_;
    QJsonArray iPatchObjects_;
    QJsonArray iMultimediaObjects_;

};


class IntelligenceData : public QObject
{
    Q_OBJECT
public:
    explicit IntelligenceData(QObject *parent = nullptr);
    virtual ~IntelligenceData();

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    QString iSig() const;

    void iBriefLocation(double& lon,
                        double& lat,
                        double& hgt,
                        int& ref);

    void setIBriefLocation(const double& lon,
                           const double& lat,
                           const double& hgt,
                           const int& ref);

    QJsonObject iGeoJSON() const;
    void setIGeoJSON(const QJsonObject &newIGeoJSON);

    double iDirHeading() const;
    void setIDirHeading(double newIDirHeading);

    double iDirEgress() const;
    void setIDirEgress(double newIDirEgress);

    QString iDirHeadingNote() const;
    void setIDirHeadingNote(const QString &newIDirHeadingNote);

    QString iDirEgressNote() const;
    void setIDirEgressNote(const QString &newIDirEgressNote);

    qint64 iPubTimeEpoch() const;
    void setIPubTimeEpoch(qint64 newIPubTimeEpoch);

    QString iPubSource() const;
    void setIPubSource(const QString &newIPubSource);

    QString iPubMarker() const;
    void setIPubMarker(const QString &newIPubMarker);

    IntelligenceItem *binding_iitem() const;
    void set_binding_iitem(IntelligenceItem *newBinding_iitem);
    void reset_binding();

private:

    QString iSig_;

    double iBriefLon_;
    double iBriefLat_;
    double iBriefHgt_;
    int iBriefRef_ = 0;

    QJsonObject iGeoJSON_;

    double iDirHeading_ = -1.0;
    double iDirEgress_ = -1.0;

    QString iDirHeadingNote_;
    QString iDirEgressNote_;
    qint64 iPubTimeEpoch_;
    QString iPubSource_;
    QString iPubMarker_;

    IntelligenceDataPackage* iPackage_ = nullptr;

    /**
     * @brief binding_iitem_
     * 绑定情报数据
     */
    IntelligenceItem* binding_iitem_ = nullptr;



};

}

#endif // INTELLIGENCEDATA_H
