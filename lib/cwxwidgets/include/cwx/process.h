#ifndef CWX_PROCESS_H
#define CWX_PROCESS_H


#include "common.h"


Struct(cwxProcessObj);

Struct(cwxProcess, {
   cwxProcessObj * obj;
   volatile bool isTerminated;
   volatile int terminationStatus;
});

DeclFunc(cwxProcess *, cwxProcess_create, (char const * const * argv; bool redirect));
DeclFunc(HM_InputStream *, cwxProcess_getInputStream, (cwxProcess * process));
DeclFunc(HM_OutputStream *, cwxProcess_getOutputStream, (cwxProcess * process));
DeclFunc(void, cwxProcess_detach, (cwxProcess * process));
DeclFunc(int, cwxProcess_waitForTermination, (cwxProcess * process));

#define cwxProcess_create(argv, ...) call_func(cwxProcess_create, (argv, __VA_ARGS__))
#define cwxProcess_getInputStream(process) call_func(cwxProcess_getInputStream, (process))
#define cwxProcess_getOutputStream(process) call_func(cwxProcess_getOutputStream, (process))
#define cwxProcess_detach(process) call_func(cwxProcess_detach, (process))
#define cwxProcess_waitForTermination(process) call_func(cwxProcess_waitForTermination, (process))


DeclFunc(bool, cwxShell, (char const * cmd));

#define cwxShell(...) call_func(cwxShell, (__VA_ARGS__))


#endif
