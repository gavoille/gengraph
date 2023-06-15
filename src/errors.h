#ifndef GENGRAPH_ERRORS_H
#define GENGRAPH_ERRORS_H


#include <stdio.h>
#include <stdlib.h>


      //"signature incorrecte dans le paramètre de ``-xy surface``.",
      //"l'entier ne doit pas dépasser ``INT_MAX`` (%s fourni).",

// Erreurs concernant GenGraph
enum {
  GGERR_NOTHING,

  // concernant la validité des paramètres donnés au programme
  GGERR_UNKNOWN_OPTION,
  GGERR_UNKNOWN_OPTION_WITHOUT_GRAPH,
  GGERR_UNKNOWN_PARAMETER,
  GGERR_UNKNOWN_GRAPH_FAMILY,
  GGERR_INVALID_PARAMETER,
  GGERR_INVALID_RANGE,
  GGERR_INVALID_PROBA,
  GGERR_INVALID_ROUTING_SCHEME,
  GGERR_INVALID_HASH_FUNCTION,
  GGERR_INVALID_SCENARIO,
  GGERR_INVALID_POLYGON_SIDES,
  GGERR_INVALID_VARIANT_NUM,
  GGERR_INVALID_XY_SURFACE,
  GGERR_INVALID_CHRONO_NUM,
  GGERR_TOO_MANY_PARAMETERS,
  GGERR_INT_ABOVE_INT_MAX,
  GGERR_NONGRAPHICAL_DEGREES_SEQ,
  GGERR_VERTEX_NAME_OR_ID_TOO_BIG,
  GGERR_NONINJECTIVE_REL_C,

  // concernant la mémoire ou d'autres problèmes divers
  GGERR_NOT_ENOUGH_MEMORY,
  GGERR_QUERY_STACK_FULL,
  GGERR_PALETTE_TOO_LONG,
  GGERR_ARITHMETIC_OVERFLOW,
  GGERR_INVALID_FUNCTION_CODE,

  // concernant les propriétés des graphes
  GGERR_NOT_CONNECTED_GRAPH,
  GGERR_NOT_SYMMETRIC_GRAPH,
  GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH,
  GGERR_NOT_GEOMETRIC_GRAPH,
  GGERR_NO_COORDINATES_IN_GRAPH,
  GGERR_NO_EDGE_IN_GRAPH,
  GGERR_NO_FAST_VARIANT,
  GGERR_CHECKONLY_WRONG_OPTION,
  GGERR_CHECKONLY_WRONG_CONSUMPTION,
  GGERR_NONEXISTING_VERTEX,
  GGERR_NONEXISTING_VERTEX_DFS_BFS,

  // concernant les fichiers
  GGERR_CANNOT_ACCESS_FILE,
  GGERR_WRONG_INPUT_FORMAT_AT,
  GGERR_INVALID_GRAPH_GROUP_FORMAT,
  GGERR_NO_GRAPH_FOUND,
  GGERR_NEGATIVE_VERTEX_ID,

  // concernant les programmes externes
  GGERR_CANNOT_OPEN_FILE,
  GGERR_CANNOT_OPEN_URL,
  GGERR_CANNOT_FORK_PROCESS,
  GGERR_CANNOT_LAUNCH_PROGRAM,
  GGERR_PROCESS_RETURN_CODE,

  // concernant l'aide
  GGERR_CANNOT_ACCESS_MANUAL,
};


void Error(int errorCode, ...);

#define FatalError(...) \
  do { Error(__VA_ARGS__); exit(EXIT_FAILURE); } while (false)

#define CustomError(format, ...) \
  fprintf(stderr, "\33[31;1mErreur :\33[0m " format "\n", ## __VA_ARGS__)

#define CustomWarning(format, ...) \
  fprintf(stderr, "\33[33;1mAvertissement :\33[0m " format "\n", ## __VA_ARGS__)


#endif
