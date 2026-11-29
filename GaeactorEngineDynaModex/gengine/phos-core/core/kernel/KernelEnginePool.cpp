#include "KernelEnginePool.h"

QMap<QString, aos::FrameEngineCore*> aos::KernelEnginePool::engine_map_by_keyed_name_;
QMap<QString, QString> aos::KernelEnginePool::engines_keyed_vs_canonical_name_map_;
//aos::KernelEnginePool *aos::KernelEnginePool::m_instance = nullptr;

//std::unique_ptr<aos::KernelEnginePool> aos::KernelEnginePool::m_instance;
//std::once_flag aos::KernelEnginePool::m_onceFlag;

aos::KernelEnginePool *aos::KernelEnginePool::instance() {
    static KernelEnginePool* instance = new KernelEnginePool;
    return instance;
}

aos::FrameEngineCore *aos::KernelEnginePool::engine_or_null(QString engine_keyed_name)
{
    if (engine_keyed_name.trimmed().isEmpty()) return nullptr;
    if (aos::KernelEnginePool::engine_map_by_keyed_name_.contains(engine_keyed_name)) {
        return aos::KernelEnginePool::engine_map_by_keyed_name_.value(engine_keyed_name);
    } else {
        return nullptr;
    }
}

QStringList aos::KernelEnginePool::engine_keyed_names() const
{
    return aos::KernelEnginePool::engine_map_by_keyed_name_.keys();
}

void aos::KernelEnginePool::upsert_engine(aos::FrameEngineCore *engine)
{
    if (engine == nullptr) return;
    if (engine->keyed_name().trimmed().isEmpty()) {
        return;
    }
    const auto engine_keyed_name = engine->keyed_name();
    //如果要覆盖引擎，则首先释放旧的引擎，避免内存泄漏
    if (aos::KernelEnginePool::engine_map_by_keyed_name_.contains(engine_keyed_name)) {
        auto engine_old = aos::KernelEnginePool::engine_map_by_keyed_name_.value(engine_keyed_name);
        if (engine_old == engine) {
            // 二次加入的engine直接返回
            return;
        }
        engine_old->deleteLater();
    }
    // 以引擎名称新增或覆盖引擎数据
    aos::KernelEnginePool::engine_map_by_keyed_name_.insert(engine_keyed_name, engine);
    // canonical name might be empty, only works for kernel mode
    aos::KernelEnginePool::engines_keyed_vs_canonical_name_map_.insert(engine_keyed_name, engine->canonical_name());
}

bool aos::KernelEnginePool::is_engine(QString engine_keyed_name)
{
    return aos::KernelEnginePool::engine_map_by_keyed_name_.contains(engine_keyed_name);
}

QMap<QString, QString> aos::KernelEnginePool::canonical_engines_map()
{
    return aos::KernelEnginePool::engines_keyed_vs_canonical_name_map_;
}

QString aos::KernelEnginePool::canonical_engine_name(QString engine_keyed_name)
{
    if (this->engines_keyed_vs_canonical_name_map_.contains(engine_keyed_name)) {
        return this->engines_keyed_vs_canonical_name_map_.value(engine_keyed_name);
    } else {
        return aos::EMPTY_STR;
    }
}

void aos::KernelEnginePool::delete_engine(const QString engine_keyed_name)
{
    aos::FrameEngineCore * engine = engine_or_null(engine_keyed_name);
    if (engine != nullptr) {
        aos::KernelEnginePool::engine_map_by_keyed_name_.remove(engine_keyed_name);
        aos::KernelEnginePool::engines_keyed_vs_canonical_name_map_.remove(engine_keyed_name);
        engine->deleteLater();
    }
}

void aos::KernelEnginePool::purge()
{
    auto engine_keyed_names = this->engine_keyed_names();
    for (auto engine_keyed_name : engine_keyed_names) {
        delete_engine(engine_keyed_name);
    }
}

aos::FrameEngineCore *aos::KernelEnginePool::load_engine(const QString& engine_path)
{
    QJsonObject engine_jo = aos::AosKernelCommon::read_json_file_object(engine_path);

    QString engine_keyed_name;
    qint64 timestamp_of_lastmodified;
    aos::FrameEngineCore::preload_keyed_name(engine_jo,
                                             engine_keyed_name,
                                             timestamp_of_lastmodified);
    auto engine_canonical_name = aos::AosKernelCommon::get_canonical_name(engine_path, aos::engine_file_ext);

    auto engine = aos::KernelEnginePool::instance()->engine_or_null(engine_keyed_name);
    if (engine == nullptr) {
        auto e = new aos::FrameEngineCore(qApp);
        e->from_json(engine_jo);
        e->set_canonical_name(engine_canonical_name);
        // upsert engine
        this->upsert_engine(e);
        return e;
    } else if (timestamp_of_lastmodified > engine->timestamp_of_lastmodified()) {
        aos::KernelEnginePool::instance()->delete_engine(engine_keyed_name);
        auto e = new aos::FrameEngineCore(qApp);
        e->from_json(engine_jo);
        e->set_canonical_name(engine_canonical_name);
        // upsert engine
        this->upsert_engine(e);
        return e;
    } else {
        return engine;
    }
}

aos::FrameEngineCore* aos::KernelEnginePool::load_engine_by_engine_keyed_name(const QString &engine_keyed_name)
{
    // get and load engine if engine not load
    auto enginepaths = aos::AosKernelCommon::get_engine_paths_by_engine_keyed_name(engine_keyed_name);
    if (enginepaths.size() == 1) {
        auto enginepath = enginepaths.at(0);
        load_engine(enginepath);
    }
    return this->engine_or_null(engine_keyed_name);
}

//aos::KernelEnginePool::KernelEnginePool()
//    : QObject (qApp)
//{

//}
