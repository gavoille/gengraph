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
// TODO : On finira par s'en débarrasser, ce qui permettra d'éviter d'inclure ce fichier à divers endroits
typedef struct {
  int NF;     // nb de sommets du graphe final (donc après suppression)
  int * V;    // étiquettes des sommets, en principe V[i]=i
  int * VF;   // VF[j] est l'indice i du j-ème sommet non supprimé
  int * INC;  // INC[i]=deg(i). Si =0, alors i est un sommet isolé
  graph * GF; // graphe pour l'option -check
} main_graph_data;

extern main_graph_data GRAPH;


// Groupe de requêtes, utile pour -output-group
typedef struct {
  int n; // nombre de requêtes
  query * * QG; // liste des requêtes
} query_group_t;


// Options générales de rendu
typedef struct {
  FILE * file; // fichier dans lequel écrire
  int format;  // type de la sortie défini par -format
  int vertex0; // voisinage du sommet à afficher pour -format vertex
  int label;   // -label : affichage des labels des sommets
  bool header; // -header
  int width;   // -width : nb maximum d'arêtes ou de sommets isolés affichés par ligne
  int shift;   // début de la numérotation des sommets (utilisé en interne par -output-sum)
  int vSize;   // code pour la taille des sommets (actuellement, soit 0 soit 1) : -vsize
} format_settings;

extern format_settings FORMAT;


// Options de rendu graphique
typedef struct {
  cstring caption; // légende du graphe
  double vSize;    // facteur d'échelle pour la taille des sommets (-view vsize)
  bool noPos;      // ne pas prendre en compte les positions des sommets (-pos 0)

  // ces options ne sont prises en compte qu'avec DOT pour l'instant, mais cela pourrait changer
  bool zero;   // vrai ssi il faut ajouter le point (0,0) en rouge
  bool border; // vrai ssi il faut ajouter un bord
  int grid;    // <>0 si on affiche une grille grisée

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


void PrintSeeds(query * Q, FILE * file);

void Out(query * Q);

void Output(cstring filename, query * Q);
void OutputGroup(cstring filename, query_group_t QG);
void OutputUnionD(cstring filename, query_group_t QG);

void PrintGraph(graph* G);
void PrintGraphList(graph const* G);
void PrintGraphMatrix(graph const* G);


adjacency_t load, group_load;


#endif
