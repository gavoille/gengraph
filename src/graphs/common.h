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


// Fonctions utilisées par plusieurs autres.
// Elles devraient être supprimées : la factorisation doit être faite autrement.
int load(query* Q);
int gabriel(query* Q);


#endif
