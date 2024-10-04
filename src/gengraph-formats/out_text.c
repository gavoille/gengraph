#include "gengraph/errors.h"
#include "internal.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph/algos/algos.h>


static bool SelectFastMode(query * Q)
/*
  Décide s'il faut utiliser QUERY_LIST ou QUERY_GRAPH en mode -fast.
  Si aucun des deux ne fonctionne, c'est une erreur fatale.
  Dans le cas où QUERY_GRAPH est choisi, le graphe est chargé dans Q->G.
  Renvoie vrai si QUERY_LIST est choisi.

  Note : QUERY_GRAPH est obsolète, destiné à la suppression au profit
  de QUERY_LIST.
*/
{
  if (Q->n <= 0) {
    return true;
  } else if (QueryList(Q, 0) != 0) {
    QueryCall(Q, GRAPH);
    if (Q->G == NULL) {
      FatalError(GGERR_NO_FAST_VARIANT, Q->gType, Q->gName);
    }
    if (!Q->directed) MakeGraphSym(Q->G);
    return false;
  }
  free(Q->L);
  return true;
}


static void OutAdj(FILE * file, query * Q, int i, int j, int * cpt, int * lastV)
/*
  Écrit l'adjacence i-j ou i->j dans file, pour les formats simple et dot.
  Pour *cpt et *lastV, voir leur déclaration dans OutEdges().
*/
{
  if (i != *lastV) {
    if (*cpt > 0) fprintf(file, "%s ", OUT.termS);
    fprintf(file, "%s", VertexName(Q, i, FORMAT.format == GG_F_SIMPLE));
  }
  *lastV = j;
  fprintf(file, "%s%s", OUT.edgeS, VertexName(Q, j, FORMAT.format == GG_F_SIMPLE));
  ++*cpt;
  if (*cpt == FORMAT.width) {
    fprintf(file, "%s\n", OUT.termS);
    *cpt = 0;
    *lastV = -1;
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
  fprintf(file, "%s", VertexName(Q, i, FORMAT.format == GG_F_SIMPLE));
  ++*cpt;
  if (*cpt == FORMAT.width) {
    fprintf(file, "%s\n", OUT.termS);
    *cpt = 0;
  }
}

void OutEdgesFast(FILE * file, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, en prenant en charge
  quatre formats de FORMAT.format : simple, dot, html et latex-tkzgraph. Mode -fast.
*/
{
  bool useList = SelectFastMode(Q);

  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché
  for (int i = 0; i < Q->n; ++i) {
    if (useList) QueryList(Q, i);
    int d = useList ? Q->d : Q->G->d[i];
    int * L = useList ? Q->L : Q->G->L[i];
    for (int a = 0; a < d; ++a) {
      int j = L[a];
      if (Q->directed || i <= j) {
        switch (FORMAT.format) {
        case GG_F_DOT:
          if (COLOR.list) break;
        case GG_F_SIMPLE:
          OutAdj(file, Q, i, j, &cpt, &lastV);
          break;

        case GG_F_HTML:
          fprintf(file, "  { from: %d, to: %d },\n", i, j);
          break;

        case GG_F_LATEX_TKZGRAPH:
          fprintf(file, "  \\Edge(%d)(%d)\n", i, j);
        }

        ++OUT.d[i];
        ++OUT.d[j];
      }
    }
    if (useList) free(L);
  }

  if (FORMAT.format == GG_F_SIMPLE || (FORMAT.format == GG_F_DOT && !COLOR.list)) {
    for (int i = 0; i < Q->n; ++i) { // affichage des sommets isolés
      if (OUT.d[i] == 0) OutIsol(file, Q, i, &cpt);
    }
  }

  if (cpt > 0) fprintf(file, "%s\n", OUT.termS); // nouvelle ligne si fini avant la fin de ligne
}

void OutEdges(FILE * file, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, en prenant en charge
  quatre formats de FORMAT.format : simple, dot, html et latex-tkzgraph.
  Mode non -fast.

  En même temps, compte les degrés, et éventuellement charge le graphe en mémoire.

  TODO : On espère rendre cette longue fonction obsolète (ainsi que le mode normal
  dans GenQueryGraph et dans OutList) en implémentant le mode -fast dans tous les
  graphes.
*/
{
  graph * G;
  if (OUT.mem) { // comme dans GenQueryGraph()
    G = new_graph(Q->n);
    G->sym = false;
    DegreesZero(G);
  }

  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché
  for (int i = 0; i < Q->n; ++i) {
    if (OUT.mem) ALLOC(G->L[i], G->n);
    for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
      if (QueryAdj(Q, i, j)) {
        if (OUT.mem) AddArc(G, i, j);

        switch (FORMAT.format) {
        case GG_F_DOT:
          if (COLOR.list) break;
        case GG_F_SIMPLE:
          OutAdj(file, Q, i, j, &cpt, &lastV);
          break;

        case GG_F_HTML:
          fprintf(file, "  { from: %d, to: %d },\n", i, j);
          break;

        case GG_F_LATEX_TKZGRAPH:
          fprintf(file, "  \\Edge(%d)(%d)\n", i, j);
        }

        ++OUT.d[i];
        ++OUT.d[j];
      }
    }
    if (OUT.mem) REALLOC(G->L[i], G->d[i]);
  }

  if (FORMAT.format == GG_F_SIMPLE || (FORMAT.format == GG_F_DOT && !COLOR.list)) {
    for (int i = 0; i < Q->n; ++i) { // affichage des sommets isolés
      if (OUT.d[i] == 0) OutIsol(file, Q, i, &cpt);
    }
  }

  if (cpt > 0) fprintf(file, "%s\n", OUT.termS); // nouvelle ligne si fini avant la fin de ligne

  if (OUT.mem) {
    if (!Q->directed) MakeGraphSym(G);
    if (Q->G != NULL) free_graph(Q->G);
    Q->G = G;
  }
}


void OutList(FILE * file, query * Q)
/*
  Écrit dans le fichier file la liste d'adjacence de Q, ou celle d'un sommet
  seulement si FORMAT.vertex0>=0. En même temps, compte les degrés dans OUT.d.
*/
{
  if (Q->genMode != GENMODE_MATRIX) { // mode -fast
    bool useList = SelectFastMode(Q);
    for (int i = 0; i < Q->n; ++i) {
      if (useList) QueryList(Q, i);
      int d = useList ? Q->d : Q->G->d[i];
      int * L = useList ? Q->L : Q->G->L[i];
      if (FORMAT.vertex0 < 0 || i == FORMAT.vertex0) {
        fprintf(file, "%s:", VertexName(Q, i, true));
        for (int a = 0; a < d; ++a) {
          fprintf(file, " %s", VertexName(Q, L[a], true));
        }
        fprintf(file, "\n");
      }
      for (int a = 0; a < d; ++a) {
        int j = L[a];
        if (Q->directed || i <= j) {
          ++OUT.d[i];
          ++OUT.d[j];
        }
      }
      if (useList) free(L);
    }

  } else { // mode normal
    for (int i = 0; i < Q->n; ++i) {
      bool show = FORMAT.vertex0 < 0 || i == FORMAT.vertex0;
      if (show) fprintf(file, "%s:", VertexName(Q, i, true));
      for (int j = 0; j < Q->n; ++j) {
        if (QueryAdjOrdered(Q, i, j)) {
          if (show) fprintf(file, " %s", VertexName(Q, j, true));
          ++OUT.d[i];
          ++OUT.d[j];
        }
      }
      if (show) fprintf(file, "\n");
    }
  }

  if (FORMAT.vertex0 >= Q->n) {
    fprintf(file, "\n"); // ligne vide si sommet à afficher est hors graphe
  }
}


void OutMatrix(FILE * file, query * Q, bool smatrix)
/*
  Écrit dans le fichier file la matrice complète (ou triangulaire supérieure
  si smatrix=true) de Q. En même temps, compte les degrés dans OUT.d.
*/
{
  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < Q->n; ++j) {
      if (smatrix && j < i) {
        fprintf(file, " ");
      } else {
        bool adj = QueryAdjOrdered(Q, i, j);
        fprintf(file, adj ? "1" : "0");
        if (adj && (i <= j || Q->directed)) {
          ++OUT.d[i];
          ++OUT.d[j];
        }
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
  char fmt[17] = "%lf %lf\n"; // format d'affichage Q->xy->pos par défaut, soit 6 chiffres après le point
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
