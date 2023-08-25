#ifndef UTIL_QUERY_H
#define UTIL_QUERY_H


#include "../query.h"


// souvent utilisé dans les fonctions d'adjacence
#define TEST_n()     do { if(Q->n<1){ Q->n=0; return 0; } } while(false)
#define SET_n(X)     do { Q->n=(X); TEST_n(); } while(false)
#define RET_n(X)     do { Q->n=(X); if(Q->n<1) Q->n=0; return 0; } while(false)
#define RET_a(X)     do { Q->a=(X); return 0; } while(false)
#define RET_error(X) do { Q->error=(X); return 1; } while (false)


double Norme_dxy(query const* Q, double dx, double dy);
double dist_ij(query const* Q);

double distgone(query const* Q, int i, int p, int k, double w);

int free_pos(query* Q);

int adjacency_rep(query* Q);
int graph_rep(query* Q);
int free_rep(query* Q);

void name_vector(string S, int const* R, int n, cstring sep, cstring par, int d, cstring f);
void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d);


#endif
