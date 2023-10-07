#ifndef GENGRAPH_GRAPHS_COMMON_H
#define GENGRAPH_GRAPHS_COMMON_H


#include "../util/query.h"
#include "decl.h"


#define TEST_n()     do { if(Q->n<1){ Q->n=0; return 0; } } while(false)
#define SET_n(X)     do { Q->n=(X); TEST_n(); } while(false)
#define RET_n(X)     do { Q->n=(X); if(Q->n<1) Q->n=0; return 0; } while(false)
#define RET_a(X)     do { Q->a=(X); return 0; } while(false)
#define RET_error(X) do { Q->error=(X); return 1; } while(false)

// Initialiser une structure utilisée pour optimiser les appels successifs à QUERY_ADJ
#define INIT_OPTIM(...) \
  do { \
    NALLOCO(struct optim, optim, { __VA_ARGS__ }); \
    Q->data = optim; \
  } while (false)

// Structure d'optimisation pour les graphes utilisant loaded()
struct loaded_optim {
  int prevI, curN; // Q->i précédent, voisin en cours (N pour « neighbor »)
};

// Structure d'optimisation pour les k-orientations
struct rep_optim {
  int k, rep[]; // rep est une matrice : rep[n][k], où rep[i][a] est la a-ième adjacence du sommet i
};

// Allouer un rep_optim, ou déclarer sa matrice
#define new_rep(n, k_) ((struct rep_optim *)CheckRealloc(NULL, 1 + (n) * (k_), sizeof(int)))
#define REP_MATRIX(data, name) int (* name)[((struct rep_optim *)(data))->k] = (void *)((struct rep_optim *)(data)).rep


// Fonctions auxiliaires
adjacency_t graphxyaux,
  graphopaux, graphopaux_unary_samev;


#endif
