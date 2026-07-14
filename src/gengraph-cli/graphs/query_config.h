#include "../common.h"
#include <gengraph/util/misc.h>
#include <gengraph/query.h>


// Informations pour les vérificateurs et les générateurs
typedef struct {
  int tupleIndex, valIndex;
  query * Q;
} qc_info;


bool IntBoundsChecker(int * val, void * data, qc_info qcInfo);
int IntBoundsGenerator(void * data, qc_info qcInfo);
bool IntBounds2Checker(int * val, void * data, qc_info qcInfo);
int IntBounds2Generator(void * data, qc_info qcInfo);
bool NotZeroChecker(int * val, void * data, qc_info qcInfo);
int NotZeroGenerator(void * data, qc_info qcInfo);
bool VertexNumChecker(int * val, void * data, qc_info qcInfo);
int VertexNumGenerator(void * data, qc_info qcInfo);
bool VertexNumGroupChecker(int * val, void * data, qc_info qcInfo);
int VertexNumGroupGenerator(void * data, qc_info qcInfo);

bool FloatBoundsChecker(double * val, void * data, qc_info qcInfo);
double FloatBoundsGenerator(void * data, qc_info qcInfo);
bool ProbaChecker(double * val, void * data, qc_info qcInfo);
double ProbaGenerator(void * data, qc_info qcInfo);

void ListValueNameFrom1(char const * format, char buf[], qc_info qcInfo);
void ListValueNameFrom0(char const * format, char buf[], qc_info qcInfo);


/*
  Informations sur les valeurs des paramètres. La fonction checker
  vérifie si la valeur fournie est correcte et peut éventuellement la
  modifier. La fonction generator génère une valeur aléatoire pour le
  paramètre (utile pour les tests).
*/

typedef struct {
  char const * name;
  bool (* checker)(int * val, void * data, qc_info qcInfo);
  int (* generator)(void * data, qc_info qcInfo);
  void * data;
} int_val_info;

typedef struct {
  // pour la longueur de la liste
  int_val_info nbItems;
  // pour chaque élément, qui peut être un n-uplet
  struct {
    void (* getName)(char const * format, char buf[], qc_info qcInfo);
    int tupleLen;
    int tupleLenFromParamI; // >=0 si la longueur du n-uplet est à prendre dans Q->param.i
    int_val_info * vals; // name utilisé pour format
  } item;
  bool (* checker)(int * vals, qc_info qcInfo);
} int_list_info;

typedef struct {
  char const * name;
  bool (* checker)(double * val, void * data, qc_info qcInfo);
  double (* generator)(void * data, qc_info qcInfo);
  void * data;
} float_val_info;

typedef struct {
  char const * name;
  char const * genValue; // valeur par défaut lorsque générée
} str_val_info;

typedef struct {
  // pour la longueur de la liste
  int_val_info nbItems;
  // pour chaque élément, qui peut être un n-uplet
  struct {
    void (* getName)(char const * format, char buf[], qc_info qcInfo);
    int tupleLen;
    str_val_info * vals; // name utilisé pour format
  } item;
} str_list_info;


typedef struct query_param query_param;

// Configuration de requête
typedef struct {
  int nbNames, nbParams;
  char const * * names; // noms du graphe sur la ligne de commande
  query_methods * methods; // la fonction des méthodes du graphe
  query_param * params; // les paramètres de la requête
  bool notReady; // vrai si le graphe n'est pas encore pleinement fonctionnel
} query_config;


/*
  Type de paramètre, pour query_param. Chacun est associé à une macro
  QP_*.
*/
typedef enum {
  QPARAM_NOTHING,
  QPARAM_GEN_GROUP,
  QPARAM_DIRECTED,
  QPARAM_LOOP,
  QPARAM_CONST_INTS,
  QPARAM_INTS,
  QPARAM_INT_MODIFY,
  QPARAM_INT_LIST,
  QPARAM_HYPERCUBE,
  QPARAM_CONST_FLOATS,
  QPARAM_FLOATS,
  QPARAM_CONST_STRINGS,
  QPARAM_STRINGS,
  QPARAM_STRING_LIST,
  QPARAM_INTSEL,
  QPARAM_QUERY_MODIFY,
  QPARAM_QUERY_CONFIG,
  QPARAM_QUERIES,
  QPARAM_QUERY_GROUP,
  QPARAM_CONST_VARIANT,
  QPARAM_VARIANT,
  QPARAM_RELINT_VARIANT,
  QPARAM_XY,
  QPARAM_XY_MESH,
} query_param_type;

/*
  Données sur un paramètre de requête, dans une configuration de requête
*/
typedef struct query_param {
  query_param_type type;
  union {
    // QP_LOOP
    bool loop;
    // QP_CONST_INTS
    struct {
      int nbCstIntVals;
      int const * cstIntVals;
    };
    // QP_INTS
    struct {
      int nbIntVals;
      int_val_info * intVals;
    };
    // QP_INT_MODIFY
    struct {
      int index;
      int (* modify)(int val);
    } intModify;
    // QP_INT_LIST
    int_list_info intList;
    // QP_HYPERCUBE, QP_RELINT_VARIANT
    int_val_info intVal;
    // QP_CONST_FLOATS
    struct {
      int nbCstFloatVals;
      double const * cstFloatVals;
    };
    // QP_FLOATS
    struct {
      int nbFloatVals;
      float_val_info * floatVals;
    };
    // QP_CONST_STRINGS
    struct {
      int nbCstStrVals;
      char const * * cstStrVals;
    };
    // QP_STRINGS
    struct {
      int nbStrVals;
      str_val_info * strVals;
    };
    // QP_STRING_LIST
    str_list_info strList;
    // QP_INTSEL
    char const * valName;
    // QP_QUERY_MODIFY
    struct {
      void (* modify)(query * Q, void * data);
      void * data;
    } queryModify;
    // QP_QUERY_CONFIG
    query_config queryConfig;
    // QP_QUERIES
    int nbQueries;
    // QP_CONST_VARIANT
    int cstVariant;
    // QP_VARIANT
    struct {
      int nb;
      char const * * names;
    } variant;
    // QP_XY
    int xyType;
    // QP_XY_MESH
    struct {
      int type;
      int paramIndex; // Q->param.i[paramIndex] sera affecté à Q->xy->width
      int round;
    } xyMesh;
  };
} query_param;


/*
  Macros pour des paramètres à insérer dans la requête : à utiliser avec
  les ... de QUERY_CONFIG. Ce sont des instructions exécutées
  séquentiellement, indiquant ce qu'il faut faire avec la ligne de
  commande et la requête.
*/

// Pour générer un groupe plutôt qu'un seul graphe
#define QP_GEN_GROUP() (query_param){ QPARAM_GEN_GROUP }

// Pour rendre le graphe orienté par défaut
#define QP_DIRECTED() (query_param){ QPARAM_DIRECTED }

// Une nouvelle valeur pour Q->loop
#define QP_LOOP(val) (query_param){ QPARAM_LOOP, .loop = val }

// Des entiers constants
#define QP_CONST_INTS(...) \
  (query_param){ \
    QPARAM_CONST_INTS, \
    .nbCstIntVals = lit_array_len(int, { __VA_ARGS__ }), \
    .cstIntVals = (int[]){ __VA_ARGS__ }, \
  }

// La modification d'une valeur entière en fonction d'elle-même, avec une fonction
#define QP_INT_MODIFY(index_, modify_) \
  (query_param){ QPARAM_INT_MODIFY, .intModify = { .index = index_, .modify = modify_ } }

// Une liste d'entiers de longueur fixe
#define QP_INTS(...) \
  (query_param){ \
    QPARAM_INTS, \
    .nbIntVals = lit_array_len(int_val_info, { __VA_ARGS__ }), \
    .intVals = (int_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste de n-uplets d'entiers terminée par ".", version étendue avec un vérificateur global
#define QP_INT_LIST_EXT(nbItemsInfo, checker_, firstIndex, ...) \
  (query_param){ \
    QPARAM_INT_LIST, \
    .intList = { \
      .nbItems = { va_args(nbItemsInfo) }, \
      .item = { \
        .getName = ListValueNameFrom ## firstIndex, \
        .tupleLen = lit_array_len(int_val_info, { __VA_ARGS__ }), \
        .tupleLenFromParamI = -1, \
        .vals = (int_val_info[]){ __VA_ARGS__ }, \
      }, \
      .checker = checker_, \
    }, \
  }

// Macros plus courantes que la précédente
#define QP_INT_LIST(nbItemsInfo, ...) QP_INT_LIST_EXT(nbItemsInfo, NULL, 1, __VA_ARGS__)
#define QP_INT_LIST0(nbItemsInfo, ...) QP_INT_LIST_EXT(nbItemsInfo, NULL, 0, __VA_ARGS__)

// Une liste de n-uplets d'entiers terminée par ".", la longueur des n-uplets étant Q->param.i[paramIndex]
#define QP_TUPLES_PARAM_LEN(nbItemsInfo, paramIndex, ...) \
  (query_param){ \
    QPARAM_INT_LIST, \
    .intList = { \
      .nbItems = { va_args(nbItemsInfo) }, \
      .item = { \
        .getName = ListValueNameFrom1, \
        .tupleLen = -1, \
        .tupleLenFromParamI = paramIndex, \
        (int_val_info[]){ __VA_ARGS__ }, \
      }, \
    }, \
  }

// Un entier transformé en autant de 2, pour hypercube
#define QP_HYPERCUBE(valName, minVal, maxVal, genMinVal, genMaxVal) \
  (query_param){ \
    QPARAM_HYPERCUBE, \
    .intVal = { .name = valName, QC_INT_BOUNDS(minVal, maxVal, genMinVal, genMaxVal) }, \
  }

// Des flottants constants (de type double)
#define QP_CONST_FLOATS(...) \
  (query_param){ \
    QPARAM_CONST_FLOATS, \
    .nbCstFloatVals = lit_array_len(double, { __VA_ARGS__ }), \
    .cstFloatVals = (double[]){ __VA_ARGS__ }, \
  }

// Une liste de flottants de longueur fixe
#define QP_FLOATS(...) \
  (query_param){ \
    QPARAM_FLOATS, \
    .nbFloatVals = lit_array_len(float_val_info, { __VA_ARGS__ }), \
    .floatVals = (float_val_info[]){ __VA_ARGS__ }, \
  }

// Des chaines de caractères constantes
#define QP_CONST_STRINGS(...) \
  (query_param){ \
    QPARAM_CONST_STRINGS, \
    .nbCstStrVals = lit_array_len(char const *, { __VA_ARGS__ }), \
    .cstStrVals = (char const *[]){ __VA_ARGS__ }, \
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
  (query_param){ \
    QPARAM_STRING_LIST, \
    .strList = { \
      .nbItems = { va_args(nbItemsInfo) }, \
      .item = { ListValueNameFrom1, lit_array_len(str_val_info, { __VA_ARGS__ }), (str_val_info[]){ __VA_ARGS__ } }, \
    }, \
  }

// Un sélecteur d'entiers
#define QP_INTSEL(name) (query_param){ QPARAM_INTSEL, .valName = name }

// Une modification arbitraire de la requête
#define QP_QUERY_MODIFY(modify_, ...) \
  (query_param){ QPARAM_QUERY_MODIFY, .queryModify = { .modify = modify_, .data = __VA_ARGS__ } }

// Une requête prédéfinie
#define QP_QUERY_CONFIG(methods, ...) \
  (query_param){ QPARAM_QUERY_CONFIG, .queryConfig = QUERY_CONFIG((), methods, __VA_ARGS__) }

// Un nombre fixe de requêtes prises sur la pile
#define QP_QUERIES(nb) (query_param){ QPARAM_QUERIES, .nbQueries = nb }

// Un groupe de requêtes, ou jusqu'à deux requêtes précédentes en l'absence de groupe
#define QP_QUERY_GROUP() (query_param){ QPARAM_QUERY_GROUP, .nbQueries = 2 }

// Un numéro de variante constant
#define QP_CONST_VARIANT(variant) \
  (query_param){ \
    QPARAM_CONST_VARIANT, \
    .cstVariant = variant, \
  }

// Un nom de variante déterminant la valeur de Q->variant
#define QP_VARIANT(...) \
  (query_param){ \
    QPARAM_VARIANT, \
    .variant = { \
      .nb = lit_array_len(char const *, { __VA_ARGS__ }), \
      .names = (char const *[]){ __VA_ARGS__ }, \
    }, \
  }

// Un entier, et la variante 1 s'il est signé (entier relatif), 0 sinon
#define QP_RELINT_VARIANT(...) (query_param){ QPARAM_RELINT_VARIANT, .intVal = { __VA_ARGS__ } }

// Le positionnement par défaut
#define QP_XY_DFL() (query_param){ QPARAM_XY, .xyType = XY_UNIF }

// Un type de positionnement donné
#define QP_XY(type) (query_param){ QPARAM_XY, .xyType = type }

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

// Pour forcer les entiers à être dans un intervalle et non nuls
#define QC_INT_NOT_ZERO(minVal, maxVal, genMinVal, genMaxVal) \
  .checker = NotZeroChecker, .generator = NotZeroGenerator, .data = (int[]){ minVal, maxVal, genMinVal, genMaxVal }

// Pour demander aux entiers d'être un numéro de sommet de la sous-requête
#define QC_VERTEX_NUM(queryIndex) \
  .checker = VertexNumChecker, .generator = VertexNumGenerator, .data = (int[]){ queryIndex }

// Pour demander aux entiers d'être un numéro de sommet de la sous-requête correspondant à leur position dans un n-uplet
#define QC_VERTEX_NUM_GROUP() \
  .checker = VertexNumGroupChecker, .generator = VertexNumGroupGenerator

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

#define QUERY_CONFIG(names_, methods_, ...) \
  (query_config){ \
    .nbNames = lit_array_len(char const *, { va_args(names_) }), \
    .nbParams = lit_array_len(query_param, { __VA_ARGS__ }), \
    .names = (char const *[]){ va_args(names_) }, \
    .methods = methods_, \
    .params = (query_param[]){ __VA_ARGS__ }, \
  }

// Si le graphe n'est pas encore pleinement fonctionnel, utiliser celle-ci
#define QUERY_CONFIG_NOT_READY(names_, methods_, ...) \
  (query_config){ \
    .nbNames = lit_array_len(char const *, { va_args(names_) }), \
    .nbParams = lit_array_len(query_param, { __VA_ARGS__ }), \
    .names = (char const *[]){ va_args(names_) }, \
    .methods = methods_, \
    .params = (query_param[]){ __VA_ARGS__ }, \
    .notReady = true, \
  }


query * QueryParamsCommandLine(query_config conf);
query * QueryParamsAutoGen(query_config conf);

query * ParseQueryArgs(int nbConfs, query_config const confs[nbConfs]);


extern query_config const graphConfs[], compoundGraphConfs[], opConfs[];
extern size_t const graphConfsLen, compoundGraphConfsLen, opConfsLen;
