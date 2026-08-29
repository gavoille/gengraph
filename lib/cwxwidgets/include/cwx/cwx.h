#ifndef CWX_H
#define CWX_H


#include "child.h"
#include "filename.h"
#include "frame.h"
#include "misc.h"
#include "process.h"
#include "thread.h"


DeclFunc(void, cwxEntry, (int argc; char * * argv; int (* theMain)(int argc, char * argv[]); void (* theEnd)(void)));

#define cwxMAIN(...) \
   int main(int argc, char * argv[]) \
   { call_func(cwxEntry, (argc, argv, __VA_ARGS__)); }


#endif
