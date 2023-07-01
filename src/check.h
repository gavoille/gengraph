#ifndef GENGRAPH_CHECK_H
#define GENGRAPH_CHECK_H


#include "query.h"


/*
  Codes pour les algorithmes via l'option -check. La variable CHECK.mode
  vaut l'une de ces constantes. Par défaut, CHECK.mode=CHECK_OFF(=0). Si
  CHECK.mode>0, alors le graphe sera stocké en mémoire. Si
  CHECK.mode>1=CHECK_ON, alors en plus l'algorithme spécifique sera
  appliqué au graphe de sortie.
*/
enum {
  CHECK_OFF = 0, // valeur par défaut
  CHECK_ON,      // graphe chargé en mémoire
  // liste des algorithmes
  CHECK_BFS,
  CHECK_DFS,
  CHECK_NCC,
  CHECK_BELLMAN,
  CHECK_STRETCH,
  CHECK_DEGENERATE,
  CHECK_PRUNE,
  CHECK_GCOLOR,
  CHECK_DEG,
  CHECK_ISO,
  CHECK_SUB,
  CHECK_ISUB,
  CHECK_MINOR,
  CHECK_TWDEG,
  CHECK_TW,
  CHECK_PS1,
  CHECK_PS1b,
  CHECK_PS1c,
  CHECK_PS1x,
  CHECK_GIRTH,
  CHECK_RADIUS,
  CHECK_BALL,
  CHECK_DIAMETER,
  CHECK_VOLM,
  CHECK_PATHS,
  CHECK_MAINCC,
  CHECK_SUBDIV,
  CHECK_KCOLOR,
  CHECK_KCOLORSAT,
  CHECK_KINDEPSAT,
  CHECK_INFO,
  CHECK_SIMPLIFY,
  CHECK_LINEGRAPH,
  CHECK_INVLINEGRAPH,
  CHECK_RS,
  CHECK_RS_CLUSTER,
  CHECK_RS_DCR,
  CHECK_RS_AGMNT,
  CHECK_RS_TZRPLG,
  CHECK_RS_BC,
  CHECK_RS_HDLBR,
};


// code du type de résultat
enum {
  RESULT_PRINT, // cas par défaut : affichage
  RESULT_GRAPH,
};


// code pour les fonctions de hachage
enum {
  H_PRIME,
  H_SHUFFLE,
  H_MIX,
  H_MOD,
};


typedef struct {
  int mode; // une des valeurs ci-dessus
  union {
    int i[PARAMSIZE];    // taille arbitraire pour éviter les avertissements
    double d[PARAMSIZE]; // (la vraie taille dépend de l'allocation)
  } * param; // liste de paramètres

  union {
    cstring s;
    int i;
  } variant; // valeur donnée dans la syntaxe « -check variant <v> »

  int hash; // fonction de hachage par défaut pour le routage

  int resultType;
  graph * G; // graphe résultant de l'algorithme, le cas échéant
} check_info;

extern check_info CHECK;


void Check(query const* Q);


#endif
