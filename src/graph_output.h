#ifndef GENGRAPH_GRAPH_OUTPUT_H
#define GENGRAPH_GRAPH_OUTPUT_H


#include "query.h"


/* constantes pour le format dot et l'option -visu */

extern double VSIZESTD, // taille standard des sommets
  VSIZEXY, // taille des sommets pour les graphes géométriques
  LEN; // longueur des arêtes avec dot neato

#define URL_vis_js1  "vis.min.js"
#define URL_vis_js2  "https://cdnjs.cloudflare.com/ajax/libs/vis/4.21.0/vis.min.js"
#define URL_vis_css1 "vis.min.css"
#define URL_vis_css2 "https://cdnjs.cloudflare.com/ajax/libs/vis/4.21.0/vis.min.css"
#define GRAPH_PDF  "g.pdf"  // nom du graphe de sortie par défaut
#define GRAPH_HTML "g.html" // nom du graphe de sortie html par défaut
#define VSIZEK 5.5 // rapport entre taille max et min des sommets (-vsize)
#define C32 32
/* Coefficient par lequel sont multipliées les coordonnées des points
   dans le cas des graphes géométriques et le format DOT. Plus la
   valeur est élevée, plus les sommets paraissent petits et les arêtes
   fines et longues */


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
  adjacence *adj; // nom de la fonction d'adjacence
  int i,j;        // dernière arête calculée par adj(i,j)
  void *ptr;      // informations permettant d'afficher le dessin de l'arête i-j
} userdot_data;

extern userdot_data USERDOT;


#endif
