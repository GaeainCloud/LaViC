#ifndef DYNIELMSSNCOMMON_H
#define DYNIELMSSNCOMMON_H

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace dynmssn {

struct DynielMssnConfig {
    const QString serverPort = "serverPort";
    const QString tickMinInterval = "tickMinInterval";
};

template <typename K, typename V>
class OrderedMap {
   public:
    QList<K> keys_ordered() { return ordered_; }

    void insert(const K& k, const V& v) {
        if (!ordered_.contains(k)) {
            ordered_.append(k);
            map_.insert(k, v);
        }
    }

    void remove(const K& k) {
        if (ordered_.contains(k)) {
            ordered_.removeAll(k);
            map_.remove(k);
        }
    }

    V& value(const K& k, bool& ok) {
        if (ordered_.contains(k)) {
            ok = true;
            return map_[k];
        } else {
            ok = false;
            return dummy_;
        }
    }

   private:
    QList<K>    ordered_;
    QHash<K, V> map_;
    V           dummy_;
};

class CommonHelpers {
   public:
    static QStringList jsonarray2stringlist(const QJsonArray& ja);
    static QJsonArray  stringlist2jsonarray(const QStringList& s);

};

}   // namespace dynmssn

#endif   // DYNIELMSSNCOMMON_H
