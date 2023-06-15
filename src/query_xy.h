#ifndef GENGRAPH_QUERY_XY_H
#define GENGRAPH_QUERY_XY_H


#include "query.h"


// codes pour les normes et graphes géométriques
enum {
  NORM_FAIL,  // norme indéterminée
  NORM_L1,    // norme L1
  NORM_L2,    // norme L2
  NORM_LMAX,  // norme Lmax
  NORM_LMIN,  // norme Lmin
  NORM_POLY,  // norme polygonale
  NORM_HYPER, // norme hyperbolique
};

/*
  Codes pour la variable XYtype indiquant le type de
  distribution/génération des points (pos) des graphes
  géométriques.
*/
enum {
  XY_NONE = 0, // ne pas modifier le paramètre
  XY_FILE,     // points lus à partir d'un fichier
  XY_UNIF,     // points selon une loi uniforme
  XY_PLAW,     // points selon une loi en puissance
  XY_PERM,     // points selon une permutation 𝜋, (i,𝜋(i))
  XY_MESH,     // points sur une grille Xmesh x Ymesh
  XY_CIRCLE,   // points aléatoires sur un cercle de rayon 1
  XY_CYCLE,    // points réguliers sur un cercle de rayon 1
  XY_RPOLY,    // points aléatoire dans un polygone convexe régulier
  XY_DISK,     // points dans le disque unité triés selon l'angle
  XY_HYPER,    // points selon une loi en puissance dans le disque unité
  XY_CONVEX,   // points dans le disque en position convexe
  XY_CONVEX2,  // variante de XY_CONVEX
  XY_USER,     // points définis par la fonction d'adjacence
};


double PosAspect(query const* Q);
int InitXY(query* Q);


#endif
