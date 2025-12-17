#include "gengraph-formats/format.h"
#include "internal.h"
#include "color.h"

#include <ctype.h>


format_settings FORMAT = {
    .vertex0 = -1,
    .width = 12,
  };

view_settings VIEW = { .vSize = 1., .dot = { .eLen = 1., .filter = "neato" } };

out_info OUT = {};


static void GuessFormat(cstring filename)
/*
  Enregistre dans FORMAT.format et éventuellement VIEW.dot.format le
  format correspondant au nom de fichier donné, si le format défini est
  « auto ».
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
        FORMAT.format = GG_F_TIKZ;
      } else if (strcmp(ext, "graphml") == 0 || strcmp(ext, "xml") == 0) {
        FORMAT.format = GG_F_GRAPHML;
      } else if (strcmp(ext, "tgf") == 0) {
        FORMAT.format = GG_F_TGF;
      } else {
        FORMAT.format = GG_F_DOT;
        VIEW.dot.format = strcmp(ext, "dot") == 0 || strcmp(ext, "gv") == 0 ? NULL : lastDot + 1;
      }
    }
  }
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
    for (int Qnum = 0; Qnum < Q->param.QLen; ++Qnum) {
      InitQueryLabeling(Q->param.Q[Qnum], level + 1);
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

  InitQueryLabeling(Q, 1);

  QueryInit(Q);

  // la plupart des cas de -vcolor requièrent que le graphe soit stocké en mémoire
  OUT.mem = (COLOR.vColor >= VCOLOR_DEGM || COLOR.list) &&
      (FORMAT.format == GG_F_DOT || FORMAT.format == GG_F_HTML);

  int * (* edgesFct)(FILE *, query *) = // fonction pour écrire des arêtes
      Q->genMode == GENMODE_FAST ? OutEdgesFast : OutEdges;
  int * d = NULL; // degrés des sommets

  switch (FORMAT.format) {
  case GG_F_NONE:
    if (FORMAT.header) {
      d = CountDegs(Q);
      Header(file, Q, HEADER_BASE | HEADER_EDGES, "//", d);
    }
    break;

  case GG_F_SIMPLE:
    if (FORMAT.header) Header(file, Q, HEADER_BASE, "//", NULL);
    OUT.termS = OUT.indentS = "";
    OUT.edgeS = Q->directed ? "->" : "-";
    d = edgesFct(file, Q);
    if (Q->n <= 0) fprintf(file, "\n"); // s'il n'y a rien : il y aura une ligne vide
    if (FORMAT.header) Header(file, Q, HEADER_EDGES, "//", d);
    break;

  case GG_F_LIST:
    if (FORMAT.header) Header(file, Q, HEADER_BASE, "//", NULL);
    d = OutList(file, Q);
    if (Q->n <= 0) fprintf(file, "\n"); // s'il n'y a rien : il y aura une ligne vide
    if (FORMAT.header) Header(file, Q, HEADER_EDGES, "//", d);
    break;

  case GG_F_MATRIX:
  case GG_F_SMATRIX:
    if (FORMAT.header) Header(file, Q, HEADER_BASE, "//", NULL);
    d = OutMatrix(file, Q, FORMAT.format == GG_F_SMATRIX);
    if (Q->n <= 0) fprintf(file, "\n"); // s'il n'y a rien : il y aura une ligne vide
    if (FORMAT.header) Header(file, Q, HEADER_EDGES, "//", d);
    break;

  case GG_F_XY:
    if (FORMAT.header) {
      d = CountDegs(Q);
      Header(file, Q, HEADER_BASE | HEADER_EDGES, "//", d);
    }
    OutXY(file, Q);
    break;

  case GG_F_DOT:
    file = OutDotInit(file, Q);
    OUT.termS = ";";
    OUT.edgeS = Q->directed ? "->" : "--";
    OUT.indentS = "\t";
    d = edgesFct(file, Q);
    OutDotEnd(file, Q, d);
    break;

  case GG_F_HTML:
    OutHtmlInit(file, Q);
    d = edgesFct(file, Q);
    OutHtmlEnd(file, Q, d);
    break;

  case GG_F_TIKZ:
    OutTikzInit(file, Q);
    OUT.termS = ",";
    OUT.edgeS = Q->directed ? " -> " : " -- ";
    OUT.indentS = "    ";
    d = edgesFct(file, Q);
    OutTikzEnd(file, Q, d);
    break;

  case GG_F_GRAPHML:
    OutGraphmlInit(file, Q);
    d = edgesFct(file, Q);
    OutGraphmlEnd(file, Q, d);
    break;

  case GG_F_TGF:
    OutTgfInit(file, Q);
    d = edgesFct(file, Q);
    break;
  }

  free(d);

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
