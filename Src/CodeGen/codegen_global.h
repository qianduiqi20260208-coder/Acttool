#pragma once

#include <QtCore/QGlobal.h>

#ifndef BUILD_STATIC
# if defined(CODEGEN_LIB)
#  define CODEGEN_EXPORT Q_DECL_EXPORT
# else
#  define CODEGEN_EXPORT Q_DECL_IMPORT
# endif
#else
# define CODEGEN_EXPORT
#endif
