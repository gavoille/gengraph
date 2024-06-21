#ifndef GENGRAPH_FORMATS_INTERNAL_H
#define GENGRAPH_FORMATS_INTERNAL_H


#include "format.h"


#define out(...) fprintf(FORMAT.file, __VA_ARGS__)

#define VSIZEK 5.5 // rapport entre taille max et min des sommets (-vsize)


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
  bool mem; // indique si le graphe doit être stocké en mémoire
  int cpt, // compteur d'arêtes ou de sommets isolés par ligne
    last; // extrémité de la dernière arête affichée
  cstring termS, // terminateur de description : "" (pour standard) ou ";" (dot)
    edgeS; // caractère pour une arête : "-" (pour standard) ou "--" (dot) ou "->" (orienté)
  double vSize; // taille des sommets pour les formats graphiques
} out_info;

extern out_info OUT;


gdesc_t * File2List(FILE * f, bool (* idFilter)(void * arg, int id), void * arg);
graph_or_group_t Path2Group(cstring path, int flags);
graph_or_group_t String2Group(cstring str, int flags);


struct deg_info ScanINC(void);
void Header(query * Q, int flags);
string VertexName(query * Q, int i, bool asLabel);
string FormatCaption(query * Q, cstring caption);

void OutDotInit(query * Q);
void OutDotEnd(query * Q);

void OutHtmlInit(query * Q);
void OutHtmlEnd(query * Q);


#endif
