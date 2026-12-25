#ifndef GENGRAPH_FORMATS_FORMAT_H
#define GENGRAPH_FORMATS_FORMAT_H


#include <gengraph/query.h>


// Codes pour les formats de sortie possibles (-format)
enum {
  GG_F_AUTO,
  GG_F_NONE,

  // formats de GenGraph
  GG_F_STANDARD,
  GG_F_LIST,
  GG_F_MATRIX,
  GG_F_SMATRIX,
  GG_F_XY,
  GG_F_CONSOLE,

  // formats graphiques
  GG_F_DOT,
  GG_F_HTML,
  GG_F_TIKZ,

  // standards divers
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
  int consoleWidth, consoleHeight; // nombre de colonnes et de lignes pour -format console
  struct {     // -label : affichage des labels des sommets
    int type, depth;
    bool outer;  // si à côté plutôt que dedans
  } label;
  struct {     // -elabel : étiquettes des arêtes
    int type;    // 0 : rien, 1 : nom, 2 : poids
    int precision; // nb de chiffres après la virgule (pour les poids)
  } eLabel;
  bool header; // -header
  int width;   // -width : nb maximum d'arêtes ou de sommets isolés affichés par ligne
  int vSize;   // code pour la taille des sommets (actuellement, soit 0 soit 1) : -vsize
  uint64_t mainSeed; // graine principale (-main-seed) à afficher dans l'en-tête
  void (* printCmd)(HM_OStream * stream); // fonction pour écrire la commande d'invocation du programme
} format_settings;

extern format_settings FORMAT;


// Options de rendu graphique
typedef struct {
  char const * caption; // légende du graphe
  double vSize;         // facteur d'échelle pour la taille des sommets (-view vsize)
  bool noPos;           // ne pas prendre en compte les positions des sommets (-view no pos)
  char const * scale;   // facteur d'échelle des points et arêtes du graphe (-view scale)

  // ces options ne sont prises en compte qu'avec DOT pour l'instant, mais cela pourrait changer
  bool zero;   // vrai ssi il faut ajouter le point (0,0) en rouge
  bool border; // vrai ssi il faut ajouter un bord
  int grid;    // nb de points de grille à afficher dans chaque dimension, 0 pour pas de grille

  // options pour paramétrer le format DOT
  struct {
    double eLen;         // longueur des arêtes avec dot neato
    char const * filter, // nom du filtre "dot" par défaut
      * dirtype,         // type d'orientation : forward, back, both, none
      * attr,            // attribut via -dot attr "..."
      * format;          // type dans -format dot-<type>
  } dot;
} view_settings;

extern view_settings VIEW;


// Drapeaux pour Header()
enum {
  HEADER_BASE = 1, // en-tête de base : date, nom du graphe, nombre de sommets
  HEADER_EDGES = 2, // nombre d'arêtes, degrés min et max
};


void PrintGraphName(HM_OStream * stream, query * Q, bool seed);
char const * CurDateTimeStr(void);
void Header(HM_OStream * stream, query * Q, char const * prefix, int d[Q->n]);

void OutputToStream(HM_OStream * stream, query * Q, bool freeQ);
void OutputGroupToStream(HM_OStream * stream, query_group_t QG, bool freeQ);
void Output(char const * filename, query * Q, bool freeQ);
void OutputGroup(char const * filename, query_group_t QG, bool freeQ);

void PrintGraph(HM_OStream * out, graph * G);
void PrintGraphList(HM_OStream * out, graph * G);
void PrintGraphMatrix(HM_OStream * out, graph * G, bool supTriangle);


query_methods load, group_load;


#endif
