#include "cli_options.h"
#include "settings.h"
#include "range.h"
#include "check.h"
#include "filters.h"


// Types de paramètres attendus par les filtres
enum { PARAMS_NONE, PARAMS_RANGE, PARAMS_GRAPH, PARAMS_SPECIAL };

// Configuration à appliquer pour un filtre
typedef struct {
  cstring name;
  ftest_t * ftest;
  int paramsType;
  int graphFlags;
  cstring range;
} FilterConfig;


static void PutFilterConfig(FilterConfig conf, int retCode)
{
  ALLOC(FQ.param, PARAMSIZE);
  FQ.pvalue = false; // par défaut, on n'affiche pas la valeur mais les graphes

  FQ.ftest = conf.ftest;

  switch (conf.paramsType) {
  case PARAMS_RANGE:
    if (conf.range == NULL) {
      ReadRange(NextArg("valeur"), FQ.param->i);
      ApplyFilter(retCode, CLI.curArgNum - 1);
      return;
    }
    ReadRange(conf.range, FQ.param->i);
    break;

  case PARAMS_GRAPH:
    FQ.param->G = File2Graph(NextArg("F2 ou H"), conf.graphFlags);
    ApplyFilter(retCode, -1);
    free_graph(FQ.param->G);
    return;

  case PARAMS_SPECIAL:
    if (false) {
    #define CASE_FILTER(theName) else if (streq(conf.name, #theName))
    } CASE_FILTER(rename) {
      NextArg("décalage", "%d", &SETT.shift);
      retCode = 0;
    } CASE_FILTER(ps1x) {
      NextArg("n", "%d", &CHECK.param->i[0]);
      for (int c = CHECK.param->i[0]; c >= 1; --c) { // met les arguments à l'envers
        NextArg("u_i", "%d", &CHECK.param->i[2 * c - 1]);
        NextArg("u_i", "%d", &CHECK.param->i[2 * c]);
      }
    } CASE_FILTER(unique) {
      FQ.param->i[0] = 0;
    } CASE_FILTER(cycle) {
      retCode = 1 - retCode;
      ReadRange(conf.range, FQ.param->i);
    } else {
      DEBUG(
        printf("[DEBUG] Le cas -filter %s est censé avoir des paramètres spéciaux…!!!\n", conf.name);
      );
    }
    break;
  }

  ApplyFilter(retCode, -1);
  free(FQ.param), FQ.param=NULL;
}


void ParseFilterArgs(void)
{
  cstring familyPath = NextArg("famille");
  CheckHelp(1); // on autorise à demander directement l'aide sur un filtre au lieu d'exiger préalablement une famille
  FQ.family = File2Graph(familyPath, 2); // lit une famille ou un graphe

  NextArg("test"); // va sur le paramètre <test> (dans -filter <F> <test>)

  int retCode = 0;
  if (streq(CLI.curArg, "not")) {
    retCode = 1;
    NextArg("test");
  }

  CheckHelp(1);

  #define FILTER_ALIAS(name, filter, ...) { #name, ftest_##filter, __VA_ARGS__ }
  #define FILTER_CONF(name, ...) FILTER_ALIAS(name, name, __VA_ARGS__)

  FilterConfig const filtersConfs[] = {
    // Cas particuliers
    FILTER_CONF(rename, PARAMS_SPECIAL),
    FILTER_CONF(ps1x, PARAMS_SPECIAL),
    FILTER_CONF(unique, PARAMS_SPECIAL),
    FILTER_ALIAS(cycle, forest, PARAMS_SPECIAL, .range = "t"),
    // Pas de paramètre
    FILTER_CONF(biconnected),
    FILTER_CONF(ps1),
    FILTER_CONF(ps1b),
    FILTER_CONF(ps1c),
    FILTER_CONF(tw2),
    // 1 intervalle en paramètre
    FILTER_CONF(id, PARAMS_RANGE),
    FILTER_CONF(vertex, PARAMS_RANGE),
    SAME_AS_NEXT(edges), FILTER_CONF(edge, PARAMS_RANGE),
    FILTER_CONF(deg, PARAMS_RANGE),
    FILTER_CONF(degenerate, PARAMS_RANGE),
    FILTER_CONF(degmax, PARAMS_RANGE),
    FILTER_CONF(degmin, PARAMS_RANGE),
    FILTER_CONF(gcolor, PARAMS_RANGE),
    FILTER_CONF(component, PARAMS_RANGE),
    FILTER_ALIAS(cut-vertex, cutvertex, PARAMS_RANGE),
    FILTER_CONF(radius, PARAMS_RANGE),
    FILTER_CONF(girth, PARAMS_RANGE),
    FILTER_CONF(diameter, PARAMS_RANGE),
    FILTER_CONF(hyper, PARAMS_RANGE),
    FILTER_CONF(tw, PARAMS_RANGE),
    FILTER_CONF(forest, PARAMS_RANGE),
    // 1 graphe en paramètre
    FILTER_CONF(minor, PARAMS_GRAPH, 34),
    FILTER_ALIAS(minor-inv, minor_inv, PARAMS_GRAPH, 34),
    FILTER_CONF(sub, PARAMS_GRAPH, 34),
    FILTER_ALIAS(sub-inv, sub_inv, PARAMS_GRAPH, 34),
    FILTER_CONF(isub, PARAMS_GRAPH, 34),
    FILTER_ALIAS(isub-inv, isub_inv, PARAMS_GRAPH, 34),
    FILTER_CONF(iso, PARAMS_GRAPH, 34),
    FILTER_CONF(minus, PARAMS_GRAPH, 2),
    FILTER_ALIAS(minus-id, minus_id, PARAMS_GRAPH, 10),
    // Alias
    FILTER_ALIAS(connected, component, PARAMS_RANGE, .range = "1"),
    FILTER_ALIAS(bipartite, gcolor, PARAMS_RANGE, .range = "<3"),
    FILTER_ALIAS(isforest, forest, PARAMS_RANGE, .range = "t"),
    FILTER_ALIAS(istree, forest, PARAMS_RANGE, .range = "1"),
    FILTER_ALIAS(all, vertex, PARAMS_RANGE, .range = "t"),
  };

  for (int filterNum = 0; filterNum < ARRAY_SIZE(filtersConfs); ++filterNum) {
    if (streq(CLI.curArg, filtersConfs[filterNum].name)) {
      while (filtersConfs[filterNum].ftest == 0) {
        ++filterNum;
      }
      PutFilterConfig(filtersConfs[filterNum], retCode);
      return;
    }
  }

  FatalError(14); // l'option après -filter n'a pas été trouvée
}
