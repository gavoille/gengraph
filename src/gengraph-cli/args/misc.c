#include "args.h"
#include "../util.h"
#include "../algos/check.h"
#include "../algos/tests.h"
#include "../command/args.h"
#include <gengraph/graph.h>
#include <gengraph/xy.h>
#include <gengraph-formats/format.h>

#include <clihe.h>


query * GetLastQuery(void)
/*
  Renvoie la requête au sommet de la pile, en vérifiant qu'il y en a
  une.
*/
{
  if (QSTACK.cur < 0) {
    FatalError(GGERR_REQUIRES_GRAPH, GetCurInstrStr().s);
  }
  return QSTACK.stack[QSTACK.cur];
}

void InitializedIsError(query * Q, bool orSingleRef)
/*
  Vérifie que la requête Q n'est pas initialisée. Les requêtes
  initialisées sont ainsi verrouillées, car sinon leur génération
  risquerait tout bonnement de faire planter le programme. Parfois, le
  problème est seulement que l'effet de l'option se répercuterait sur
  les différentes références de la requête, auquel cas orSingleRef doit
  être mis à vrai.
*/
{
  if (Q->initialized && (!orSingleRef || Q->refs > 1)) {
    FatalError(GGERR_INVALID_ON_INITIALIZED, GetCurInstrStr().s, Q->gName);
  }
}

query * GetLastQNonInit(bool orSingleRef)
/* Appelle GetLastQuery() puis InitializedIsError(orSingleRef). */
{
  query * Q = GetLastQuery();
  InitializedIsError(Q, orSingleRef);
  return Q;
}


static void PrintStack(bool tree)
/*
  Sortie de l'option -print-stack[-tree] : affiche la pile, c'est-à-dire
  les requêtes avec leurs graines et requêtes absorbées ainsi que les
  séparateurs de groupes.
*/
{
  if (QSTACK.cur < 0 && QSTACK.grpCur < 0) {
    hm_printf(hm_stdout, "The stack is empty.\n");
  } else if (!tree) {
    int grp = 0;
    char const * prefix = "";
    for (int q = 0; q <= QSTACK.cur + 1; ++q) {
      while (grp <= QSTACK.grpCur && QSTACK.groupSeps[grp].pos == q) {
        if (QSTACK.groupSeps[grp].type == GROUP_OPENING) {
          hm_printf(hm_stdout, "%s[", prefix);
          prefix = " ";
        } else {
          hm_printf(hm_stdout, " ]");
          prefix = "; ";
        }
        ++grp;
      }
      if (q <= QSTACK.cur) {
        hm_printf(hm_stdout, "%s", prefix);
        PrintGraphName(hm_stdout, QSTACK.stack[q], false);
        prefix = "; ";
      }
    }
    hm_printf(hm_stdout, "\n");
  } else {
    int grp = 0, level = 0;
    for (int q = 0; q <= QSTACK.cur + 1; ++q) {
      while (grp <= QSTACK.grpCur && QSTACK.groupSeps[grp].pos == q) {
        bool opening = QSTACK.groupSeps[grp].type == GROUP_OPENING;
        level += opening ? 0 : -1;
        hm_printf(hm_stdout, "%*s%s\n", level * 2, "", opening ? "[" : "]");
        level += opening ? 1 : 0;
        ++grp;
      }
      if (q <= QSTACK.cur) {
        hm_printf(hm_stdout, "%*s", level * 2, "");
        query * Q = QSTACK.stack[q];
        if (Q->id >= 0) {
          hm_printf(hm_stdout, "[%d] ", Q->id);
        }
        PrintGraphName(hm_stdout, Q, true);
        hm_printf(hm_stdout, "\n");
      }
    }
  }
}


static void PrintVisualVertexPosition(query * Q, int v)
/*
  Affiche dans la console un rendu visuel de la position en 2D du
  sommet v de Q. Un cadre est affiché, avec un « x » gras à l'intérieur.
  Le cadre fait 40×16 cases au maximum, un ratio étant appliqué.
*/
{
  double const boxW = Q->xy->bbox.xMax - Q->xy->bbox.xMin,
    boxH = Q->xy->bbox.yMax - Q->xy->bbox.yMin;
  int nbCols = 40, nbRows = 16;
  if (boxW > boxH) {
    nbRows = round(nbCols * boxH / boxW * .4);
  } else {
    nbCols = round(nbRows * boxW / boxH / .4);
  }
  int const vX = round((Q->xy->pos[v].x - Q->xy->bbox.xMin) * nbCols / boxW),
    vY = round((Q->xy->pos[v].y - Q->xy->bbox.yMin) * nbRows / boxH);
  for (int row = nbRows; row >= 0; --row) {
    for (int col = -1; col <= nbCols; ++col) {
      if (row == vY && col == vX) {
        printf("%s", Clihe_format("**x**").s);
      } else if ((row == 0 || row == nbRows) && (col == 0 || col == nbCols)) {
        printf("+");
      } else if (row == 0 || (row == nbRows && col >= 0)) {
        printf("-");
      } else if (col == 0 || col == nbCols) {
        printf("|");
      } else {
        printf(" ");
      }
    }
    printf("\n");
  }
  printf(" |\n");
}

static void InteractiveExploration(query * Q, int v)
/*
  Réalise une exploration interactive du graphe de Q à partir du sommet
  v.
*/
{
  DeclareList(int);

  QueryInit(Q);
  printf("\nGraph: ");
  PrintGraphName(hm_stdout, Q, true);
  printf("\n");

  if (v < 0) {
    Error(GGERR_NEGATIVE_ID, v);
    return;
  } else if (v >= Q->n) {
    Error(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    return;
  }

  List(int) visitOrder = NULL, * iter = &visitOrder;
  NALLOC0(int, nVisits, Q->n);
  while (0 <= v && v < Q->n) {
    list_cons(v, iter);
    iter = &(*iter)->next;
    ++nVisits[v];

    printf("\nCurrent vertex: #%d / %d\n", v, Q->n);
    Q->i = v;
    if (QueryCall(Q, NAME) == 0) {
      printf("Name: %s\n", Q->name);
    }
    if (Q->xy != NULL) {
      printf("Position: %.*lf × %.*lf\n", Q->xy->round, Q->xy->pos[v].x, Q->xy->round, Q->xy->pos[v].y);
    }
    QueryList(Q, v);
    printf("Neighbors:");
    for_size (int, u, Q->L, Q->d) {
      if (nVisits[u] > 0) {
        printf(Clihe_format(" __%d__").s, u);
      } else {
        printf(" %d", u);
      }
    }
    printf("\n");
    free(Q->L);
    if (Q->xy != NULL) {
      PrintVisualVertexPosition(Q, v);
    }

    printf("\nGo to vertex: ");
    if (scanf("%d", &v) != 1) {
      v = -1;
    }
    scanf("%*[^\n]");
  }

  printf("\nvisit order:");
  for_list (int, u, visitOrder) {
    printf(" %d", u);
  }
  if (Q->n < 100 && list_len(visitOrder) * 4 >= (size_t)Q->n) {
    printf("\nvisit counts:");
    for_size (int, count, nVisits, Q->n) {
      printf(" %d", count);
    }
  }
  printf("\n\n");
  list_free(visitOrder);
  free(nVisits);
}


static void ParseArgs_Callback(int begin, int end, void * data)
{
  (void)data;
  ParseArgs(begin, end);
}

bool ParseControlFlowOptions(int firstBlockOpen, void (* parseFct)(int begin, int end, void * data), void * data)
/*
  Exécute les options de contrôle du flux de commandes. Ces options
  fonctionnent au milieu des commandes principales, mais également au
  sein des tests. firstBlockOpen est l'indice, dans ARGS.blockOpen, de
  la première ouverture de bloc utilisable. L'option « }times » appelle
  parseFct avec data.
*/
{
  if (ARG_EQ("{")) {
    if (ARGS.nbBlockOpen >= (int)array_len(ARGS.blockOpen)) {
      FatalError(GGERR_OPEN_BLOCKS_LIMIT, (int)array_len(ARGS.blockOpen));
    }
    ARGS.blockOpen[ARGS.nbBlockOpen] = ARGS.argi;
    ++ARGS.nbBlockOpen;
  } else if (ARG_EQ("}while")) {
    if (ARGS.nbBlockOpen <= firstBlockOpen) {
      FatalError(GGERR_NO_OPEN_BLOCK, ARGS.cur);
    }
    qtest_t * test = ParseTestArgs(true);
    if (QSTACK.cur >= 0 && test->fqtest(QSTACK.stack[QSTACK.cur], test)) {
      ARGS.argi = ARGS.blockOpen[ARGS.nbBlockOpen - 1];
    } else {
      --ARGS.nbBlockOpen;
    }
    free_test(test);
  } else if (ARG_EQ("}times")) {
    if (ARGS.nbBlockOpen <= firstBlockOpen) {
      FatalError(GGERR_NO_OPEN_BLOCK, ARGS.cur);
    }
    int const pos = ARGS.argi;
    int n; NextArg("n", "%d", &n);
    int const endPos = ARGS.argi;
    for (int i = 1; i < n; ++i) {
      parseFct(ARGS.blockOpen[ARGS.nbBlockOpen - 1] + 1, pos, data);
    }
    ARGS.argi = endPos;
    --ARGS.nbBlockOpen;
  } else {
    return false;
  }
  return true;
}


bool ParseMiscOptions(void)
/* Options qui ne modifient aucune requête. */
{
  // Aide
  if (ARG_IN("-help", "?")) {
    if (ARGS.argi + 1 < ARGS.argc) {
      HelpAPropos();
    } else {
      Help();
    }
  } else if (ARG_IN("-list", "-list-options", "-list-graphs")) {
    ListCommands(ARGS.caseI);
  } else if (ARG_EQ("-version")) {
    Version();
  } else if (ARG_EQ("-html")) {
    SETT.htmlHelp = true;
  } else if (ARG_EQ("-nohtml")) {
    SETT.htmlHelp = false;

  // Contrôle du flux de commandes
  } else if (ParseControlFlowOptions(0, &ParseArgs_Callback, NULL)) {
  } else if (ARG_EQ("{stop}")) {
    ARGS.stop = true;
  } else if (ARG_EQ("{quit}")) {
    if (ARGS.argi + 1 < ARGS.argc) {
      Warning(GGWARN_QUITTING, ARGS.cur);
    }
    exit(EXIT_SUCCESS);

  // Accessoires
  } else if (ARG_EQ("-chrono-reset")) {
    TopChrono(4);
  } else if (ARG_EQ("-chrono")) {
    printf("Chronometer value: %s\n", TopChrono(-4));
  } else if (ARG_EQ("-print")) {
    printf("%s\n", NextArg("texte"));
  } else if (ARG_EQ("-print-fmt")) {
    printf("%s\n", Clihe_formatAndWrap(NextArg("texte")).s);
  } else if (ARG_EQ("-pause")) {
    scanf("%*[^\n]");
    scanf("%*1[\n]");
  } else if (ARG_EQ("-print-seeds")) {
    printf("Main seed: %" PRIu64 "\n", FORMAT.mainSeed);
    if (QSTACK.cur >= 0) {
      printf("Query seeds: ");
      PrintGraphName(hm_stdout, QSTACK.stack[QSTACK.cur], true);
      printf("\n");
    }
  } else if (ARG_IN("-print-stack", "-print-stack-tree")) {
    PrintStack(ARGS.caseI >= 1);
  } else if (ARG_EQ("-i-explore")) {
    int v;
    NextArg("v", "%d", &v);
    query * Q = GetLastQuery();
    InteractiveExploration(Q, v);
    free_query(Q);
    --QSTACK.cur;

  // Réglages pour les prochaines commandes
  } else if (ARG_EQ("-seed-bits")) {
    char const * arg = NextArg("b");
    if (strcmp(arg, "-") == 0) {
      SETT.seedBits = 64;
    } else {
      --ARGS.argi;
      NextArg("b", "%d", &SETT.seedBits);
      SETT.seedBits = max(0, min(SETT.seedBits, 64));
    }
    InitMainSeed();
  } else if (ARG_EQ("-main-seed")) {
    NextArg("s", "%" SCNu64, &FORMAT.mainSeed);
    pcg32_srandom(0, FORMAT.mainSeed); // arguments : position dans la séquence aléatoire, numéro de séquence
  } else if (ARG_EQ("-weights")) {
    CHECK.iwMode = index_of_str(NextArg("mode"), {
        [IW_DFL] = "default", [IW_UNW] = "unif", [IW_GEO] = "geom",
        [IW_R01] = "rand01", [IW_RM11] = "randm11", [IW_FILE] = "file",
      });
    if (CHECK.iwMode < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    } else if (CHECK.iwMode == IW_FILE) {
      CHECK.iwFile = NextArg("file");
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


void PrintProp(qprop_t prop)
/*
  Affiche la valeur d'une propriété pour la requête au sommet de la
  pile.
*/
{
  query * Q = GetLastQuery();
  if (Q->id >= 0) {
    printf("[%d] ", Q->id);
  }
  printf("%s: %d\n", prop.name, prop.prop(Q));
}

bool ParseAlgoOptions(void)
/* Options qui exécutent un algorithme. */
{
  if (ARG_EQ("-prop")) {
    PrintProp(QPROPS[GetPropIndex(NextArg("propriété"), true)]);
  } else if (ARG_EQ("-test")) {
    qtest_t * test = ParseTestArgs(false);
    if (test != NULL) {
      query * Q = GetLastQuery();
      if (Q->id >= 0) {
        printf("[%d] ", Q->id);
      }
      bool result = test->fqtest(Q, test);
      printf("%s: %s\n", GetTestName(test).s, result ? "yes" : "no");
      free_test(test);
    }
  } else if (ARG_EQ("-test-ret")) {
    qtest_t * test = ParseTestArgs(false);
    if (test != NULL) {
      if (QSTACK.cur < 0) {
        SETT.falseRetVal = true;
      } else {
        query * Q = QSTACK.stack[QSTACK.cur];
        SETT.falseRetVal = !test->fqtest(Q, test);
      }
    }
  } else {
    return false;
  }
  return true;
}


bool ParseQueryOptions(void)
/*
  Options qui modifient la requête au sommet de la pile, sans la
  consommer.
*/
{
  // Paramétrage de requête
  if (ARG_EQ("-id")) {
    query * Q = GetLastQNonInit(true);
    NextArg("id", "%d", &Q->id);
    if (Q->id < 0) {
      Q->id = -1;
    }
  } else if (ARG_EQ("-seed")) {
    query * Q = GetLastQNonInit(false);
    NextArg("s", "%" SCNu64, &Q->seed);
    InitQueryRNGs(Q);
  } else if (ARG_EQ("-fast")) {
    query * Q = GetLastQNonInit(false);
    Q->fast = true;
  } else if (ARG_EQ("-directed")) {
    query * Q = GetLastQNonInit(false);
    Q->directed = Q->loop = true;
    Q->customDirected = true;
  } else if (ARG_EQ("-undirected")) {
    query * Q = GetLastQNonInit(false);
    Q->directed = Q->loop = false;
    Q->customDirected = true;
  } else if (ARG_EQ("-loop")) {
    query * Q = GetLastQNonInit(false);
    Q->loop = true;
  } else if (ARG_EQ("-noloop")) {
    query * Q = GetLastQNonInit(false);
    Q->loop = false;

  // Paramétrage géométrique
  } else if (ARG_EQ("-norm")) {
    query * Q = GetLastQNonInit(false);
    if (Q->xy == NULL) {
      Q->xy = new_query_xy(Q);
    }
    Q->xy->norm = index_of_str(NextArg("ℓ"), {
        [NORM_L1] = "L1", [NORM_L2] = "L2", [NORM_LP] = "Lp", [NORM_LMAX] = "Lmax",
        [NORM_LMIN] = "Lmin", [NORM_POLY] = "poly", [NORM_HYPER] = "hyper",
      });
    if (Q->xy->norm == NORM_LP) {
      NextArg("p", "%lf", &Q->xy->normLp);
      if (Q->xy->normLp <= 0.) Q->xy->norm = NORM_FAIL; // norme non définie
    }
    if (Q->xy->norm == NORM_POLY) {
      NextArg("p", "%d", &Q->xy->normPoly);
      if (Q->xy->normPoly < 3) Q->xy->norm = NORM_L2; // comme L2 dans ce cas
    }
    if (Q->xy->norm < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    }

  // Changement d'état
  } else if (ARG_EQ("-init")) {
    QueryInit(GetLastQuery());
  } else if (ARG_EQ("-store")) {
    MakeQueryStored(GetLastQuery());
  } else if (ARG_EQ("-store-weights")) {
    query * Q = GetLastQuery();
    MakeQueryStored(Q);
    // comme -weights, puis comme dans InitWeightsForCheck(Q)
    int iwMode = index_of_str(NextArg("mode"), {
        [IW_DFL] = "default", [IW_UNW] = "unif", [IW_GEO] = "geom",
        [IW_R01] = "rand01", [IW_RM11] = "randm11", [IW_FILE] = "file",
      });
    char const * iwFile = NULL;
    if (iwMode < 0) {
      FatalError(GGERR_UNKNOWN_SUBOPTION, ARGS.argv[ARGS.stack[0]], ARGS.cur);
    } else if (iwMode == IW_FILE) {
      iwFile = NextArg("file");
    }
    if (Q->xy != NULL) {
      ALLOC(Q->G->pos, Q->n);
      hm_memcpy(Q->G->pos, Q->xy->pos, Q->n);
    }
    iwMode = InitWeights(Q->G, iwMode, iwFile);
    if (iwMode == IW_FAIL) {
      FatalError(GGERR_INIT_WEIGHTS_FAILED, GetCurInstrStr().s);
    }
    Q->G->iwMode = iwMode;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
