#ifndef CWX_MISC_H
#define CWX_MISC_H


#include "common.h"


DeclFunc(int64_t, cwxGetUTCTime, ());
DeclFunc(int64_t, cwxGetUTCTimeMillis, ());

#define cwxGetUTCTime() call_func(cwxGetUTCTime, ())
#define cwxGetUTCTimeMillis() call_func(cwxGetUTCTimeMillis, ())


DeclFunc(void, cwxMilliSleep, (unsigned long ms));

#define cwxMilliSleep(ms) call_func(cwxMilliSleep, (ms))


Struct(cwxFrame);


DeclFunc(int, cwxMessageBox, (char const * title, * content; cwxFrame * parent));
#define cwxMessageBox(title, content, ...) call_func(cwxMessageBox, (title, content, __VA_ARGS__))


#endif
