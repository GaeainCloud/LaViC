#ifndef GENGINEFUNCCONTEXT_H
#define GENGINEFUNCCONTEXT_H

#include <QString>
#include <QHash>

namespace gng {

class GengineFuncContext
{
public:
    GengineFuncContext();

    static QString& engine_name(const quint64& ctxt_id);
    static void init_context_content(const quint64& ctxt_id,
                                     const QString &new_engine_name);

    static QByteArray& frame_in_hex(const quint64& index);
    static void update_frame_in_hex(const quint64 index, const QByteArray &new_frame_in_hex);

    quint64 mimo_context_id() const;
    void set_mimo_context_id(quint64 newMimo_context_id);
    static bool has_context_id(quint64 newMimo_context_id);

private:

    /**
     * @brief mimo_context_id_
     * current context id for Gengine Func MIMO
     */
    quint64 mimo_context_id_;

    enum ContextEnumIndex {

        ContextEnumIndexEngineName = 0,
        ContextEnumIndexFrameCache = 1

    };

    // cache frame in hex bin
    static QHash<quint64, std::tuple<QString, QByteArray>> context_contents_;

    static QByteArray frame_dummy_;
    static QString engine_name_dummy_;

};


}

#endif // GENGINEFUNCCONTEXT_H
