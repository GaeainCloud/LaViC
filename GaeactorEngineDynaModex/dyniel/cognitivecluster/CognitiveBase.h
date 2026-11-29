#ifndef CognitiveBASE_H
#define CognitiveBASE_H

#include <QObject>
#include <QJsonObject>
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveBase : public QObject
{
    Q_OBJECT
public:
    typedef std::function<void (const unsigned char *, const uint32_t &)> sendata_callback;
    explicit CognitiveBase(QObject *parent = nullptr);
    virtual ~CognitiveBase();

    virtual void initialize();
    virtual void finalize();
    void set_deal_data_send_callback(sendata_callback _sendata_callback);
    void set_cgntvKeyword(const QString& _cgntvKeyword);
protected:

    const QJsonObject& getDefaultSettingsJo();
    void load_config_from_json(const QString& plugin_name);

    const QJsonObject& getCgntvKeyword();
protected:
    sendata_callback m_sendata_callback;
private:

    QJsonObject defaultSettingsJo;
    QJsonObject cgntvKeyword;

};




}



#endif // CognitiveIFFBASE_H
