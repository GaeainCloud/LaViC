#ifndef KERNELENGINEPOOL_H
#define KERNELENGINEPOOL_H

#include <QObject>
#include "AosKernelCommon.h"
#include "definitions/FrameEngineCore.h"
#include <memory>
#include <mutex>
#include "aosk_core_export_global.h"

namespace aos {

/**
 *
 * @brief The KernelEnginePool class
 * 内核引擎池，所有的报文引擎都定义在此，作为全局单例存在
 *
 */
class AOS_KERNEL_CORE_EXPORT KernelEnginePool {
public:

    static KernelEnginePool* instance();
    aos::FrameEngineCore* engine_or_null(QString engine_keyed_name);
    QStringList engine_keyed_names() const;

    /**
     * @brief upsert_engine, 覆盖增加报文引擎
     * @param engine
     */
    void upsert_engine(aos::FrameEngineCore* engine);
    bool is_engine(QString engine_keyed_name);
    QMap<QString, QString> canonical_engines_map();
    QString canonical_engine_name(QString engine_keyed_name);
    void delete_engine(const QString engine_keyed_name);
    void purge();

    /**
     * @brief load_latest_engine
     * 根据引擎配置文件中的关键字名称和上次修改时间戳判断如何加载最新的引擎实例
     * @param engine_path 引擎配置文件完整路径
     * @return engine instance, 如果引擎存在则直接从引擎单例池中提取engine实例，否则新建engine实例
     */
    aos::FrameEngineCore* load_engine(const QString& engine_path);

    /**
     * @brief load_engine_by_path
     * @param engine_keyed_name，通过engine_keyed_name构建engine_path后，调用load_engine API
     * @return engine instance, 如果引擎存在则直接从引擎单例池中提取engine实例，否则新建engine实例
     */
    aos::FrameEngineCore* load_engine_by_engine_keyed_name(const QString& engine_keyed_name);

private:
    KernelEnginePool()= default;
    ~KernelEnginePool()= default;
    KernelEnginePool(const KernelEnginePool&)= delete;
    KernelEnginePool& operator=(const KernelEnginePool&)= delete;
private:
    // engine keyed name --> aos::FrameEngineCore*
    static QMap<QString, aos::FrameEngineCore*> engine_map_by_keyed_name_;

    // engine keyed name --> engine canonical name
    static QMap<QString, QString> engines_keyed_vs_canonical_name_map_;
};

}



#endif // KERNELENGINEPOOL_H
