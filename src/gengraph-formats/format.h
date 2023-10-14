#ifndef GENGRAPH_FORMATS_FORMAT_H
#define GENGRAPH_FORMATS_FORMAT_H


#include <gengraph/query.h>
#include <gengraph/conv.h>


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


// Options générales de rendu
typedef struct {
  int format;  // type de la sortie défini par -format
  int vertex0; // voisinage du sommet à afficher pour -format vertex
  int label;   // -label : affichage des labels des sommets
  bool header; // -header
  int width;   // -width : nb maximum d'arêtes ou de sommets isolés affichés par ligne
  int shift;   // début de la numérotation des sommets (utilisé en interne par -output-sum)
  int vSize;   // code pour la taille des sommets (actuellement, soit 0 soit 1)
} format_settings;

extern format_settings FORMAT;


// Options de rendu graphique
typedef struct {
  double vSize; // facteur d'échelle pour la taille des sommets (-view vsize)

  // ces options ne sont prises en compte qu'avec DOT pour l'instant, mais cela pourrait changer
  bool noPos;     // ne pas prendre en compte les positions des sommets (-pos 0)
  bool zero;      // vrai ssi il faut ajouter le point (0,0) en rouge
  bool border;    // vrai ssi il faut ajouter un bord
  int grid;       // <>0 si on affiche une grille grisée
  string caption; // légende du graphe

  // options pour paramétrer le format DOT
  struct {
    double eLen;    // longueur des arêtes avec dot neato
    cstring filter, // nom du filtre "dot" par défaut
      scale,        // facteur d'échelle des points et arêtes du graphe (dot)
      dirtype,      // type d'orientation : forward, back, both, none (dot)
      attr,         // attribut via -dot attr "..."
      format;       // type dans -format dot-<type>
  } dot;
} view_settings;

extern view_settings VIEW;


gdesc_t * File2List(FILE * f, bool (* idFilter)(void * arg, int id), void * arg);
graph_or_group_t Path2Group(cstring path, int flags);
graph_or_group_t String2Group(cstring str, int flags);


void Out(query * Q);

void PrintGraph(graph* G);
void PrintGraphList(graph const* G);
void PrintGraphMatrix(graph const* G);


adjacency_t loaded, load, graphgroup_load;


#endif
