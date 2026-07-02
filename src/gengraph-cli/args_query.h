#include "common.h"
#include <gengraph/util/misc.h>
#include <gengraph/query.h>


inline bool IntBoundsChecker(int val, int i, query * Q, void * data)
{
  (void)i; (void)Q;
  int * bounds = data;
  return bounds[0] <= val && val <= bounds[1];
}

inline int IntBoundsGenerator(int i, query * Q, void * data)
{
  (void)i; (void)Q;
  int * bounds = data;
  return randomu(bounds[1] - bounds[0] + 1) + bounds[0];
}

inline bool IntBoundsChecker2(int val, int i, query * Q, void * data)
{
  (void)i; (void)Q;
  int * info = data;
  return info[0] <= val && val < Q->param.i[info[1]];
}

inline int IntBoundsGenerator2(int i, query * Q, void * data)
{
  (void)i; (void)Q;
  int * info = data;
  return randomu(Q->param.i[info[1]] - info[0] + 1) + info[0];
}


inline void IntListItemNameFrom1(int i, query * Q, char const * format, void * data, char buf[])
{
  (void)Q; (void)data;
  sprintf(buf, format, i + 1);
}


inline bool ProbaChecker(double val, int i, query * Q, void * data)
{
  (void)i; (void)Q; (void)data;
  return 0. <= val && val <= 1.;
}

inline double ProbaGenerator(int i, query * Q, void * data)
{
  (void)i; (void)Q; (void)data;
  return (double)RAND64() / UINT64_MAX;
}


typedef enum {
  QPARAM_NOTHING,
  QPARAM_CONST_INTS,
  QPARAM_INTS,
  QPARAM_INT_LIST,
  QPARAM_FLOATS,
  QPARAM_XY_DFL,
  QPARAM_XY_MESH,
} query_param_type;

typedef struct {
  char const * name;
  bool (* checker)(int val, int i, query * Q, void * data);
  int (* generator)(int i, query * Q, void * data);
  void * data;
} int_val_info;

typedef struct {
  void (* getName)(int i, query * Q, char const * format, void * data, char buf[]);
  char const * getNameFormat;
  bool (* checker)(int val, int i, query * Q, void * data);
  int (* generator)(int i, query * Q, void * data);
  void * data;
} int_list_info;

typedef struct {
  char const * name;
  bool (* checker)(double val, int i, query * Q, void * data);
  double (* generator)(int i, query * Q, void * data);
  void * data;
} float_val_info;

typedef struct {
  query_param_type type;
  union {
    struct {
      int nbCstIntVals;
      int const * cstIntVals;
    };
    struct {
      int nbIntVals;
      int_val_info * intVals;
    };
    int_list_info intList;
    struct {
      int nbFloatVals;
      float_val_info * floatVals;
    };
    struct {
      int type;
      int paramIndex; // Q->xy->mesh sera pioché dans Q->param.i[xyMeshParamIndex]
      int round;
    } xyMesh;
  };
} query_param;

typedef struct {
  int nbNames, nbParams;
  char const * * names;
  query_methods * methods;
  query_param * params;
} query_config;


/*
  Macros pour des paramètres à insérer dans la requête : à utiliser avec
  les ... de QUERY_CONFIG.
*/

// Des entiers constants
#define QP_CONST_INTS(...) \
  (query_param){ \
    QPARAM_CONST_INTS, \
    .nbCstIntVals = sizeof((int[]){ __VA_ARGS__ }) / sizeof(int), \
    .cstIntVals = (int[]){ __VA_ARGS__ }, \
  }

// Une liste d'entiers de longueur fixe
#define QP_INTS(...) \
  (query_param){ \
    QPARAM_INTS, \
    .nbIntVals = sizeof((int_val_info[]){ __VA_ARGS__ }) / sizeof(int_val_info), \
    .intVals = (int_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste d'entiers terminée par "."
#define QP_INT_LIST(nameFormat, ...) \
  (query_param){ QPARAM_INT_LIST, .intList = { IntListItemNameFrom1, nameFormat, __VA_ARGS__ } }

// Une liste de flottants de longueur fixe
#define QP_FLOATS(...) \
  (query_param){ \
    QPARAM_FLOATS, \
    .nbFloatVals = sizeof((float_val_info[]){ __VA_ARGS__ }) / sizeof(float_val_info), \
    .floatVals = (float_val_info[]){ __VA_ARGS__ }, \
  }

// Le positionnement par défaut
#define QP_XY_DFL() \
  (query_param){ QPARAM_XY_DFL }

// Un positionnement en filet avec largeur verticale définie par un des paramètres entiers
#define QP_XY_MESH(type, paramIndex, round) \
  (query_param){ QPARAM_XY_MESH, .xyMesh = { type, paramIndex, round } }


/*
  Macros pour configurer les paramètres à insérer dans la requête :
  voir les exemples d'utilisation.
*/

// Pour forcer les entiers à être dans un intervalle
#define QC_INT_BOUNDS(minVal, maxVal) \
  .checker = IntBoundsChecker, .generator = IntBoundsGenerator, .data = (int[]){ minVal, maxVal }

// Pour forcer les entiers à être dans l'intervalle [minVal, Q->param.i[bounder]]
#define QC_INT_BOUNDS2(minVal, bounder) \
  .checker = IntBoundsChecker2, .generator = IntBoundsGenerator2, .data = (int[]){ minVal, bounder }

// Pour forcer les flottants à être une probabilité dans l'intervalle [0, 1]
#define QC_FLOAT_PROBA() \
  .checker = ProbaChecker, .generator = ProbaGenerator


/* La macro pour une configuration de requête */

#define QUERY_CONFIG(names, methods, ...) \
  (query_config){ \
    sizeof((char const *[]){ va_args(names) }) / sizeof(char const *), \
    sizeof((query_param[]){ __VA_ARGS__ }) / sizeof(query_param), \
    (char const *[]){ va_args(names) }, \
    methods, \
    (query_param[]){ __VA_ARGS__ }, \
  }


query * ParseQueryArgs(int nbConfs, query_config const confs[nbConfs]);
