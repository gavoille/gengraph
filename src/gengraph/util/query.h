#ifndef GENGRAPH_UTIL_QUERY_H
#define GENGRAPH_UTIL_QUERY_H


#include "../xy.h"


void QueryRandomChangePos(query * Q, int i, int j, long * lastEdge, int nPerEdge);

double Norme_dxy(query_xy const* xy, double dx, double dy);
double dist_pq(query_xy const* Qxy, point P, point Q);

// distance entre les points Q->xy->pos[Q->i] et Q->xy->pos[Q->j]
// selon Q->xy->norm
#define dist_ij(Q) dist_pq(Q->xy,Q->xy->pos[Q->i],Q->xy->pos[Q->j]) 

double distgone(query const* Q, int i, int p, int k, double w);

void name_vector(string S, int const* R, int n, cstring sep, cstring par, int d, cstring f);
void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d);

int NameOrNumber(string name, query * Q, int i);


#endif
