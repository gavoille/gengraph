#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/graph.h>
#include <gengraph/algos/algos.h>

#include <ctype.h>


format_settings FORMAT = { .vertex0 = -1, .width = 12 };

view_settings VIEW = { .vSize = 1., .dot = { .eLen = 1., .filter = "neato" } };

out_info OUT = {};


static void GuessFormat(cstring filename)
/*
  Enregistre dans FORMAT.format et éventuellement VIEW.dot.format le
  format correspondant au nom de fichier donné, si le format défini est
  « auto ».
*/
{
  if (FORMAT.format != GG_F_AUTO) {
    return;
  }
  cstring lastDot = strrchr(filename, '.');
  if (lastDot == NULL) {
    FORMAT.format = GG_F_SIMPLE;
    return;
  }
  char ext[strlen(lastDot)];
  strcpy(ext, lastDot + 1);
  for (char * c = ext; *c != '\0'; ++c) {
    *c = tolower(*c);
  }
  char const * allExts[][4] = {
      [GG_F_SIMPLE] = { "txt", "edges", "gg" },
      [GG_F_LIST] = { "list" },
      [GG_F_MATRIX] = { "mat" },
      [GG_F_SMATRIX] = { "smat" },
      [GG_F_XY] = { "pos", "xy" },
      [GG_F_HTML] = { "html", "htm" },
      [GG_F_TIKZ] = { "tex" },
      [GG_F_GML] = { "gml" },
      [GG_F_GRAPHML] = { "graphml" },
      [GG_F_TGF] = { "tgf" },
      [GG_F_VRML] = { "wrl" },
    };
  for (size_t i = 0; i < array_len(allExts); ++i) {
    for (size_t j = 0; allExts[i][j] != NULL; ++j) {
      if (strcmp(ext, allExts[i][j]) == 0) {
        FORMAT.format = i;
        return;
      }
    }
  }
  FORMAT.format = GG_F_DOT;
  VIEW.dot.format = strcmp(ext, "dot") == 0 || strcmp(ext, "gv") == 0 ? NULL : lastDot + 1;
}


static void OutputWrapper(cstring filename, void (* outFunc)(FILE * file, void * arg, bool freeQ), void * arg, bool freeQ)
/*
  Lance la fonction outFunc() (en paramètre) en ouvrant le fichier de
  chemin filename dans FORMAT.file (« - » pour la sortie standard).
*/
{
  int prevFormat = FORMAT.format;
  GuessFormat(filename);
  FILE * file = strcmp(filename, "-") == 0 ? stdout : fopen(filename, "wb");
  if (file == NULL) {
    FatalError(GGERR_CANNOT_WRITE_TO_FILE, filename);
  } else if (file == stdout && FORMAT.format == GG_F_DOT && VIEW.dot.format != NULL) {
    FatalError(GGERR_INVALID_FORMAT_FOR_STDOUT);
  }
  outFunc(file, arg, freeQ);
  if (file != stdout && (FORMAT.format != GG_F_DOT || VIEW.dot.format == NULL)) {
    fclose(file); // dans le cas de -format dot-<type>, le fichier est fermé ailleurs
  }
  FORMAT.format = prevFormat;
}


static void InitQueryLabeling(query * Q, int level)
/*
  Initialise le champ Q->label de la requête et de ses sous-requêtes
  (qui existent avec les opérations), en fonction de FORMAT.label. level
  est le niveau d'imbrication de la requête, augmenté de 1 à chaque
  appel récursif.
*/
{
  if (level < FORMAT.label.depth || FORMAT.label.type == 1) {
    Q->label = 1;
    for (size_t Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      InitQueryLabeling(Q->param.Q[Qnum], Q->adj == stored ? level : level + 1);
    }
  } else {
    Q->label = FORMAT.label.type;
  }
}


static void Output_Callback(FILE * file, void * Qptr, bool freeQ)
/*
  Effectue l'écriture du graphe de Q dans le fichier file, en appelant
  les bonnes fonctions, avec les bons arguments.
*/
{
  query * Q = Qptr;

  // la plupart des cas de -vcolor requièrent que le graphe soit stocké en mémoire
  if ((COLOR.vColor >= VCOLOR_DEGM || COLOR.list) &&
      (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML)) {
    MakeQueryStored(Q);
  }
  QueryInit(Q);
  InitQueryLabeling(Q, 1);

  void (* edgesFct)(FILE *, query *) = // fonction pour écrire des arêtes
    Q->genMode == GENMODE_FAST ? OutEdgesFast : OutEdges;
  int * d = // degrés des sommets
    Q->adj == stored ? Q->G->d :
    FORMAT.header || FORMAT.vSize == 1 || COLOR.vColor != VCOLOR_NONE ? CountDegs(Q) : NULL;

  switch (FORMAT.format) {
  case GG_F_NONE:
  case GG_F_XY:
    Header(file, Q, "//", d);
    if (FORMAT.format == GG_F_XY) {
      OutXY(file, Q);
    }
    break;

  case GG_F_SIMPLE:
    Header(file, Q, "//", d);
    OUT.termS = OUT.indentS = "";
    OUT.edgeS = Q->directed ? "->" : "-";
    edgesFct(file, Q);
    if (Q->n <= 0) {
      fprintf(file, "\n"); // s'il n'y a rien : il y aura une ligne vide
    }
    break;

  case GG_F_LIST:
    Header(file, Q, "//", d);
    if (FORMAT.vertex0 >= Q->n) { // sommet non présent dans le graphe
      fprintf(file, "\n");
    } else if (FORMAT.vertex0 >= 0) { // -format vertex avec sommet dans le graphe
      OutVertex(file, Q, FORMAT.vertex0);
    } else { // -format list
      OutList(file, Q);
      if (Q->n <= 0) {
        fprintf(file, "\n"); // s'il n'y a rien : il y aura une ligne vide
      }
    }
    break;

  case GG_F_MATRIX:
  case GG_F_SMATRIX:
    Header(file, Q, "//", d);
    OutMatrix(file, Q, FORMAT.format == GG_F_SMATRIX);
    if (Q->n <= 0) {
      fprintf(file, "\n"); // s'il n'y a rien : il y aura une ligne vide
    }
    break;

  case GG_F_DOT:
    file = OutDotInit(file, Q, d);
    OUT.termS = ";";
    OUT.edgeS = Q->directed ? "->" : "--";
    OUT.indentS = "\t";
    edgesFct(file, Q);
    OutDotEnd(file, Q, d);
    break;

  case GG_F_HTML:
    OutHtmlInit(file, Q, d);
    edgesFct(file, Q);
    OutHtmlEnd(file, Q, d);
    break;

  case GG_F_TIKZ:
    OutTikzInit(file, Q, d);
    OUT.termS = ",";
    OUT.edgeS = Q->directed ? " -> " : " -- ";
    OUT.indentS = "    ";
    edgesFct(file, Q);
    OutTikzEnd(file, Q, d);
    break;

  case GG_F_GML:
    OutGmlInit(file, Q, d);
    edgesFct(file, Q);
    OutGmlEnd(file, Q, d);
    break;

  case GG_F_GRAPHML:
    OutGraphmlInit(file, Q, d);
    edgesFct(file, Q);
    OutGraphmlEnd(file, Q, d);
    break;

  case GG_F_TGF:
    OutTgfInit(file, Q);
    edgesFct(file, Q);
    break;

  case GG_F_VRML:
    OutVrmlInit(file, Q, d);
    OutVrmlEdges(file, Q);
    OutVrmlEnd(file, Q, d);
    break;

  }


  if (Q->adj != stored) {
    free(d);
  }
  if (freeQ) {
    free_query(Q);
  }
}


static void OutputGroup_Callback(FILE * file, void * QGptr, bool freeQ)
/*
  Affiche les graphes du groupe QG, avec leurs identifiants. Les
  identifiants non définis sont remplacés par le premier identifiant
  libre dans le groupe.
*/
{
  query_group_t * QG = QGptr;
  if (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML || FORMAT.format == GG_F_TIKZ) {
    FatalError(GGERR_INVALID_FORMAT_FOR_GROUP);
  }
  bool usedIds[QG->n];
  all_bits_off(usedIds);
  for (int i = 0; i < QG->n; ++i) {
    int id = QG->QG[i]->id;
    if (0 <= id && id < QG->n) {
      usedIds[id] = true;
    }
  }
  int id = 0;
  for (int i = 0; i < QG->n; ++i) {
    if (i > 0) {
      fprintf(file, "\n");
    }
    query * Q = QG->QG[i];
    if (Q->id < 0) {
      while (usedIds[id]) {
        ++id;
      }
      Q->id = id;
      ++id;
    }
    fprintf(file, "[%d] ", Q->id);
    int refs = Q->refs; // décrémenté si freeQ est vrai
    Output_Callback(file, Q, freeQ);
    if (refs > 1 && Q->id < QG->n && !usedIds[Q->id]) {
      Q->id = -1;
    }
  }
  if (QG->n <= 0) {
    fprintf(file, "\n");
  }
}


void Output(cstring filename, query * Q, bool freeQ)
{ OutputWrapper(filename, &Output_Callback, Q, freeQ); }

void OutputGroup(cstring filename, query_group_t QG, bool freeQ)
{ OutputWrapper(filename, &OutputGroup_Callback, &QG, freeQ); }
