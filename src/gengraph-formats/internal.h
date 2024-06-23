#ifndef GENGRAPH_FORMATS_INTERNAL_H
#define GENGRAPH_FORMATS_INTERNAL_H

// Fichier à ne pas inclure depuis l'extérieur de GenGraph Formats


#include "format.h"
#include <gengraph/conv.h>


#define VSIZEK 5.5 // rapport entre taille max et min des sommets (-vsize)


// Drapeaux pour Header()
enum {
  HEADER_BASE = 1, // en-tête de base : date, nom du graphe, nombre de sommets
  HEADER_EDGES = 2, // nombre d'arêtes, degrés min et max
};

// Renvoyé par ComputeDegInfo()
struct deg_info {
  int minDeg, maxDeg;
  long nbEdges;
};

// Variables utilisées par Out() pour réaliser les différentes étapes d'écriture
typedef struct {
  bool mem; // indique si le graphe doit être stocké en mémoire
  int * d; // degrés des sommets
  cstring termS, // terminateur de description : "" (pour standard) ou ";" (dot)
    edgeS; // caractères pour une arête : "-" (pour standard) ou "--" (dot) ou "->" (orienté)
  double vSize; // taille des sommets pour les formats graphiques
} out_info;

extern out_info OUT;


gdesc_t * File2List(FILE * f, bool (* idFilter)(void * arg, int id), void * arg);
graph_or_group_t Path2Group(cstring path, int flags);
graph_or_group_t String2Group(cstring str, int flags);


void CountDegs(query * Q);
struct deg_info ComputeDegInfo(query * Q);
void Header(FILE * file, query * Q, int flags);
string VertexName(query * Q, int i, bool asLabel);
string FormatCaption(query * Q, cstring caption);

void OutEdgesFast(FILE * file, query * Q);
void OutEdges(FILE * file, query * Q);
void OutList(FILE * file, query * Q);
void OutMatrix(FILE * file, query * Q, bool smatrix);
void OutXY(FILE * file, query * Q);

void OutDotInit(FILE * file, query * Q);
void OutDotEnd(FILE * file, query * Q);

void OutHtmlInit(FILE * file, query * Q);
void OutHtmlEnd(FILE * file, query * Q);


#endif
