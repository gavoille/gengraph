#include "cli_options.h"
#include "settings.h"
#include "graph_conv.h"
#include "range.h"
#include "graph_output.h"


enum {
  PARAMS_NONE,
  PARAMS_TEST, // le test précédent
  PARAMS_INT, // une valeur entière
  PARAMS_INTSEL, // un sélecteur d'entiers
  PARAMS_INTSEL_CONST, // un sélecteur d'entiers fixe
  PARAMS_GRAPH, // un graphe et un booléen indiquant l'ordre (« a » ou « est »)
  PARAMS_GRAPHS, // plusieurs graphes
};

typedef struct {
  fqtest_t * test;
  int paramsType;
  int intVal; // valeur de PARAMS_INT
  cstring sel; // sélecteur de PARAMS_INTSEL_CONST
  bool has; // relation « a G comme » ou « est G de »
} TestConfig;

typedef struct {
  qprop_t prop;
  int * sel;
} PropAndSel;


static void free_prop_and_sel(PropAndSel * data)
{
  free(data->sel);
  free(data);
}

static void free_one_graph(graph * * Gptr)
{
  free_graph(*Gptr);
  free(Gptr);
}

static void free_graph_group_ptr(graph_group * GG)
{
  free_graph_group(*GG);
  free(GG);
}

static void free_qtest(qtest_t * test)
{
  if (test->free_data != NULL) {
    test->free_data(test->data);
  }
  free(test);
}


#define ASSIGN_DATA(dat, free) \
  do { \
    SETT.test.data = dat; \
    SETT.test.free_data = (void (* )(void * data))(free); \
  } while (false);

static void PutTestConfig(TestConfig conf)
{
  qtest_t oldTest = SETT.test;
  if (conf.paramsType != PARAMS_TEST && oldTest.free_data != NULL) {
    oldTest.free_data(oldTest.data);
  }

  SETT.test = (qtest_t){ CLI.curArg, conf.test };

  switch (conf.paramsType) {
    case PARAMS_TEST: {
      NALLOCO(qtest_t, test, oldTest);
      ASSIGN_DATA(test, &free_qtest);
    } break;
    case PARAMS_INT: {
      NALLOCO(int, val, conf.intVal);
      ASSIGN_DATA(val, &free);
    } break;
    case PARAMS_INTSEL: {
      NALLOC(int, sel, CMDMAX);
      ReadRange(NextArg("sélecteur"), sel);
      ASSIGN_DATA(sel, &free);
    } break;
    case PARAMS_INTSEL_CONST: {
      NALLOC(int, sel, CMDMAX);
      ReadRange(conf.sel, sel);
      ASSIGN_DATA(sel, &free);
    } break;
    case PARAMS_GRAPH: {
      if (1 > CLI_Q.cur) {
        char optName[STRING_LEN("-test ") + strlen(SETT.test.name) + 1];
        sprintf(optName, "-test %s", SETT.test.name);
        FatalError(GGERR_REQUIRES_MORE_GRAPHS, optName, 1, CLI_Q.cur);
      }
      struct test_data {
        graph * G;
        bool has;
      };
      query * Q = CLI_Q.stack[CLI_Q.cur];
      GenQueryGraph(Q);
      NALLOCO(struct test_data, data, { Q->G, conf.has });
      Q->G = NULL;
      free_query(Q);
      --CLI_Q.cur;
      ASSIGN_DATA(data, &free_one_graph);
    } break;
    case PARAMS_GRAPHS: {
      int n; NextArg("n", "%d", &n);
      if (n > CLI_Q.cur) {
        char optName[STRING_LEN("-test ") + strlen(SETT.test.name) + 1];
        sprintf(optName, "-test %s", SETT.test.name);
        FatalError(GGERR_REQUIRES_MORE_GRAPHS, optName, n, CLI_Q.cur);
      }
      NALLOCO(graph_group, GG, { .n = n });
      ALLOC(GG->g, n);
      int firstQ = CLI_Q.cur - n + 1;
      for (int i = 0; i < n; ++i) {
        query * Q = CLI_Q.stack[firstQ + i];
        GenQueryGraph(Q);
        GG->g[i].id = Q->id;
        GG->g[i].G = Q->G;
        Q->G = NULL;
        free_query(Q);
      }
      CLI_Q.cur -= n;
      ASSIGN_DATA(GG, &free_graph_group_ptr);
    } break;
  }
}


void ParseTestArgs(void)
{
  NextArg("test");
  CheckHelp(1);

  #define PUT_TEST_CONFIG(test, ...) \
    PutTestConfig((TestConfig){ &qtest_ ## test, __VA_ARGS__ })

  #define TEST_ALIAS(name, test, confFields, ...) \
    CASE_ARG(#name) { \
      PUT_TEST_CONFIG(test, va_args(confFields)); \
      __VA_ARGS__ \
    }
  #define TEST_CONF(name, ...) TEST_ALIAS(name, name, __VA_ARGS__)
  #define TEST_HAS_IS(name) \
    TEST_ALIAS("has-" #name, name, (PARAMS_GRAPH, .has = true)) \
    TEST_ALIAS("is-" #name, name, (PARAMS_GRAPH, .has = false))

  if (false);

  CASE_ARG("true") { // erreur si on utilise TEST_CONF() : « true » se transforme en « 1 » !!
      PUT_TEST_CONFIG(true);
    }
  TEST_CONF(not, (PARAMS_TEST))
  TEST_CONF(random, (), {
      double p; NextArg("p", "%lf", &p);
      NALLOCO(long, thresh, (long)(p * RAND_MAX) - 1);
      ASSIGN_DATA(thresh, &free);
    })
  TEST_CONF(prop, (PARAMS_INTSEL), {
      NALLOCO(PropAndSel, data, { SETT.prop, (int *)SETT.test.data });
      ASSIGN_DATA(data, &free_prop_and_sel);
    })
  TEST_ALIAS(same-id, same_id, (PARAMS_GRAPHS))
  TEST_CONF(iso, (PARAMS_GRAPHS))
  TEST_CONF(unique, (), {
      for (int i = 1; i <= CLI_Q.cur; ++i) {
        GenQueryGraph(CLI_Q.stack[i]);
      }
    })
  TEST_HAS_IS(minor)
  TEST_HAS_IS(sub)
  TEST_HAS_IS(isub)
  TEST_CONF(deg, (PARAMS_INTSEL))
  TEST_CONF(forest, (PARAMS_INTSEL))
  CASE_ARG("cycle") {
      PUT_TEST_CONFIG(forest, PARAMS_INTSEL_CONST, .sel = "t");
      PUT_TEST_CONFIG(not, PARAMS_TEST);
    }
  CASE_ARG("bipartite") {
      PUT_TEST_CONFIG(prop, PARAMS_INTSEL_CONST, .sel = "<3");
      int i = 0;
      while (!streq(QPROPS[i].name, "gcolor")) ++i;
      NALLOCO(PropAndSel, data, { QPROPS[i], (int *)SETT.test.data });
      ASSIGN_DATA(data, &free_prop_and_sel);
    }
  CASE_ARG("connected") {
      PUT_TEST_CONFIG(prop, PARAMS_INTSEL_CONST, .sel = "1");
      int i = 0;
      while (!streq(QPROPS[i].name, "cc")) ++i;
      NALLOCO(PropAndSel, data, { QPROPS[i], (int *)SETT.test.data });
      ASSIGN_DATA(data, &free_prop_and_sel);
    }
  TEST_CONF(biconnected, ())
  TEST_CONF(ps1, (PARAMS_INT, 0))
  TEST_ALIAS(ps1b, ps1, (PARAMS_INT, 1))
  TEST_ALIAS(ps1c, ps1, (PARAMS_INT, 2))
  TEST_ALIAS(ps1x, ps1, (PARAMS_INT, 3))
  TEST_CONF(tw2, ())

  else {
    int i = 0;
    while (QPROPS[i].name != NULL && !streq(QPROPS[i].name, CLI.curArg)) ++i;
    if (QPROPS[i].name != NULL) {
      PUT_TEST_CONFIG(prop, PARAMS_INTSEL);
      NALLOCO(PropAndSel, data, { QPROPS[i], (int *)SETT.test.data });
      ASSIGN_DATA(data, &free_prop_and_sel);

    } else {
      FatalError(GGERR_UNKNOWN_PARAMETER, "-test", CLI.curArg);
    }
  }
}


cmd_string GetTestName(qtest_t test)
{
  cmd_string name;
  if (streq(test.name, "not")) {
    sprintf(name.s, "not %s", GetTestName(*(qtest_t *)SETT.test.data).s);
  } else if (streq(test.name, "prop")) {
    strcpy(name.s, ((PropAndSel *)test.data)->prop.name);
  } else {
    strcpy(name.s, test.name);
  }
  return name;
}
