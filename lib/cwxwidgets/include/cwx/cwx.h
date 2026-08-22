#ifndef CWX_H
#define CWX_H


#include "misc.h"
#include "frame.h"


DeclFunc(void, cwxEntry, (int argc; char * * argv; int (* theMain)(int argc, char * argv[]); void (* theEnd)(void)));

#define cwxMAIN(func, ...) \
   int main(int argc, char * argv[]) \
   { call_func(cwxEntry, (argc, argv, func, ## __VA_ARGS__)); }


#endif
