#ifndef GENGRAPH_FORMATS_IN_H
#define GENGRAPH_FORMATS_IN_H

// Fichier à ne pas inclure depuis l'extérieur de GenGraph Formats


#include "handymacros.h"
#include <gengraph/graph.h>
#include <gengraph/selectors.h>


// Groupe de graphes avec identifiant (pour -test et load+)
typedef struct {
  int n;
  struct {
    int id;
    graph * G;
  } * g;
} graph_group;

// Soit un graphe seul, soit un groupe
typedef union {
  graph * G;
  graph_group GG;
} graph_or_group_t;


// Drapeaux modifiant le comportement des fonctions de chargement de graphe
enum {
  GCONV_SINGLE_GRAPH = 1, // premier graphe seulement
  GCONV_DONT_FREE = 2,    // ne pas libérer la liste à la fin
};


graph_or_group_t Stream2Group(HM_IStream * stream, intsel_t * sel, int flags);


#endif
