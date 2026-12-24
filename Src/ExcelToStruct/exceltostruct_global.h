#pragma once

#include <QtCore/QGlobal.h>
//qglobal.h
#ifndef BUILD_STATIC
# if defined(EXCELTOSTRUCT_LIB)
#  define EXCELTOSTRUCT_EXPORT Q_DECL_EXPORT
# else
#  define EXCELTOSTRUCT_EXPORT Q_DECL_IMPORT
# endif
#else
# define EXCELTOSTRUCT_EXPORT
#endif