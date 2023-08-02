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


// Permet d'initialiser les structures utilisées pour optimiser les appels successifs à QUERY_ADJ
#define INIT_OPTIM(...) \
  do { \
    NALLOCO(struct optim, optim, { __VA_ARGS__ }); \
    Q->data = optim; \
  } while (false)

// Structure d'optimisation du graphe loaded()
struct loaded_optim {
  int prevI, curN; // Q->i précédent, voisin en cours (N pour « neighbor »)
};


// Fonctions auxiliaires
int graphopaux(query * Q);
int graphopaux_unary_samev(query * Q);


// Fonction d'adjacence utilisée par plusieurs autres (TODO : on devrait plutôt avoir une fonction auxiliaire)
adjacency_t gabriel;


#endif
