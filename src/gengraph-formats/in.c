#include "in.h"
#include <gengraph/selectors.h>


static graph_group Graph2Group(graph * G)
/* Renvoie un groupe composé d'un seul graphe G d'id 0. */
{
  graph_group GG = { .n = 1 };
  ALLOC(GG.g, 1);
  GG.g[0].id = 0;
  GG.g[0].G = G;
  return GG;
}


// Types pour gdesc_t, conçus pour correspondre au format standard
enum {
  // fondamentaux
  T_NODE,  // u : item est un sommet u
  T_EDGE,  // -v : item est un sommet v connecté au précédent de la liste par une arête
  T_ARC,   // ->v : item est un sommet v connecté au précédent de la liste par un arc

  // sucres
  T_OPENE, // -(v ... : item est le premier sommet v d'un groupe d'arêtes
  T_OPENA, // ->(v ... : item est le premier sommet v d'un groupe d'arcs
  T_UNIV,  // -* : item=-1 et le sommet précédent est universel u-(0 ... n-1) sauf u-u
  T_UNOUT, // ->* : item=-1 et le sommet précédent est universel u->(0 ... n-1) sauf u->u
  T_UNIN,  // *->u : item est un sommet universel (0 ... n-1)-> sauf u->u

  // pour les groupes
  T_ID,    // [i] : item est l'identifiant d'un nouveau graphe d'un groupe
  T_NB,    // (en tête de description) item est le nombre de graphes du groupe
};

// Liste chaînée décrivant un graphe ou un groupe de graphes
typedef struct gdesc_t gdesc_t;
struct gdesc_t {
  int type, item;
  gdesc_t * next;
};


static gdesc_t * * GDesc_Insert(gdesc_t * * l, int v, int t)
/*
  Écrit (v,t) dans *l, en utilisant la valeur initiale de *l pour
  ->next. Renvoie un pointeur sur le nouvel élément ->next.
*/
{
  NALLOCO(gdesc_t, elem, { .item = v, .type = t, .next = *l });
  *l = elem;
  return &elem->next;
}

static void GDesc_Free(gdesc_t * l)
{
  while (l != NULL) {
    gdesc_t * p = l;
    l = l->next;
    free(p);
  }
}


static graph * List2Graph(gdesc_t * L, int flags)
/*
  Retourne le graphe G défini par L (qui ne doit pas contenir un groupe
  de graphes mais bien un seul graphe).

  Pour calculer les graphes (et leurs listes d'adjacence), on effectue
  plusieurs passes sur L :
  - une pour déterminer n ;
  - une pour calculer les degrés des sommets ;
  - une pour remplir G ;
  - éventuellement une pour libérer la liste L.

  Pour les drapeaux : voir les valeurs commençant par GCONV_.
*/
{
  assert(L == NULL || L->type == T_NODE || L->type == T_UNIN);

  // on détermine n à partir du plus haut numéro de sommet
  int n = 0;
  for (gdesc_t * p = L; p != NULL; p = p->next) {
    int v = p->item;
    if (v >= 0 && v >= n) {
      n = v + 1;
    }
  }

  NALLOC0(int, d, n);

  // lit les degrés (sortants) des sommets, et les met dans le tableau d
  int u;
  bool notInGroup = true; // vrai ssi on n'est PAS dans un groupe
  for (gdesc_t * p = L; p != NULL; p = p->next) {
    int v = p->item;
    switch (p->type) {
      case T_NODE:  notInGroup = true; break;
      case T_EDGE:  ++d[u]; if (u != v) ++d[v]; break; // u-v
      case T_ARC:   ++d[u]; break;                     // u->v
      case T_OPENE:                                    // u-(v
        ++d[u]; if (u != v) ++d[v];
        notInGroup = false;
        break;
      case T_OPENA: ++d[u]; notInGroup = false; break; // u->(v
      case T_UNIV:                                     // u-*
        d[u] += n - 2;
        for (int w = 0; w < n; ++w) ++d[w];
        break;
      case T_UNOUT: d[u] += n - 1; break;              // u->*
      case T_UNIN:                                     // *->u
        notInGroup = true;
        for (int w = 0; w < n; ++w) ++d[w];
        --d[v];
        break;
      default: assert(false);
    }
    if (notInGroup && v >= 0) u = v;
  }

  graph * G = new_graph(n); // graphe renvoyé
  for (int u = 0; u < n; ++u) {
    ALLOC(G->L[u], d[u]);
    G->d[u] = 0;
  }

  // remplit G
  notInGroup = true; // vrai ssi on n'est PAS dans un groupe
  for (gdesc_t * p = L; p != NULL; p = p->next) {
    int v = p->item;
    switch (p->type) {
      case T_NODE:  notInGroup = true; break;
      case T_EDGE:  if (u == v) AddArc(G, u, v); else AddEdge(G, u, v); break;
      case T_ARC:   AddArc(G, u, v); G->sym = false; break;
      case T_OPENE:
        if (u == v) AddArc(G, u, v); else AddEdge(G, u, v);
        notInGroup = false;
        break;
      case T_OPENA: AddArc(G, u, v); G->sym = false; notInGroup = false; break;
      case T_UNIV:
        for (int w = 0; w < n; ++w) if (w != u) AddEdge(G, u, w);
        break;
      case T_UNOUT:
        for (int w = 0; w < n; ++w) if (w != u) AddArc(G, u, w);
        G->sym = false;
        break;
      case T_UNIN:
        notInGroup = true;
        for (int w = 0; w < n; ++w) if (w != v) AddArc(G, w, v);
        G->sym = false;
        break;
      default: assert(false);
    }
    if (notInGroup && v >= 0) u = v;
  }

  if ((flags & GCONV_DONT_FREE) != GCONV_DONT_FREE) GDesc_Free(L);

  free(d);
  return G;
}

graph_or_group_t List2Group(gdesc_t * L, int flags)
/*
  Construit et renvoie le groupe de graphes GG décrit par L,
  ou bien seulement le premier graphe G décrit par L si flags
  contient GCONV_SINGLE_GRAPH.

  Pour les drapeaux : voir les valeurs commençant par GCONV_.
*/
{
  if (L == NULL || L->type != T_NB) { // graphe seul
    graph * G = List2Graph(L, flags);
    return (flags & GCONV_SINGLE_GRAPH) == GCONV_SINGLE_GRAPH ?
      (graph_or_group_t){ .G = G } : (graph_or_group_t){ .GG = Graph2Group(G) };
  }

  graph_group GG = { .n = L->item };
  gdesc_t * elem = L->next;

  if (GG.n <= 0) {
    if ((flags & GCONV_SINGLE_GRAPH) == GCONV_SINGLE_GRAPH) FatalError(GGERR_NO_GRAPH_FOUND);
    if ((flags & GCONV_DONT_FREE) != GCONV_DONT_FREE) GDesc_Free(L);
    return (graph_or_group_t){ .GG = GG };
  } else if (flags & GCONV_SINGLE_GRAPH) {
    GG.n = 1;
  }

  ALLOC(GG.g, GG.n);

  for (int i = 0; i < GG.n; ++i) { // pour chaque graphe
    if (elem == NULL || elem->type != T_ID) FatalError(GGERR_INVALID_GRAPH_GROUP_FORMAT);
    GG.g[i].id = elem->item;
    gdesc_t * * dStart = &elem->next, * * dEnd; // début et fin de description du graphe i
    do {
      dEnd = &elem->next; // cherche la fin du graphe i
      elem = elem->next;
    } while (elem != NULL && elem->type != T_ID);
    // ici le graphe i va de *dStart à *dEnd=elem non inclus
    *dEnd = NULL; // tronque
    GG.g[i].G = List2Graph(*dStart, flags | GCONV_DONT_FREE);
    *dEnd = elem; // recolle
  }

  if ((flags & GCONV_DONT_FREE) != GCONV_DONT_FREE) GDesc_Free(L);

  // extrait le premier graphe
  if ((flags & GCONV_SINGLE_GRAPH) == GCONV_SINGLE_GRAPH) {
    graph * G = GG.g[0].G;
    free(GG.g);
    return (graph_or_group_t){ .G = G };
  }

  return (graph_or_group_t){ .GG = GG };
}


gdesc_t * File2List(FILE * f, bool (* idFilter)(void * arg, int id), void * arg)
/*
  Lit le fichier "f" contenant un graphe ou un groupe de graphes
  au format standard, et retourne le contenu dans une liste.

  Exemple pour le fichier :
    [0] 0-1 2 1-2-3 5->4
    [1] 0-(2 3) 4 5->(6 7)
    [5] 0-1
    [8] 0->2-1
  La liste retournée sera : {
    (T_NB, 4),
    (T_ID, 0), (T_NODE, 0), (T_EDGE, 1), (T_NODE, 2), (T_NODE, 1),
      (T_EDGE, 2), (T_EDGE, 3), (T_NODE, 5), (T_ARC, 4),
    (T_ID, 1), (T_NODE, 0), (T_OPENE, 2), (T_EDGE, 3), (T_NODE, 4),
      (T_NODE, 5), (T_OPENA, 6), (T_ARC, 7)
    (T_ID, 5), (T_NODE, 0), (T_EDGE, 1),
    (T_ID, 8), (T_NODE, 0), (T_ARC, 2), (T_EDGE, 1)
  }
*/
{
  gdesc_t * GL = NULL, * * GL_next = &GL; // tête de la liste, et prochain élément

  int n = 0; // nb de graphes dans le groupe
  int t = -2; // t=T_EDGE/T_ARC si dans une étoile -(), t=-1 si on peut en ouvrir, t=-2 sinon
  bool skip = false; // on saute les graphes d'id pas dans idSel

  // même si fscanf() échoue, elle risque de faire avancer la lecture, donc on utilise fseek() constamment
  #define fscanf_from(f, p, ...) (fseek(f, p, SEEK_SET), fscanf(f, __VA_ARGS__))
  /*
    %u ne suffit malheureusement pas à empêcher les valeurs négatives ni « -0 ». On utilise cette macro
    pour scanner les entiers naturels de façon sure, en commençant par vérifier qu'il y a bien un chiffre.
    Remarque : devant %d, les espaces sont déjà sautées. On autorise les espaces partout.
  */
  #define fscanf_natint(f, p, prefix, suffix, s, v) \
    (fscanf_from(f, p, prefix " %1[0-9]", s) == 1 ? fscanf_from(f, p, prefix "%d " suffix, v) : 0)
  fscanf(f, " ");
  while (!feof(f)) {
    long p = ftell(f);
    char s[2]; // sentinelle pour fscanf()
    int v; // valeur lue
    bool error = false;

    if (fscanf(f, "//%*[^\n] "), ftell(f) >= p + 2) { // on a lu au moins 2 caractères -> commentaire

    } else if (fscanf_natint(f, p, "[", "]", s, &v) == 1) {
      skip = idFilter != NULL && !idFilter(arg, v);
      if (!skip) { GL_next = GDesc_Insert(GL_next, v, T_ID); ++n; }
    } else if (skip) {
      fscanf_from(f, p, " %*c"); // saute au moins un caractère

    } else if (fscanf_natint(f, p, , , s, &v) == 1) {
      if (t >= 0 && fscanf(f, " %1[)]", s) == 1) {
        GL_next = GDesc_Insert(GL_next, v, t); t = -2;
      } else {
        GL_next = GDesc_Insert(GL_next, v, t < 0 ? T_NODE : t);
        if (t < -1) t = -1;
      }
    } else if (t < 0 && fscanf_natint(f, p, "* -> ", , s, &v) == 1) {
      GL_next = GDesc_Insert(GL_next, v, T_UNIN); t = -1;
    } else if (t == -1) {
      if (fscanf_natint(f, p, "- ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_EDGE);
      } else if (fscanf_natint(f, p, "-> ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_ARC);
      } else if (fscanf_natint(f, p, "- ( ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENE);
        p = ftell(f);
        if (fscanf(f, " %1[)]", s) == 1) t = -2;
        else { t = T_EDGE; fseek(f, p, SEEK_SET); }
      } else if (fscanf_natint(f, p, "-> ( ", , s, &v) == 1) {
        GL_next = GDesc_Insert(GL_next, v, T_OPENA);
        p = ftell(f);
        if (fscanf(f, " %1[)]", s) == 1) t = -2;
        else { t = T_ARC; fseek(f, p, SEEK_SET); }
      } else if (fscanf_from(f, p, "- %1[*]", s) == 1) {
        GL_next = GDesc_Insert(GL_next, -1, T_UNIV);
        t = -2;
      } else if (fscanf_from(f, p, "-> %1[*]", s) == 1) {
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
      char word[17] = "";
      fscanf_from(f, p, "%16[!-~]", word); // ! à ~ : caractères 33 à 126, ASCII imprimables
      if (word[0] == '\0') FatalError(GGERR_NON_ASCII_PRINTABLE_DATA, p, fgetc(f));
      else FatalError(GGERR_WRONG_INPUT_FORMAT_AT, p, word);
    }

    fscanf(f, " ");
  }
  #undef fscanf_from
  #undef next_is_figure

  if (t >= 0) FatalError(GGERR_WRONG_INPUT_AT_END);

  if (n > 0) { // on a un groupe
    // on ajoute en tête de la liste un nouvel élément indiquant le nombre de graphes du groupe
    GDesc_Insert(&GL, n, T_NB);
  }

  return GL; // on retourne la tête
}


graph_or_group_t Path2Group(cstring path, int flags)
/*
  Renvoie un graphe ou un groupe à partir d'un chemin :
  soit <fichier> soit <fichier>:<sélecteur>.
*/
{
  intsel_t * idSel = NULL;

  FILE * f = strcmp(path, "-") == 0 ? stdin : fopen(path, "rb");
  if (f == NULL) {
    cstring r = strrchr(path, ':'); // est-ce <fichier>:<sélecteur> ?
    if (r == NULL) FatalError(GGERR_CANNOT_ACCESS_FILE, path);
    char path2[r - path + 1];
    sprintf(path2, "%.*s", (int)(r - path), path);
    f = strcmp(path2, "-") == 0 ? stdin : fopen(path2, "rb");
    if (f == NULL) FatalError(GGERR_CANNOT_ACCESS_FILE, path2);
    idSel = new_intsel(r + 1);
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

  void const * idFilter = idSel == NULL ? NULL : IntSelMatch;
  graph_or_group_t GG = List2Group(File2List(f, idFilter, idSel), flags);
  fclose(f);
  free_intsel(idSel);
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

  graph_or_group_t GG = List2Group(File2List(f, NULL, NULL), flags);
  fclose(f);
  return GG;
}
