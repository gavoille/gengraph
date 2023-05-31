#ifndef GENGRAPH_SETTINGS_H
#define GENGRAPH_SETTINGS_H


#include "graph.h"


typedef struct {
  double dele;   // proba de supprimer une arête
  double delv;   // proba de supprimer un sommet
  double redirect; // proba de rediriger une arête
  int vertex0;   // voisinage du sommet à afficher pour -format vertex
  int shift;     // début de la numérotation des sommets
  bool permute;  // vrai ssi -permute
  bool pos;      // vrai ssi -pos
  bool fast;     // vrai ssi -fast
  int variant;   // variante de l'option -variant
  int label;     // option -label : affichage des labels des sommets
  int norm;      // norme pour les graphes géométriques : L2 par défaut
  int normPoly;  // nombre de côtés de la norme polygonale
  int format;    // type de la sortie, par défaut le format standard
  bool header;   // par défaut pas de préambule
  int width;     // nb maximum d'arêtes ou de sommets isolés affichés par ligne
  unsigned seed; // graine du générateur d'aléatoire

  cstring fileXY; // nom du fichier des coordonnées (pointera sur un élément de argv)
  double boxX, boxY; // pour le redimensionement : <0 signifie pas de redim.
  double xMin, yMin, xMax, yMax; // boîte englobante par défaut
  int round; // arrondi de Q->xpos/Q->ypos à 10^-ROUND près
  double XYnoiser, XYnoisep; // paramètres pour -xy noise : <0 signifie pas de "noise"
  int XYtype; // type de génération des points, uniforme par défaut
  bool XYunique; // vrai ssi on élimine les points doubles
  int XYgrid; // <>0 si on affiche une grille grisée
  int XYpoly; // nombre de côtés du polygone régulier pour -xy polygon
  double XYratio; // ratio pour les options -xy polar, circle, convex
  bool XYzero; // vrai ssi il faut ajouter le point (0,0) en rouge pour le format dot
  bool XYborder; // vrai ssi il faut ajouter un bord pour le format dot
  int Xmesh, Ymesh; // dimension de la grille pour l'option -xy mesh
  double XYvsize; // facteur d'échelle pour la taille des sommets dans F_dot
  int XYseedk;  // nombre de graînes pour génération des points
  double XYpower; // exposant pour la loi puissance de la génération des points
  double * xSeed, * ySeed; // tableaux de doubles pour les graines
  int XYsurfacesize; // nombre de coutures de la surface pour les graphes géométriques
  int XYsurface[SURFACEMAX]; // signature de la surface
  bool loadc; // vrai ssi graphe "loadc file"
  int hash; // fonction de hachage par défaut
  int vSize; // code pour la taille des sommets
  int vColor; // code pour la couleur les sommets

  int check; // option -check
  union {
    int i[PARAMSIZE];    // taille arbitraire pour éviter les avertissements
    double d[PARAMSIZE]; // (la vraie taille dépend de l'allocation)
  } * cParam; // liste de paramètres pour -check
} settings;

extern settings SETT;


#endif
