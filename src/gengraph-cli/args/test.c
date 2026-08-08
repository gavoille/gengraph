#include "args.h"
#include "../util.h"
#include <gengraph/query.h>
#include <gengraph/graph.h>
#include <gengraph/selectors.h>


// Structure de -test prop
typedef struct {
  qprop_t prop;
  intsel_t * sel;
} PropAndSel;

// Structure des tests utilisant PARAMS_TESTS
typedef struct {
  qtest_t * tests;
  int nbTests;
} TestsArray;


// Types de paramètres communément attendus par les tests
enum {
  PARAMS_NONE, // aucun (valeur par défaut)
  PARAMS_TESTS, // les tests précédents
  PARAMS_INT, // une valeur entière fixe
  PARAMS_INTSEL, // un sélecteur d'entiers
  PARAMS_INTSEL_CONST, // un sélecteur d'entiers fixe
  PARAMS_GRAPH, // un graphe et un booléen indiquant l'ordre (« a » ou « est »)
  PARAMS_QUERY, // une requête de graphe
};

// Configuration générique à appliquer pour un test
typedef struct {
  fqtest_t * test; // fonction du test
  int paramsType; // valeur de l'énumération ci-dessus
  int intVal; // valeur de PARAMS_INT, ou nombre de tests à prendre avec PARAMS_TESTS
  cstring sel; // sélecteur de PARAMS_INTSEL_CONST
  bool has; // relation « a G comme ... » ou « est ... de G » pour PARAMS_GRAPH
  TestsArray * testsStack; // la pile de tests dans laquelle piocher avec PARAMS_TESTS
} TestConfig;


int GetPropIndex(char const * propName, bool mustBeProp)
/*
  Renvoie l'indice dans QPROPS de la propriété dont le nom est propName.
  Si ce nom n'est pas trouvé, soit c'est une erreur fatale (si
  mustBeProp est vrai), soit on renvoie -1. Si mustBeProp est vrai, il
  faut avoir propName=ARGS.cur.
*/
{
  if (mustBeProp) {
    CheckHelpTestProp(true);
  }
  int i = 0;
  while (QPROPS[i].name != NULL && strcmp(QPROPS[i].name, propName) != 0) {
    ++i;
  }
  if (QPROPS[i].name != NULL) {
    return i;
  }
  if (mustBeProp) {
    FatalError(GGERR_INVALID_TEST_OR_PROP, propName, ARGS.argi);
  }
  return -1;
}


/* Fonctions pour désallouer les données d'un test */

static void free_intsel_void(void * ptr)
{ free_intsel(ptr); }

static void free_prop_and_sel(void * ptr)
{
  PropAndSel * data = ptr;
  free_intsel(data->sel);
  free(data);
}

static void free_graph_container(void * ptr)
{
  graph * * Gptr = ptr;
  free_graph(*Gptr);
  free(Gptr);
}

static void free_query_void(void * ptr)
{ free_query(ptr); }

static void free_tests(void * ptr)
{
  TestsArray * tArr = ptr;
  for (int i = 0; i < tArr->nbTests; ++i) {
    free_test(tArr->tests[i]);
  }
  free(tArr->tests);
  free(tArr);
}


static void AssignData(qtest_t * test, void * data, void (* free_data)(void * data))
/*
  Fonction pour affecter facilement des données à un test, sans écraser
  les autres champs du test.
*/
{
  test->data = data;
  test->free_data = free_data;
}

static qtest_t new_test(TestConfig conf)
/*
  Met en place les données d'un test à partir de la configuration conf.
*/
{
  qtest_t test = { .name = ARGS.cur, .test = conf.test };

  switch (conf.paramsType) {
  case PARAMS_TESTS: {
    if (conf.testsStack->nbTests < conf.intVal) {
      FatalError(GGERR_REQUIRES_MORE_TESTS, test.name, conf.testsStack->nbTests, conf.intVal);
    }
    NALLOCO(TestsArray, subTests, { .nbTests = conf.intVal });
    ALLOC(subTests->tests, conf.intVal);
    hm_memcpy(subTests->tests, conf.testsStack->tests + (conf.testsStack->nbTests - conf.intVal), conf.intVal);
    AssignData(&test, subTests, &free_tests);
    conf.testsStack->nbTests -= conf.intVal;
  } break;

  case PARAMS_INT: {
    NALLOCO(int, val, conf.intVal);
    AssignData(&test, val, &free);
  } break;

  case PARAMS_INTSEL:
    AssignData(&test, new_intsel(NextArg("sélecteur")), &free_intsel_void);
    break;

  case PARAMS_INTSEL_CONST:
    AssignData(&test, new_intsel(conf.sel), &free_intsel_void);
    break;

  case PARAMS_GRAPH: {
    struct test_data {
      graph * G; // le graphe absorbé par le test
      bool has; // si la variante has-* est utilisée plutôt que is-*
    };
    query * Q = GetLastQuery();
    graph * G = GenQueryGraph(Q);
    NALLOCO(struct test_data, data, { G, conf.has });
    free_query(Q);
    --QSTACK.cur;
    AssignData(&test, data, &free_graph_container);
  } break;

  case PARAMS_QUERY:
    AssignData(&test, GetLastQuery(), &free_query_void);
    --QSTACK.cur;
    break;
  }

  return test;
}

static qtest_t new_prop_test(char const * propName, TestConfig conf)
/* Crée un test pour une propriété. */
{
  qtest_t test = new_test(conf);
  int propIndex = GetPropIndex(propName, false);
  NALLOCO(PropAndSel, data, { QPROPS[propIndex], test.data });
  AssignData(&test, data, &free_prop_and_sel);
  return test;
}

void free_test(qtest_t test)
{
  if (test.free_data != NULL) {
    test.free_data(test.data);
  }
}


static qtest_t ParseTestComponentArgs(TestsArray * testsStack)
/*
  Renvoie le test corespondant à l'argument actuel sur la ligne de
  commande. Pour cela, la fonction fait un switch sur cet argument afin
  de choisir la configuration à appliquer.
*/
{
  #define NEW_TEST(test_name, ...) \
    new_test((TestConfig){ .test = &qtest_##test_name, __VA_ARGS__ })
  #define NEW_PROP_TEST(propName, ...) \
    new_prop_test(propName, (TestConfig){ .test = &qtest_prop, __VA_ARGS__ })

  /*
    - name = mot-clé de la ligne de commande
    - type = le nom de la fonction de test, sans le préfixe « qtest_ »
    - confFields = autres champs de la structure TestConfig
    - ... = instructions supplémentaires
  */
  #define TEST_CONFIG(name, fct, confFields, ...) \
    if (ARG_EQ(name)) { \
      qtest_t test = NEW_TEST(fct, va_args(confFields)); \
      __VA_ARGS__ \
      return test; \
    }
  #define TESTS_HAS_IS(name) \
    TEST_CONFIG("has-" #name, name, (PARAMS_GRAPH, .has = true)) \
    TEST_CONFIG("is-" #name, name, (PARAMS_GRAPH, .has = false))

  if (ARG_EQ("true")) { // erreur si on utilise TEST_CONFIG() : « true » se transforme en « 1 » !
    return new_test((TestConfig){ .test = &qtest_true });
  }
  TEST_CONFIG("not", not, (.paramsType = PARAMS_TESTS, .intVal = 1, .testsStack = testsStack))
  TEST_CONFIG("and", and, (.paramsType = PARAMS_TESTS, .intVal = 2, .testsStack = testsStack))
  TEST_CONFIG("or", or, (.paramsType = PARAMS_TESTS, .intVal = 2, .testsStack = testsStack))
  TEST_CONFIG("xor", xor, (.paramsType = PARAMS_TESTS, .intVal = 2, .testsStack = testsStack))
  TEST_CONFIG("random", random, (), {
      double p; NextArg("p", "%lf", &p);
      CheckProba(p);
      NALLOCO(uint64_t, thresh, (uint64_t)(p * (UINT32_MAX + 1.)));
      AssignData(&test, thresh, &free);
    })
  TEST_CONFIG("init", init, ())
  TEST_CONFIG("store", store, ())
  TEST_CONFIG("same-id", same_id, (), {
      query * Q = GetLastQuery();
      NALLOCO(int, data, Q->id);
      free_query(Q);
      --QSTACK.cur;
      AssignData(&test, data, &free);
    })
  TEST_CONFIG("same", same, (PARAMS_QUERY))
  TEST_CONFIG("iso", iso, (PARAMS_GRAPH))
  TESTS_HAS_IS(minor)
  TESTS_HAS_IS(sub)
  TESTS_HAS_IS(isub)
  TEST_CONFIG("deg", deg, (PARAMS_INTSEL))
  TEST_CONFIG("forest", forest, ())
  if (ARG_EQ("tree")) {
    qtest_t forestTest = NEW_TEST(forest),
      ccTest = NEW_PROP_TEST("cc", PARAMS_INTSEL_CONST, .sel = "1");
    TestsArray testsStack = { (qtest_t[]){ forestTest, ccTest }, 2 };
    qtest_t andTest = NEW_TEST(and, PARAMS_TESTS, 2, .testsStack = &testsStack);
    andTest.name = ""; // pour que seulement « tree » soit affiché
    return andTest;
  }
  TEST_CONFIG("tree", forest, (PARAMS_INTSEL_CONST, .sel = "1"))
  if (ARG_EQ("cycle")) {
    qtest_t forestTest = NEW_TEST(forest),
      notTest = NEW_TEST(not, PARAMS_TESTS, 1, .testsStack = &(TestsArray){ &forestTest, 1 });
    notTest.name = ""; // pour que « cycle » ne soit affiché qu'une fois
    return notTest;
  }
  if (ARG_EQ("bipartite")) {
    return NEW_PROP_TEST("gcolor", PARAMS_INTSEL_CONST, .sel = "<3");
  }
  if (ARG_EQ("connected")) {
    return NEW_PROP_TEST("connected", PARAMS_INTSEL_CONST, .sel = "1");
  }
  TEST_CONFIG("biconnected", biconnected, ())
  TEST_CONFIG("ps1", ps1, (PARAMS_INT, 0))
  TEST_CONFIG("ps1b", ps1, (PARAMS_INT, 1))
  TEST_CONFIG("ps1c", ps1, (PARAMS_INT, 2))
  TEST_CONFIG("ps1x", ps1, (), {
      int n = 0;
      while (strcmp(NextArg("."), ".") != 0) {
        NextArg("v_i");
        ++n;
      }
      ARGS.argi -= n * 2 + 1;
      struct {
        int version, len;
        int vals[];
      } * data = ReallocChecked(NULL, 1, sizeof(*data) + n * sizeof(*data->vals));
      data->version = 3;
      data->len = n;
      for (int i = 0; i < n; ++i) {
        NextArg("u_i", "%d", &data[i * 2]);
        NextArg("v_i", "%d", &data[i * 2 + 1]);
      }
      NextArg(".");
      AssignData(&test, data, &free);
    })
  TEST_CONFIG("tw2", tw2, ())

  if (GetPropIndex(ARGS.cur, false) >= 0) {
    // il y a une propriété qui correspond au nom donné par l'utilisateur
    qtest_t test = NEW_PROP_TEST(ARGS.cur, .paramsType = PARAMS_INTSEL);
    test.name = "prop"; // pour faire la différence avec les alias tels que « connected »
    return test;
  }

  FatalError(GGERR_INVALID_TEST_OR_PROP, ARGS.cur, ARGS.argi);
}

static void AddTestOnStack(TestsArray * testsStack, qtest_t test, int testArgI)
{
  if (testsStack->nbTests >= STACK_LEN) {
    FatalError(GGERR_STACK_FULL, STACK_LEN, testArgI, ARGS.argv[testArgI]);
  }
  testsStack->tests[testsStack->nbTests] = test;
  ++testsStack->nbTests;
}

static void ParseTestArgsRec(int begin, int end, void * data)
/*
  Lit les tests de la ligne de commande de façon en agissant sur
  testsStack. La lecture des arguments commence à la position begin et
  se termine soit au "." marqueur de fin s'il est rencontré soit à
  l'arrivée à la position end.
*/
{
  TestsArray * testsStack = data;
  size_t firstBlockOpen = ARGS.nbBlockOpen;

  ARGS.argi = begin - 1;
  NextArg("test");
  while (ARGS.argi < end && !ARG_EQ(".")) {
    if (ParseControlFlowOptions(firstBlockOpen, &ParseTestArgsRec, testsStack)) {
    } else if (ARG_IN("}and", "}or")) {
      if (ARGS.nbBlockOpen <= firstBlockOpen) {
        FatalError(GGERR_NO_OPEN_BLOCK, ARGS.cur);
      } else if (!HasClosedGroupAtEnd()) {
        FatalError(GGERR_REQUIRES_CLOSED_GROUP, ARGS.cur, ARGS.argi);
      }
      fqtest_t * fqtest = (fqtest_t *[]){ &qtest_and, &qtest_or }[ARGS.caseI];
      int grp = QSTACK.grpCur - 1,
        begin = ARGS.blockOpen[ARGS.nbBlockOpen - 1] + 1,
        end = ARGS.argi;
      while (QSTACK.grpCur >= grp && QSTACK.cur >= QSTACK.groupSeps[grp].pos) {
        ParseTestArgsRec(begin, end, testsStack);
        qtest_t test = new_test((TestConfig){ fqtest, PARAMS_TESTS, 2, .testsStack = testsStack });
        AddTestOnStack(testsStack, test, end);
      }
      --ARGS.nbBlockOpen;
      QSTACK.grpCur = min(grp - 1, QSTACK.grpCur);
    } else {
      CheckHelpTestProp(false);

      int testArgI = ARGS.argi;
      qtest_t test = ParseTestComponentArgs(testsStack);
      AddTestOnStack(testsStack, test, testArgI);

      RemoveGroupsAfterStack();
    }
    NextArg(testsStack->nbTests == 1 && ARGS.nbBlockOpen <= firstBlockOpen ? "." : "test"); // test suivant
  }
}

qtest_t ParseTestArgs(void)
/*
  Renvoie le test correspondant aux arguments de la ligne de commande.
  Il peut être composé en notation polonaise inversée (avec des tests
  comme « not » ou « and ») et doit dans tous les cas être terminé par
  un argument ".". ARGS.argi doit se trouver sur l'argument précédant le
  test lors de l'appel de cette fonction.
*/
{
  qtest_t tests[STACK_LEN];
  TestsArray testsStack = { .tests = tests };
  size_t firstBlockOpen = ARGS.nbBlockOpen;

  ParseTestArgsRec(ARGS.argi + 1, ARGS.argc, &testsStack);

  if (testsStack.nbTests != 1) {
    FatalError(GGERR_INVALID_TESTS_STACK_SIZE, ARGS.cur, ARGS.argi, 1, testsStack.nbTests);
  } else if (ARGS.nbBlockOpen > firstBlockOpen) {
    Warning(GGWARN_MISSING_BLOCK_CLOSING, ARGS.nbBlockOpen - firstBlockOpen);
    ARGS.nbBlockOpen = firstBlockOpen;
  }
  return tests[0];
}


static fixed_str GetTestNameRec(qtest_t test, int depth)
/*
  Essaie de générer une description sympathique du test donné en
  paramètre. On ne va pas à une profondeur de plus de 2.
*/
{
  fixed_str name;
  if (depth >= 2) {
    strcpy(name.s, "…");
  } else if (test.free_data == &free_tests) {
    TestsArray * subTests = test.data;
    if (test.name[0] == '\0') { // pour les alias composés (comme « cycle »)
      return GetTestNameRec(subTests->tests[0], depth);
    } else if (subTests->nbTests == 2) {
      sprintf(name.s, "(%s) %s (%s)",
        GetTestNameRec(subTests->tests[0], depth + 1).s, test.name,
        GetTestNameRec(subTests->tests[1], depth + 1).s);
    } else {
      int pos = sprintf(name.s, "%s", test.name);
      for (int i = 0; i < subTests->nbTests; ++i) {
        pos += sprintf(name.s + pos, " (%s)", GetTestNameRec(subTests->tests[i], depth + 1).s);
      }
    }
  } else if (test.free_data == &free_intsel_void) {
    fixed_str selDesc = IntSelDesc((intsel_t *)test.data);
    sprintf(name.s, "%s%s%s", test.name, selDesc.s[0] == '\0' ? "" : " ", selDesc.s);
  } else if (strcmp(test.name, "prop") == 0) {
    PropAndSel * test_data = test.data;
    sprintf(name.s, "%s %s", test_data->prop.name, IntSelDesc(test_data->sel).s);
  } else {
    strcpy(name.s, test.name);
  }
  return name;
}

fixed_str GetTestName(qtest_t test)
{ return GetTestNameRec(test, 0); }
