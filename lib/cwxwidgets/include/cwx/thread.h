#ifndef CWX_THREAD_H
#define CWX_THREAD_H


#include "common.h"


Struct(cwxThread);

DeclFunc(cwxThread *, cwxThread_create, (void * (* func)(void * arg); void * arg));
DeclFunc(bool, cwxThread_join, (cwxThread * thread; void * * ret));

#define cwxThread_create(func, ...) call_func(cwxThread_create, (func, __VA_ARGS__))
#define cwxThread_join(thread, ...) call_func(cwxThread_join, (thread, __VA_ARGS__))


#endif
