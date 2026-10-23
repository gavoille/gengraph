#include "command.h"
#include "configs.h"
#include "../util.h"
#include "../algos/tests.h"
#include "../args/args.h"


#define TEST_CONFIG(names, func, ...) COMMAND_CONFIG(names, CP_TEST_FUNC(func), __VA_ARGS__)


tests_stack_t TSTACK;


static bool LastQueryVertexNumChecker(int * val, void * data, command_data * C)
/*
  Fonctionne comme VertexNumChecker mais sur la requête au sommet de la
  pile plutôt qu'une sous-requête.
*/
{
  (void)C;
  int * shift = data;
  query * Q = GetLastQuery();
  return 0 <= *val && (!Q->initialized || *val <= Q->n + *shift);
}

static int LastQueryVertexNumGenerator(void * data, command_data * C)
{
  (void)C;
  int * shift = data;
  query * Q = GetLastQuery();
  return randomu(Q->initialized ? Q->n + 1 + *shift : 16);
}


enum {
  TCONF_TRUE,
  TCONF_NOT,
  TCONF_AND,
  TCONF_OR,
  TCONF_XOR,
  TCONF_RANDOM,
  TCONF_INIT,
  TCONF_STORE,
  TCONF_SAME_ID,
  TCONF_SAME,
  TCONF_ISO,
  TCONF_HAS_MINOR,
  TCONF_IS_MINOR,
  TCONF_HAS_SUB,
  TCONF_IS_SUB,
  TCONF_HAS_ISUB,
  TCONF_IS_ISUB,
  TCONF_DEG,
  TCONF_FOREST,
  TCONF_TREE,
  TCONF_CYCLE,
  TCONF_BIPARTITE,
  TCONF_CONNECTED,
  TCONF_BICONNECTED,
  TCONF_CHORDAL,
  TCONF_EULERIAN,
  TCONF_PS1,
  TCONF_PS1b,
  TCONF_PS1c,
  TCONF_PS1x,
  TCONF_TW2,
};

command_config const TESTS[] = {
  [TCONF_TRUE] = TEST_CONFIG(("true"), qtest_true),
  [TCONF_NOT] = TEST_CONFIG(
    ("not"),
    qtest_not,
    CP_TESTS(1),
  ),
  [TCONF_AND] = TEST_CONFIG(
    ("and"),
    qtest_and,
    CP_TESTS(2),
  ),
  [TCONF_OR] = TEST_CONFIG(
    ("or"),
    qtest_or,
    CP_TESTS(2),
  ),
  [TCONF_XOR] = TEST_CONFIG(
    ("xor"),
    qtest_xor,
    CP_TESTS(2),
  ),
  [TCONF_RANDOM] = TEST_CONFIG(
    ("random"),
    qtest_random,
    CP_FLOAT("p", CC_FLOAT_PROBA()),
  ),
  [TCONF_INIT] = TEST_CONFIG(("init"), qtest_init),
  [TCONF_STORE] = TEST_CONFIG(("store"), qtest_store),
  [TCONF_SAME_ID] = TEST_CONFIG(
    ("same-id"),
    qtest_same_id,
    CP_QUERY_ID(CC_INT_BOUNDS_GEN(0, 99)),
  ),
  [TCONF_SAME] = TEST_CONFIG(
    ("same"),
    qtest_same,
    CP_QUERIES(1),
  ),
  [TCONF_ISO] = TEST_CONFIG(
    ("iso"),
    qtest_iso,
    CP_QUERIES(1),
    CP_CONST_INTS(0),
  ),
  [TCONF_HAS_MINOR] = TEST_CONFIG(
    ("has-minor"),
    qtest_minor,
    CP_QUERIES(1),
    CP_CONST_INTS(1),
  ),
  [TCONF_IS_MINOR] = TEST_CONFIG(
    ("is-minor"),
    qtest_minor,
    CP_QUERIES(1),
    CP_CONST_INTS(0),
  ),
  [TCONF_HAS_SUB] = TEST_CONFIG(
    ("has-sub"),
    qtest_sub,
    CP_QUERIES(1),
    CP_CONST_INTS(1),
  ),
  [TCONF_IS_SUB] = TEST_CONFIG(
    ("is-sub"),
    qtest_sub,
    CP_QUERIES(1),
    CP_CONST_INTS(0),
  ),
  [TCONF_HAS_ISUB] = TEST_CONFIG(
    ("has-isub"),
    qtest_isub,
    CP_QUERIES(1),
    CP_CONST_INTS(1),
  ),
  [TCONF_IS_ISUB] = TEST_CONFIG(
    ("is-isub"),
    qtest_isub,
    CP_QUERIES(1),
    CP_CONST_INTS(0),
  ),
  [TCONF_DEG] = TEST_CONFIG(
    ("deg"),
    qtest_deg,
    CP_INTSEL("sélecteur"),
  ),
  [TCONF_FOREST] = TEST_CONFIG(("forest"), qtest_forest),
  [TCONF_TREE] = TEST_CONFIG(
    ("tree"),
    qtest_and,
    CP_TEST_CONFIG(qtest_forest),
    CP_TEST_CONFIG(
      qtest_prop,
      CP_PROP("cc"),
      CP_CONST_INTSEL("1"),
    ),
  ),
  [TCONF_CYCLE] = TEST_CONFIG(
    ("cycle"),
    qtest_not,
    CP_TEST_CONFIG(qtest_forest),
  ),
  [TCONF_BIPARTITE] = TEST_CONFIG(
    ("bipartite"),
    qtest_prop,
    CP_PROP("gcolor"),
    CP_CONST_INTSEL("<3"),
  ),
  [TCONF_CONNECTED] = TEST_CONFIG(
    ("connected"),
    qtest_prop,
    CP_PROP("cc"),
    CP_CONST_INTSEL("1"),
  ),
  [TCONF_BICONNECTED] = TEST_CONFIG(("biconnected"), qtest_biconnected),
  [TCONF_CHORDAL] = TEST_CONFIG(("chordal"), qtest_chordal),
  [TCONF_EULERIAN] = TEST_CONFIG(("eulerian"), qtest_eulerian),
  [TCONF_PS1] = TEST_CONFIG(
    ("ps1"),
    qtest_ps1,
    CP_CONST_INTS(0),
  ),
  [TCONF_PS1b] = TEST_CONFIG(
    ("ps1b"),
    qtest_ps1,
    CP_CONST_INTS(1),
  ),
  [TCONF_PS1c] = TEST_CONFIG(
    ("ps1c"),
    qtest_ps1,
    CP_CONST_INTS(2),
  ),
  [TCONF_PS1x] = TEST_CONFIG(
    ("ps1x"),
    qtest_ps1,
    CP_CONST_INTS(3),
    CP_LIST(
      ("n", .checker = LastQueryVertexNumChecker, .generator = LastQueryVertexNumGenerator, .data = (int[]){ 0 }),
      (
        CP_INT("u_%d", .checker = LastQueryVertexNumChecker, .generator = LastQueryVertexNumGenerator, .data = (int[]){ -1 }),
        CP_INT("v_%d", CC_INT_BOUNDS(0, 1, 0, 1)),
      ),
      ListValueNameFrom1,
    ),
  ),
  [TCONF_TW2] = TEST_CONFIG(("tw2"), qtest_tw2),
};

size_t const NB_TESTS = array_len(TESTS);


qtest_t * CommandData2Test(command_data * C)
/*
  Crée et renvoie le test correspondant aux données de commande
  fournies. Après l'appel, C est invalidée et ne doit plus être
  utilisée.
*/
{
  NALLOCO(qtest_t, test, {});

  test->fqtest = C->fqtest;
  test->param.i = C->param.i.data;
  test->param.d = C->param.d.data;
  if (C->param.Q.len > 0) {
    test->param.Q = C->param.Q.data[0];
    free(C->param.Q.data);
  }
  test->param.sel = C->param.sel;
  test->param.prop = C->param.prop;
  test->param.t = C->param.t.data;
  test->param.tLen = C->param.t.len;

  return test;
}

void free_test(qtest_t * test)
{
  free(test->param.i);
  free(test->param.d);
  free_query(test->param.Q);
  free_intsel(test->param.sel);
  for (size_t i = 0; i < test->param.tLen; ++i) {
    free_test(test->param.t[i]);
  }
  free(test->param.t);
  free(test);
}


int GetPropIndex(char const * propName, bool mustHaveProp)
/*
  Renvoie l'indice dans QPROPS de la propriété dont le nom est propName.
  Si ce nom n'est pas trouvé, soit c'est une erreur fatale (si
  mustHaveProp est vrai), soit on renvoie -1. Si mustHaveProp est vrai,
  il faut avoir propName=ARGS.cur pour le bon affichage de l'erreur.
*/
{
  if (mustHaveProp) {
    if (CheckHelpTestProp(1, true)) {
      longjmp(ARGS.backToParsing, 1);
    }
  }
  size_t i = 0;
  while (i < NB_QPROPS && strcmp(QPROPS[i].name, propName) != 0) {
    ++i;
  }
  if (i < NB_QPROPS) {
    return i;
  }
  if (mustHaveProp) {
    FatalError(GGERR_INVALID_TEST_OR_PROP, propName, ARGS.argi);
  }
  return -1;
}


static qtest_t * ParseTestComponentArgs(void)
/*
  Cherche si l'argument actuel de la ligne de commande correspond à
  l'une des configurations de test fournies. Si oui, retourne le
  test préparé avec les arguments suivants. Si non, on cherche parmi les
  propriétés. Si rien de trouvé, erreur fatale.
*/
{
  for (size_t i = 0; i < NB_TESTS; ++i) {
    for (int j = 0; j < TESTS[i].nbNames; ++j) {
      if (ARG_EQ(TESTS[i].names[j])) {
        char const * testName = ARGS.cur;
        command_data C = CommandParamsCommandLine(TESTS[i]);
        qtest_t * test = CommandData2Test(&C);
        test->name = testName;
        return test;
      }
    }
  }
  if (GetPropIndex(ARGS.cur, false) >= 0) {
    // il y a une propriété qui correspond au nom donné par l'utilisateur
    command_config const propConfig = TEST_CONFIG((), qtest_prop, CP_PROP(ARGS.cur), CP_INTSEL("sélecteur"));
    command_data C = CommandParamsCommandLine(propConfig);
    qtest_t * test = CommandData2Test(&C);
    test->name = "prop"; // pour faire la différence avec les alias tels que « connected »
    return test;
  }
  FatalError(GGERR_INVALID_TEST_OR_PROP, ARGS.cur, ARGS.argi);
}


static void ParseTestArgsRec(int begin, int end, void * data)
/*
  Lit les tests de la ligne de commande de façon en agissant sur
  testsStack. La lecture des arguments commence à la position begin et
  se termine soit au "." marqueur de fin s'il est rencontré soit à
  l'arrivée à la position end.
*/
{
  DynArr(qtest_ptr_t) * testsStack = data;
  int firstBlockOpen = ARGS.nbBlockOpen;

  ARGS.argi = begin - 1;
  NextArg("test");
  while (ARGS.argi < end && !ARG_EQ(".")) {
    if (setjmp(ARGS.backToParsing) != 0) {
      ARGS.stackLen = 1; // pour afficher l'aide sur -test si plus d'argument
      NextArg(testsStack->len == 1 && ARGS.nbBlockOpen <= firstBlockOpen ? "." : "test"); // test suivant
      if (ARGS.argi >= end || ARG_EQ(".")) {
        break;
      }
    }

    if (ParseControlFlowOptions(firstBlockOpen, &ParseTestArgsRec, testsStack)) {

    } else if (ARG_IN("}and", "}or")) {
      if (CheckHelpTestProp(1, false)) {
        longjmp(ARGS.backToParsing, 1);
      }
      if (ARGS.nbBlockOpen <= firstBlockOpen) {
        FatalError(GGERR_NO_OPEN_BLOCK, ARGS.cur);
      } else if (!HasClosedGroupAtEnd()) {
        FatalError(GGERR_REQUIRES_CLOSED_GROUP, ARGS.cur, ARGS.argi);
      }
      command_config const * testConf = (command_config const *[]){ &TESTS[TCONF_AND], &TESTS[TCONF_OR] }[ARGS.caseI];
      int grp = QSTACK.grpCur - 1,
        begin = ARGS.blockOpen[ARGS.nbBlockOpen - 1] + 1,
        end = ARGS.argi;
      while (QSTACK.grpCur >= grp && QSTACK.cur >= QSTACK.groupSeps[grp].pos) {
        ParseTestArgsRec(begin, end, testsStack);
        char const * testName = ARGS.cur;
        CheckHelpTestProp(1, false); // pour réaffecter à ARGS.stack
        command_data C = CommandParamsCommandLine(*testConf);
        qtest_t * test = CommandData2Test(&C);
        test->name = testName;
        while (testsStack->len > TSTACK.len) { // met à jour la pile de tests locale
          dynarr_pop(testsStack);
        }
        dynarr_push(testsStack, test);
      }
      --ARGS.nbBlockOpen;
      QSTACK.grpCur = min(grp - 1, QSTACK.grpCur);

    } else {
      if (CheckHelpTestProp(1, false)) {
        longjmp(ARGS.backToParsing, 1);
      }

      qtest_t * test = ParseTestComponentArgs();
      while (testsStack->len > TSTACK.len) { // met à jour la pile de tests locale
        dynarr_pop(testsStack);
      }
      dynarr_push(testsStack, test);

      RemoveGroupsAfterStack();
    }

    TSTACK.tests = testsStack->data; // rend disponible la pile de tests
    TSTACK.len = testsStack->len;

    NextArg(testsStack->len == 1 && ARGS.nbBlockOpen <= firstBlockOpen ? "." : "test"); // test suivant
  }
}

qtest_t * ParseTestArgs(bool required)
/*
  Renvoie le test correspondant aux arguments de la ligne de commande.
  Il peut être composé en notation polonaise inversée (avec des tests
  comme « not » ou « and ») et doit dans tous les cas être terminé par
  un argument ".". ARGS.argi doit se trouver sur l'argument précédant le
  test lors de l'appel de cette fonction.

  Si required vaut false, la fonction peut renvoyer NULL, dans le cas où
  l'option -test a été utilisée juste pour demander l'aide sur un test
  notamment.
*/
{
  DynArr(qtest_ptr_t) testsStack = {};
  int firstBlockOpen = ARGS.nbBlockOpen;
  TSTACK = (tests_stack_t){};

  ParseTestArgsRec(ARGS.argi + 1, ARGS.argc, &testsStack);

  if (testsStack.len == 0 && !required) {
    return NULL;
  } else if (testsStack.len != 1) {
    FatalError(GGERR_INVALID_TESTS_STACK_SIZE, ARGS.cur, ARGS.argi, 1, (int)testsStack.len);
  } else if (ARGS.nbBlockOpen > firstBlockOpen) {
    Warning(GGWARN_MISSING_BLOCK_CLOSING, ARGS.nbBlockOpen - firstBlockOpen);
    ARGS.nbBlockOpen = firstBlockOpen;
  }
  qtest_t * test = testsStack.data[0];
  free(testsStack.data);
  return test;
}


static fixed_str GetTestNameRec(qtest_t * test, int depth)
/*
  Essaie de générer une description sympathique du test donné en
  paramètre. On ne va pas à une profondeur de plus de 2.
*/
{
  fixed_str name;
  if (test->name == NULL) { // pour les alias composés (comme « cycle »), attention à la bidouille
    name.s[0] = '\0';
  } else if (depth >= 2) {
    strcpy(name.s, "…");
  } else if (test->param.tLen >= 1) {
    if (test->param.tLen == 2) {
      fixed_str subName1 = GetTestNameRec(test->param.t[0], depth + 1),
        subName2 = GetTestNameRec(test->param.t[1], depth + 1);
      if (subName1.s[0] == '\0' && subName2.s[0] == '\0') {
        strcpy(name.s, test->name);
      } else {
        sprintf(name.s, "(%s) %s (%s)", subName1.s, test->name, subName2.s);
      }
    } else {
      int pos = sprintf(name.s, "%s", test->name);
      for (size_t i = 0; i < test->param.tLen; ++i) {
        fixed_str subName = GetTestNameRec(test->param.t[i], depth + 1);
        if (subName.s[0] != '\0') {
          pos += sprintf(name.s + pos, " (%s)", subName.s);
        }
      }
    }
  } else if (test->param.sel != NULL) {
    fixed_str selDesc = IntSelDesc(test->param.sel);
    char const * testName = strcmp(test->name, "prop") == 0 ? test->param.prop->name : test->name;
    sprintf(name.s, "%s%s%s", testName, selDesc.s[0] == '\0' ? "" : " ", selDesc.s);
  } else {
    strcpy(name.s, test->name);
  }
  return name;
}

fixed_str GetTestName(qtest_t * test)
{ return GetTestNameRec(test, 0); }
