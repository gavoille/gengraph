#ifndef GENGRAPH_COMPUT_QUERY_H
#define GENGRAPH_COMPUT_QUERY_H


#include "../query.h"
#include "../xy.h"


void QueryRandomChangePos(query * Q, int i, int j, long * lastEdge, int nPerEdge);

double NormDxy(query_xy const* xy, double dx, double dy, double dz);
double dist_pq(query_xy const* Qxy, point P, point Q);

// distance entre les points Q->xy->pos[Q->i] et Q->xy->pos[Q->j]
// selon Q->xy->norm
#define dist_ij(Q) dist_pq(Q->xy,Q->xy->pos[Q->i],Q->xy->pos[Q->j]) 

double distgone(query const* Q, int i, int p, int k, double w);

void name_vector(char * S, int const* R, int n, char const * sep, char const * par, int d, char const * f);
void name_base(char * S, int u, int b, int n, char const * sep, char const * par, int d);


#endif
