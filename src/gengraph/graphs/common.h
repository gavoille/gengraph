#ifndef GENGRAPH_GRAPHS_COMMON_H
#define GENGRAPH_GRAPHS_COMMON_H


#include "../query.h"
#include "decl.h"


#define TEST_n()     do { if (Q->n<1) { Q->n=0; return 0; } } while (false)
#define SET_n(X)     do { Q->n=(X); TEST_n(); } while (false)
#define RET_n(X)     do { Q->n=(X); if(Q->n<1) Q->n=0; return 0; } while (false)
#define RET_a(X)     do { Q->a=(X); return 0; } while (false)
#define RET_error(X) do { Q->error=(X); return 1; } while (false)


// Initialiser une structure utilisée pour optimiser les appels successifs à QUERY_ADJ
#define INIT_OPTIM(...) \
  do { \
    NALLOCO(struct optim, optim, { __VA_ARGS__ }); \
    Q->data = optim; \
  } while (false)

// Structure d'optimisation pour les graphes utilisant stored()
struct stored_optim {
  int prevI, curN; // Q->i précédent, voisin en cours (N pour « neighbor »)
};

// Structure d'optimisation pour les k-orientations (voir graphaux_rep())
struct rep_optim {
  int i, a;     // pour QUERY_EDGE
  int k, rep[]; // rep est une matrice : rep[n][k], où rep[i][a] est la a-ième adjacence du sommet i
};

// Déclarer la matrice d'un rep_optim
#define REP_MATRIX(data, name) \
  int (* name)[abs(((struct rep_optim *)(data))->k)] = (void *)((struct rep_optim *)(data))->rep

// Allouer un nouveau rep_optim, le stocker dans Q->data et déclarer sa matrice
#define NEW_REP(Q, k, name) \
  Q->data = new_rep((Q)->n, k); \
  REP_MATRIX(Q->data, name)

inline struct rep_optim * new_rep(int n, int k)
{
  NALLOC(char, buf, sizeof(struct rep_optim) + n * abs(k) * sizeof(int));
  struct rep_optim * optim = (void *)buf;
  optim->i = 0;
  optim->a = -1;
  optim->k = k;
  return optim;
}


// Fonctions auxiliaires
query_methods graphaux_storefast;
int graphaux_rep(query * Q, struct rep_optim * optim);
query_methods graphxyaux;
query_methods opaux, opaux_unary_samev;
void opaux_stored_init(query * Q, bool transfer);
query_methods opaux_vassoc;

void SimplifyRep(bool directed, int n, int k, int rep[n][abs(k)]);
void TransferPropertiesToSubQ(query * Q, query * subQ);


#endif
