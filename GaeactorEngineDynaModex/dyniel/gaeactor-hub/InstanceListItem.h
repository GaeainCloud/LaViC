#ifndef INSTANCELISTITEM_H
#define INSTANCELISTITEM_H

#include "AosKernelCommon.h"

namespace aos {

class InstanceRootItem;
/**
 * @brief The InstanceListItem class
 * 返回给InstanceStage前端的树结构叶子节点DTO
 */
class InstanceListItem : public QObject
{
    Q_OBJECT
public:
    explicit InstanceListItem(QObject *parent = nullptr);
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    static void purge_cfgvars_in_json(QJsonObject& jo);

    // 更新时间戳
    qint64                                  update_stamp_ = QDateTime::currentMSecsSinceEpoch();

    QString                                 insname;            // kernel instance name
    aos::KernelInstanceSerialNumber         idsn;               // kernel instance id serial number
    QString                                 timestamp;          //

    QJsonObject                             ks0;                // kernel initial state (cfgvars inside)
    qint64                                  pid;                // kernel process id
    QStringList                             urls;               // kernel connection urls
    aos::KernelInstStatus                   status;             // kernel current status
    bool                                    is_poisoned;        // kernel poisoned status
    QString                                 client_pointer;     // client pointer string

    // KERNEL_STATUS_TO_HEARTBEAT_STEP 7
    quint16                                 knlmd;              // kernel mode
    double                                  freq;               // kernel frequency
    KernelFnwkConnOverallStatus             fnwk_status_overall;// firmnetwork status overall connection
    KernelInstanceRunningLocation           location;           // kernel instance running location,
                                                                // native as localhost by default
    KernelInfoHeartbeatStatus               physical_heartbeat; // physical heartbeat signal
    QJsonObject                             kinfo_;         // kernel info
};

/**
 * @brief The InstanceRootItem class
 * 返回给InstanceStage前端的树结构根节点DTO
 */
class InstanceRootItem : public QObject
{
    Q_OBJECT
public:
    explicit InstanceRootItem(QObject *parent = nullptr);
    virtual ~InstanceRootItem();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    static void purge_cfgvars_in_json(QJsonObject& jo);

    // 叶子节点操作
    void add_item(aos::InstanceListItem* item_or_null);
    aos::InstanceListItem* item_or_null(const QString& idsn);
    void delete_item(const QString& idsn);
    void merge_another_rootitem(aos::InstanceRootItem* item, qint64 timestamp);

    void update_item_locations(KernelInstanceRunningLocation location);
    void update_item_hostips(const QString& hostip);
    void update_kpath_to_adapt_local_installer();

    /**
     * @brief purge_outdated
     * purge outdated items (timestamp less than input `stamp`) under the root item
     * @param stamp
     */
    void purge_outdated(qint64 stamp);

    bool has_item(const QString& iicode);

    QString kkey() const;
    void set_kkey(const QString &kkey);

    QString basename() const;
    void set_basename(const QString &basename);

    QMap<QString, InstanceListItem *> items() const;

    QString kpath() const;
    void set_kpath(const QString &kpath);

    QJsonObject kinfo() const;
    void set_kinfo(const QJsonObject &kinfo);

    QJsonArray cfgvardefs() const;
    void set_cfgvardefs(const QJsonArray &cfgvardefs);

    int num_of_items_of_status(aos::KernelInstStatus filter = aos::INSSTA_UNDEF);

    // lcy
    void update_items_host(const QString& host);
private:

    QString                             kkey_;          // kernel key
    QString                             kpath_;         // kernel_path
    QJsonObject                         kinfo_;         // kernel info
    QJsonArray                          cfgvardefs_;    // kernel config vardefs
    QString                             basename_;      // basename
    QMap<QString, InstanceListItem*>    items_;         // idsn --> instance list item

};

}


#endif // INSTANCELISTITEM_H
