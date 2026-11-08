#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/graph.h>
#include <gengraph/algos/algos.h>

#include <ctype.h>


format_settings FORMAT = { .vertex0 = -1, .width = 12 };

view_settings VIEW = { .vSize = 1., .dot = { .eLen = 1., .filter = "neato" } };

out_info OUT = {};


static void GuessFormat(char const * filename)
/*
  Enregistre dans FORMAT.format et éventuellement VIEW.dot.format le
  format correspondant au nom de fichier donné, si le format défini est
  « auto ».
*/
{
  if (FORMAT.format != GG_F_AUTO) {
    return;
  }
  char const * lastDot = strrchr(filename, '.');
  if (lastDot == NULL) {
    FORMAT.format = GG_F_STANDARD;
    return;
  }
  char ext[strlen(lastDot)];
  strcpy(ext, lastDot + 1);
  for (char * c = ext; *c != '\0'; ++c) {
    *c = tolower((unsigned char)*c);
  }
  char const * allExts[][4] = {
      [GG_F_STANDARD] = { "txt", "edges", "gg" },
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


static void OutputWrapper(char const * filename, void (* outFunc)(HM_OStream * stream, void * arg, bool freeQ), void * arg,
  bool freeQ)
/*
  Lance la fonction outFunc() (en paramètre) en ouvrant le fichier de
  chemin filename (« - » pour la sortie standard).
*/
{
  int prevFormat = FORMAT.format;
  GuessFormat(filename);
  HM_OStream * stream = strcmp(filename, "-") == 0 ? hm_use_o_file(stdout) : hm_open_o_file(filename, false, false);
  if (stream == NULL) {
    FatalError(GGERR_CANNOT_WRITE_TO_FILE, filename);
  } else if (hm_get_o_file(stream) == stdout && FORMAT.format == GG_F_DOT && VIEW.dot.format != NULL) {
    FatalError(GGERR_INVALID_FORMAT_FOR_STDOUT);
  }
  outFunc(stream, arg, freeQ);
  if (FORMAT.format != GG_F_DOT || VIEW.dot.format == NULL) {
    hm_o_close(stream); // dans le cas de -format dot-<type>, le fichier est fermé ailleurs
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
      InitQueryLabeling(Q->param.Q[Qnum], Q->methods == stored ? level : level + 1);
    }
  } else {
    Q->label = FORMAT.label.type;
  }
}


void OutputToStream(HM_OStream * stream, query * Q, bool freeQ)
/*
  Effectue l'écriture du graphe de Q dans le flux stream, en appelant
  les bonnes fonctions, avec les bons arguments.
*/
{
  // la plupart des cas de -vcolor requièrent que le graphe soit stocké en mémoire
  if ((COLOR.vColor >= VCOLOR_DEGM || COLOR.list) &&
      (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML)) {
    MakeQueryStored(Q);
  }
  QueryInit(Q);
  InitQueryLabeling(Q, 1);

  void (* edgesFct)(HM_OStream * stream, query * Q) = // fonction pour écrire des arêtes
    Q->fast ? OutEdgesFast : OutEdges;
  int * d = // degrés des sommets
    Q->methods == stored ? Q->G->d :
    FORMAT.header || FORMAT.vSize == 1 || COLOR.vColor != VCOLOR_NONE ? CountDegs(Q) : NULL;

  switch (FORMAT.format) {
  case GG_F_NONE:
    Header(stream, Q, "//", d);
    break;

  case GG_F_STANDARD:
    Header(stream, Q, "//", d);
    OUT.termS = OUT.indentS = "";
    OUT.edgeS = Q->directed ? "->" : "-";
    edgesFct(stream, Q);
    if (Q->n <= 0) {
      hm_printf(stream, "\n"); // s'il n'y a rien : il y aura une ligne vide
    }
    break;

  case GG_F_LIST:
    Header(stream, Q, "//", d);
    if (FORMAT.vertex0 >= Q->n) { // sommet non présent dans le graphe
      hm_printf(stream, "\n");
    } else if (FORMAT.vertex0 >= 0) { // -format vertex avec sommet dans le graphe
      OutVertex(stream, Q, FORMAT.vertex0);
    } else { // -format list
      OutList(stream, Q);
      if (Q->n <= 0) {
        hm_printf(stream, "\n"); // s'il n'y a rien : il y aura une ligne vide
      }
    }
    break;

  case GG_F_MATRIX:
  case GG_F_SMATRIX:
    Header(stream, Q, "//", d);
    OutMatrix(stream, Q, FORMAT.format == GG_F_SMATRIX);
    if (Q->n <= 0) {
      hm_printf(stream, "\n"); // s'il n'y a rien : il y aura une ligne vide
    }
    break;

  case GG_F_XY:
    Header(stream, Q, "//", d);
    OutXY(stream, Q);
    break;

  case GG_F_CONSOLE:
    Header(stream, Q, "//", d);
    OutConsole(stream, Q);
    break;

  case GG_F_DOT:
    stream = OutDotInit(stream, Q, d);
    OUT.termS = ";";
    OUT.edgeS = Q->directed ? "->" : "--";
    OUT.indentS = "\t";
    edgesFct(stream, Q);
    OutDotEnd(stream, Q, d);
    break;

  case GG_F_HTML:
    OutHtmlInit(stream, Q, d);
    edgesFct(stream, Q);
    OutHtmlEnd(stream, Q, d);
    break;

  case GG_F_TIKZ:
    OutTikzInit(stream, Q, d);
    OUT.termS = ",";
    OUT.edgeS = Q->directed ? " -> " : " -- ";
    OUT.indentS = "    ";
    edgesFct(stream, Q);
    OutTikzEnd(stream, Q, d);
    break;

  case GG_F_GML:
    OutGmlInit(stream, Q, d);
    edgesFct(stream, Q);
    OutGmlEnd(stream, Q, d);
    break;

  case GG_F_GRAPHML:
    OutGraphmlInit(stream, Q, d);
    edgesFct(stream, Q);
    OutGraphmlEnd(stream, Q, d);
    break;

  case GG_F_TGF:
    OutTgfInit(stream, Q);
    edgesFct(stream, Q);
    break;

  case GG_F_VRML:
    OutVrmlInit(stream, Q, d);
    OutVrmlEdges(stream, Q);
    OutVrmlEnd(stream, Q, d);
    break;

  }

  if (Q->methods != stored) {
    free(d);
  }
  if (freeQ) {
    free_query(Q);
  }
}

static void Output_Callback(HM_OStream * stream, void * Qptr, bool freeQ)
{ OutputToStream(stream, Qptr, freeQ); }


void OutputGroupToStream(HM_OStream * stream, query_group_t QG, bool freeQ)
/*
  Écrit dans stream les graphes du groupe QG, avec leurs identifiants.
  Les identifiants non définis sont remplacés par le premier identifiant
  libre dans le groupe.
*/
{
  if (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML || FORMAT.format == GG_F_TIKZ) {
    FatalError(GGERR_INVALID_FORMAT_FOR_GROUP);
  }
  bool usedIds[QG.n];
  all_bits_off(usedIds);
  for (int i = 0; i < QG.n; ++i) {
    int id = QG.QG[i]->id;
    if (0 <= id && id < QG.n) {
      usedIds[id] = true;
    }
  }
  int id = 0;
  for (int i = 0; i < QG.n; ++i) {
    if (i > 0) {
      hm_printf(stream, "\n");
    }
    query * Q = QG.QG[i];
    if (Q->id < 0) {
      while (usedIds[id]) {
        ++id;
      }
      Q->id = id;
      ++id;
    }
    hm_printf(stream, "[%d] ", Q->id);
    int refs = Q->refs; // décrémenté si freeQ est vrai
    OutputToStream(stream, Q, freeQ);
    if (refs > 1 && Q->id < QG.n && !usedIds[Q->id]) {
      Q->id = -1;
    }
  }
  if (QG.n <= 0) {
    hm_printf(stream, "\n");
  }
}

void OutputGroup_Callback(HM_OStream * stream, void * QGptr, bool freeQ)
{
  query_group_t * QG = QGptr;
  OutputGroupToStream(stream, *QG, freeQ);
}


void Output(char const * filename, query * Q, bool freeQ)
{ OutputWrapper(filename, &Output_Callback, Q, freeQ); }

void OutputGroup(char const * filename, query_group_t QG, bool freeQ)
{ OutputWrapper(filename, &OutputGroup_Callback, &QG, freeQ); }
