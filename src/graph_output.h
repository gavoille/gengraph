#ifndef GENGRAPH_GRAPH_OUTPUT_H
#define GENGRAPH_GRAPH_OUTPUT_H


#include "query.h"


#define QueryCall(Q, step) (Q->code = QUERY_##step, Q->adj(Q))
#define QueryOut(Q, step) (Q->code = QUERY_##step, Out(Q))


/* codes pour les formats de sortie possibles */
enum {
  F_simple, // format par défaut, dit aussi standard ou simple (liste d'arêtes)
  F_list,
  F_matrix,
  F_smatrix,
  F_dot,
  F_userdot,
  F_html,
  F_xy,
  F_no,
};


typedef struct {
  int NF;     // nb de sommets du graphe final (donc après suppression)
  int NEXTRA, // nb de sommets rajoutés (-star, -apex) et leur premier indice
    extraFirst;   // FIXME : c'est bancal, voir generation.c
  int * V;    // étiquettes des sommets, en principe V[i]=i
  int * VF;   // VF[j] est l'indice i du j-ème sommet non supprimé
  int * INC;  // INC[i]=deg(i). Si =0, alors i est un sommet isolé
  graph * GF; // graphe pour l'option -check
} main_graph_data;

extern main_graph_data GRAPH;


typedef struct {
  double vSizeStd, // taille standard des sommets
    vSizeXY, // taille des sommets pour les graphes géométriques
    len; // longueur des arêtes avec dot neato

  string caption; // légende du graphe (dot)
  struct {
    cstring filter, // nom du filtre "dot" par défaut
      scale,        // facteur d'échelle des points et arêtes du graphe (dot)
      dirtype,      // type d'orientation : forward, back, both, none (dot)
      attr,         // attribut via -dot attr "..."
      format;       // type dans -format dot-<type>
  } dot;

  struct { // pour définir une arête avec Out(i,j) sous le format F_userdot
    adjacency_t * adj; // nom de la fonction d'adjacence
    int i, j;          // dernière arête calculée par adj(i,j)
    void * ptr;        // informations permettant d'afficher le dessin de l'arête i-j
  } userdot;
} view_settings;

extern view_settings VIEW;


void GeneratorCore(query * Q);
void ExecQuery(query * Q);

void Out(query * Q);


#endif
