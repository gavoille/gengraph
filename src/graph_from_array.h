#ifndef GENGRAPH_GRAPH_FROM_ARRAY_H
#define GENGRAPH_GRAPH_FROM_ARRAY_H


#include "query.h"


/***********************************
           GRAPHES DÉFINIS
      À PARTIR D'UN TABLEAU FIXE
***********************************/


enum{
  GFA_END   = -1, // fin du graphe
  GFA_CUT   = -2, // fin d'une séquence
  GFA_PATH  = -3, // chemin de sommets consécutifs
  GFA_HAM   = -4, // cycle Hamiltonien
  GFA_STAR  = -5, // étoile
  GFA_WHEEL = -6, // camembert
};


int GraphFromArray(query* Q, const int* T);


#define GFA(name) \
  extern int const name ## _array[]; \
  inline int name(query* Q) { return GraphFromArray(Q, name ## _array); }
GFA(tutte)
GFA(icosahedron)
GFA(rdodecahedron)
GFA(herschel)
GFA(goldner_harary)
GFA(triplex)
GFA(jaws)
GFA(starfish)
GFA(fritsch)
GFA(soifer)
GFA(poussin)
GFA(errera)
GFA(kittell)
GFA(frucht)
GFA(moser)
GFA(markstrom)
GFA(robertson)
GFA(heawood4)
GFA(wiener_araya)
GFA(zamfirescu)
GFA(hatzel)
GFA(harborth)
GFA(doily)
GFA(cricket)
GFA(moth)
GFA(dart)
GFA(antenna)
GFA(suzuki)
GFA(bull)
GFA(hgraph)
GFA(rgraph)
#undef GFA


#endif
