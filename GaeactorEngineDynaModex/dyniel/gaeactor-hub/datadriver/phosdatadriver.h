#ifndef PHOSDATADRIVER_H
#define PHOSDATADRIVER_H
#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "../InsbookCtrlPacket.h"
#include "../InstanceListItem.h"
#include "basedatadriver.h"
class TransTool;
class KlusterWebSocketClient;

struct tagKernelInfo
{
    QString insname;
    QString idsn;
    QString entitysig;
    QJsonObject itemjo;
    QJsonArray urls;
    tagKernelInfo()
    {
    }
};

class PhosDataDriver:public BaseDataDriver
{
    Q_OBJECT
public:
    PhosDataDriver(uint64_t _id, const QString &idsn, TransTool *pTransTool, QObject *parent = nullptr);
    virtual ~PhosDataDriver();

    virtual void eventDataDealCallback(const EVENT_KEY_TYPE &eventtitle,
                                       const tagEventItem &tagEventItm);
    void init(tagKernelInfo &kernelInfo);

    void slot_deal_aos_data(const QString& txtmsg);
    void deal_close_aos_slot();
    void deal_connected_aos_slot();
    KlusterWebSocketClient *pKlusterWebSocketClient() const;
    QString idsn() const;
private:
    TransTool *m_pTransTool;


    tagKernelInfo m_tagKernelInfo;

    KlusterWebSocketClient* m_pKlusterWebSocketClient;
};
#endif // PHOSDATADRIVER_H
