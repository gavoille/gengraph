#ifndef GENGRAPH_FILTERS_H
#define GENGRAPH_FILTERS_H


#include "graph_conv.h"
#include "query.h"


// fonction de test sur un graphe
typedef bool ftest_t(query * Q);


ftest_t ftest_minus, ftest_minus_id, ftest_unique, ftest_minor, ftest_minor_inv,
  ftest_sub, ftest_sub_inv, ftest_isub, ftest_isub_inv, ftest_iso,
  ftest_id, ftest_vertex, ftest_edge, ftest_degmax, ftest_degmin, ftest_deg,
  ftest_degenerate, ftest_gcolor, ftest_component, ftest_forest, ftest_cutvertex, ftest_biconnected,
  ftest_ps1, ftest_ps1b, ftest_ps1c, ftest_ps1x,
  ftest_radius, ftest_girth, ftest_diameter,
  ftest_hyper, ftest_tw, ftest_tw2, ftest_rename;

void ApplyFilter(bool invert, int index);


typedef struct {
  int cvalue;      // sert pour la valeur
  bool printVal;   // vrai ssi on doit afficher la valeur du paramètre
  ftest_t * ftest; // fonction du filtre à appliquer
  union {
    int i[PARAMSIZE]; // taille arbitraire pour éviter les avertissements (la vraie taille dépend de l'allocation)
    graph * G;
    graph_group GG;
  } * param;
  graph_group GG;
} filter_query;

extern filter_query FILTER;


#endif
