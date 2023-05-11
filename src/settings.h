#ifndef GENGRAPH_SETTINGS_H
#define GENGRAPH_SETTINGS_H


#include "cli.h"
#include "graph.h"


typedef struct {
  int PVALUE;      /* =1 ssi on affiche la valeur du paramètre dans -filter */
  test *FTEST;     /* pour l'option -filter */
  double DELE;   /* proba de supprimer une arêtes */
  double DELV;   /* proba de supprimer un sommet */
  double REDIRECT; /* proba de rediriger une arête */
  int VERTEX0;  /* voisinage du sommet à afficher pour -format vertex */
  int SHIFT;     /* début de la numérotation des sommets */
  int PERMUTE;   /* vrai ssi -permute */
  int POS;       /* vrai ssi -pos */
  int FAST;      /* vrai ssi -fast */
  int CHECK;     /* vrai ssi option -check */
  int VARIANT;   /* variante de l'option -variant */
  int LABEL;     /* vrai ssi affiche les labels des sommets (-label) */
  int NORM;/* norme pour les graphes géométriques: L2 par défaut */
  int NORM_poly; /* nombre de cotés de la norme polygonale */
  int FORMAT; /* type de la sortie, par défaut le format standard */
  int HEADER;    /* par défaut pas de préambule, sinon HEADER=1 */
  int WIDTH;    /* nb maximum d'arêtes ou de sommets isolés affichés par ligne */
  unsigned SEED;   /* graîne du générateur aléatoire */
  cstring DOTFILTER; /* nom du filtre "dot" par défaut */
  cstring DOTSCALE; /* facteur d'échelle des points et arêtes du graphe (dot) */
  cstring DOTDIRTYPE; /* type d'orientation: forward, back, both, none (dot) */
  cstring DOTATTR; /* attribut via -dot attr "..." */
  string CAPTION; /* légende du graphe (dot) */

  cstring FILEXY;    /* nom de fichier des coordonnées */
  double BOXX,BOXY; /* pour le redimensionement: <0 signifie pas de redim. */
  double XMIN,YMIN,XMAX,YMAX; /* Bounding Box par défaut */
  int ROUND; /* arrondi de Q->xpos/Q->ypos à 10^-ROUND près */
  double XYnoiser,XYnoisep; /* paramètres pour -xy noise: <0 signifie pas de "noise" */
  int XYtype; /* type de génération des points, uniforme par défaut */
  int XYunique; /* =1 ssi on élimine les points doubles */
  int XYgrid; /* <>0 si on affiche une grille grisée */
  int XYpoly; /* nombre de cotés du polygone régulier pour -xy polygon */
  double XYratio; /* ratio pour les options -xy polar, circle, convex */
  int XYzero; /* =1 ssi il faut ajouter le point (0,0) en rouge pour le format dot */
  int XYborder; /* =1 ssi il faut ajouter un bord pour le format dot */
  int Xmesh,Ymesh; /* dimension de la grille pour l'option -xy mesh */
  double XYvsize; /* facteur d'échelle pour la taille des sommets dans F_dot */
  int XYseedk;  /* nombre de graînes pour génération des points */
  double XYpower; /* exposant pour la loi puissance de la génération des points */
  double *XSEED,*YSEED; /* tableaux de doubles pour les graînes */
  int XYsurfacesize; /* nombre de coutures de la surface pour les graphes géométriques */
  int XYsurface[SURFACEMAX]; /* signature de la surface */
  int LOADC; /* vrai ssi graphe "loadc file" */
  graph* GF;     /* graphe pour l'option -check */
  graph* FAMILY; /* graphe pour l'option -filter */
  int HASH; /* fonction de hashage par défaut */
  int VSIZE; /* code pour la taille des sommets */
  int VCOLOR; /* code pour la couleur les sommets */
} settings;


extern settings SETT;


#endif
