#include "args.h"
#include "util.h"
#include <gengraph/util/sort.h>
#include <gengraph/xy.h>
#include <gengraph-formats/format.h>
#include <clih/clih.h>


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

static void InitializedIsError(query * Q, bool onlyMultiRefs)
/*
  Vérifie que la requête Q n'est pas initialisée. Les requêtes
  initialisées sont ainsi verrouillées, car sinon leur génération
  risquerait tout bonnement de faire planter le programme. Parfois, le
  problème est seulement que l'effet de l'option se répercuterait sur
  les différentes références de la requête, auquel cas onlyMultiRefs
  doit être mis à vrai.
*/
{
  if (Q->initialized && (!onlyMultiRefs || Q->refs > 1)) {
    FatalError(GGERR_INVALID_ON_INITIALIZED, GetCurInstrStr().s, Q->gType, Q->gName);
  }
}

query * GetLastQNonInit(bool onlyMultiRefs)
/* Appelle GetLastQuery() puis InitializedIsError(onlyMultiRefs). */
{
  query * Q = GetLastQuery();
  InitializedIsError(Q, onlyMultiRefs);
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
    printf("The stack is empty.\n");
  } else if (ARGS.caseI == 0) {
    int grp = 0;
    char const * prefix = "";
    for (int q = 0; q <= QSTACK.cur + 1; ++q) {
      while (QSTACK.groupSeps[grp].pos == q) {
        printf("%s%s", prefix, QSTACK.groupSeps[grp].type == GROUP_OPENING ? "[" : "]");
        prefix = " ";
        ++grp;
      }
      if (q <= QSTACK.cur) {
        printf("%s", prefix);
        PrintGraphName(QSTACK.stack[q], stdout, false);
        prefix = " ";
      }
    }
    printf("\n");
  } else {
    int grp = 0, level = 0;
    for (int q = 0; q <= QSTACK.cur + 1; ++q) {
      while (QSTACK.groupSeps[grp].pos == q) {
        bool opening = QSTACK.groupSeps[grp].type == GROUP_OPENING;
        level += opening ? 0 : -1;
        printf("%*s%s\n", level * 2, "", opening ? "[" : "]");
        level += opening ? 1 : 0;
        ++grp;
      }
      if (q <= QSTACK.cur) {
        printf("%*s", level * 2, "");
        PrintGraphName(QSTACK.stack[q], stdout, true);
        printf("\n");
      }
    }
  }
}


static void ParseArgs_Callback(int begin, int end, void * data)
{ ParseArgs(begin, end); }

bool ParseControlFlowOptions(int firstBlockOpen,
  void (* parseFct)(int begin, int end, void * data), void * data)
/*
  Exécute les options de contrôle du flux de commandes. Ces options
  fonctionnent au milieu des commandes principales, mais également au
  sein des tests. firstBlockOpen est l'indice, dans ARGS.blockOpen, de
  la première ouverture de bloc utilisable. L'option « }times » appelle
  parseFct avec data.
*/
{
  if (ARG_EQ("{")) {
    if (ARGS.nbBlockOpen >= array_len(ARGS.blockOpen)) {
      FatalError(GGERR_OPEN_BLOCKS_LIMIT, (int)array_len(ARGS.blockOpen));
    }
    ARGS.blockOpen[ARGS.nbBlockOpen] = ARGS.argi;
    ++ARGS.nbBlockOpen;
  } else if (ARG_EQ("}while")) {
    if (ARGS.nbBlockOpen <= firstBlockOpen) {
      FatalError(GGERR_NO_OPEN_BLOCK, ARGS.cur);
    }
    qtest_t test = ParseTestArgs();
    if (QSTACK.cur >= 0 && test.test(QSTACK.stack[QSTACK.cur], test.data)) {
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

  // Contrôle du flux de commandes
  } else if (ParseControlFlowOptions(0, &ParseArgs_Callback, NULL)) {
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
    printf("%s\n", Clih_formatAndWrap(NextArg("texte")).s);
  } else if (ARG_EQ("-pause")) {
    scanf("%*[^\n]");
    scanf("%*1[\n]");
  } else if (ARG_EQ("-print-seeds")) {
    printf("Main seed: %" PRIu64 "\n", FORMAT.mainSeed);
    if (QSTACK.cur >= 0) {
      printf("Query seeds: ");
      PrintGraphName(QSTACK.stack[QSTACK.cur], stdout, true);
      printf("\n");
    }
  } else if (ARG_IN("-print-stack", "-print-stack-tree")) {
    PrintStack(ARGS.caseI >= 1);

  // Réglages pour les prochaines requêtes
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
  } else if (ARG_EQ("-xy-as-default")) {
    query * Q = GetLastQNonInit(false);
    free_query_xy(default_xy);
    default_xy = NULL;
    if (Q->xy != NULL) {
      default_xy = clone_query_xy(Q->xy,0);
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


void PrintProp(qprop_t prop)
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
    qtest_t test = ParseTestArgs();
    query * Q = GetLastQuery();
    if (Q->id >= 0) {
      printf("[%d] ", Q->id);
    }
    printf("%s: %s\n", GetTestName(test).s, test.test(Q, test.data) ? "yes" : "no");
    free_test(test);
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
  // Génération
  if (ARG_EQ("-fast")) {
    query * Q = GetLastQNonInit(false);
    Q->genMode = GENMODE_FAST;
  } else if (ARG_EQ("-seed")) {
    query * Q = GetLastQNonInit(false);
    NextArg("s", "%" SCNu64, &Q->seed);
    pcg32_srandom_r(&Q->rng, 0, Q->seed);
    InitQuerySubSeeds(Q);

  // Paramétrage de requête
  } else if (ARG_EQ("-id")) {
    query * Q = GetLastQNonInit(true);
    NextArg("id", "%d", &Q->id);
    if (Q->id < 0) FatalError(GGERR_NEGATIVE_ID, Q->id);
  } else if (ARG_EQ("-variant")) {
    query * Q = GetLastQNonInit(false);
    NextArg("v", "%d", &Q->variant);
  } else if (ARG_EQ("-directed")) {
    query * Q = GetLastQNonInit(false);
    Q->directed = Q->loop = true;
  } else if (ARG_EQ("-undirected")) {
    query * Q = GetLastQNonInit(false);
    Q->directed = Q->loop = false;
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
      Q->xy = new_query_xy();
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
    
  } else {
    return false; // aucune option correspondante
  }

  return true;
}


static void FreeLastGroup(void)
/*
  Supprime le groupe au sommet de la pile (et les requêtes qu'il
  contient), en supposant que la pile est terminée par un groupe fermé.
*/
{
  assert(QSTACK.grpCur >= 1);
  assert(QSTACK.groupSeps[QSTACK.grpCur].type == GROUP_CLOSING);
  assert(QSTACK.groupSeps[QSTACK.grpCur - 1].type == GROUP_OPENING);
  int pos = QSTACK.groupSeps[QSTACK.grpCur - 1].pos;
  while (QSTACK.cur >= pos) {
    free_query(QSTACK.stack[QSTACK.cur]);
    --QSTACK.cur;
  }
  QSTACK.grpCur -= 2;
}


void EnsureSpaceInQStack(int nbNewQ)
{
  if (QSTACK.cur + nbNewQ >= STACK_LEN) {
    FatalError(GGERR_STACK_FULL, STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
  }
}

static void AddGroupSeparator(int type)
/* Ajoute un séparateur de groupe au sommet de la pile. */
{
  ++QSTACK.grpCur;
  if (QSTACK.grpCur >= STACK_LEN) {
    FatalError(GGERR_STACK_FULL, STACK_LEN, ARGS.stack[0], ARGS.argv[ARGS.stack[0]]);
  }
  QSTACK.groupSeps[QSTACK.grpCur] = (group_separator){ .type = type, .pos = QSTACK.cur + 1 };
}


bool ParseStackOptions(void)
/* Options qui modifient la pile. */
{
  if (ARG_EQ("-discard")) {
    if (HasClosedGroupAtEnd()) {
      FreeLastGroup();
    } else if (QSTACK.cur >= 0) {
      free_query(QSTACK.stack[QSTACK.cur]);
      --QSTACK.cur;
    }
  } else if (ARG_EQ("-dup")) {
    if (HasClosedGroupAtEnd()) {
      // on duplique le groupe complet
      group_separator openSep = QSTACK.groupSeps[QSTACK.grpCur - 1];
      assert(openSep.type == GROUP_OPENING);
      int nbQ = QSTACK.cur - openSep.pos + 1;
      EnsureSpaceInQStack(nbQ);
      AddGroupSeparator(GROUP_OPENING);
      for (int i = 0; i < nbQ; ++i) {
        ++QSTACK.cur;
        QSTACK.stack[QSTACK.cur] = clone_query(QSTACK.stack[openSep.pos + i]);
      }
      AddGroupSeparator(GROUP_CLOSING);
    } else {
      // on duplique la dernière requête
      EnsureSpaceInQStack(1);
      query * Q = GetLastQuery();
      ++QSTACK.cur;
      QSTACK.stack[QSTACK.cur] = clone_query(Q);
      QSTACK.stack[QSTACK.cur]->id = -1;
    }

  } else {
    return false; // aucune option correspondante
  }

  return true;
}


static int ExtractAll(qtest_t test, bool invertTest)
/*
  Place au sommet de la pile les graphes pour lequel le test actuel est
  vrai (ou faux si invertTest est vrai). Seul le groupe actuel est
  parcouru (voir GetCurrentGroupInfo). Les séparateurs de groupes sont
  décalés du nombre de graphes retirés avant eux. L'indice du premier
  graphe extrait est retourné.
*/
{
  group_info info = GetCurrentGroupInfo();
  query * winners[info.nbQ];
  int newPos = info.firstQ, grp = info.sepIndex + 1;
  for (int oldPos = info.firstQ; oldPos <= QSTACK.cur; ++oldPos) {
    for (; grp <= QSTACK.grpCur && QSTACK.groupSeps[grp].pos <= oldPos; ++grp) {
      QSTACK.groupSeps[grp].pos -= oldPos - newPos;
    }
    if (test.test(QSTACK.stack[oldPos], test.data) != invertTest) {
      winners[oldPos - newPos] = QSTACK.stack[oldPos];
    } else {
      QSTACK.stack[newPos] = QSTACK.stack[oldPos];
      ++newPos;
    }
  }
  for (; grp <= QSTACK.grpCur; ++grp) {
    QSTACK.groupSeps[grp].pos = newPos;
  }
  for (int i = newPos; i <= QSTACK.cur; ++i) {
    QSTACK.stack[i] = winners[i - newPos];
  }
  return newPos;
}


bool ParseGroupOptions(void)
/* Options affectant le groupe de graphes au sommet de la pile. */
{
  // Actions sur les séparateurs de groupes
  if (ARG_EQ("[")) {
    AddGroupSeparator(GROUP_OPENING);
  } else if (ARG_EQ("]")) {
    if (QSTACK.grpCur < 0 || QSTACK.groupSeps[QSTACK.grpCur].type != GROUP_OPENING) {
      FatalError(GGERR_REQUIRES_OPEN_GROUP, ARGS.argv[ARGS.stack[0]], ARGS.stack[0]);
    }
    AddGroupSeparator(GROUP_CLOSING);
  } else if (ARG_EQ("[before")) {
    int const nbQ = QSTACK.grpCur < 0 ? QSTACK.cur + 1 : QSTACK.cur - QSTACK.groupSeps[QSTACK.grpCur].pos + 1;
    int n;
    NextArg("n", "%d", &n);
    if (nbQ < n) {
      FatalError(GGERR_REQUIRES_MORE_GRAPHS, ARGS.argv[ARGS.stack[0]], nbQ, n);
    }
    AddGroupSeparator(GROUP_OPENING);
    QSTACK.groupSeps[QSTACK.grpCur].pos -= n;
  } else if (ARG_EQ("[open")) {
    if (!HasClosedGroupAtEnd()) {
      FatalError(GGERR_REQUIRES_CLOSED_GROUP, ARGS.argv[ARGS.stack[0]], ARGS.stack[0]);
    }
    --QSTACK.grpCur;
  } else if (ARG_EQ("-ungroup")) {
    if (QSTACK.grpCur >= 0 && QSTACK.groupSeps[QSTACK.grpCur].type == GROUP_CLOSING) {
      assert(QSTACK.grpCur >= 1 && QSTACK.groupSeps[QSTACK.grpCur - 1].type == GROUP_OPENING);
      QSTACK.grpCur -= 2;
    }
  } else if (ARG_EQ("]ungroup")) {
    if (QSTACK.grpCur < 0 || QSTACK.groupSeps[QSTACK.grpCur].type != GROUP_OPENING) {
      FatalError(GGERR_REQUIRES_OPEN_GROUP, ARGS.cur, ARGS.argi);
    }
    --QSTACK.grpCur;

  // Actions sur les identifiants des requêtes
  } else if (ARG_EQ("-forget-ids")) {
    group_info info = GetCurrentGroupInfo();
    for (int i = 0; i < info.nbQ; ++i) {
      query * Q = QSTACK.stack[info.firstQ + i];
      InitializedIsError(Q, true);
      Q->id = -1;
    }
  } else if (ARG_EQ("-shift-ids")) {
    int s;
    NextArg("s", "%d", &s);
    group_info info = GetCurrentGroupInfo();
    for (int i = 0; i < info.nbQ; ++i) {
      query * Q = QSTACK.stack[info.firstQ + i];
      InitializedIsError(Q, true);
      if (Q->id >= 0) {
        Q->id = max(-1, Q->id + s);
      }
    }

  // Traitements sur les groupes
  } else if (ARG_IN("-sort", "-sort-inv")) {
    bool isInv = ARGS.caseI != 0;
    qprop_t prop = QPROPS[GetPropIndex(NextArg("propriété"), true)];
    group_info info = GetCurrentGroupInfo();
    struct qval { int val; int index; } vals[info.nbQ];
    query * stack[info.nbQ];
    int oldCur = QSTACK.cur;
    for (int i = 0; i < info.nbQ; ++i) {
      QSTACK.cur = info.firstQ + i;
      stack[i] = QSTACK.stack[QSTACK.cur];
      vals[i] = (struct qval){ prop.prop(stack[i]), i };
    }
    QSTACK.cur = oldCur;
    for (int grp = QSTACK.grpCur; grp >= info.sepIndex; --grp) {
      int firstQ = grp < 0 ? 1 : QSTACK.groupSeps[grp].pos,
        nbQ = (grp >= QSTACK.grpCur ? QSTACK.cur + 1 : QSTACK.groupSeps[grp + 1].pos) - firstQ;
      QSORT(vals + firstQ - info.firstQ, nbQ, isInv ? fcmp_int_inv : fcmp_int);
    }
    for (int i = 0; i < info.nbQ; ++i) {
      QSTACK.stack[info.firstQ + i] = stack[vals[i].index];
    }
  } else if (ARG_EQ("-extract")) {
    qtest_t test = ParseTestArgs();
    group_info info = GetCurrentGroupInfo();
    int i = QSTACK.cur;
    while (!test.test(QSTACK.stack[i], test.data)) {
      --i;
      if (i < info.firstQ) {
        FatalError(GGERR_NO_MATCHING_QUERY, ARGS.argv[ARGS.stack[0]], ARGS.stack[0], GetTestName(test).s);
      }
    }
    free_test(test);
    // décale tous les séparateurs situés après le graphe trouvé
    int grp = info.sepIndex;
    while (grp <= QSTACK.grpCur && QSTACK.groupSeps[grp].pos <= i) {
      ++grp;
    }
    while (grp <= QSTACK.grpCur) {
      --QSTACK.groupSeps[grp].pos;
      ++grp;
    }
    // décale tous les graphes situés après le graphe trouvé
    query * Q = QSTACK.stack[i];
    memmove(QSTACK.stack + i, QSTACK.stack + i + 1, (QSTACK.cur - i) * sizeof(*QSTACK.stack));
    QSTACK.stack[QSTACK.cur] = Q;
  } else if (ARG_EQ("-extract-all")) {
    qtest_t test = ParseTestArgs();
    int firstQ = ExtractAll(test, false);
    free_test(test);
    AddGroupSeparator(GROUP_OPENING);
    QSTACK.groupSeps[QSTACK.grpCur].pos = firstQ;
    AddGroupSeparator(GROUP_CLOSING);
  } else if (ARG_EQ("-filter")) {
    qtest_t test = ParseTestArgs();
    int firstQ = ExtractAll(test, true);
    free_test(test);
    for (int i = firstQ; i <= QSTACK.cur; ++i) {
      free_query(QSTACK.stack[i]);
    }
    QSTACK.cur = firstQ - 1;

  } else {
    return false; // aucune option correspondante
  }

  return true;
}
