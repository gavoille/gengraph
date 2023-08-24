#ifndef GENGRAPH_GRAPHS_COMMON_H
#define GENGRAPH_GRAPHS_COMMON_H


#include "../util_query.h"


// Pour alkane()
enum {
  ALK_NOR,
  ALK_CYC,
  ALK_ISO,
  ALK_NEO,
  ALK_SEC,
  ALK_TER,
};


// Permet d'initialiser les structures utilisées pour optimiser les appels successifs à QUERY_ADJ
#define INIT_OPTIM(...) \
  do { \
    NALLOCO(struct optim, optim, { __VA_ARGS__ }); \
    Q->data = optim; \
  } while (false)

// Structure d'optimisation pour les graphes utilisant loaded()
struct loaded_optim {
  int prevI, curN; // Q->i précédent, voisin en cours (N pour « neighbor »)
};


// Fonctions auxiliaires
adjacency_t graphgeomaux,
  graphopaux, graphopaux_unary_samev;

// Fonction d'adjacence utilisée par plusieurs autres
adjacency_t loaded;


#endif
