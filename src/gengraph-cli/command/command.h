#ifndef GENGRAPH_CLI_COMMAND_COMMAND_H
#define GENGRAPH_CLI_COMMAND_COMMAND_H


#include "../common.h"
#include <gengraph/comput/misc.h>
#include <gengraph/query.h>
#include <gengraph/xy.h>


typedef struct qprop_t qprop_t;
typedef struct qtest_t qtest_t;
typedef bool fqtest_t(query * Q, qtest_t * test);

DeclareDynArr(int);
DeclareDynArr(double);
typedef char * string;
DeclareDynArr(string);
typedef query * query_ptr;
DeclareDynArr(query_ptr);
typedef qtest_t * qtest_ptr_t;
DeclareDynArr(qtest_ptr_t);


/*
  Données sur une commande, à utiliser pour initialiser une requête, un
  test, un algorithme, etc.
*/
typedef struct command_data command_data;

struct command_data {
  // pour les requêtes de graphes ou d'opérations
  query_methods * queryMethods;
  bool isGroup;
  bool directed, loop;
  query_xy_command xyCmd;
  int norm;

  // pour les algorithmes (-check) et le positionnement (-xy, -xy-adj)
  int mode;

  // pour les tests (-test, ...)
  fqtest_t * fqtest;

  // paramètres divers
  struct {
    DynArr(int) i;
    DynArr(double) d;
    DynArr(string) s;
    DynArr(query_ptr) Q;
    intsel_t * sel;

    // tests uniquement
    qprop_t const * prop;
    DynArr(qtest_ptr_t) t;
  } param;
};


// Informations pour les vérificateurs et les générateurs
typedef struct {
  int tupleIndex, // numéro du n-uplet (-1 hors de liste)
    valIndex; // position au sein du n-uplet (-1 hors de liste)
  command_data * C; // commande concernée par la valeur
} cc_info;

// Données pour la vérification des bornes des flottants
typedef struct {
  double minVal, maxVal, // extrema pour le vérificateur
    genMinVal, genMaxVal; // extrema pour le générateur
  bool excludeMin, excludeMax; // si le minimum et le maximum doivent être exclus de l'intervalle
} cc_float_bounds_data;


// Vérificateurs, générateurs et générateurs de noms
bool IntBoundsChecker(int * val, void * data, cc_info ccInfo);
int IntBoundsGenerator(void * data, cc_info ccInfo);
bool IntBounds2Checker(int * val, void * data, cc_info ccInfo);
int IntBounds2Generator(void * data, cc_info ccInfo);
bool NotZeroChecker(int * val, void * data, cc_info ccInfo);
int NotZeroGenerator(void * data, cc_info ccInfo);
bool VertexNumChecker(int * val, void * data, cc_info ccInfo);
int VertexNumGenerator(void * data, cc_info ccInfo);
bool VertexNumGroupChecker(int * val, void * data, cc_info ccInfo);
int VertexNumGroupGenerator(void * data, cc_info ccInfo);

bool FloatBoundsChecker(double * val, void * data, cc_info ccInfo);
double FloatBoundsGenerator(void * data, cc_info ccInfo);

void ListValueNameFrom1(char const * format, char buf[], cc_info ccInfo);
void ListValueNameFrom0(char const * format, char buf[], cc_info ccInfo);


/*
  Informations sur les valeurs des paramètres. La fonction checker
  vérifie si la valeur fournie est correcte et peut éventuellement la
  modifier. La fonction generator génère une valeur aléatoire pour le
  paramètre (utile pour les tests).
*/

typedef struct {
  char const * name;
  bool (* checker)(int * val, void * data, cc_info ccInfo);
  int (* generator)(void * data, cc_info ccInfo);
  void * data;
} int_val_info;

typedef struct {
  // pour la longueur de la liste
  int_val_info nbItems;
  // pour chaque élément, qui peut être un n-uplet
  struct {
    void (* getName)(char const * format, char buf[], cc_info ccInfo);
    int tupleLen;
    int tupleLenFromParamI; // >=0 si la longueur du n-uplet est à prendre dans C->param.i
    int_val_info * vals; // name utilisé pour format
  } item;
  bool (* checker)(int * vals, cc_info ccInfo);
} int_list_info;

typedef struct {
  char const * name;
  bool (* checker)(double * val, void * data, cc_info ccInfo);
  double (* generator)(void * data, cc_info ccInfo);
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
    void (* getName)(char const * format, char buf[], cc_info ccInfo);
    int tupleLen;
    str_val_info * vals; // name utilisé pour format
  } item;
} str_list_info;


typedef struct command_param command_param;

// Configuration de commande
typedef struct {
  int nbNames, nbParams;
  char const * * names; // noms de la commande sur la ligne de commande
  command_param * params; // les paramètres de la commande
} command_config;


/*
  Type de paramètre, pour command_param. Chacun est associé à une macro
  CP_*.
*/
typedef enum {
  CPARAM_NOTHING,
  CPARAM_QUERY_METHODS,
  CPARAM_GEN_GROUP,
  CPARAM_DIRECTED,
  CPARAM_LOOP,
  CPARAM_MODE,
  CPARAM_TEST_FUNC,
  CPARAM_CONST_INTS,
  CPARAM_INTS,
  CPARAM_INT_MODIFY,
  CPARAM_INT_LIST,
  CPARAM_HYPERCUBE,
  CPARAM_CONST_FLOATS,
  CPARAM_FLOATS,
  CPARAM_CONST_STRINGS,
  CPARAM_STRINGS,
  CPARAM_STRING_LIST,
  CPARAM_INTSEL,
  CPARAM_CONST_INTSEL,
  CPARAM_COMMAND_MODIFY,
  CPARAM_QUERY_CONFIG,
  CPARAM_QUERIES,
  CPARAM_QUERY_GROUP,
  CPARAM_QUERY_ID,
  CPARAM_FILE_STREAM,
  CPARAM_STRING_STREAM,
  CPARAM_VARIANT,
  CPARAM_RELINT_VARIANT,
  CPARAM_PROP,
  CPARAM_TESTS,
  CPARAM_TEST_CONFIG,
  CPARAM_XY,
  CPARAM_XY_WITH_INT,
  CPARAM_CONDITIONAL,
  CPARAM_COUNT
} command_param_type;

typedef enum {
  CPARAM_COND_KEYWORD,
  CPARAM_COND_INT_VALUE,
  CPARAM_COND_INT_SEL,
} command_param_cond_type;

/*
  Données sur un paramètre de commande, dans une configuration de
  commande.
*/
struct command_param {
  command_param_type type;

  union {
    // CP_QUERY_METHODS
    query_methods * queryMethods;

    // CP_LOOP
    bool loop;

    // CP_MODE
    int mode;

    // CP_TEST_FUNC
    fqtest_t * fqtest;

    // CP_CONST_INTS
    struct {
      int nbCstIntVals;
      int const * cstIntVals;
    };

    // CP_INTS
    struct {
      int nbIntVals;
      int_val_info * intVals;
    };

    // CP_INT_MODIFY
    struct {
      int index;
      int (* modify)(int val);
    } intModify;

    // CP_INT_LIST
    int_list_info intList;

    // CP_QUERY_ID, CP_HYPERCUBE, CP_RELINT_VARIANT
    int_val_info intVal;

    // CP_CONST_FLOATS
    struct {
      int nbCstFloatVals;
      double const * cstFloatVals;
    };

    // CP_FLOATS
    struct {
      int nbFloatVals;
      float_val_info * floatVals;
    };

    // CP_CONST_STRINGS
    struct {
      int nbCstStrVals;
      char const * * cstStrVals;
    };

    // CP_STRINGS
    struct {
      int nbStrVals;
      str_val_info * strVals;
    };

    // CP_STRING_LIST
    str_list_info strList;

    // CP_INTSEL, CP_CONST_INTSEL
    char const * valName;

    // CP_COMMAND_MODIFY
    struct {
      void (* modify)(command_data * C, void * data);
      void * data;
    } commandModify;

    // CP_QUERY_CONFIG, CP_TEST_CONFIG
    command_config commandConfig;

    // CP_QUERIES, CP_QUERY_GROUP, CP_TESTS
    struct {
      int nbQueries, nbMinQueries;
    };

    // CP_FILE_STREAM
    struct {
      char const * name, * genValue, * selGenValue;
      bool withSel;
    } stream;

    // CP_VARIANT, CP_MANDATORY_VARIANT, CP_MANDATORY_VARIANT_HELP
    struct {
      int nb;
      char const * * names;
      bool mandatory;
      int checkHelpIndex;
    } variant;

    // CP_PROP
    char const * propName;

    // CP_XY, CP_XY_WITH_INT
    struct {
      int type;
      int paramIndex; // C->param.i[paramIndex] sera affecté à xyCmd->param.i[0]
    } xy;

    // CP_COND_KEYWORD, CP_COND_INT_VALUE, CP_COND_INT_SEL
    struct {
      int nbIfCP, nbElseCP;
      command_param * ifCP, * elseCP;
      command_param_cond_type type;
      char const * kwOrSel;
      int index, value;
    } cond;
  };
};


/*
  Macros pour des paramètres de la commande : à utiliser avec les ... de
  COMMAND_CONFIG. Ce sont des instructions exécutées séquentiellement,
  indiquant ce qu'il faut faire avec la ligne de commande et les données
  de commande. « CP » pour « command parameter ».
*/

// Pour générer un groupe plutôt qu'un seul graphe
#define CP_GEN_GROUP() { CPARAM_GEN_GROUP }

// Pour fournir les méthodes de la requête
#define CP_QUERY_METHODS(methods) { CPARAM_QUERY_METHODS, .queryMethods = methods }

// Pour rendre le graphe orienté par défaut
#define CP_DIRECTED() { CPARAM_DIRECTED }

// Une nouvelle valeur pour C->loop
#define CP_LOOP(val) { CPARAM_LOOP, .loop = val }

// Un mode, par exemple un choix d'algorithme avec -check
#define CP_MODE(val) { CPARAM_MODE, .mode = val }

// Pour fournir la fonction du test
#define CP_TEST_FUNC(func) { CPARAM_TEST_FUNC, .fqtest = func }

// Des entiers constants
#define CP_CONST_INTS(...) \
  { \
    CPARAM_CONST_INTS, \
    .nbCstIntVals = lit_array_len(int, { __VA_ARGS__ }), \
    .cstIntVals = (int[]){ __VA_ARGS__ }, \
  }

// La modification d'une valeur entière en fonction d'elle-même, avec une fonction
#define CP_INT_MODIFY(index_, modify_) \
  { CPARAM_INT_MODIFY, .intModify = { .index = index_, .modify = modify_ } }

// Une liste d'entiers de longueur fixe
#define CP_INTS(...) \
  { \
    CPARAM_INTS, \
    .nbIntVals = lit_array_len(int_val_info, { __VA_ARGS__ }), \
    .intVals = (int_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste de n-uplets d'entiers terminée par ".", version étendue avec un vérificateur global
#define CP_INT_LIST_EXT(nbItemsInfo, checker_, firstIndex, ...) \
  { \
    CPARAM_INT_LIST, \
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
#define CP_INT_LIST(nbItemsInfo, ...) CP_INT_LIST_EXT(nbItemsInfo, NULL, 1, __VA_ARGS__)
#define CP_INT_LIST0(nbItemsInfo, ...) CP_INT_LIST_EXT(nbItemsInfo, NULL, 0, __VA_ARGS__)

// Une liste de n-uplets d'entiers terminée par ".", la longueur des n-uplets étant C->param.i[paramIndex]
#define CP_TUPLES_PARAM_LEN(nbItemsInfo, paramIndex, ...) \
  { \
    CPARAM_INT_LIST, \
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
#define CP_HYPERCUBE(valName, minVal, maxVal, genMinVal, genMaxVal) \
  { \
    CPARAM_HYPERCUBE, \
    .intVal = { .name = valName, CC_INT_BOUNDS(minVal, maxVal, genMinVal, genMaxVal) }, \
  }

// Des flottants constants (de type double)
#define CP_CONST_FLOATS(...) \
  { \
    CPARAM_CONST_FLOATS, \
    .nbCstFloatVals = lit_array_len(double, { __VA_ARGS__ }), \
    .cstFloatVals = (double[]){ __VA_ARGS__ }, \
  }

// Une liste de flottants de longueur fixe
#define CP_FLOATS(...) \
  { \
    CPARAM_FLOATS, \
    .nbFloatVals = lit_array_len(float_val_info, { __VA_ARGS__ }), \
    .floatVals = (float_val_info[]){ __VA_ARGS__ }, \
  }

// Des chaines de caractères constantes
#define CP_CONST_STRINGS(...) \
  { \
    CPARAM_CONST_STRINGS, \
    .nbCstStrVals = lit_array_len(char const *, { __VA_ARGS__ }), \
    .cstStrVals = (char const *[]){ __VA_ARGS__ }, \
  }

// Une liste de chaînes de caractères de longueur fixe
#define CP_STRINGS(...) \
  { \
    CPARAM_STRINGS, \
    .nbStrVals = lit_array_len(str_val_info, { __VA_ARGS__ }), \
    .strVals = (str_val_info[]){ __VA_ARGS__ }, \
  }

// Une liste de n-uplets de chaînes de caractères terminée par "."
#define CP_STRING_LIST(nbItemsInfo, ...) \
  { \
    CPARAM_STRING_LIST, \
    .strList = { \
      .nbItems = { va_args(nbItemsInfo) }, \
      .item = { ListValueNameFrom1, lit_array_len(str_val_info, { __VA_ARGS__ }), (str_val_info[]){ __VA_ARGS__ } }, \
    }, \
  }

// Un sélecteur d'entiers
#define CP_INTSEL(name) { CPARAM_INTSEL, .valName = name }

// Un sélecteur d'entiers constant
#define CP_CONST_INTSEL(desc) { CPARAM_CONST_INTSEL, .valName = desc }

// Une modification arbitraire de la commande
#define CP_COMMAND_MODIFY(modify_, ...) \
  { CPARAM_COMMAND_MODIFY, .commandModify = { .modify = modify_, .data = __VA_ARGS__ } }

// Une commande prédéfinie
#define CP_QUERY_CONFIG(methods, ...) \
  { CPARAM_QUERY_CONFIG, .commandConfig = QUERY_CONFIG((), methods, __VA_ARGS__) }

// Un nombre fixe de requêtes prises sur la pile
#define CP_QUERIES(nb) { CPARAM_QUERIES, .nbQueries = nb }

// Un groupe de requêtes, ou jusqu'à deux requêtes précédentes en l'absence de groupe
#define CP_QUERY_GROUP() { CPARAM_QUERY_GROUP, .nbQueries = 2 }

// Un groupe de requêtes comme ci-dessus, mais qui doit contenir une requête au minimum
#define CP_QUERY_GROUP_WITH_MIN(min) { CPARAM_QUERY_GROUP, .nbQueries = 2, .nbMinQueries = 1 }

// L'identifiant de la requête au sommet de la pile, en désallouant cette requête
#define CP_QUERY_ID(...) { CPARAM_QUERY_ID, .intVal = { __VA_ARGS__ } }

// Un fichier obtenu à partir d'un chemin
#define CP_FILE_STREAM(name_, genValue_) { CPARAM_FILE_STREAM, .stream = { .name = name_, .genValue = genValue_ } }

// Un fichier avec un sélecteur (après un deux-points, par exemple G.gg:0,2-5)
#define CP_FILE_STREAM_WITH_SEL(name_, genValue_, selGenValue_) \
  { CPARAM_FILE_STREAM, .stream = { .name = name_, .genValue = genValue_, .selGenValue = selGenValue_, .withSel = true } }

// Une chaîne de caractères ouverte en flux (pour être lue comme un fichier)
#define CP_STRING_STREAM(name_, genValue_) { CPARAM_STRING_STREAM, .stream = { .name = name_, .genValue = genValue_ } }

// Un nom de variante facultatif, dont l'indice sera stocké parmi les entiers
#define CP_VARIANT(...) \
  { \
    CPARAM_VARIANT, \
    .variant = { \
      .nb = lit_array_len(char const *, { __VA_ARGS__ }), \
      .names = (char const *[]){ __VA_ARGS__ }, \
    }, \
  }

// Un nom de variante obligatoire, dont l'indice sera stocké parmi les entiers
#define CP_MANDATORY_VARIANT(...) \
  { \
    CPARAM_VARIANT, \
    .variant = { \
      .nb = lit_array_len(char const *, { __VA_ARGS__ }), \
      .names = (char const *[]){ __VA_ARGS__ }, \
      .mandatory = true, \
    }, \
  }

// Un nom de variante obligatoire, indice stocké parmi les entiers et demande d'aide possible
#define CP_MANDATORY_VARIANT_HELP(helpIndex, ...) \
  { \
    CPARAM_VARIANT, \
    .variant = { \
      .nb = lit_array_len(char const *, { __VA_ARGS__ }), \
      .names = (char const *[]){ __VA_ARGS__ }, \
      .mandatory = true, \
      .checkHelpIndex = helpIndex, \
    }, \
  }

// Un entier, et la variante 1 s'il est signé avec + ou - (entier relatif), 0 sinon
#define CP_RELINT_VARIANT(...) { CPARAM_RELINT_VARIANT, .intVal = { __VA_ARGS__ } }

// Une propriété de requête (qprop_t)
#define CP_PROP(name) { CPARAM_PROP, .propName = name }

// Un sous-test prédéfini
#define CP_TEST_CONFIG(func, ...) { CPARAM_TEST_CONFIG, .commandConfig = TEST_CONFIG((), func, __VA_ARGS__) }

// Des sous-tests pris sur la pile
#define CP_TESTS(nbTests) { CPARAM_TESTS, .nbQueries = nbTests }

// Le positionnement par défaut
#define CP_XY_DFL() { CPARAM_XY, .xy.type = XY_UNIF }

// Un type de positionnement donné
#define CP_XY(type_) { CPARAM_XY, .xy.type = type_ }

// Un positionnement en filet avec largeur verticale définie par un des paramètres entiers
#define CP_XY_WITH_INT(type, paramIndex) { CPARAM_XY_WITH_INT, .xy = { type, paramIndex } }

// Des paramètres différents en fonction de la présence d'un mot clef
#define CP_COND_KEYWORD(kw, ifCP_, elseCP_) \
  { \
    CPARAM_CONDITIONAL, \
    .cond = { \
      .nbIfCP = lit_array_len(command_param, { va_args(ifCP_) }), \
      .nbElseCP = lit_array_len(command_param, { va_args(elseCP_) }), \
      .ifCP = (command_param[]){ va_args(ifCP_) }, \
      .elseCP = (command_param[]){ va_args(elseCP_) }, \
      .type = CPARAM_COND_KEYWORD, \
      .kwOrSel = kw, \
    }, \
  }

// Des paramètres différents selon qu'un entier de C->param.i est égal à une valeur ou non
#define CP_COND_INT_VALUE(index_, value_, ifCP_, elseCP_) \
  { \
    CPARAM_CONDITIONAL, \
    .cond = { \
      .nbIfCP = lit_array_len(command_param, { va_args(ifCP_) }), \
      .nbElseCP = lit_array_len(command_param, { va_args(elseCP_) }), \
      .ifCP = (command_param[]){ va_args(ifCP_) }, \
      .elseCP = (command_param[]){ va_args(elseCP_) }, \
      .type = CPARAM_COND_INT_VALUE, \
      .index = index_, \
      .value = value_, \
    }, \
  }

// Des paramètres différents selon que la valeur d'un entier de C->param.i est dans un sélecteur
#define CP_COND_INT_SEL(index_, sel, ifCP_, elseCP_) \
  { \
    CPARAM_CONDITIONAL, \
    .cond = { \
      .nbIfCP = lit_array_len(command_param, { va_args(ifCP_) }), \
      .nbElseCP = lit_array_len(command_param, { va_args(elseCP_) }), \
      .ifCP = (command_param[]){ va_args(ifCP_) }, \
      .elseCP = (command_param[]){ va_args(elseCP_) }, \
      .type = CPARAM_COND_INT_SEL, \
      .kwOrSel = sel, \
      .index = index_, \
    }, \
  }


/*
  Macros pour configurer les paramètres de commande : voir les exemples
  d'utilisation. « CC » pour « command checker ».
*/

// Pour forcer les entiers à être dans un intervalle
#define CC_INT_BOUNDS(minVal, maxVal, genMinVal, genMaxVal) \
  .checker = IntBoundsChecker, .generator = IntBoundsGenerator, .data = (int[]){ minVal, maxVal, genMinVal, genMaxVal }

// Pour forcer les entiers à être dans un intervalle, avec le générateur seulement
#define CC_INT_BOUNDS_GEN(genMinVal, genMaxVal) \
  .checker = IntBoundsChecker, .generator = IntBoundsGenerator, .data = (int[]){ INT_MIN, INT_MAX, genMinVal, genMaxVal }

// Pour forcer les entiers à être dans l'intervalle [minVal, C->param.i[paramIndex] + shift]
#define CC_INT_BOUNDS2(minVal, paramIndex, shift) \
  .checker = IntBounds2Checker, .generator = IntBounds2Generator, .data = (int[]){ minVal, paramIndex, shift }

// Pour forcer les entiers à être dans un intervalle et non nuls
#define CC_INT_NOT_ZERO(minVal, maxVal, genMinVal, genMaxVal) \
  .checker = NotZeroChecker, .generator = NotZeroGenerator, .data = (int[]){ minVal, maxVal, genMinVal, genMaxVal }

// Pour demander aux entiers d'être un nombre de sommets ou numéro de sommet (avec shift=-1) de sous-requête
#define CC_VERTEX_NUM(queryIndex, shift) \
  .checker = VertexNumChecker, .generator = VertexNumGenerator, .data = (int[]){ queryIndex, shift }

// Pour demander aux entiers d'être un numéro de sommet de sous-requête correspondant à leur position dans un n-uplet
#define CC_VERTEX_NUM_GROUP() \
  .checker = VertexNumGroupChecker, .generator = VertexNumGroupGenerator

// Pour forcer les flottants à être dans un intervalle
#define CC_FLOAT_BOUNDS(minVal, maxVal, genMinVal, genMaxVal) \
  .checker = FloatBoundsChecker, \
  .generator = FloatBoundsGenerator, \
  .data = &(cc_float_bounds_data){ minVal, maxVal, genMinVal, genMaxVal }

// Pour générer des flottants dans un intervalle
#define CC_FLOAT_BOUNDS_GEN(genMinVal, genMaxVal) \
  .checker = FloatBoundsChecker, \
  .generator = FloatBoundsGenerator, \
  .data = &(cc_float_bounds_data){ DBL_MIN, DBL_MAX, genMinVal, genMaxVal }

// Pour forcer les flottants à être dans un intervalle, bornes éventuellement strictes (écrire < ou <=)
#define CC_FLOAT_BOUNDS_EXT(minVal, maxVal, genMinVal, genMaxVal, compMinVal, compMaxVal) \
  .checker = FloatBoundsChecker, \
  .generator = FloatBoundsGenerator, \
  .data = &(cc_float_bounds_data){ minVal, maxVal, genMinVal, genMaxVal, !(0 compMinVal 0), !(0 compMaxVal 0) }

// Pour forcer les flottants à être une probabilité dans l'intervalle [0, 1]
#define CC_FLOAT_PROBA() \
  .checker = FloatBoundsChecker, \
  .generator = FloatBoundsGenerator, \
  .data = &(cc_float_bounds_data){ 0., 1., 0., 1. }


/* La macro pour une configuration de commande */

#define COMMAND_CONFIG(names_, ...) \
  { \
    .nbNames = lit_array_len(char const *, { va_args(names_) }), \
    .nbParams = lit_array_len(command_param, { __VA_ARGS__ }), \
    .names = (char const *[]){ va_args(names_) }, \
    .params = (command_param[]){ __VA_ARGS__ }, \
  }


void free_command_data(command_data * C);


void AddHypercubeArgs(command_data * C, int nb);


typedef void (* apply_param_t)(command_data * C, command_param param);

extern apply_param_t APPLY_COMMAND_PARAM_AG[];


command_data CommandParamsCommandLine(command_config conf);
command_data CommandParamsAutoGen(command_config conf);


#endif
