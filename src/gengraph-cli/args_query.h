#include "common.h"
#include <gengraph/util/misc.h>
#include <gengraph/query.h>


bool IntBoundsChecker(int * val, int i, query * Q, void * data);
int IntBoundsGenerator(int i, query * Q, void * data);
bool IntBounds2Checker(int * val, int i, query * Q, void * data);
int IntBounds2Generator(int i, query * Q, void * data);
bool VertexNumChecker(int * val, int i, query * Q, void * data);
int VertexNumGenerator(int i, query * Q, void * data);

bool FloatBoundsChecker(double * val, int i, query * Q, void * data);
double FloatBoundsGenerator(int i, query * Q, void * data);
bool ProbaChecker(double * val, int i, query * Q, void * data);
double ProbaGenerator(int i, query * Q, void * data);

void ListValueNameFrom0(int i, query * Q, char const * format, char buf[]);
void ListValueNameFrom1(int i, query * Q, char const * format, char buf[]);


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
  } nbItems;
  // pour chaque élément, qui peut être un n-uplet
  struct {
    void (* getName)(int i, query * Q, char const * format, char buf[]);
    int tupleLen;
    int_val_info * val; // name utilisé pour format
  } item;
} int_list_info;

typedef struct {
  char const * name;
  bool (* checker)(double * val, int i, query * Q, void * data);
  double (* generator)(int i, query * Q, void * data);
  void * data;
} float_val_info;

typedef struct {
  char const * name;
  char const * genValue; // valeur par défaut lorsque générée
} str_val_info;

typedef struct {
  // pour la longueur de la liste
  struct {
    char const * name;
    bool (* checker)(int * val, int i, query * Q, void * data);
    int (* generator)(int i, query * Q, void * data);
    void * data;
  } nbItems;
  // pour chaque élément, qui peut être un n-uplet
  struct {
    void (* getName)(int i, query * Q, char const * format, char buf[]);
    int tupleLen;
    str_val_info * val; // name utilisé pour format
  } item;
} str_list_info;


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
  QPARAM_STRING_LIST,
  QPARAM_QUERIES,
  QPARAM_QUERY_GROUP,
  QPARAM_VARIANT,
  QPARAM_GEN_GROUP,
  QPARAM_DIRECTED,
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
    str_list_info strList;
    int nbQueries;
    struct {
      int nb;
      char const * * names;
    } variant;
    bool loop;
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
  les ... de QUERY_CONFIG. Ce sont des instructions exécutées
  séquentiellement, indiquant ce qu'il faut faire avec la ligne de
  commande et la requête.
*/

// Des entiers constants
#define QP_CONST_INTS(...) \
  (query_param){ \
    QPARAM_CONST_INTS, \
    .nbCstIntVals = lit_array_len(int, { __VA_ARGS__ }), \
    .cstIntVals = (int[]){ __VA_ARGS__ }, \
  }

// Une liste d'entiers de longueur fixe
#define QP_INTS(...) \
  (query_param){ \
    QPARAM_INTS, \
    .nbIntVals = lit_array_len(int_val_info, { __VA_ARGS__ }), \
    .intVals = (int_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste de n-uplets d'entiers terminée par "."
#define QP_INT_LIST_INDEXED(nbItemsInfo, firstIndex, ...) \
  (query_param){ QPARAM_INT_LIST, \
    .intList = { \
      .nbItems = { va_args(nbItemsInfo) }, \
      .item = { \
        ListValueNameFrom ## firstIndex, \
        lit_array_len(int_val_info, { __VA_ARGS__ }), \
        (int_val_info[]){ __VA_ARGS__ }, \
      }, \
    }, \
  }
#define QP_INT_LIST(nbItemsInfo, ...) QP_INT_LIST_INDEXED(nbItemsInfo, 1, __VA_ARGS__)
#define QP_INT_LIST0(nbItemsInfo, ...) QP_INT_LIST_INDEXED(nbItemsInfo, 0, __VA_ARGS__)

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
    .nbFloatVals = lit_array_len(float_val_info, { __VA_ARGS__ }), \
    .floatVals = (float_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste de chaînes de caractères de longueur fixe
#define QP_STRINGS(...) \
  (query_param){ \
    QPARAM_STRINGS, \
    .nbStrVals = lit_array_len(str_val_info, { __VA_ARGS__ }), \
    .strVals = (str_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste de n-uplets de chaînes de caractères terminée par "."
#define QP_STRING_LIST(nbItemsInfo, ...) \
  (query_param){ QPARAM_STRING_LIST, \
    .strList = { \
      .nbItems = { va_args(nbItemsInfo) }, \
      .item = { ListValueNameFrom1, lit_array_len(str_val_info, { __VA_ARGS__ }), (str_val_info[]){ __VA_ARGS__ } }, \
    }, \
  }

// Un nombre fixe de requêtes prises sur la pile
#define QP_QUERIES(nb) (query_param){ QPARAM_QUERIES, .nbQueries = nb }

// Un groupe de requêtes, ou jusqu'à deux requêtes précédentes en l'absence de groupe
#define QP_QUERY_GROUP() (query_param){ QPARAM_QUERY_GROUP, .nbQueries = 2 }

// Un nom de variante déterminant la valeur de Q->variant
#define QP_VARIANT(...) \
  (query_param){ \
    QPARAM_VARIANT, \
    .variant = { \
      .nb = lit_array_len(char const *, { __VA_ARGS__ }), \
      .names = (char const *[]){ __VA_ARGS__ }, \
    }, \
  }

// Pour générer un groupe plutôt qu'un seul graphe
#define QP_GEN_GROUP() (query_param){ QPARAM_GEN_GROUP }

// Pour rendre le graphe orienté par défaut
#define QP_DIRECTED() (query_param){ QPARAM_DIRECTED }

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
  .checker = IntBounds2Checker, .generator = IntBounds2Generator, .data = (int[]){ minVal, paramIndex, shift }

#define QC_VERTEX_NUM(queryIndex) \
  .checker = VertexNumChecker, .generator = VertexNumGenerator, .data = (int[]){ queryIndex }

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
    lit_array_len(char const *, { va_args(names) }), \
    lit_array_len(query_param, { __VA_ARGS__ }), \
    (char const *[]){ va_args(names) }, \
    methods, \
    (query_param[]){ __VA_ARGS__ }, \
  }


query * ParseQueryArgs(int nbConfs, query_config const confs[nbConfs]);
