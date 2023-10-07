#ifndef GENGRAPH_UTIL_QUERY_H
#define GENGRAPH_UTIL_QUERY_H


#include "../query.h"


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
