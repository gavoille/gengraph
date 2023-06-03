#include "cli_options.h"
#include "settings.h"
#include "range.h"
#include "check.h"
#include "filters.h"


enum { PARAMS_NONE, PARAMS_RANGE, PARAMS_GRAPH, PARAMS_SPECIAL };

typedef struct {
  cstring name;
  ftest_t * ftest;
  int paramsType, graphFlags;
  cstring range;
} FilterParams;


static void PutFilterParams(FilterParams par, int retCode)
{
  ALLOC(FQ.param, PARAMSIZE);
  FQ.pvalue = false; // par défaut, on n'affiche pas la valeur mais les graphes

  FQ.ftest = par.ftest;

  switch (par.paramsType) {
  case PARAMS_RANGE:
    if (par.range == NULL) {
      ReadRange(NextArg("valeur"), FQ.param->i);
      ApplyFilter(retCode, CLI.curArgNum - 1);
      return;
    }
    ReadRange(par.range, FQ.param->i);
    break;

  case PARAMS_GRAPH:
    FQ.param->G = File2Graph(NextArg("F2 ou H"), par.graphFlags);
    ApplyFilter(retCode, -1);
    free_graph(FQ.param->G);
    return;

  case PARAMS_SPECIAL:
    if (false) {
    #define CASE_FILTER(theName) else if (streq(par.name, #theName))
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
      ReadRange(par.range, FQ.param->i);
    } else {
      DEBUG(
        printf("[DEBUG] Le cas -filter %s est censé avoir des paramètres spéciaux…!!!\n", par.name);
      );
    }
    break;
  }

  ApplyFilter(retCode, -1);
  free(FQ.param), FQ.param=NULL;
}


void ParseFilterArgs(void)
{
  FQ.family = File2Graph(NextArg("famille"), 2); // lit une famille ou un graphe

  NextArg("test"); // va sur le paramètre juste après -filter

  int retCode = 0;
  if (streq(CLI.curArg, "not")) {
    retCode = 1;
    NextArg("test");
  }

  CheckHelp(1);

  #define FILTER_ALIAS(name, filter, ...) { #name, ftest_##filter, __VA_ARGS__ }
  #define FILTER_PARAMS(name, ...) FILTER_ALIAS(name, name, __VA_ARGS__)

  FilterParams const filterPar[] = {
    // Cas particuliers
    FILTER_PARAMS(rename, PARAMS_SPECIAL),
    FILTER_PARAMS(ps1x, PARAMS_SPECIAL),
    // Pas de paramètre
    FILTER_PARAMS(biconnected),
    FILTER_PARAMS(ps1),
    FILTER_PARAMS(ps1b),
    FILTER_PARAMS(ps1c),
    FILTER_PARAMS(tw2),
    FILTER_PARAMS(unique),
    // 1 intervalle en paramètre
    FILTER_PARAMS(id, PARAMS_RANGE),
    FILTER_PARAMS(vertex, PARAMS_RANGE),
    SAME_AS_NEXT(edges), FILTER_PARAMS(edge, PARAMS_RANGE),
    FILTER_PARAMS(deg, PARAMS_RANGE),
    FILTER_PARAMS(degenerate, PARAMS_RANGE),
    FILTER_PARAMS(degmax, PARAMS_RANGE),
    FILTER_PARAMS(degmin, PARAMS_RANGE),
    FILTER_PARAMS(gcolor, PARAMS_RANGE),
    FILTER_PARAMS(component, PARAMS_RANGE),
    FILTER_ALIAS(cut-vertex, cutvertex, PARAMS_RANGE),
    FILTER_PARAMS(radius, PARAMS_RANGE),
    FILTER_PARAMS(girth, PARAMS_RANGE),
    FILTER_PARAMS(diameter, PARAMS_RANGE),
    FILTER_PARAMS(hyper, PARAMS_RANGE),
    FILTER_PARAMS(tw, PARAMS_RANGE),
    FILTER_PARAMS(forest, PARAMS_RANGE),
    // 1 graphe en paramètre
    FILTER_PARAMS(minor, PARAMS_GRAPH, 34),
    FILTER_ALIAS(minor-inv, minor_inv, PARAMS_GRAPH, 34),
    FILTER_PARAMS(sub, PARAMS_GRAPH, 34),
    FILTER_ALIAS(sub-inv, sub_inv, PARAMS_GRAPH, 34),
    FILTER_PARAMS(isub, PARAMS_GRAPH, 34),
    FILTER_ALIAS(isub-inv, isub_inv, PARAMS_GRAPH, 34),
    FILTER_PARAMS(iso, PARAMS_GRAPH, 34),
    FILTER_PARAMS(minus, PARAMS_GRAPH, 2),
    FILTER_ALIAS(minus-id, minus_id, PARAMS_GRAPH, 10),
    // Alias
    FILTER_ALIAS(connected, component, PARAMS_RANGE, .range = "1"),
    FILTER_ALIAS(bipartite, gcolor, PARAMS_RANGE, .range = "<3"),
    FILTER_ALIAS(isforest, forest, PARAMS_RANGE, .range = "t"),
    FILTER_ALIAS(istree, forest, PARAMS_RANGE, .range = "1"),
    FILTER_ALIAS(cycle, forest, PARAMS_SPECIAL, .range = "t"),
    FILTER_ALIAS(all, vertex, PARAMS_RANGE, .range = "t"),
  };

  for (int filterNum = 0; filterNum < ARRAY_SIZE(filterPar); ++filterNum) {
    if (streq(CLI.curArg, filterPar[filterNum].name)) {
      while (filterPar[filterNum].ftest == 0) {
        ++filterNum;
      }
      PutFilterParams(filterPar[filterNum], retCode);
      return;
    }
  }

  FatalError(14); // l'option après -filter n'a pas été trouvée
}
