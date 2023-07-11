#ifndef GENGRAPH_GRAPHS_COMMON_H
#define GENGRAPH_GRAPHS_COMMON_H


#include "../query.h"


// Pour alkane()
enum {
  ALK_NOR,
  ALK_CYC,
  ALK_ISO,
  ALK_NEO,
  ALK_SEC,
  ALK_TER,
};


// Fonctions d'adjacence utilisées de façon éparpillée par plusieurs autres.
// Ce serait mieux de factoriser autrement.
int load(query* Q);
int gabriel(query* Q);


#endif
