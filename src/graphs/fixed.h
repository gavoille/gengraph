#ifndef GENGRAPH_GRAPHS_FIXED_H
#define GENGRAPH_GRAPHS_FIXED_H


#include "common.h"


int GraphFromArray(query* Q, int const* T);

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
