#ifndef CWX_H
#define CWX_H


#include "misc.h"
#include "frame.h"


CFUNC void cwxEntry(int argc, char * argv[], int (* theMain)(int argc, char * argv[]));

#define cwxMAIN(func) \
   int main(int argc, char * argv[]) \
   { cwxEntry(argc, argv, func); }


#endif
