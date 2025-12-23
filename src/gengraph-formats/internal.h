#ifndef GENGRAPH_FORMATS_INTERNAL_H
#define GENGRAPH_FORMATS_INTERNAL_H

// Fichier à ne pas inclure depuis l'extérieur de GenGraph Formats


#include "format.h"
#include <gengraph/conv.h>


#define VSIZEK 5.5 // rapport entre taille max et min des sommets (-vsize)


// Renvoyé par ComputeDegInfo()
struct deg_info {
  int minDeg, maxDeg;
  long nbEdges;
};

// Renvoyé par GetInfoForDegVSize()
struct vsize_deg_info {
  int minDeg;
  double minSize, // taille pour le sommet le plus petit
    stepSize; // augmentation de la taille pour chaque unité de plus
};

// Variables utilisées par Out() pour réaliser les différentes étapes d'écriture
typedef struct {
  cstring termS, // terminateur de terme : "" (pour standard) ou ";" (dot)
    edgeS, // caractères pour une arête : "-" (pour standard) ou "--" (dot) ou "->" (orienté)
    indentS; // indentation en début de ligne de description d'arêtes
  double vSize; // taille des sommets pour les formats graphiques
} out_info;

extern out_info OUT;


gdesc_t * File2List(FILE * f, bool (* idFilter)(void * arg, int id), void * arg);
graph_or_group_t Path2Group(cstring path, int flags);
graph_or_group_t String2Group(cstring str, int flags);


struct deg_info ComputeDegInfo(int n, int * d);
struct vsize_deg_info GetInfoForDegVSize(int n, int * d);
fixed_str FormatCaption(query * Q, cstring caption);
void ComputePixelsScales(query * Q, double * xScale, double * yScale);

void OutEdgesFast(FILE * file, query * Q);
void OutEdges(FILE * file, query * Q);
void OutVertex(FILE * file, query * Q, int i);
void OutList(FILE * file, query * Q);
void OutMatrix(FILE * file, query * Q, bool smatrix);
void OutXY(FILE * file, query * Q);
void OutTgfInit(FILE * file, query * Q);

FILE * OutDotInit(FILE * file, query * Q, int d[Q->n]);
void OutDotEnd(FILE * file, query * Q, int d[Q->n]);

void OutHtmlInit(FILE * file, query * Q, int d[Q->n]);
void OutHtmlEnd(FILE * file, query * Q, int d[Q->n]);

void OutTikzInit(FILE * file, query * Q, int d[Q->n]);
void OutTikzEnd(FILE * file, query * Q, int d[Q->n]);

void OutGmlInit(FILE * file, query * Q, int d[Q->n]);
void OutGmlEnd(FILE * file, query * Q, int d[Q->n]);

void OutGraphmlInit(FILE * file, query * Q, int d[Q->n]);
void OutGraphmlEnd(FILE * file, query * Q, int d[Q->n]);


#endif
