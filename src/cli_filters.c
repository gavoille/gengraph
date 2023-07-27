#include "cli_options.h"
#include "settings.h"
#include "graph_conv.h"
#include "range.h"
#include "check.h"
#include "filters.h"


// Types de paramètres attendus par les filtres
enum { PARAMS_NONE, PARAMS_RANGE, PARAMS_GRAPH };

// Configuration à appliquer pour un filtre (similaire à GraphConfig dans cli_graphs.c)
typedef struct {
  ftest_t * ftest;
  int paramsType;
  int graphFlags;
  cstring range;
} FilterConfig;


static int PutFilterConfig(FilterConfig conf)
{
  ALLOC(FILTER.param, PARAMSIZE);
  FILTER.printVal = false; // par défaut, on n'affiche pas la valeur mais les graphes

  FILTER.ftest = conf.ftest;

  int argIndex = -1;

  switch (conf.paramsType) {
  case PARAMS_RANGE:
    if (conf.range == NULL) {
      ReadRange(NextArg("valeur"), FILTER.param->i);
      argIndex = CLI.curArgNum - 1;
    } else {
      ReadRange(conf.range, FILTER.param->i);
    }
    break;

  case PARAMS_GRAPH:
    graph_or_group_t GorGG = Path2Group(NextArg("F2 ou H"), conf.graphFlags);
    if (conf.graphFlags & GCONV_SINGLE_GRAPH) FILTER.param->G = GorGG.G;
    else FILTER.param->GG = GorGG.GG;
    break;
  }

  return argIndex;
}


void ParseFilterArgs(void)
{
  cstring groupPath = NextArg("group");
  CheckHelp(1); // on autorise à demander directement l'aide sur un filtre au lieu d'exiger préalablement un groupe
  FILTER.GG = Path2Group(groupPath, GCONV_AUTO_SHIFT).GG;

  NextArg("test"); // va sur le paramètre <test> (dans -filter <F> <test>)

  int retCode = 0;
  if (streq(CLI.curArg, "not")) {
    retCode = 1;
    NextArg("test");
  }

  CheckHelp(1);

  FilterConfig conf;

  #define PUT_FILTER_CONFIG(filter, ...) \

  #define FILTER_ALIAS(name, filter, confFields, ...) \
    CASE_ARG(#name) { \
      conf = (FilterConfig){ ftest_##filter, va_args(confFields) }; \
      __VA_ARGS__ \
    }
  #define FILTER_ALIAS_2(name1, name2, filter, confFields, ...) \
    CASE_ARG_IN(#name1, #name2) { \
      conf = (FilterConfig){ ftest_##filter, va_args(confFields) }; \
      __VA_ARGS__ \
    }
  #define FILTER_CONF(name, ...) FILTER_ALIAS(name, name, __VA_ARGS__)
  #define FILTER_CONF_2(name, altName, ...) FILTER_ALIAS_2(name, altName, name, __VA_ARGS__)

  if (false);

  // Pas de paramètre
  FILTER_CONF(biconnected, ())
  FILTER_CONF(ps1, ())
  FILTER_CONF(ps1b, ())
  FILTER_CONF(ps1c, ())
  FILTER_CONF(tw2, ())
  // 1 intervalle en paramètre
  FILTER_CONF(id, (PARAMS_RANGE))
  FILTER_CONF(vertex, (PARAMS_RANGE))
  FILTER_CONF_2(edge, edges, (PARAMS_RANGE))
  FILTER_CONF(deg, (PARAMS_RANGE))
  FILTER_CONF(degenerate, (PARAMS_RANGE))
  FILTER_CONF(degmax, (PARAMS_RANGE))
  FILTER_CONF(degmin, (PARAMS_RANGE))
  FILTER_CONF(gcolor, (PARAMS_RANGE))
  FILTER_CONF(component, (PARAMS_RANGE))
  FILTER_ALIAS(cut-vertex, cutvertex, (PARAMS_RANGE))
  FILTER_CONF(radius, (PARAMS_RANGE))
  FILTER_CONF(girth, (PARAMS_RANGE))
  FILTER_CONF(diameter, (PARAMS_RANGE))
  FILTER_CONF(hyper, (PARAMS_RANGE))
  FILTER_CONF(tw, (PARAMS_RANGE))
  FILTER_CONF(forest, (PARAMS_RANGE))
  // 1 graphe en paramètre
  FILTER_CONF(minor, (PARAMS_GRAPH, 0x22))
  FILTER_ALIAS(minor-inv, minor_inv, (PARAMS_GRAPH, 0x22))
  FILTER_CONF(sub, (PARAMS_GRAPH, 0x22))
  FILTER_ALIAS(sub-inv, sub_inv, (PARAMS_GRAPH, 0x22))
  FILTER_CONF(isub, (PARAMS_GRAPH, 0x22))
  FILTER_ALIAS(isub-inv, isub_inv, (PARAMS_GRAPH, 0x22))
  FILTER_CONF(iso, (PARAMS_GRAPH, 0x22))
  FILTER_CONF(minus, (PARAMS_GRAPH, 2))
  FILTER_ALIAS(minus-id, minus_id, (PARAMS_GRAPH, 0xA))
  // Alias
  FILTER_ALIAS(all, vertex, (PARAMS_RANGE, .range = "t"))
  FILTER_ALIAS(connected, component, (PARAMS_RANGE, .range = "1"))
  FILTER_ALIAS(bipartite, gcolor, (PARAMS_RANGE, .range = "<3"))
  FILTER_ALIAS(isforest, forest, (PARAMS_RANGE, .range = "t"))
  FILTER_ALIAS(istree, forest, (PARAMS_RANGE, .range = "1"))
  FILTER_ALIAS(cycle, forest, (PARAMS_RANGE, .range = "t"), {
      retCode = 1 - retCode;
    })
  // Cas particuliers
  FILTER_CONF(rename, (), {
      NextArg("décalage", "%d", &SETT.shift);
      retCode = 0;
    })
  FILTER_CONF(ps1x, (), {
      NextArg("n", "%d", &CHECK.param->i[0]);
      for (int c = CHECK.param->i[0]; c >= 1; --c) { // met les arguments à l'envers
        NextArg("u_i", "%d", &CHECK.param->i[2 * c - 1]);
        NextArg("u_i", "%d", &CHECK.param->i[2 * c]);
      }
    })
  FILTER_CONF(unique, (), {
      FILTER.param->i[0] = 0;
    })

  else {
    FatalError(GGERR_UNKNOWN_PARAMETER, "-filter", CLI.curArg); // l'option après -filter n'a pas été trouvée
  }

  int argIndex = PutFilterConfig(conf);
  ApplyFilter(retCode, argIndex);

  if (conf.paramsType == PARAMS_GRAPH) {
    if (conf.graphFlags & GCONV_SINGLE_GRAPH) free_graph(FILTER.param->G);
    else free_graph_group(FILTER.param->GG);
  }
  free(FILTER.param), FILTER.param = NULL;

  SETT.shift = 0;
}
