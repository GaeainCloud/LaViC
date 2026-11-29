#include "InstanceListItem.h"
#include "InstagentGlobals.h"

aos::InstanceListItem::InstanceListItem(QObject *parent)
    : QObject(parent)
    , location(KNL_IR_LOC_NTV)
{

}

void aos::InstanceListItem::from_json(const QJsonObject& jo)
{
    this->insname = jo[aos::instree_insname].toString();
    this->idsn = jo[aos::instree_idsn].toString();
    this->knlmd = static_cast<quint16>(jo[aos::instree_knlmd].toInt());
    this->freq = jo[aos::instree_freq].toDouble();
    this->ks0 = jo[aos::instree_ks0].toObject();
    this->pid = static_cast<qint64>(jo[aos::instree_pid].toInt());
    this->urls = jo[aos::instree_urls].toVariant().toStringList();
    this->status = static_cast<aos::KernelInstStatus>(jo[aos::instree_status].toInt());
    this->is_poisoned = jo[aos::instree_poisoned].toBool();
    this->client_pointer = jo[aos::instree_client].toString();
    // KERNEL_STATUS_TO_HEARTBEAT_STEP 13
    this->fnwk_status_overall = static_cast<aos::KernelFnwkConnOverallStatus>(jo[aos::instree_firmnetwork_status].toInt());
    this->physical_heartbeat = static_cast<aos::KernelInfoHeartbeatStatus>(jo[aos::instree_heartbeat_status].toInt());
    this->location = static_cast<aos::KernelInstanceRunningLocation>(jo[aos::instree_location].toInt(KNL_IR_LOC_NTV));
    this->kinfo_ = jo[aos::instree_kinfo].toObject();
}

void aos::InstanceListItem::to_json(QJsonObject &tjo)
{
    QJsonObject jo;
    jo[aos::instree_insname] = this->insname;
    jo[aos::instree_idsn] = this->idsn;
    jo[aos::instree_knlmd] = static_cast<int>(this->knlmd);
    jo[aos::instree_freq] = this->freq;
    jo[aos::instree_ks0] = this->ks0;
    jo[aos::instree_pid] = static_cast<int>(this->pid);
    jo[aos::instree_urls] = QJsonArray::fromStringList(this->urls);
    jo[aos::instree_status] = this->status;
    jo[aos::instree_poisoned] = this->is_poisoned;
    jo[aos::instree_client] = this->client_pointer;

    // KERNEL_STATUS_TO_HEARTBEAT_STEP 14
    jo[aos::instree_firmnetwork_status] = this->fnwk_status_overall;
    jo[aos::instree_heartbeat_status] = this->physical_heartbeat;
    jo[aos::instree_location] = this->location;
    jo[aos::instree_kinfo] = this->kinfo_;
    tjo = jo;
}

void aos::InstanceListItem::purge_cfgvars_in_json(QJsonObject &jo)
{
    if (jo.contains(aos::kernel_configvars)) {
        jo[aos::kernel_configvars] = QJsonArray();
    }
}

aos::InstanceRootItem::InstanceRootItem(QObject *parent)
    : QObject(parent)
{
}

aos::InstanceRootItem::~InstanceRootItem()
{
    DELETELATER_CONTAINER_MAP(this->items_)
}

void aos::InstanceRootItem::from_json(const QJsonObject& jo)
{
    this->kkey_ = jo[aos::instree_kkey].toString();
    this->basename_ = jo[aos::instree_basename].toString();
    this->kpath_ = jo[aos::instree_kpath].toString();
    this->kinfo_ = jo[aos::instree_kinfo].toObject();
    this->cfgvardefs_ = jo[aos::instree_kcfgvds].toArray();
    DELETELATER_CONTAINER_MAP(this->items_);
    this->items_.clear();
    auto itemja = jo[aos::instree_items].toArray();
    for (auto iij = 0; iij < itemja.size(); ++iij) {
        auto itemjo = itemja[iij].toObject();
        auto item = new InstanceListItem(nullptr);
        item->from_json(itemjo);
        this->add_item(item);
    }
}

void aos::InstanceRootItem::to_json(QJsonObject &jo)
{
    jo[aos::instree_kkey] = this->kkey_;
    jo[aos::instree_basename] = this->basename_;
    jo[aos::instree_kpath] = this->kpath();
    jo[aos::instree_kinfo] = this->kinfo();
    jo[aos::instree_kcfgvds] = this->cfgvardefs();
    QJsonArray itemja;
    for (auto item : this->items_) {
        QJsonObject itemjo;
        item->to_json(itemjo);
        itemja.append(itemjo);
    }
    jo[aos::instree_items] = itemja;
}

void aos::InstanceRootItem::purge_cfgvars_in_json(QJsonObject &tree_jo)
{
    // purge instree_kcfgvds
    if (tree_jo.contains(aos::instree_kcfgvds) && tree_jo[aos::instree_kcfgvds].isArray()) {
        tree_jo[aos::instree_kcfgvds] = QJsonArray();
    }
    if (tree_jo.contains(aos::instree_items) && tree_jo[aos::instree_items].isArray()) {
        auto tree_items = tree_jo[aos::instree_items].toArray();
        if (!tree_items.isEmpty()) {
            for (auto iti = 0, nti = tree_items.size(); iti < nti; ++iti) {
                auto tree_item_jo = tree_items[iti].toObject();
                if (tree_item_jo.contains(aos::instree_ks0)) {
                    auto ks0jo = tree_item_jo[aos::instree_ks0].toObject();
                    aos::InstanceListItem::purge_cfgvars_in_json(ks0jo);
                    tree_item_jo[aos::instree_ks0] = ks0jo;
                }
                tree_items[iti] = tree_item_jo;
            }
            tree_jo[aos::instree_items] = tree_items;
        }
    }
}

void aos::InstanceRootItem::add_item(aos::InstanceListItem *item)
{
    if (!items_.contains(item->idsn)) {
        items_.insert(item->idsn, item);
    }
}

aos::InstanceListItem *aos::InstanceRootItem::item_or_null(const QString &idsn)
{
    if (this->items_.contains(idsn)) {
        return this->items_[idsn];
    } else {
        return nullptr;
    }
}

void aos::InstanceRootItem::delete_item(const QString& idsn)
{
    if (this->items_.contains(idsn)) {
        this->items_[idsn]->deleteLater();
        this->items_.remove(idsn);
    }
}

void aos::InstanceRootItem::merge_another_rootitem(aos::InstanceRootItem *ritem, qint64 timestamp)
{
    if (ritem == nullptr) return;
    if (ritem->kkey() != this->kkey()) return;
    for (auto item : ritem->items()) {
        auto idsn = item->idsn;
        QJsonObject itemjo;
        item->to_json(itemjo);
        if (!this->items_.contains(idsn)) {
            // deep copy to avoid wild pointer
            auto item0 = new aos::InstanceListItem(this);
            item0->from_json(itemjo);
            item0->update_stamp_ = timestamp;
            this->add_item(item0);
        } else {
            // temporary variable
//            auto item0 = aos::InstanceListItem(this);
//            item0.from_json(itemjo);
            this->items_[idsn]->from_json(itemjo);
            this->items_[idsn]->update_stamp_ = timestamp;
//            this->items_[idsn]->freq = item0.freq;
        }
    }
}

void aos::InstanceRootItem::update_item_locations(aos::KernelInstanceRunningLocation location)
{
    for (auto item : this->items_) {
        item->location = location;
    }
}

void aos::InstanceRootItem::update_item_hostips(const QString &hostip)
{
    for (auto item : this->items_) {
        for (auto iu = 0, nu = item->urls.size(); iu < nu; ++iu) {
            auto url = item->urls[iu];
            if(url.contains("127.0.0.1"))
            {
                auto u = QUrl(url);
                u.setHost(hostip);
                item->urls[iu] = u.toString();
                item->location = aos::KNL_IR_LOC_LAN;
            }
        }
    }
}

void aos::InstanceRootItem::update_kpath_to_adapt_local_installer()
{
    auto kpath0 = this->kpath();
    auto kpath = this->kpath();
    if (!QFileInfo::exists(kpath)) {

        auto dirseg_inst = QString("installer");
        auto dirseg_inst_knls = QString("%1/kernels").arg(dirseg_inst);
        auto index_inst_knls = kpath0.indexOf(dirseg_inst_knls);
        auto kpath00 = kpath0;
        auto kpath_suffix = kpath00.remove(0, index_inst_knls + dirseg_inst.size());
        kpath = QString("%1/%2")
                    .arg(aos::AosKernelCommon::get_installer_dir())
                    .arg(kpath_suffix);

        if (QFileInfo::exists(kpath)) {
            this->set_kpath(kpath);
        }

    }
}

void aos::InstanceRootItem::purge_outdated(qint64 stamp)
{
    for (auto it = this->items_.begin(); it != this->items_.end();) {
        if (it.value()->update_stamp_ < stamp) {
            it.value()->deleteLater();
            // 返回删除元素后面的那个元素
            // https://stackoverflow.com/questions/11689465/how-to-remove-values-from-a-qmap
            it = this->items_.erase(it);
        }
        else{
            ++it;
        }
    }
}

bool aos::InstanceRootItem::has_item(const QString &iicode)
{
    return this->items_.contains(iicode);
}

QString aos::InstanceRootItem::basename() const
{
    return basename_;
}

void aos::InstanceRootItem::set_basename(const QString &basename)
{
    basename_ = basename;
}

QMap<QString, aos::InstanceListItem *> aos::InstanceRootItem::items() const
{
    return items_;
}

QString aos::InstanceRootItem::kpath() const
{
    return kpath_;
}

void aos::InstanceRootItem::set_kpath(const QString &kpath)
{
    kpath_ = kpath;
}

QJsonArray aos::InstanceRootItem::cfgvardefs() const
{
    return cfgvardefs_;
}

void aos::InstanceRootItem::set_cfgvardefs(const QJsonArray &cfgvardefs)
{
    cfgvardefs_ = cfgvardefs;
}

int aos::InstanceRootItem::num_of_items_of_status(aos::KernelInstStatus filter)
{
    if (filter == aos::INSSTA_UNDEF) {
        return this->items_.size();
    } else {
        auto result = 0;
        for (auto i : this->items_) {
            if (i->status == filter) {
                result++;
            }
        }
        return result;
    }
}

void aos::InstanceRootItem::update_items_host(const QString &host)
{
    for(auto item: items_){
        auto urls = item->urls;
        for(int i = 0, si = urls.size(); i < si; i++){
            auto port = urls[i].split(aos::kernel_sensing_media_driving_state_key_val).last();
            auto nurl = host + aos::kernel_sensing_media_driving_state_key_val + port;
            urls[i] = nurl;
        }
        item->urls = urls;
    }
}

QJsonObject aos::InstanceRootItem::kinfo() const
{
    return kinfo_;
}

void aos::InstanceRootItem::set_kinfo(const QJsonObject &kinfo)
{
    kinfo_ = kinfo;
}

QString aos::InstanceRootItem::kkey() const
{
    return kkey_;
}

void aos::InstanceRootItem::set_kkey(const QString &kkey)
{
    kkey_ = kkey;
}
