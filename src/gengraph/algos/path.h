#ifndef GENGRAPH_ALGOS_PATH_H
#define GENGRAPH_ALGOS_PATH_H


#include "../graph.h"


// chemin simple d'un graphe G
typedef struct {
  int n;  // nombre de sommets du chemin
  int *P; // liste ordonnée des sommets du chemin
  int *V; /* V[u]=i si le sommet u de G est le i-ème (i dans [0,G->n[)
             sommet du chemin (V[P[i]]=i), V[u]=-1 si u n'est dans le chemin */
  int **aux; // tableau auxiliaire utilisé (et géré) par NextPath()
} path;


path *new_path(graph const* G, int* L, int k);
void free_path(path* P);

int NextPath(graph const* G, path* P, int j);

void PrintPath(graph const* G, path const* P);


// Dans conflict.c
int PS1(graph* G, path* P, int version, int ps1xDataLen, int ps1xData[]);


#endif
