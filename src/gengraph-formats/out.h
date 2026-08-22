#ifndef GENGRAPH_FORMATS_OUT_H
#define GENGRAPH_FORMATS_OUT_H

// Fichier à ne pas inclure depuis l'extérieur de GenGraph Formats


#include <gengraph/query.h>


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
  char const * termS, // terminateur de terme : "" (pour standard) ou ";" (dot)
    * edgeS, // caractères pour une arête : "-" (pour standard) ou "--" (dot) ou "->" (orienté)
    * indentS; // indentation en début de ligne de description d'arêtes
  double vSize; // taille des sommets pour les formats graphiques
} out_info;

extern out_info OUT;


struct deg_info ComputeDegInfo(int n, int * d);
struct vsize_deg_info GetInfoForDegVSize(int n, int * d);
fixed_str FormatCaption(query * Q, char const * caption);
void ComputePixelsScales(query * Q, double * xScale, double * yScale);

void OutEdgesFast(HM_OutputStream * stream, query * Q);
void OutEdges(HM_OutputStream * stream, query * Q);
void OutVertex(HM_OutputStream * stream, query * Q, int i);
void OutList(HM_OutputStream * stream, query * Q);
void OutMatrix(HM_OutputStream * stream, query * Q, bool smatrix);
void OutXY(HM_OutputStream * stream, query * Q);
void OutTgfInit(HM_OutputStream * stream, query * Q);

HM_OutputStream * OutDotInit(HM_OutputStream * stream, query * Q, int d[Q->n]);
void OutDotEnd(HM_OutputStream * stream, query * Q, int d[Q->n]);

void OutHtmlInit(HM_OutputStream * stream, query * Q, int d[Q->n]);
void OutHtmlEnd(HM_OutputStream * stream, query * Q, int d[Q->n]);

void OutTikzInit(HM_OutputStream * stream, query * Q, int d[Q->n]);
void OutTikzEnd(HM_OutputStream * stream, query * Q, int d[Q->n]);

void OutGmlInit(HM_OutputStream * stream, query * Q, int d[Q->n]);
void OutGmlEnd(HM_OutputStream * stream, query * Q, int d[Q->n]);

void OutGraphmlInit(HM_OutputStream * stream, query * Q, int d[Q->n]);
void OutGraphmlEnd(HM_OutputStream * stream, query * Q, int d[Q->n]);


#endif
