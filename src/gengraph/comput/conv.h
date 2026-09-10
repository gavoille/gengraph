#ifndef GENGRAPH_COMPUT_CONV_H
#define GENGRAPH_COMPUT_CONV_H


#include "../graph.h"


graph * Matrix2Graph(int n, bool M[n][n]);
bool * Graph2Matrix(graph const * G);
graph * Edges2Graph(int nbNodes, int nbEdges, couple const * edges);
couple * Graph2Edges(graph * G);


#endif
