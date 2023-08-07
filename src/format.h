#ifndef GENGRAPH_FORMAT_H
#define GENGRAPH_FORMAT_H


#include "query.h"
#include "graph_conv.h"
#include "selectors.h"


#define QueryOut(Q, step) (Q->code = QUERY_##step, Out(Q)) // semblable à QueryCall()


// Codes pour les formats de sortie possibles (-format)
enum {
  GG_F_AUTO,
  GG_F_NO,

  GG_F_SIMPLE, // format par défaut, dit aussi standard ou simple (liste d'arêtes)
  GG_F_LIST,
  GG_F_MATRIX,
  GG_F_SMATRIX,
  GG_F_XY,

  GG_F_DOT,
  GG_F_HTML,
};


// Données utilisées par GeneratorCore()
// On finira par s'en débarrasser, ce qui permettra d'éviter d'inclure ce fichier à divers endroits
typedef struct {
  int NF;     // nb de sommets du graphe final (donc après suppression)
  int NEXTRA, // nb de sommets rajoutés (-star, -apex) et leur premier indice
    extraFirst; // FIXME : c'est bancal, voir query_gen.c
  int * V;    // étiquettes des sommets, en principe V[i]=i
  int * VF;   // VF[j] est l'indice i du j-ème sommet non supprimé
  int * INC;  // INC[i]=deg(i). Si =0, alors i est un sommet isolé
  graph * GF; // graphe pour l'option -check
} main_graph_data;

extern main_graph_data GRAPH;


// Options de rendu graphique
typedef struct {
  double vSizeStd, // taille standard des sommets
    vSizeXY, // taille des sommets pour les graphes géométriques
    eLen; // longueur des arêtes avec dot neato

  string caption; // légende du graphe (dot)
  struct {
    cstring filter, // nom du filtre "dot" par défaut
      scale,        // facteur d'échelle des points et arêtes du graphe (dot)
      dirtype,      // type d'orientation : forward, back, both, none (dot)
      attr,         // attribut via -dot attr "..."
      format;       // type dans -format dot-<type>
  } dot;
} view_settings;

extern view_settings VIEW;


// Drapeaux pour Header()
enum {
  HEADER_BASE = 1, // en-tête de base : date, nom du graphe, nombre de sommets
  HEADER_EDGES = 2, // nombre d'arêtes, degrés min et max
};

// Renvoyé par ScanINC()
struct deg_info {
  int minDeg, maxDeg, nbEdges;
};


// Variables utilisées par Out() pour réaliser les différentes étapes d'écriture
typedef struct {
  int cpt,  // compteur d'arêtes ou de sommets isolés par ligne
    last; // extrémité de la dernière arête affichée
  cstring sep1, // séparateur d'arête: "" (pour standard) ou ";" (dot)
    sep2, // autre séparateur
    sepe; // caractère pour une arête: "-" (pour standard) ou "--" (dot)
} out_info;

extern out_info OUT;


gdesc_t * File2List(FILE * f, intsel_t const * idSel);
graph_or_group_t Path2Group(cstring path, int flags);
graph_or_group_t String2Group(cstring str, int flags);


void Out(query * Q);


// Fonctions appelées seulement dans format_*.c
struct deg_info ScanINC(void);
void Header(int flags);
string VertexName(query * Q, int i, bool asLabel);

void OutDotInit(query * Q);
void OutDotEnd(query * Q);
void OutHtmlInit(query * Q);
void OutHtmlEnd(query * Q);


#endif
