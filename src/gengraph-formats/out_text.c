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

static void OutEdgesEnd(FILE * file, query * Q, graph * G, int * d, int * cpt)
/* Fin des fonctions OutEdges et OutEdgesFast. */
{
  if (FORMAT.format == GG_F_SIMPLE || (FORMAT.format == GG_F_DOT && !COLOR.list)) {
    for (int i = 0; i < Q->n; ++i) { // affichage des sommets isolés
      if (d[i] == 0) {
        OutIsol(file, Q, i, cpt);
      }
    }
  }

  if (*cpt > 0) {
    fprintf(file, "%s\n", OUT.termS); // nouvelle ligne si fini avant la fin de ligne
  }

  if (OUT.mem) {
    if (!Q->directed) {
      MakeGraphSym(G);
    }
    free_graph(Q->G);
    Q->G = G;
  }
}

int * OutEdgesFast(FILE * file, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, pour les formats
  textuels listant les arêtes uniformément. En même temps, compte les
  degrés, et éventuellement charge le graphe en mémoire. Mode -fast.
*/
{
  graph * G;
  int * dAlloc;
  if (OUT.mem) { // comme dans GenQueryGraph()
    G = new_graph(Q->n);
    G->sym = false; // attention : à cause de ça, d<>G->d possiblement
    DegreesZero(G);
    ALLOC0(dAlloc, G->n); // dAlloc[i] est la taille allouée pour G->L[i]
  }
  NALLOC0(int, d, Q->n); // degrés des sommets

  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché

  query_edge_data qe_data = {};
  while (QueryEdge(Q, &qe_data)) {
    int i = Q->i, j = Q->j; // car modifiés pour l'obtention du nom des sommets
    OutAdj(file, Q, i, j, &cpt, &lastV);

    if (OUT.mem) {
      if (G->d[i] >= dAlloc[i]) {
        dAlloc[i] = max(dAlloc[i] + 1, dAlloc[i] * 2);
        REALLOC(G->L[i], dAlloc[i]);
      }
      AddArc(G, i, j);
    }

    ++d[i];
    ++d[j];
  }

  if (OUT.mem) {
    free(dAlloc);
    for (int i = 0; i < Q->n; ++i) {
      REALLOC(G->L[i], G->d[i]);
    }
  }

  OutEdgesEnd(file, Q, G, d, &cpt);

  return d;
}

int * OutEdges(FILE * file, query * Q)
/*
  Écrit les arêtes du graphe de Q dans le fichier file, pour les formats
  textuels listant les arêtes uniformément. En même temps, compte les
  degrés, et éventuellement charge le graphe en mémoire. Mode non -fast.
*/
{
  graph * G;
  if (OUT.mem) { // comme dans GenQueryGraph()
    G = new_graph(Q->n);
    G->sym = false;
    DegreesZero(G);
  }
  NALLOC0(int, d, Q->n); // degrés des sommets

  int cpt = 0, lastV = -1; // compteur d'arêtes par ligne, numéro du dernier sommet affiché

  for (int i = 0; i < Q->n; ++i) {
    if (OUT.mem) ALLOC(G->L[i], G->n);
    for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
      QueryAdj(Q, i, j);
      for (int k = 0; k < Q->a; ++k) {
        OutAdj(file, Q, i, j, &cpt, &lastV);
        if (OUT.mem) AddArc(G, i, j);
      }
      d[i] += Q->a;
      d[j] += Q->a;
    }
    if (OUT.mem) REALLOC(G->L[i], G->d[i]);
  }

  OutEdgesEnd(file, Q, G, d, &cpt);

  return d;
}


int * OutList(FILE * file, query * Q)
/*
  Écrit dans le fichier file la liste d'adjacence de Q, ou celle d'un
  sommet seulement si FORMAT.vertex0>=0. En même temps, compte les
  degrés et les renvoie.
*/
{
  NALLOC0(int, d, Q->n);

  if (Q->genMode == GENMODE_FAST) { // mode -fast
    for (int i = 0; i < Q->n; ++i) {
      QueryList(Q, i);
      if (FORMAT.vertex0 < 0 || i == FORMAT.vertex0) {
        fprintf(file, "%s:", QueryName(Q, i));
        for (int a = 0; a < Q->d; ++a) {
          fprintf(file, " %s", QueryName(Q, Q->L[a]));
        }
        fprintf(file, "\n");
      }
      for (int a = 0; a < Q->d; ++a) {
        int j = Q->L[a];
        if (Q->directed || i <= j) {
          ++d[i];
          ++d[j];
        }
      }
      free(Q->L);
    }

  } else { // mode normal
    for (int i = 0; i < Q->n; ++i) {
      bool show = FORMAT.vertex0 < 0 || i == FORMAT.vertex0;
      if (show) fprintf(file, "%s:", QueryName(Q, i));
      for (int j = 0; j < Q->n; ++j) {
        QueryAdjOrdered(Q, i, j);
        if (show) {
          QueryName(Q, j);
          for (int k = 0; k < Q->a; ++k) {
            fprintf(file, " %s", Q->name);
          }
        }
        d[i] += Q->a;
        d[j] += Q->a;
      }
      if (show) fprintf(file, "\n");
    }
  }

  if (FORMAT.vertex0 >= Q->n) {
    fprintf(file, "\n"); // ligne vide si sommet à afficher est hors graphe
  }

  return d;
}


int * OutMatrix(FILE * file, query * Q, bool smatrix)
/*
  Écrit dans le fichier file la matrice complète (ou triangulaire
  supérieure si smatrix=true) de Q. En même temps, compte les degrés et
  les renvoie.
*/
{
  NALLOC0(int, d, Q->n);
  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < Q->n; ++j) {
      if (smatrix && j < i) {
        fprintf(file, " ");
      } else {
        QueryAdjOrdered(Q, i, j);
        fprintf(file, Q->a > 9 ? "+" : "%d", Q->a);
        if (i <= j || Q->directed) {
          d[i] += Q->a;
          d[j] += Q->a;
        }
      }
    }
    fprintf(file, "\n");
  }
  return d;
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
