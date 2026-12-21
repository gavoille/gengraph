#ifndef GENGRAPH_CLI_ALGOS_CHECK_H
#define GENGRAPH_CLI_ALGOS_CHECK_H


#include "../common.h"
#include "routing_schemes.h"


typedef struct graph graph;

// Codes pour les algorithmes via l'option -check, enregistrés dans CHECK.mode
enum {
  CHECK_NONE,
  CHECK_BFS,
  CHECK_DFS,
  CHECK_NCC,
  CHECK_BELLMAN,
  CHECK_LEXBFS,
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
  CHECK_EULERIAN,
  CHECK_KCOLOR,
  CHECK_KCOLOR_SAT,
  CHECK_KINDEP_SAT,
  CHECK_CLIQUE,
  CHECK_DIJKSTRA,
  CHECK_DIJKSTRA_EXT,
  CHECK_ASTAR,
  CHECK_ASTAR_EXT,
  CHECK_INFO,
  CHECK_WEIGHTS,
  CHECK_RS,
    CHECK_RS_CLUSTER,
    CHECK_RS_DCR,
    CHECK_RS_AGMNT,
    CHECK_RS_TZRPLG,
    CHECK_RS_BC,
    CHECK_RS_HDLBR,
};

typedef struct {
  int mode; // une des valeurs ci-dessus

  struct {
    int * i; // paramètres entiers
    double * d; // paramètres flottants
    query * * Q; // requêtes de graphes à traiter
  } param;

  routing_scenario rscen; // scénario de routage pour -check routing

  int iwMode; // mode d'initialisation des valeurs des arêtes (option -weights)
  char const * iwFile; // chemin d'un fichier dans lequel lire les valeurs
} check_info;

extern check_info CHECK;


void Check(void);


#endif
