#include "internal.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>


static cstring VertexName(query * Q, int i)
/*
  Renvoie le nom d'un sommet, enregistré dans Q->name. En général, il
  s'agit du nom retourné par QueryName(). Mais dans le cas des formats
  graphiques, ce nom est le numéro du sommet.
*/
{
  switch (FORMAT.format) {
  case GG_F_DOT:
    sprintf(Q->name, "%d", i);
    break;
  case GG_F_TIKZ:
    sprintf(Q->name, "(%d)", i);
    break;
  default:
    QueryName(Q, i);
  }
  return Q->name;
}

static void OutAdj(FILE * file, query * Q, int i, int j, int * cpt, int * lastV)
/*
  Écrit l'adjacence i-j ou i->j dans file, pour les formats d'arêtes.
  Pour *cpt et *lastV, voir leur déclaration dans OutEdges().
*/
{
  switch (FORMAT.format) {
  case GG_F_DOT:
    if (COLOR.list) break;
  case GG_F_SIMPLE:
  case GG_F_TIKZ:
    if (i != *lastV) { // nécessité d'écrire i
      if (*cpt == 0) fprintf(file, "%s", OUT.indentS);
      else fprintf(file, "%s ", OUT.termS);
      fprintf(file, "%s", VertexName(Q, i));
    }
    *lastV = j; // écriture de j
    fprintf(file, "%s%s", OUT.edgeS, VertexName(Q, j));
    ++*cpt;
    if (*cpt == FORMAT.width) { // nécessité de revenir à la ligne
      fprintf(file, "%s\n", OUT.termS);
      *cpt = 0;
      *lastV = -1;
    }
    break;

  case GG_F_HTML:
    fprintf(file, "  { from: %d, to: %d },\n", i, j);
    break;

  case GG_F_GML:
    fprintf(file, "  edge [\n");
    fprintf(file, "    source %d\n", i);
    fprintf(file, "    target %d\n", j);
    fprintf(file, "  ]\n");
    break;

  case GG_F_GRAPHML:
    fprintf(file, "    <edge source=\"%d\" target=\"%d\"/>\n", i, j);
    break;

  case GG_F_TGF:
    fprintf(file, "%d %d\n", i, j);
  }
}

static void OutIsol(FILE * file, query * Q, int i, int * cpt)
/*
  Écrit un sommet isolé (i) dans file, pour les formats simple et dot.
  *cpt est le compteur qui implique un retour à la ligne lorsqu'il
  atteint FORMAT.width.
*/
{
  if (*cpt > 0) fprintf(file, "%s ", OUT.termS);
  fprintf(file, "%s", VertexName(Q, i));
  ++*cpt;
  if (*cpt == FORMAT.width) {
    fprintf(file, "%s\n", OUT.termS);
    *cpt = 0;
  }
}

static void OutEdgesEnd(FILE * file, query * Q, bits_t found[bitnslots(Q->n)], int * cpt)
/* Fin des fonctions OutEdges et OutEdgesFast. */
{
  if (FORMAT.format == GG_F_SIMPLE || (FORMAT.format == GG_F_DOT && !COLOR.list)) {
    for (int i = 0; i < Q->n; ++i) { // affichage des sommets isolés
      if (!bit(found, i)) {
        OutIsol(file, Q, i, cpt);
      }
    }
  }

  if (*cpt > 0) {
    fprintf(file, "%s\n", OUT.termS); // nouvelle ligne si fini avant la fin de ligne
  }
}

void OutEdgesFast(FILE * file, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, pour les formats
  textuels listant les arêtes uniformément. Mode -fast.
*/
{
  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché
  NALLOC0(bits_t, found, bitnslots(Q->n)); // marque les sommets non isolés

  query_edge_data qe_data = {};
  while (QueryEdge(Q, &qe_data)) {
    int i = Q->i, j = Q->j; // car modifiés pour l'obtention du nom des sommets
    bit_on(found, i);
    bit_on(found, j);
    OutAdj(file, Q, i, j, &cpt, &lastV);
  }

  OutEdgesEnd(file, Q, found, &cpt);

  free(found);
}

void OutEdges(FILE * file, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, pour les formats
  textuels listant les arêtes uniformément. Mode non -fast.
*/
{
  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché
  NALLOC0(bits_t, found, bitnslots(Q->n)); // marque les sommets non isolés

  for (int i = 0; i < Q->n; ++i) {
    for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
      QueryAdj(Q, i, j);
      for (int k = 0; k < Q->a; ++k) {
        bit_on(found, i);
        bit_on(found, j);
        OutAdj(file, Q, i, j, &cpt, &lastV);
      }
    }
  }

  OutEdgesEnd(file, Q, found, &cpt);

  free(found);
}


void OutVertex(FILE * file, query * Q, int i)
/*
  Écrit dans le fichier file la liste des voisins du sommet i dans le
  graphe de la requête Q.
*/
{
  if (Q->genMode == GENMODE_FAST) { // mode -fast
    QueryList(Q, i);
    fprintf(file, "%s:", QueryName(Q, i));
    for (int a = 0; a < Q->d; ++a) {
      fprintf(file, " %s", QueryName(Q, Q->L[a]));
    }
    fprintf(file, "\n");
    free(Q->L);

  } else { // mode normal
    fprintf(file, "%s:", QueryName(Q, i));
    for (int j = 0; j < Q->n; ++j) {
      QueryAdjOrdered(Q, i, j);
      QueryName(Q, j);
      for (int k = 0; k < Q->a; ++k) {
        fprintf(file, " %s", Q->name);
      }
      fprintf(file, "\n");
    }
  }
}

void OutList(FILE * file, query * Q)
/* Écrit dans le fichier file la liste d'adjacence de Q. */
{
  for (int i = 0; i < Q->n; ++i) {
    OutVertex(file, Q, i);
  }
}


void OutMatrix(FILE * file, query * Q, bool smatrix)
/*
  Écrit dans le fichier file la matrice complète (ou triangulaire
  supérieure si smatrix=true) de Q.
*/
{
  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < Q->n; ++j) {
      if (smatrix && j < i) {
        fprintf(file, " ");
      } else {
        QueryAdjOrdered(Q, i, j);
        fprintf(file, Q->a > 9 ? "+" : "%d", Q->a);
      }
    }
    fprintf(file, "\n");
  }
}


void OutXY(FILE * file, query * Q)
/* Écrit dans le fichier file les coordonnées des sommets, pour le format XY. */
{
  if (Q->xy == NULL || Q->xy->pos == NULL) {
    FatalError(GGERR_NOT_GEOMETRIC_GRAPH, "-format xy");
  }
  char fmt[32] = "%lf %lf\n"; // format d'affichage Q->xy->pos par défaut, soit 6 chiffres après le point
  fprintf(file, "%d\n", Q->n); // nombre de sommets final
  point const * pos = Q->xy->pos;
  if (Q->xy->round >= DBL_DIG) { // par défaut vérifie si que coordonnées entières
    int x = 0;
    while (x < Q->n && pos[x].x == floor(pos[x].x) && pos[x].y == floor(pos[x].y)) {
      x++;
    }
    if (x == Q->n) Q->xy->round = 0; // si que des coordonnées entières, on fait comme si Q->xy->round=0
  }
  if (Q->xy->round < DBL_DIG) { // construit le nouveau format
    int r = max(Q->xy->round, 0); // si Q->xy->round<0 -> 0
    sprintf(fmt, "%%.%dlf %%.%dlf\n", r, r);
  }
  for (int x = 0; x < Q->n; ++x) { // affiche les coordonnées au format fmt
    fprintf(file, fmt, pos[x].x, pos[x].y);
  }
}


void OutTgfInit(FILE * file, query * Q)
/* Début de la sortie du format TGF. */
{
  for (int i = 0; i < Q->n; ++i) {
    if (FORMAT.label.type != 0) {
      fprintf(file, "%d %s\n", i, QueryName(Q, i));
    } else {
      fprintf(file, "%d\n", i);
    }
  }
  fprintf(file, "#\n");
}
