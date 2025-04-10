#include "args.h"
#include <gengraph/conv.h>
#include <gengraph/query.h>
#include <gengraph-formats/selectors.h>


// Types de paramètres communément attendus par les tests
enum {
  PARAMS_NONE,
  PARAMS_TESTS, // les tests précédents
  PARAMS_INT, // une valeur entière fixe
  PARAMS_INTSEL, // un sélecteur d'entiers
  PARAMS_INTSEL_CONST, // un sélecteur d'entiers fixe
  PARAMS_GRAPH, // un graphe et un booléen indiquant l'ordre (« a » ou « est »)
  PARAMS_GROUP, // un groupe de graphes
};

// Configuration de base à appliquer pour un test (similaire à GraphConfig dans args_graphs.c)
typedef struct {
  fqtest_t * test;
  int paramsType;
  int intVal; // valeur de PARAMS_INT, ou nombre de tests à prendre avec PARAMS_TESTS
  cstring sel; // sélecteur de PARAMS_INTSEL_CONST
  bool has; // relation « a G comme ... » ou « est ... de G »
} TestConfig;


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


extern inline bool CallCurTest(query * Q);


/* Fonctions pour désallouer les données */

static void free_sel(void * ptr)
{
  intsel_t * sel = ptr;
  free_intsel(sel);
}

static void free_prop_and_sel(void * ptr)
{
  PropAndSel * data = ptr;
  free_intsel(data->sel);
  free(data);
}

static void free_one_graph(void * ptr)
{
  graph * * Gptr = ptr;
  free_graph(*Gptr);
  free(Gptr);
}

static void free_graph_group_ptr(void * ptr)
{
  graph_group * GG = ptr;
  free_graph_group(*GG);
  free(GG);
}

static void free_tests(void * ptr)
{
  TestsArray * tArr = ptr;
  for (int i = 0; i < tArr->nbTests; ++i) {
    if (tArr->tests[i].free_data != NULL) {
      tArr->tests[i].free_data(tArr->tests[i].data);
    }
  }
  free(tArr->tests);
  free(tArr);
}


#define ASSIGN_DATA(test, data_, free) \
  do { \
    (test)->data = data_; \
    (test)->free_data = free; \
  } while (false);

static void PutTestConfig(TestConfig conf)
/* Met en place les données d'une option -test à partir de la configuration conf. */
{
  qtest_t test = { ARGS.cur, conf.test };

  switch (conf.paramsType) {
    case PARAMS_TESTS: {
      if (SETT.curTest + 1 < conf.intVal) {
        FatalError(GGERR_REQUIRES_MORE_TESTS, test.name, SETT.curTest + 1, conf.intVal);
      }
      NALLOCO(TestsArray, subTests, { .nbTests = conf.intVal });
      ALLOC(subTests->tests, conf.intVal);
      memcpy(subTests->tests, SETT.tests + (SETT.curTest + 1 - conf.intVal), conf.intVal * sizeof(*subTests->tests));
      ASSIGN_DATA(&test, subTests, &free_tests);
      SETT.curTest -= conf.intVal;
    } break;

    case PARAMS_INT: {
      NALLOCO(int, val, conf.intVal);
      ASSIGN_DATA(&test, val, &free);
    } break;

    case PARAMS_INTSEL:
      ASSIGN_DATA(&test, new_intsel(NextArg("sélecteur")), &free_sel);
      break;

    case PARAMS_INTSEL_CONST:
      ASSIGN_DATA(&test, new_intsel(conf.sel), &free_sel);
      break;

    case PARAMS_GRAPH: {
      if (QSTACK.cur < 1) {
        FatalError(GGERR_REQUIRES_GRAPH, GetCurInstrStr().s);
      }
      struct test_data {
        graph * G; // le graphe absorbé par le test
        bool has; // si la variante has-* est utilisée plutôt que is-*
      };
      query * Q = QSTACK.stack[QSTACK.cur];
      graph * G = GenQueryGraph(Q);
      NALLOCO(struct test_data, data, { G, conf.has });
      free_query(Q);
      --QSTACK.cur;
      ASSIGN_DATA(&test, data, &free_one_graph);
    } break;

    case PARAMS_GROUP: {
      TOP_GROUP_BOUNDS(firstQ, nbQ);
      NALLOCO(graph_group, GG, { .n = nbQ });
      ALLOC(GG->g, nbQ);
      for (int i = 0; i < nbQ; ++i) {
        query * Q = QSTACK.stack[firstQ + i];
        graph * G = GenQueryGraph(Q);
        GG->g[i].id = Q->id;
        GG->g[i].G = G;
        free_query(Q);
      }
      PopQStackGroup();
      ASSIGN_DATA(&test, GG, &free_graph_group_ptr);
    } break;
  }

  ++SETT.curTest;
  if (SETT.curTest >= array_len(SETT.tests)) {
    if (SETT.tests[0].free_data != NULL) {
      SETT.tests[0].free_data(SETT.tests[0].data);
    }
    memmove(SETT.tests, SETT.tests + 1, (array_len(SETT.tests) - 1) * sizeof(*SETT.tests));
    SETT.curTest = array_len(SETT.tests) - 1;
  }
  SETT.tests[SETT.curTest] = test;
}


void ParseTestArgs(void)
/*
  Fait un switch sur l'argument de la ligne de commande suivant -test
  pour choisir la configuration à appliquer. ARGS.argi doit être sur
  "-test" quand cette fonction est appelée.
*/
{
  NextArg("test"); // va sur le paramètre juste après -test
  CheckHelp(1);

  #define PUT_TEST_CONFIG(test, ...) \
    PutTestConfig((TestConfig){ &qtest_##test, __VA_ARGS__ })

  #define TEST_CONFIG(name, fct, confFields, ...) \
    else if (ARG_EQ(name)) { \
      PUT_TEST_CONFIG(fct, va_args(confFields)); \
      qtest_t * test = &SETT.tests[SETT.curTest]; (void)test; \
      __VA_ARGS__ \
    }
  #define TESTS_HAS_IS(name) \
    TEST_CONFIG("has-" #name, name, (PARAMS_GRAPH, .has = true)) \
    TEST_CONFIG("is-" #name, name, (PARAMS_GRAPH, .has = false))

  if (false);

  else if (ARG_EQ("true")) { // erreur si on utilise TEST_CONFIG() : « true » se transforme en « 1 » !
    PutTestConfig((TestConfig){ &qtest_true });
  }
  TEST_CONFIG("not", not, (PARAMS_TESTS, 1))
  TEST_CONFIG("and", and, (PARAMS_TESTS, 2))
  TEST_CONFIG("or", or, (PARAMS_TESTS, 2))
  TEST_CONFIG("xor", xor, (PARAMS_TESTS, 2))
  TEST_CONFIG("random", random, (), {
      double p; NextArg("p", "%lf", &p);
      CheckProba(p);
      NALLOCO(long, thresh, (long)(p * (UINT32_MAX + 1.) - 1.));
      ASSIGN_DATA(test, thresh, &free);
    })
  TEST_CONFIG("prop", prop, (PARAMS_INTSEL), {
      NALLOCO(PropAndSel, data, { SETT.prop, SETT.tests[SETT.curTest].data });
      ASSIGN_DATA(test, data, &free_prop_and_sel);
    })
  TEST_CONFIG("same-id", same_id, (), {
      TOP_GROUP_BOUNDS(firstQ, nbQ);
      NALLOC(int, data, nbQ + 1);
      data[0] = nbQ;
      for (int i = 0; i < nbQ; ++i) {
        query * Q = QSTACK.stack[firstQ + i];
        data[i + 1] = Q->id;
        free_query(Q);
      }
      PopQStackGroup();
      ASSIGN_DATA(test, data, &free);
    })
  TEST_CONFIG("iso", iso, (PARAMS_GRAPH))
  TEST_CONFIG("unique", unique, (), {
      for (int i = QSTACK.grpSeps[QSTACK.grpCur]; i <= QSTACK.cur; ++i) {
        MakeQueryStored(QSTACK.stack[i]);
      }
    })
  TESTS_HAS_IS(minor)
  TESTS_HAS_IS(sub)
  TESTS_HAS_IS(isub)
  TEST_CONFIG("deg", deg, (PARAMS_INTSEL))
  TEST_CONFIG("forest", forest, (PARAMS_INTSEL))
  TEST_CONFIG("is-forest", forest, (PARAMS_INTSEL_CONST, .sel = "t"))
  TEST_CONFIG("is-tree", forest, (PARAMS_INTSEL_CONST, .sel = "1"))
  else if (ARG_EQ("cycle")) {
    PUT_TEST_CONFIG(forest, PARAMS_INTSEL_CONST, .sel = "t");
    PUT_TEST_CONFIG(not, PARAMS_TESTS, 1);
    SETT.tests[SETT.curTest].name = ""; // pour que "cycle" ne soit affiché qu'une fois
  }
  TEST_CONFIG("bipartite", prop, (PARAMS_INTSEL_CONST, .sel = "<3"), {
      int i = 0;
      while (strcmp(QPROPS[i].name, "gcolor") != 0) ++i;
      NALLOCO(PropAndSel, data, { QPROPS[i], SETT.tests[SETT.curTest].data });
      ASSIGN_DATA(test, data, &free_prop_and_sel);
    })
  TEST_CONFIG("connected", prop, (PARAMS_INTSEL_CONST, .sel = "1"), {
      int i = 0;
      while (strcmp(QPROPS[i].name, "cc") != 0) ++i;
      NALLOCO(PropAndSel, data, { QPROPS[i], SETT.tests[SETT.curTest].data });
      ASSIGN_DATA(test, data, &free_prop_and_sel);
    })
  TEST_CONFIG("biconnected", biconnected, ())
  TEST_CONFIG("ps1", ps1, (PARAMS_INT, 0))
  TEST_CONFIG("ps1b", ps1, (PARAMS_INT, 1))
  TEST_CONFIG("ps1c", ps1, (PARAMS_INT, 2))
  TEST_CONFIG("ps1x", ps1, (), {
      int n;
      NextArg("n", "%d", &n);
      if (n < 0) {
        FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "n", ARGS.cur);
      }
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
      ASSIGN_DATA(test, data, &free);
    })
  TEST_CONFIG("tw2", tw2, ())

  else {
    int i = 0;
    while (QPROPS[i].name != NULL && strcmp(QPROPS[i].name, ARGS.cur) != 0) ++i;
    if (QPROPS[i].name != NULL) { // il y a une propriété qui correspond au nom donné par l'utilisateur
      PUT_TEST_CONFIG(prop, PARAMS_INTSEL); // on utilise -test prop
      qtest_t * test = &SETT.tests[SETT.curTest];
      test->name = "prop";
      NALLOCO(PropAndSel, data, { QPROPS[i], test->data });
      ASSIGN_DATA(test, data, &free_prop_and_sel);

    } else {
      FatalError(GGERR_UNKNOWN_SUBOPTION, "-test", ARGS.cur);
    }
  }
}


cmd_string GetTestName(qtest_t test)
/* Essaie de générer une description sympathique du test donné en paramètre. */
{
  cmd_string name;
  if (test.free_data == &free_tests) {
    TestsArray * subTests = test.data;
    if (test.name[0] == '\0') { // pour les alias composés
      name = GetTestName(subTests->tests[0]);
    } else if (subTests->nbTests == 1) {
      sprintf(name.s, "%s (%s)", test.name, GetTestName(subTests->tests[0]).s);
    } else {
      sprintf(name.s, "(%s) %s (%s)", GetTestName(subTests->tests[0]).s, test.name, GetTestName(subTests->tests[1]).s);
    }
  } else if (test.free_data == &free_sel) {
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
