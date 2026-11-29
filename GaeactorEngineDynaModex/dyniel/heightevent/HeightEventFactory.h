#ifndef HeightEventFACTORY_H
#define HeightEventFACTORY_H

#include <QObject>
#include "HeightEventPlugins.h"
#include <atomic>
#include "HeightEvent_export_globals.h"

namespace hgtevt {

class HeightEventBase;
class HeightEvent_EXPORT HeightEventFactory : public QObject
{
    Q_OBJECT
public:
    explicit HeightEventFactory(QObject *parent = nullptr);

    static HeightEventBase* build_heightevent_or_null(const QString& plugin_full_name);
    static HeightEventBase* build_heightvvent_default();
    static HeightEventBase* build_heightevent_by_index(const quint8& plugin_index);

    static void initialize();

private:

    static std::atomic_bool initialized_;
    static QMap<quint8, QString> plugin_index_plugin_name_mapping_;

};

}



#endif // HeightEventFACTORY_H
