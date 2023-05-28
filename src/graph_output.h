#ifndef GENGRAPH_GRAPH_OUTPUT_H
#define GENGRAPH_GRAPH_OUTPUT_H


#include "query.h"


#define GRAPH_PDF  "g.pdf"  // nom du graphe de sortie par défaut
#define GRAPH_HTML "g.html" // nom du graphe de sortie HTML par défaut

#define C32 32
/* Coefficient par lequel sont multipliées les coordonnées des points
   dans le cas des graphes géométriques et le format DOT. Plus la
   valeur est élevée, plus les sommets paraissent petits et les arêtes
   fines et longues */

extern double VSIZESTD, // taille standard des sommets
  VSIZEXY, // taille des sommets pour les graphes géométriques
  LEN; // longueur des arêtes avec dot neato


/* codes pour les formats de sortie possibles */
enum {
  F_standard,
  F_list,
  F_matrix,
  F_smatrix,
  F_dot,
  F_userdot,
  F_html,
  F_xy,
  F_no,
};


typedef struct { // pour définir une arête avec Out(i,j) sous le format F_userdot
  adjacency_t *adj; // nom de la fonction d'adjacence
  int i,j;          // dernière arête calculée par adj(i,j)
  void *ptr;        // informations permettant d'afficher le dessin de l'arête i-j
} userdot_data;

extern userdot_data USERDOT;



void Out(query* Q);


#endif
