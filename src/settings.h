#ifndef GENGRAPH_SETTINGS_H
#define GENGRAPH_SETTINGS_H


#include "graph.h"


#define PARAMSIZE 1024 // taille mémoire des buffers fParam et cParam (en octets)


typedef struct {
  int pvalue;    // =1 ssi on affiche la valeur du paramètre dans -filter
  ftest_t *ftest;// pour l'option -filter
  double dele;   // proba de supprimer une arêtes
  double delv;   // proba de supprimer un sommet
  double redirect; // proba de rediriger une arête
  int vertex0;   // voisinage du sommet à afficher pour -format vertex
  int shift;     // début de la numérotation des sommets
  bool permute;  // vrai ssi -permute
  bool pos;      // vrai ssi -pos
  bool fast;     // vrai ssi -fast
  int check;     // option -check
  int variant;   // variante de l'option -variant
  int label;     // option -label : affichage des labels des sommets
  int norm;      // norme pour les graphes géométriques : L2 par défaut
  int normPoly;  // nombre de cotés de la norme polygonale
  int format;    // type de la sortie, par défaut le format standard
  int header;    // par défaut pas de préambule, sinon header=1
  int width;     // nb maximum d'arêtes ou de sommets isolés affichés par ligne
  unsigned seed; // graîne du générateur aléatoire
  cstring dotfilter; // nom du filtre "dot" par défaut
  cstring dotscale; // facteur d'échelle des points et arêtes du graphe (dot)
  cstring dotdirtype; // type d'orientation : forward, back, both, none (dot)
  cstring dotattr; // attribut via -dot attr "..."
  string caption; // légende du graphe (dot)

  cstring fileXY;   // nom de fichier des coordonnées
  double boxX,boxY; // pour le redimensionement : <0 signifie pas de redim.
  double xMin, yMin, xMax, yMax; // Bounding Box par défaut
  int round; // arrondi de Q->xpos/Q->ypos à 10^-ROUND près
  double XYnoiser,XYnoisep; // paramètres pour -xy noise : <0 signifie pas de "noise"
  int XYtype; // type de génération des points, uniforme par défaut
  bool XYunique; // vrai ssi on élimine les points doubles
  int XYgrid; // <>0 si on affiche une grille grisée
  int XYpoly; // nombre de cotés du polygone régulier pour -xy polygon
  double XYratio; // ratio pour les options -xy polar, circle, convex
  bool XYzero; // vrai ssi il faut ajouter le point (0,0) en rouge pour le format dot
  bool XYborder; // vrai ssi il faut ajouter un bord pour le format dot
  int Xmesh,Ymesh; // dimension de la grille pour l'option -xy mesh
  double XYvsize; // facteur d'échelle pour la taille des sommets dans F_dot
  int XYseedk;  // nombre de graînes pour génération des points
  double XYpower; // exposant pour la loi puissance de la génération des points
  double *xSeed,*ySeed; // tableaux de doubles pour les graines
  int XYsurfacesize; // nombre de coutures de la surface pour les graphes géométriques
  int XYsurface[SURFACEMAX]; // signature de la surface
  bool loadc; // vrai ssi graphe "loadc file"
  graph* GF;     // graphe pour l'option -check
  graph* family; // graphe pour l'option -filter
  int hash; // fonction de hashage par défaut
  int vSize; // code pour la taille des sommets
  int vColor; // code pour la couleur les sommets

  union {
    int i[1]; // on est obligé de mettre [1] pour pouvoir utiliser le champ comme tableau de taille variable
    double d[1];
  } * cParam; // liste de paramètres pour -check
  union {
    int i[1];
    graph * G;
  } * fParam; // liste de paramètres (pointeur tout type, en octets) pour -filter
} settings;

extern settings SETT;


#endif
