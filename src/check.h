#ifndef GENGRAPH_CHECK_H
#define GENGRAPH_CHECK_H


#include "query.h"


/*
  Codes pour les algorithmes via les options -check et -algo, enregistrés dans CHECK.mode.
  Si CHECK.mode!=CHECK_OFF alors le générateur enregistre le graphe dans Q->G
  (cela n'est pas utilisé que par -check et -algo).
  L'option historique est -check, on souhaite qu'-algo lui succède autant que possible.
*/
enum {
  CHECK_OFF,
  CHECK_ON, // permet d'enregistrer le graphe dans Q->G sans exécuter un algorithme

  // -check
  CHECK_BFS,
  CHECK_DFS,
  CHECK_NCC,
  CHECK_BELLMAN,
  CHECK_STRETCH,
  CHECK_DEGENERATE,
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
  CHECK_KCOLOR,
  CHECK_KCOLORSAT,
  CHECK_KINDEPSAT,
  CHECK_INFO,
  CHECK_SIMPLIFY,
  CHECK_RS,
    CHECK_RS_CLUSTER,
    CHECK_RS_DCR,
    CHECK_RS_AGMNT,
    CHECK_RS_TZRPLG,
    CHECK_RS_BC,
    CHECK_RS_HDLBR,

  CHECK_ALGO_SEPARATOR,

  // -algo
  CHECK_MAINCC,
  CHECK_SUBDIV,
  CHECK_PRUNE,
  CHECK_LINEGRAPH,
  CHECK_INVLINEGRAPH,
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
  graph * G; // graphe résultant de l'algorithme (-algo)
} check_info;

extern check_info CHECK;


void Check(query const * Q);

void CheckAlgo(query const * Q);


#endif
