#include "GengineFuncContext.h"

QHash<quint64, std::tuple<QString, QByteArray>> gng::GengineFuncContext::context_contents_;

QByteArray gng::GengineFuncContext::frame_dummy_;
QString gng::GengineFuncContext::engine_name_dummy_;

namespace gng {

GengineFuncContext::GengineFuncContext()
{

}

QString& GengineFuncContext::engine_name(const quint64 &ctxt_id)
{
    if (context_contents_.contains(ctxt_id)) {
        return std::get<ContextEnumIndexEngineName>(context_contents_[ctxt_id]);
    } else {
        return engine_name_dummy_;
    }
}

void GengineFuncContext::init_context_content(const quint64 &ctxt_id,
                                              const QString &new_engine_name)
{
    if (!context_contents_.contains(ctxt_id)) {
        context_contents_.insert(ctxt_id, std::make_tuple(new_engine_name, QByteArray()));
    }
}

QByteArray &GengineFuncContext::frame_in_hex(const quint64 &ctxt_id)
{
    if (context_contents_.contains(ctxt_id)) {
        return std::get<ContextEnumIndexFrameCache>(context_contents_[ctxt_id]);
    } else {
        return frame_dummy_;
    }
}

void GengineFuncContext::update_frame_in_hex(const quint64 ctxt_id, const QByteArray &new_frame_in_hex)
{
    if (context_contents_.contains(ctxt_id)) {
        std::get<ContextEnumIndexFrameCache>(context_contents_[ctxt_id]) = new_frame_in_hex;
    }
}

quint64 GengineFuncContext::mimo_context_id() const
{
    return mimo_context_id_;
}

void GengineFuncContext::set_mimo_context_id(quint64 ctxt_id)
{
    mimo_context_id_ = ctxt_id;
}

bool GengineFuncContext::has_context_id(quint64 ctxt_id)
{
    return context_contents_.contains(ctxt_id);
}

}
