#ifndef GENGRAPH_COMPUT_SETS_H
#define GENGRAPH_COMPUT_SETS_H


#include "../common.h"


bool NextPermutation(int* P, int n, int const *C);
bool NextSet(int* S, int n, int k);
bool NextArrangement(int* S, int* P, int n, int k);
int* NextPart(int* S, int n, int s, int* C);
int* NextIntPartition(int* S, int n, int* t);
int* RandomIntPartition(int* S, int n);


#endif
