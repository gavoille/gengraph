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
  int cpt, // compteur d'arêtes ou de sommets isolés par ligne
    last; // extrémité de la dernière arête affichée
  cstring termS, // terminateur de description : "" (pour standard) ou ";" (dot)
    edgeS; // caractère pour une arête : "-" (pour standard) ou "--" (dot) ou "->" (orienté)
  double vSize; // taille des sommets pour les formats graphiques
} out_info;

extern out_info OUT;


struct deg_info ScanINC(void);
void Header(query * Q, int flags);
string VertexName(query * Q, int i, bool asLabel);
string FormatCaption(query * Q, cstring caption);

void OutDotInit(query * Q);
void OutDotEnd(query * Q);

void OutHtmlInit(query * Q);
void OutHtmlEnd(query * Q);


#endif
