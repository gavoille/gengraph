#ifndef GENGRAPH_FORMATS_FORMAT_H
#define GENGRAPH_FORMATS_FORMAT_H


#include <gengraph/query.h>


// Codes pour les formats de sortie possibles (-format)
enum {
  GG_F_AUTO,
  GG_F_NONE,

  GG_F_SIMPLE, // format par défaut, dit aussi standard ou simple (liste d'arêtes)
  GG_F_LIST,
  GG_F_MATRIX,
  GG_F_SMATRIX,
  GG_F_XY,

  GG_F_DOT,
  GG_F_HTML,
  GG_F_TIKZ,
  GG_F_GML,
  GG_F_GRAPHML,
  GG_F_TGF,
  GG_F_VRML,
};


// Groupe de requêtes
typedef struct {
  int n; // nombre de requêtes
  query * * QG; // liste des requêtes
} query_group_t;


// Options générales de rendu
typedef struct {
  int format;  // type de la sortie défini par -format
  int vertex0; // voisinage du sommet à afficher pour -format vertex
  struct {     // -label : affichage des labels des sommets
    int type, depth;
    bool outer;  // si à côté plutôt que dedans
  } label;
  bool header; // -header
  int width;   // -width : nb maximum d'arêtes ou de sommets isolés affichés par ligne
  int vSize;   // code pour la taille des sommets (actuellement, soit 0 soit 1) : -vsize
  uint64_t mainSeed; // graine principale (-main-seed) à afficher dans l'en-tête
  void (* printCmd)(FILE * file); // fonction pour écrire la commande d'invocation du programme
} format_settings;

extern format_settings FORMAT;


// Options de rendu graphique
typedef struct {
  cstring caption; // légende du graphe
  double vSize;    // facteur d'échelle pour la taille des sommets (-view vsize)
  bool noPos;      // ne pas prendre en compte les positions des sommets (-pos 0)
  cstring scale;   // facteur d'échelle des points et arêtes du graphe

  // ces options ne sont prises en compte qu'avec DOT pour l'instant, mais cela pourrait changer
  bool zero;   // vrai ssi il faut ajouter le point (0,0) en rouge
  bool border; // vrai ssi il faut ajouter un bord
  int grid;    // <>0 si on affiche une grille grisée

  // options pour paramétrer le format DOT
  struct {
    double eLen;    // longueur des arêtes avec dot neato
    cstring filter, // nom du filtre "dot" par défaut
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


void PrintGraphName(FILE * file, query * Q, bool seed);
cstring CurDateTimeStr(void);
void Header(FILE * file, query * Q, cstring prefix, int d[Q->n]);

void Output(cstring filename, query * Q, bool freeQ);
void OutputGroup(cstring filename, query_group_t QG, bool freeQ);

void PrintGraph(graph* G);


adjacency_t load, group_load;


#endif
