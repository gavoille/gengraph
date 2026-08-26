#ifndef CWX_FILENAME_H
#define CWX_FILENAME_H


#include "common.h"


DeclFunc(char *, cwxCreateTempFilePath, (char const * prefix, * suffix));
DeclFunc(char *, cwxMakePathAbsolute, (char const * path));

#define cwxCreateTempFilePath(prefix, ...) call_func(cwxCreateTempFilePath, (prefix, __VA_ARGS__))
#define cwxMakePathAbsolute(path) call_func(cwxMakePathAbsolute, (path))


#endif
