#ifndef AGENT_GLOBAL_H
#define AGENT_GLOBAL_H

#include <QtCore/qglobal.h>

#if defined(AGENT_LIBRARY)
#  define AGENT_EXPORT Q_DECL_EXPORT
#else
#  define AGENT_EXPORT Q_DECL_IMPORT
#endif

#endif // AGENT_GLOBAL_H
