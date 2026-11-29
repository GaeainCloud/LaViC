#ifndef TRIANGLE_GLOBAL_H
#define TRIANGLE_GLOBAL_H

#include <QtCore/qglobal.h>
#ifdef __cplusplus
extern "C" {
#endif
#if defined(TRIANGLE_LIBRARY)
#  define TRIANGLE_EXPORT Q_DECL_EXPORT
#else
#  define TRIANGLE_EXPORT Q_DECL_IMPORT
#endif
#ifdef __cplusplus
}
#endif

#endif // TRIANGLE_GLOBAL_H
