#ifndef GENGRAPH_CLI_CHECK_H
#define GENGRAPH_CLI_CHECK_H


#include "common.h"
#include <gengraph/query.h>


/* Codes pour les algorithmes via l'option -check, enregistrés dans CHECK.mode. */
enum {
  CHECK_NONE,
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
  CHECK_BALL,
  CHECK_VOLM,
  CHECK_PATHS,
  CHECK_KCOLOR,
  CHECK_KCOLORSAT,
  CHECK_KINDEPSAT,
  CHECK_CLIQUE,
  CHECK_INFO,
  CHECK_RS,
    CHECK_RS_CLUSTER,
    CHECK_RS_DCR,
    CHECK_RS_AGMNT,
    CHECK_RS_TZRPLG,
    CHECK_RS_BC,
    CHECK_RS_HDLBR,
};

// Codes pour les fonctions de hachage (-check routing hash)
enum {
  H_PRIME,
  H_SHUFFLE,
  H_MIX,
  H_MOD,
};


typedef struct {
  int mode; // une des valeurs ci-dessus
  struct {
    int * i; // paramètres entiers
    double * d; // paramètres flottants
    graph * G; // graphe paramètre
  } param;

  union {
    cstring s;
    int i;
  } variant; // valeur donnée dans la syntaxe « -check variant <v> »

  int hash; // fonction de hachage par défaut pour le routage
} check_info;

extern check_info CHECK;


void Check(query const * Q);


#endif
