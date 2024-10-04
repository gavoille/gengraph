#include "internal.h"
#include "color.h"

#include <ctype.h>


format_settings FORMAT = {
    .vertex0 = -1,
    .width = 12,
  };

view_settings VIEW = { .vSize = 1., .dot = { .eLen = 1., .filter = "neato" } };

out_info OUT = {};


static void OutputQuery(FILE * file, query * Q)
/*
  Effectue l'écriture du graphe de Q dans le fichier file, en appelant les
  bonnes fonctions, avec les bons arguments.
*/
{
  InitQuery(Q);

  // la plupart des cas de -vcolor requièrent que le graphe soit stocké en mémoire
  // TODO : utiliser QUERY_LIST pour ça lorsque tous les graphes l'auront
  OUT.mem = (COLOR.vColor >= VCOLOR_DEGM || COLOR.list) &&
      (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML);

  // pareil ici : à supprimer lorsque tous les graphes auront QUERY_LIST car il
  // fournira le degré lui-même
  if (FORMAT.header && (FORMAT.format == GG_F_NO || FORMAT.format == GG_F_XY)) {
    ALLOC0(OUT.d, Q->n);
    CountDegs(Q);
  }

  switch (FORMAT.format) {
  case GG_F_NO:
    if (FORMAT.header) Header(file, Q, HEADER_BASE | HEADER_EDGES, "//");
    break;

  case GG_F_SIMPLE:
    if (FORMAT.header) Header(file, Q, HEADER_BASE, "//");
    OUT.termS = "";
    OUT.edgeS = Q->directed ? "->" : "-";
    ALLOC0(OUT.d, Q->n);
    (Q->genMode != GENMODE_MATRIX ? OutEdgesFast : OutEdges)(file, Q);
    if (Q->n <= 0) fprintf(file, "\n"); // s'il n'y a rien : il y aura une ligne vide
    if (FORMAT.header) Header(file, Q, HEADER_EDGES, "//");
    break;

  case GG_F_LIST:
    if (FORMAT.header) Header(file, Q, HEADER_BASE, "//");
    ALLOC0(OUT.d, Q->n);
    OutList(file, Q);
    if (FORMAT.header) Header(file, Q, HEADER_EDGES, "//");
    break;

  case GG_F_MATRIX:
  case GG_F_SMATRIX:
    if (FORMAT.header) Header(file, Q, HEADER_BASE, "//");
    ALLOC0(OUT.d, Q->n);
    OutMatrix(file, Q, FORMAT.format == GG_F_SMATRIX);
    if (FORMAT.header) Header(file, Q, HEADER_EDGES, "//");
    break;

  case GG_F_XY:
    if (FORMAT.header) Header(file, Q, HEADER_BASE | HEADER_EDGES, "//");
    OutXY(file, Q);
    break;

  case GG_F_DOT:
    OutDotInit(file, Q);
    OUT.termS = ";";
    OUT.edgeS = Q->directed ? "->" : "--";
    ALLOC0(OUT.d, Q->n);
    (Q->genMode != GENMODE_MATRIX ? OutEdgesFast : OutEdges)(file, Q);
    OutDotEnd(file, Q);
    break;

  case GG_F_HTML:
    OutHtmlInit(file, Q);
    ALLOC0(OUT.d, Q->n);
    (Q->genMode != GENMODE_MATRIX ? OutEdgesFast : OutEdges)(file, Q);
    OutHtmlEnd(file, Q);
    break;

  case GG_F_LATEX_TKZGRAPH:
    if (FORMAT.header) Header(file, Q, HEADER_BASE, "%");
    OutLatexTkzGraphInit(file, Q);
    ALLOC0(OUT.d, Q->n);
    (Q->genMode != GENMODE_MATRIX ? OutEdgesFast : OutEdges)(file, Q);
    OutLatexTkzGraphEnd(file, Q);
    if (FORMAT.header) Header(file, Q, HEADER_EDGES, "%");
    break;
  }

  free(OUT.d), OUT.d = NULL;

  QueryCall(Q, END);
}


static void GuessFormat(cstring filename)
/*
  Enregistre dans FORMAT.format et éventuellement VIEW.dot.format le format
  correspondant au nom de fichier donné, si le format défini est « auto ».
*/
{
  if (FORMAT.format == GG_F_AUTO) {
    cstring lastDot = strrchr(filename, '.');
    if (lastDot == NULL) {
      FORMAT.format = GG_F_SIMPLE;
    } else {
      char ext[strlen(lastDot)];
      strcpy(ext, lastDot + 1);
      for (char * c = ext; *c != '\0'; ++c) *c = tolower(*c);
      if (strcmp(ext, "txt") == 0 || strcmp(ext, "edges") == 0 || strcmp(ext, "gg") == 0) {
        FORMAT.format = GG_F_SIMPLE;
      } else if (strcmp(ext, "list") == 0) {
        FORMAT.format = GG_F_LIST;
      } else if (strcmp(ext, "mat") == 0) {
        FORMAT.format = GG_F_MATRIX;
      } else if (strcmp(ext, "smat") == 0) {
        FORMAT.format = GG_F_SMATRIX;
      } else if (strcmp(ext, "pos") == 0 || strcmp(ext, "xy") == 0) {
        FORMAT.format = GG_F_XY;
      } else if (strcmp(ext, "html") == 0 || strcmp(ext, "htm") == 0) {
        FORMAT.format = GG_F_HTML;
      } else if (strcmp(ext, "tex") == 0) {
        FORMAT.format = GG_F_LATEX_TKZGRAPH;
      } else {
        FORMAT.format = GG_F_DOT;
        VIEW.dot.format = strcmp(ext, "dot") == 0 || strcmp(ext, "gv") == 0 ? NULL : lastDot + 1;
      }
    }
  }
}


static void OutputWrapper(cstring filename, void (* outFunc)(FILE * file, void * arg), void * arg)
/*
  Lance la fonction outFunc() (paramètre) en ouvrant le fichier de chemin filename
  dans FORMAT.file (« - » pour la sortie standard).
*/
{
  int prevFormat = FORMAT.format;
  GuessFormat(filename);
  FILE * file = strcmp(filename, "-") == 0 ? stdout : fopen(filename, "wb");
  if (file == NULL) {
    FatalError(GGERR_CANNOT_WRITE_TO_FILE, filename);
  }
  outFunc(file, arg);
  if (file != stdout && (FORMAT.format != GG_F_DOT || VIEW.dot.format == NULL)) {
    fclose(file);
  }
  FORMAT.format = prevFormat;
}

static void OutputGroup_Callback(FILE * file, query_group_t * QG)
/*
  Affiche les graphes du groupe QG, avec leurs identifiants. Les
  identifiants non définis sont remplacés par le premier identifiant
  libre dans le groupe.
*/
{
  if (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML) {
    FatalError(GGERR_INVALID_FORMAT_FOR_OPTION, "-output-group");
  }
  bool usedIds[QG->n];
  memset(usedIds, 0, sizeof(usedIds));
  for (int i = 0; i < QG->n; ++i) {
    int id = QG->QG[i]->id;
    if (0 <= id && id < QG->n) usedIds[id] = true;
  }
  int id = 0;
  for (int i = 0; i < QG->n; ++i) {
    if (i > 0) {
      fprintf(file, "\n");
    }
    query * Q = QG->QG[i];
    if (Q->id < 0) {
      while (usedIds[id]) ++id;
      Q->id = id;
      ++id;
    }
    fprintf(file, "[%d] ", Q->id);
    OutputQuery(file, Q);
  }
  if (QG->n <= 0) {
    fprintf(file, "\n");
  }
}

static void OutputUnionD_Callback(FILE * file, query_group_t * QG)
/*
  Affiche les graphes du groupe QG, en décalant chaque fois les numéros de sommets
  pour obtenir une union disjointe de graphes.
*/
{
  if (FORMAT.format != GG_F_SIMPLE && FORMAT.format != GG_F_LIST) {
    FatalError(GGERR_INVALID_FORMAT_FOR_OPTION, "-output-union-d");
  }
  for (int i = 0; i < QG->n; ++i) {
    query * Q = QG->QG[i];
    OutputQuery(file, Q);
    FORMAT.shift += Q->n;
  }
  FORMAT.shift = 0;
  if (QG->n <= 0) {
    fprintf(file, "\n");
  }
}

void Output(cstring filename, query * Q)
{ OutputWrapper(filename, (void (* )(FILE *, void *))&OutputQuery, Q); }

void OutputGroup(cstring filename, query_group_t QG)
{ OutputWrapper(filename, (void (* )(FILE *, void *))&OutputGroup_Callback, &QG); }

void OutputUnionD(cstring filename, query_group_t QG)
{ OutputWrapper(filename, (void (* )(FILE *, void *))&OutputUnionD_Callback, &QG); }
