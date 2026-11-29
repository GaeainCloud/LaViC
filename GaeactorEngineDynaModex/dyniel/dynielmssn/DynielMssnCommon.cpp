#include "DynielMssnCommon.h"

QJsonArray dynmssn::CommonHelpers::stringlist2jsonarray(const QStringList& s) {
    QJsonArray ja;
    for (auto i = 0, n = s.size(); i < n; ++i) {
        ja[i] = s.at(i);
    }
    return ja;
}

QStringList dynmssn::CommonHelpers::jsonarray2stringlist(const QJsonArray &ja)
{
    QStringList list;
    for (auto i = 0, n = ja.size(); i < n; ++i) {
        auto s = ja[i].toString();
        list.append(s);
    }
    return list;
}
