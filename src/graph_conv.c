#include "graph_conv.h"
#include "settings.h"
#include "util_graph.h"
#include "range.h"
#include "graph_output.h"
#include "cli.h"


graph_group new_graph_group(int n)
{
  graph_group GG = { .n = n };
  ALLOC(GG.g, n);
  return GG;
}

void free_graph_group(graph_group GG)
{
  for (int i = 0; i < GG.n; ++i) free_graph(GG.g[i].G);
  free(GG.g);
}


extern inline gdesc_t * * GDesc_Insert(gdesc_t * * l, int v, int t);

void GDesc_Free(gdesc_t * l)
{
  while (l != NULL) {
    gdesc_t * p = l;
    l = l->next;
    free(p);
  }
}


graph * Matrix2Graph(int n, bool M[n][n])
/*
  Renvoie le graphe correspondant à la matrice d'adjacence n × n où
  seule la partie inférieure est utilisée. Les listes du graphe de
  retour sont triées et les champs ->m et ->sort sont mis à jour.
*/
{
  if (M == NULL || n <= 0) return NULL;
  graph * G = new_fullgraph(n);
  int m = 0;

  for (int u = 0; u < n; ++u) {
    for (int v = 0; v < u; ++v) {
      if (M[u][v]) {
        AddEdge(G, u, v); // ajoute u-v et v-u
        ++m; // une arête de plus
      }
    }
  }

  GraphRealloc(G, G->d); // réduit les listes

  G->m = m;
  G->sort = true;
  return G;
}


graph * Edges2Graph(int nbNodes, int nbEdges, couple const * edges)
/* Crée un graphe à partir d'une liste d'arêtes non orientées. */
{
  graph * G = new_graph(nbNodes);
  DegreesZero(G);
  for (int edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    ++G->d[edges[edgeNum].i];
    ++G->d[edges[edgeNum].j];
  }
  for (int v = 0; v < nbNodes; ++v) {
    ALLOC(G->L[v], G->d[v]);
  }
  DegreesZero(G);
  for (int edgeNum = 0; edgeNum < nbEdges; ++edgeNum) {
    couple edge = edges[edgeNum];
    G->L[edge.i][G->d[edge.i]] = edge.j;
    G->L[edge.j][G->d[edge.j]] = edge.i;
    ++G->d[edge.i];
    ++G->d[edge.j];
  }
  G->m = nbEdges;
  return G;
}

couple * Graph2Edges(graph* G)
/*
  Construit la liste des arêtes de G, chaque arête uv ne figure qu'une
  seule fois. On a, pour tout i, E[i].i < E[i].j. Le champ G->m est
  mis à jour.
*/
{
  assert(G->sym);
  int const m = G->m = CountEdges(G), n = G->n;
  int j = 0;
  NALLOC(couple, E, m);
  for (int u = 0; u < n; ++u){
    int d = G->d[u];
    for (int i = 0; i < d; ++i) {
      int v = G->L[u][i];
      if (u < v) E[j] = (couple){ u, v }, ++j;
    }
  }
  return E;
}


gdesc_t * File2List(FILE * f, int const * range)
/*
  Lit le fichier "f" contenant un graphe (ou un groupe) au format
  standard, orienté ou non, et retourne le contenu dans une liste.
  Tient compte de -shift mais pas des noms originaux (-label 1).

  Chaque élément de la liste est une paire d'entiers (item,type) où
  "type" précise le rôle joué par l'entier "item". Voir l'enum pour
  une description des types.

  Si, par exemple, le graphe est "0-1 2 1-2-3 5->4" alors la liste
  retournée sera { (0,T_NODE), (1,T_EDGE), (2,T_NODE), (1,T_NODE),
  (2,T_EDGE), (3,T_EDGE), (5,T_NODE), (4,T_ARC) }.

  Si le graphe est "0-(2 3) 4 5->(6 7)" alors la liste retournée sera
  { (0,T_NODE), (2,T_OPENE), (3,T_OPENE), (4,T_NODE), (5,T_NODE),
  (6,T_OPENA), (7,T_ARC) }. Autrement dit, T_OPENE et T_OPENA décrivent
  un groupe d'arêtes ou d'arcs.

  NB : "i-j-(k ...)" est correct mais pas "i-(j ...)-k".

  La fonction est généralisée à la lecture d'un groupe de graphes.
  Si le fichier contient "[5] 0-1 [8] 0->2-1" alors la liste
  contiendra { (2,T_NB), (5,T_ID), (0,T_NODE), (1,T_EDGE), (8,T_ID),
  (0,T_NODE), (2,T_ARC), (1,T_EDGE) }, où le premier élément (n,T_NB)
  signifie qu'il s'agit d'un groupe de n graphes, et où (u,T_ID)
  signifie que u est l'identifiant du graphe à venir.
*/
{
  int const defaultRange[] = { 2, R_TRUE };
  if (range == NULL) range = defaultRange;

  gdesc_t * GL = NULL, * * GL_next = &GL; // tête de la liste, et prochain élément

  int n = 0; // nb de graphes dans le groupe
  int t = -2; // t=T_EDGE/T_ARC si dans une étoile -(), t=-1 si on peut en ouvrir, t=-2 sinon
  bool skip = false; // pour InRange(), par défaut on lit tout

  #define fscanf_from(f, p, ...) (fseek(f, p, SEEK_SET), fscanf(f, __VA_ARGS__))
  fscanf(f, " ");
  while (!feof(f)) {
    long p = ftell(f);
    char c2[2]; // sentinelle pour fscanf()
    int v; // valeur lue
    bool error = false;

    if (fscanf(f, "//%*[^\n] "), ftell(f) >= p + 2) { // on a lu au moins 2 caractères -> commentaire

    } else if (fscanf_from(f, p, "[%d ]", &v) > 0 && v >= 0) { // remarque : devant %d, les espaces sont déjà sautées
      skip = !InRange(v, range);
      if (!skip) { GL_next = GDesc_Insert(GL_next, v, T_ID); ++n; }
    } else if (skip) {
      fscanf_from(f, p, " %*c"); // lit au moins un caractère

    // remarque : %u ne suffit pas à empêcher les valeurs négatives, donc on vérifie chaque fois si v>=0
    } else if (fscanf_from(f, p, " %1[-]", c2) <= 0 && fscanf_from(f, p, "%d", &v) > 0 && v >= 0) {
      if (t >= 0 && fscanf(f, " %1[)]", c2) > 0) {
        GL_next = GDesc_Insert(GL_next, v, t); t = -2;
      } else {
        GL_next = GDesc_Insert(GL_next, v, t < 0 ? T_NODE : t);
        if (t < -1) t = -1;
      }
    } else if (t < 0 && fscanf_from(f, p, "* ->%d", &v) > 0 && v >= 0) {
      GL_next = GDesc_Insert(GL_next, v, T_UNIN); t = -1;
    } else if (t == -1) {
      if (fscanf_from(f, p, "-%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_EDGE);
      } else if (fscanf_from(f, p, "->%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_ARC);
      } else if (fscanf_from(f, p, "- (%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENE);
        p = ftell(f);
        if (fscanf(f, " %1[)]", c2) > 0) t = -2;
        else { t = T_EDGE; fseek(f, p, SEEK_SET); }
      } else if (fscanf_from(f, p, "-> (%d", &v) > 0 && v >= 0) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENA);
        p = ftell(f);
        if (fscanf(f, " %1[)]", c2) > 0) t = -2;
        else { t = T_ARC; fseek(f, p, SEEK_SET); }
      } else if (fscanf_from(f, p, "- %1[*]", c2) > 0) {
        GL_next = GDesc_Insert(GL_next, -1, T_UNIV);
        t = -2;
      } else if (fscanf_from(f, p, "-> %1[*]", c2) > 0) {
        GL_next = GDesc_Insert(GL_next, -1, T_UNOUT);
        t = -2;
      } else {
        error = true;
      }
    } else {
      error = true;
    }

    if (error) {
      // rien d'adéquat
      cmd_string word = { "" };
      fscanf_from(f, p, "%16[!-~]", word.s);
      if (word.s[0] == '\0') FatalError(GGERR_NON_ASCII_PRINTABLE_DATA, p, fgetc(f));
      else FatalError(GGERR_WRONG_INPUT_FORMAT_AT, p, word.s);
    }

    fscanf(f, " ");
  }
  #undef fscanf_from

  if (t >= 0) FatalError(GGERR_WRONG_INPUT_AT_END);

  if (n > 0) { // il s'agit d'un groupe
    // on ajoute en tête de la liste un nouvel élément indiquant le nombre de graphes du groupe
    GDesc_Insert(&GL, n, T_NB);
  }

  return GL; // on retourne la tête
}

graph * List2Graph(gdesc_t * L, int flags)
/*
  Retourne le graphe G défini par L (qui ne doit pas contenir un groupe
  de graphes mais bien un seul graphe).

  Pour calculer les graphes (et leurs listes d'adjacence), on effectue
  plusieurs passes sur L :
  - une pour déterminer n ;
  - une pour calculer les degrés des sommets ;
  - une pour remplir G ;
  - éventuellement une pour libérer la liste L.
*/
{
  int n;

  if (flags & GCONV_USE_GLOBAL_SUBGRAPH) { // si sous-graphe défini par (GRAPH.V, GRAPH.NF)
    for (gdesc_t * p = L; p != NULL; p = p->next) {
      if (p->item < GRAPH.extraFirst) {
        p->item = GRAPH.V[p->item] - SETT.shift;
      } else {
        p->item -= GRAPH.extraFirst + GRAPH.NF;
      }
    }
    n = GRAPH.NF + GRAPH.NEXTRA; // on connaît n

  } else { // sinon, on calcule n, et on lit les valeurs min (=u) et valeur max (=v) de L
    int u = INT_MAX, v = -1;
    for (gdesc_t * p = L; p != NULL; p = p->next) {
      int x = p->item;
      assert(x >= 0);
      if (x < u) u = x;
      if (x > v) v = x;
    }
    if (L == NULL) u = 0;
    if (flags & GCONV_AUTO_SHIFT) { // on décale les valeurs dans [0,n[
      for (gdesc_t * p = L; p != NULL; p = p->next) {
        p->item -= u;
      }
      n = L == NULL ? 0 : v + 1 - u;
    } else {
      n = v + 1;
    }
  }

  NALLOCZ(int, D, n, 0);

  // lit les degrés (sortants) des sommets, et les met dans le tableau D
  int u; assert(L == NULL || L->type == T_NODE);
  bool x = true; // x vrai ssi on n'est PAS dans un groupe
  for (gdesc_t * p = L; p != NULL; p = p->next) {
    int v = p->item;
    switch (p->type) {
      case T_NODE:  x = true; break;
      case T_EDGE:  ++D[u]; ++D[v]; break;            // u-v
      case T_ARC:   ++D[u]; break;                    // u->v
      case T_OPENE: ++D[u]; ++D[v]; x = false; break; // u-(v
      case T_OPENA: ++D[u]; x = false; break;         // u->(v
      case T_UNIV:                                    // u-*
        D[u] += n - 2;
        for (v = 0; v < n; ++v) ++D[v];
        break;
      case T_UNOUT: D[u] += n - 1; break;             // u->*
      case T_UNIN:                                    // *->u
        x = true; u = v;
        for (v = 0; v < n; ++v) ++D[v];
        --D[u];
        break;
      default: assert(false);
    }
    if (x) u = v;
  }

  graph * G = new_graph(n); // graphe renvoyé
  for (int u = 0; u < n; ++u) {
    ALLOC(G->L[u], D[u]);
    G->d[u] = 0;
  }

  // remplit G
  x = true; // x vrai ssi on n'est PAS dans un groupe
  for (gdesc_t * p = L; p != NULL; p = p->next) {
    int v = p->item;
    switch (p->type) {
      case T_NODE:  x = true; break;
      case T_EDGE:  AddEdge(G, u, v); break;
      case T_ARC:   AddArc(G, u, v); G->sym = false; break;
      case T_OPENE: AddEdge(G, u, v); x = false; break;
      case T_OPENA: AddArc(G, u, v); G->sym = false; x = false; break;
      case T_UNIV:
        for (v = 0; v < n; ++v) if (v != u) AddEdge(G, u, v);
        break;
      case T_UNOUT:
        for (v = 0; v < n; ++v) if (v != u) AddArc(G, u, v);
        G->sym = false;
        break;
      case T_UNIN:
        x = true; u = v;
        for (v = 0; v < n; ++v) if (v != u) AddArc(G, v, u);
        G->sym = false;
        break;
      default: assert(false);
    }
    if (x) u = v;
  }

  if (!(flags & GCONV_DONT_FREE)) GDesc_Free(L);

  free(D);
  if (flags & GCONV_SORT_LISTS) SortGraphIfNeeded(G);
  return G;
}

graph_or_group_t List2Group(gdesc_t * L, int flags)
/*
  Construit et renvoie le groupe de graphes GG décrit par L,
  ou bien seulement le premier graphe G décrit par L si flags
  contient GCONV_SINGLE_GRAPH.
*/
{
  if (L == NULL || L->type != T_NB) { // graphe seul
    graph * G = List2Graph(L, flags);
    return flags & GCONV_SINGLE_GRAPH ? (graph_or_group_t){ .G = G } : (graph_or_group_t){ .GG = Graph2Group(G) };
  }

  graph_group GG = { .n = L->item };
  L = L->next;

  if (GG.n <= 0) {
    if (flags & GCONV_SINGLE_GRAPH) FatalError(GGERR_NO_GRAPH_FOUND);
    if (!(flags & GCONV_DONT_FREE)) GDesc_Free(L);
    return (graph_or_group_t){ .GG = GG };
  } else if (flags & GCONV_SINGLE_GRAPH) {
    GG.n = 1;
  }

  ALLOC(GG.g, GG.n);

  for (int i = 0; i < GG.n; ++i) { // pour chaque graphe
    if (L == NULL || L->type != T_ID) FatalError(GGERR_INVALID_GRAPH_GROUP_FORMAT);
    GG.g[i].id = L->item;
    gdesc_t * dStart = L->next, * * dEnd = &L->next; // début et fin de description du graphe i
    L = L->next;
    while (L != NULL && L->type != T_ID) { dEnd = &L->next; L = L->next; } // cherche la fin du graphe i
    // ici le graphe i va de dStart à *dEnd=L non inclus
    *dEnd = NULL; // tronque
    GG.g[i].G = List2Graph(dStart, flags | GCONV_DONT_FREE);
    *dEnd = L; // recolle
  }

  if (flags & GCONV_SORT_IDS) {
    static_assert((char const *)&GG.g[0].id == (char const *)&GG.g[0]); // id doit être le premier champ
    QSORT(GG.g, GG.n, fcmp_int);
  }

  if (!(flags & GCONV_DONT_FREE)) GDesc_Free(L);

  // extrait le premier graphe
  if (flags & GCONV_SINGLE_GRAPH) {
    graph * G = GG.g[0].G;
    free(GG.g);
    return (graph_or_group_t){ .G = G };
  }

  return (graph_or_group_t){ .GG = GG };
}

graph_or_group_t Path2Group(cstring path, int flags)
/*
  Renvoie un graphe ou un groupe à partir d'un chemin :
  soit <fichier> soit <fichier>:<sélecteur>.
*/
{
  int range[CMDMAX] = { 2, R_TRUE }; // par défaut : range toujours vrai

  FILE * f = strcmp(path, "-") ? fopen(path, "r") : stdin;
  if (f == NULL) {
    cstring r = strchr(path, ':'); // est-ce <fichier>:<sélecteur> ?
    if (r == NULL) FatalError(GGERR_CANNOT_ACCESS_FILE, path);
    char path2[r - path + 1];
    sprintf(path2, "%.*s", (int)(r - path), path);
    f = strcmp(path2, "-") ? fopen(path2, "r") : stdin;
    if (f == NULL) FatalError(GGERR_CANNOT_ACCESS_FILE, path2);
    ReadRange(r + 1, range);
  }

  if (fseek(f, 0, SEEK_CUR) != 0) {
    // fseek() ne fonctionne pas (cas des tubes, notamment l'entrée des terminaux), on utilise un fichier temporaire
    FILE * f2 = tmpfile();
    int c;
    while ((c = fgetc(f)) != EOF) fputc(c, f2);
    rewind(f2);
    if (f != stdin) fclose(f);
    f = f2;
  }

  graph_or_group_t GG = List2Group(File2List(f, range), flags);
  fclose(f);
  return GG;
}

graph_or_group_t String2Group(cstring str, int flags)
/*
  Renvoie un graphe ou un groupe à partir d'une description au format standard
  donnée directement en paramètre.
*/
{
  FILE *f = tmpfile();
  fputs(str, f);
  rewind(f);

  graph_or_group_t GG = List2Group(File2List(f, NULL), flags);
  fclose(f);
  return GG;
}


graph_group Graph2Group(graph * G)
/* Renvoie un groupe composé d'un seul graphe G d'id 0. */
{
  graph_group GG = { .n = 1 };
  ALLOC(GG.g, 1);
  GG.g[0].id = 0;
  GG.g[0].G = G;
  return GG;
}
