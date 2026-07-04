#include "common.h"
#include <gengraph/util/misc.h>
#include <gengraph/query.h>


bool IntBoundsChecker(int * val, int i, query * Q, void * data);
int IntBoundsGenerator(int i, query * Q, void * data);
bool IntBoundsChecker2(int * val, int i, query * Q, void * data);
int IntBoundsGenerator2(int i, query * Q, void * data);

void IntListItemNameFrom1(int i, query * Q, char const * format, char buf[]);

bool FloatBoundsChecker(double * val, int i, query * Q, void * data);
double FloatBoundsGenerator(int i, query * Q, void * data);
bool ProbaChecker(double * val, int i, query * Q, void * data);
double ProbaGenerator(int i, query * Q, void * data);


/*
  Informations sur les valeurs des paramètres. La fonction checker
  vérifie si la valeur fournie est correcte et peut éventuellement la
  modifier. La fonction generator génère une valeur aléatoire pour le
  paramètre (utile pour les tests).
*/

typedef struct {
  char const * name;
  bool (* checker)(int * val, int i, query * Q, void * data);
  int (* generator)(int i, query * Q, void * data);
  void * data;
} int_val_info;

typedef struct {
  // pour la longueur de la liste
  struct {
    char const * name;
    bool (* checker)(int * val, int i, query * Q, void * data);
    int (* generator)(int i, query * Q, void * data);
    void * data;
  } nbVals;
  // pour chaque élément
  struct {
    void (* getName)(int i, query * Q, char const * format, char buf[]);
    char const * getNameFormat; // pour l'argument format de getName
    bool (* checker)(int * val, int i, query * Q, void * data);
    int (* generator)(int i, query * Q, void * data);
    void * data;
  } item;
} int_list_info;

typedef struct {
  char const * name;
  bool (* checker)(double * val, int i, query * Q, void * data);
  double (* generator)(int i, query * Q, void * data);
  void * data;
} float_val_info;

typedef struct {
  char const * name, * genValue; // valeur par défaut lorsque générée
} str_val_info;


/*
  Type de paramètre, pour query_param. Chacun est associé à une macro
  QP_*.
*/
typedef enum {
  QPARAM_NOTHING,
  QPARAM_CONST_INTS,
  QPARAM_INTS,
  QPARAM_INT_LIST,
  QPARAM_HYPERCUBE,
  QPARAM_FLOATS,
  QPARAM_STRINGS,
  QPARAM_VARIANT,
  QPARAM_LOOP,
  QPARAM_XY_DFL,
  QPARAM_XY_MESH,
} query_param_type;

/*
  Données sur un paramètre de requête, dans une configuration de requête
*/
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
      int nbStrVals;
      str_val_info * strVals;
    };
    struct {
      int nb;
      char const * * names;
    } variant;
    int loop;
    struct {
      int type;
      int paramIndex; // Q->param.i[paramIndex] sera affecté à Q->xy->mesh
      int round;
    } xyMesh;
  };
} query_param;


// Configuration de requête
typedef struct {
  int nbNames, nbParams;
  char const * * names; // noms du graphe sur la ligne de commande
  query_methods * methods; // la fonction des méthodes du graphe
  query_param * params; // les paramètres de la requête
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
#define QP_INT_LIST(nbValsInfo, nameFormat, ...) \
  (query_param){ QPARAM_INT_LIST, \
    .intList = { \
      .nbVals = { va_args(nbValsInfo) }, \
      .item = { IntListItemNameFrom1, nameFormat, __VA_ARGS__ }, \
    }, \
  }

// Un entier transformé en autant de 2, pour hypercube
#define QP_HYPERCUBE(valName, minVal, maxVal, genMinVal, genMaxVal) \
  (query_param){ \
    QPARAM_HYPERCUBE, \
    .nbIntVals = 1, \
    .intVals = (int_val_info[]){ { .name = valName, .data = (int[]){ minVal, maxVal, genMinVal, genMaxVal } } }, \
  }

// Une liste de flottants de longueur fixe
#define QP_FLOATS(...) \
  (query_param){ \
    QPARAM_FLOATS, \
    .nbFloatVals = sizeof((float_val_info[]){ __VA_ARGS__ }) / sizeof(float_val_info), \
    .floatVals = (float_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste de chaines de caractères de longueur fixe
#define QP_STRINGS(...) \
  (query_param){ \
    QPARAM_STRINGS, \
    .nbStrVals = sizeof((str_val_info[]){ __VA_ARGS__ }) / sizeof(str_val_info), \
    .strVals = (str_val_info[]){ __VA_ARGS__ }, \
  }

// Un nom de variante déterminant la valeur de Q->variant
#define QP_VARIANT(...) \
  (query_param){ \
    QPARAM_VARIANT, \
    .variant = { \
      .nb = sizeof((char const *[]){ __VA_ARGS__ }) / sizeof(char const *), \
      .names = (char const *[]){ __VA_ARGS__ }, \
    }, \
  }

// Une nouvelle valeur pour Q->loop
#define QP_LOOP(val) (query_param){ QPARAM_LOOP, .loop = val }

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
#define QC_INT_BOUNDS(minVal, maxVal, genMinVal, genMaxVal) \
  .checker = IntBoundsChecker, .generator = IntBoundsGenerator, .data = (int[]){ minVal, maxVal, genMinVal, genMaxVal }

// Pour forcer les entiers à être dans un intervalle, avec le générateur seulement
#define QC_INT_BOUNDS_GEN(genMinVal, genMaxVal) \
  .checker = IntBoundsChecker, .generator = IntBoundsGenerator, .data = (int[]){ INT_MIN, INT_MAX, genMinVal, genMaxVal }

// Pour forcer les entiers à être dans l'intervalle [minVal, Q->param.i[paramIndex] + shift]
#define QC_INT_BOUNDS2(minVal, paramIndex, shift) \
  .checker = IntBoundsChecker2, .generator = IntBoundsGenerator2, .data = (int[]){ minVal, paramIndex, shift }

// Pour forcer les flottants à être dans un intervalle
#define QC_FLOAT_BOUNDS(minVal, maxVal, genMinVal, genMaxVal) \
  .checker = FloatBoundsChecker, .generator = FloatBoundsGenerator, .data = (double[]){ minVal, maxVal, genMinVal, genMaxVal }

// Pour forcer les flottants à être dans un intervalle, avec le générateur seulement
#define QC_FLOAT_BOUNDS_GEN(genMinVal, genMaxVal) \
  .checker = FloatBoundsChecker, .generator = FloatBoundsGenerator, .data = (double[]){ DBL_MIN, DBL_MAX, genMinVal, genMaxVal }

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
