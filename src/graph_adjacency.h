#ifndef GENGRAPH_GRAPH_ADJACENCY_H
#define GENGRAPH_GRAPH_ADJACENCY_H


#include "settings.h"
#include "util_graph.h"
#include "graph_ops.h"
#include "query_xy.h"


#define EULER_MASCHERONI 0.5772156649015328606 // sert pour func1()


// souvent utilisé dans les fonctions d'adjacence
#define TEST_n()     do { if(Q->n<1){ Q->n=0; return 0; } } while(false)
#define SET_n(X)     do { Q->n=(X); TEST_n(); } while(false)
#define RET_n(X)     do { Q->n=(X); if(Q->n<1) Q->n=0; return 0; } while(false)
#define RET_a(X)     do { Q->a=(X); return 0; } while(false)
#define RET_error(X) do { Q->error=(X); return 1; } while (false)


// codes pour la fonction SortInt()
enum {
  SORT_INC,     // tri croissant selon les valeurs
  SORT_DEC,     // tri décroissant selon les valeurs
  SORT_INC_RANK,// donne le rang des valeurs de T dans l'ordre croissant
  SORT_DEC_RANK,// donne le rang des valeurs de T dans l'ordre décroissant
  SORT_FREQv,   // donne la fréquence des valeurs de T
  SORT_FREQe,   // donne la fréquence des éléments de T
  SORT_INDEXi,  // donne l'indice des éléments de T dans l'ordre croissant
  SORT_INDEXe,  // donne les éléments de T dans l'ordre croissant
};


double Norme_dxy(query const* Q, double dx, double dy);
double dist_ij(query const* Q);

double distgone(query const* Q, int i, int p, int k, double w);

double func1(double k, void const* n);
double Minimize(double (*f)(double, void const*), void *info, double ax, double bx, double tol);


int NextPermutation(int* P, int n, int const *C);
int NextSet(int* S, int n, int k);
int NextArrangement(int* S, int* P, int n, int k);
int* NextPart(int* S, int n, int s, int* C);
int* NextIntPartition(int* S, int n, int* t);
int* RandomIntPartition(int* S, int n);

int SetCmp(int *T1, int *T2, int n1, int n2);
int SetSearch(int u, int const* T, int n, int sort);
int Binom(int n, int k);
int *SortInt(int* T, int* R, int n, int a, int* m, int code);


int free_pos(query* Q);

int adjacency_rep(query* Q);
int graph_rep(query* Q);
int free_rep(query* Q);

void name_vector(string S, const int* R, int n, cstring sep, cstring par, int d, cstring f);
void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d);


#endif
