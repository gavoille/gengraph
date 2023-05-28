#include "cli.h"
#include "settings.h"
#include "range.h"
#include "filters.h"


enum { PARAMS_NONE, PARAMS_RANGE, PARAMS_GRAPH, PARAMS_SPECIAL };

typedef struct {
  cstring name;
  ftest_t * ftest;
  int paramsType, graphFlags;
  cstring range;
} FilterParams;


static int PutFilterParams(FilterParams par, int retCode, int argNum)
{
  SETT.ftest = par.ftest;

  switch (par.paramsType) {
  case PARAMS_RANGE:
    if (par.range == NULL) {
      ReadRange(NextArg(&argNum), SETT.fParam->i);
      ApplyFilter(retCode, argNum - 1);
      return argNum;
    }
    ReadRange(par.range, SETT.fParam->i);
    break;

  case PARAMS_GRAPH:
    SETT.fParam->G = File2Graph(NextArg(&argNum), par.graphFlags);
    ApplyFilter(retCode, -1);
    free_graph(SETT.fParam->G);
    return argNum;

  case PARAMS_SPECIAL:
    if (false) {
    #define CASE_FILTER(theName) else if (streq(par.name, #theName))
    } CASE_FILTER(rename) {
      SETT.shift = atoi(NextArg(&argNum));
      retCode = 0;
    } CASE_FILTER(ps1x) {
      SETT.cParam->i[0] = atoi(NextArg(&argNum));
      for (int c = SETT.cParam->i[0]; c >= 1; --c) { // met les arguments à l'envers
        SETT.cParam->i[2 * c - 1] = atoi(NextArg(&argNum));
        SETT.cParam->i[2 * c] = atoi(NextArg(&argNum));
      }
    } CASE_FILTER(unique) {
      SETT.fParam->i[0] = 0;
    } CASE_FILTER(cycle) {
      retCode = 1 - retCode;
      ReadRange(par.range, SETT.fParam->i);
    } else {
      DEBUG(
        printf("[DEBUG] Le cas -filter %s est censé avoir des paramètres spéciaux…!!!\n", par.name);
      );
    }
    break;
  }

  ApplyFilter(retCode, -1);

  return argNum;
}


int ParseFilterArgs(int argNum)
{
  int retCode = 0;

  SETT.family = File2Graph(CLI.argv[argNum], 2); // lit une famille ou un graphe
  NextArg(&argNum);

  if (SETT.fParam == NULL) ALLOC(SETT.fParam, PARAMSIZE);

  SETT.pvalue = 0; // par défaut, on n'affiche pas "value" mais les graphes

  CheckHelp(argNum + 1);

  if (streq(CLI.argv[argNum], "not")) {
    retCode = 1;
    NextArg(&argNum);
    CheckHelp(argNum + 1);
  }

  #define FILTER_ALIAS(name, filter, ...) { #name, ftest_##filter, __VA_ARGS__ }
  #define FILTER_PARAMS(name, ...) FILTER_ALIAS(name, name, __VA_ARGS__)
  #define SAME_AS_NEXT(name) { #name }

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
    // alias
    FILTER_ALIAS(connected, component, PARAMS_RANGE, .range = "1"),
    FILTER_ALIAS(bipartite, gcolor, PARAMS_RANGE, .range = "<3"),
    FILTER_ALIAS(isforest, forest, PARAMS_RANGE, .range = "t"),
    FILTER_ALIAS(istree, forest, PARAMS_RANGE, .range = "1"),
    FILTER_ALIAS(cycle, forest, PARAMS_SPECIAL, .range = "t"),
    FILTER_ALIAS(all, vertex, PARAMS_RANGE, .range = "t"),
  };

  for (int filterNum = 0; filterNum < ARRAY_SIZE(filterPar); ++filterNum) {
    if (streq(CLI.argv[argNum], filterPar[filterNum].name)) {
      while (filterPar[filterNum].ftest == 0) ++filterNum;
      return PutFilterParams(filterPar[filterNum], retCode, argNum);
    }
  }

  FatalError(14); // l'option après -filter n'a pas été trouvée
  return argNum;
}
