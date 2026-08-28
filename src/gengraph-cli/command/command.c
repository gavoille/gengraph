#include "command.h"
#include "configs.h"
#include "args.h"
#include "../util.h"
#include "../args/args.h"
#include "../algos/tests.h"
#include "handymacros.h"
#include <gengraph/xy.h>


static void free_command_data(command_data * C)
{
  free(C->param.i);
  free(C->param.d);
  for (size_t sNum = 0; sNum < C->param.sLen; ++sNum) {
    free(C->param.s[sNum]);
  }
  free(C->param.s);
  for (size_t Qnum = 0; Qnum < C->param.QLen; ++Qnum) {
    free_query(C->param.Q[Qnum]);
  }
  free(C->param.Q);
  free_intsel(C->param.sel);
  for (size_t tNum = 0; tNum < C->param.tLen; ++tNum) {
    free_test(C->param.t[tNum]);
  }
  free(C->param.t);
}


/*
  Vérificateurs et générateurs pour les structures *_info.

  - *val est la valeur à contrôler et adapter.
  - data sont d'éventuelles données de paramétrage.
  - ccInfo fournit la commande concernée et la position de la valeur.
*/

bool IntBoundsChecker(int * val, void * data, cc_info ccInfo)
{
  (void)ccInfo;
  int * bounds = data;
  return bounds[0] <= *val && *val <= bounds[1];
}

int IntBoundsGenerator(void * data, cc_info ccInfo)
{
  (void)ccInfo;
  int * bounds = data;
  return randomu((int64_t)bounds[3] - bounds[2] + 1) + bounds[2];
}

bool IntBounds2Checker(int * val, void * data, cc_info ccInfo)
{
  struct { int minVal, paramIndex, shift; } * info = data;
  return info->minVal <= *val && *val <= ccInfo.C->param.i[info->paramIndex] + info->shift;
}

int IntBounds2Generator(void * data, cc_info ccInfo)
{
  struct { int minVal, paramIndex, shift; } * info = data;
  return randomu(ccInfo.C->param.i[info->paramIndex] + info->shift - info->minVal + 1) + info->minVal;
}

bool NotZeroChecker(int * val, void * data, cc_info ccInfo)
{
  (void)ccInfo;
  int * bounds = data;
  return *val != 0 && bounds[0] <= *val && *val <= bounds[1];
}

int NotZeroGenerator(void * data, cc_info ccInfo)
{
  (void)ccInfo;
  int * bounds = data;
  int result = randomu(bounds[3] - bounds[2]) + bounds[2];
  return result >= 0 ? result + 1 : result;
}

bool VertexNumChecker(int * val, void * data, cc_info ccInfo)
{
  struct { int queryIndex, shift; } * info = data;
  query * subQ = ccInfo.C->param.Q[info->queryIndex];
  return 0 <= *val && (!subQ->initialized || *val <= subQ->n + info->shift);
}

int VertexNumGenerator(void * data, cc_info ccInfo)
{
  struct { int queryIndex, shift; } * info = data;
  query * subQ = ccInfo.C->param.Q[info->queryIndex];
  return randomu(subQ->initialized ? subQ->n + 1 + info->shift : 16);
}

bool VertexNumGroupChecker(int * val, void * data, cc_info ccInfo)
{
  (void)data;
  query * subQ = ccInfo.C->param.Q[ccInfo.valIndex];
  return 0 <= *val && (!subQ->initialized || *val < subQ->n);
}

int VertexNumGroupGenerator(void * data, cc_info ccInfo)
{
  (void)data;
  query * subQ = ccInfo.C->param.Q[ccInfo.valIndex];
  return randomu(subQ->initialized ? subQ->n : 16);
}


bool FloatBoundsChecker(double * val, void * data, cc_info ccInfo)
{
  (void)ccInfo;
  cc_float_bounds_data * bounds = data;
  bool minValGood = bounds->excludeMin ? bounds->minVal < *val : bounds->minVal <= *val,
    maxValGood = bounds->excludeMax ? *val < bounds->maxVal : *val <= bounds->maxVal;
  return minValGood && maxValGood;
}

double FloatBoundsGenerator(void * data, cc_info ccInfo)
{
  (void)ccInfo;
  cc_float_bounds_data * bounds = data;
  double minShift = bounds->excludeMin ? 1. : 0.,
    maxShift = bounds->excludeMax ? 1. : 0.;
  return ((double)RAND64() + minShift) / ((double)UINT64_MAX + minShift + maxShift) *
    (bounds->genMaxVal - bounds->genMinVal) + bounds->genMinVal;
}


void ListValueNameFrom1(char const * format, char buf[], cc_info ccInfo)
{ sprintf(buf, format, ccInfo.tupleIndex + 1, ccInfo.valIndex + 1); }

void ListValueNameFrom0(char const * format, char buf[], cc_info ccInfo)
{ sprintf(buf, format, ccInfo.tupleIndex, ccInfo.valIndex); }

/* Fin des vérificateurs et générateurs */


/* Fonctions utilitaires */

static void ReadIntVal(command_data * C, int_val_info info, int * val)
/* Lit sur la ligne de commande un entier placé dans *val. */
{
  NextArg(info.name, "%d", val);
  if (info.checker != NULL && !info.checker(val, info.data, (cc_info){ -1, -1, C })) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
  }
}

static int GetListNbVals(command_data * C, int_val_info info, int tupleLen)
/*
  Fournit le nombre de valeurs de la liste terminée par "." sur la ligne
  de commande, en vérifiant la validité de ce nombre.
*/
{
  int nbVals = 0;
  while (strcmp(NextArg("."), ".") != 0) {
    ++nbVals;
  }
  int nbTuples = nbVals / tupleLen;
  if (info.checker != NULL && !info.checker(&nbTuples, info.data, (cc_info){ -1, -1, C })) {
    char nbTuplesStr[32];
    sprintf(nbTuplesStr, "%d", nbTuples);
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, nbTuplesStr);
  }
  ARGS.argi -= nbVals + 1;
  return nbVals;
}

static void AddHypercubeArgs(command_data * C, int nb)
/* Ajoute des 2 (quantité nb) à C->param.i. */
{
  size_t i = C->param.iLen;
  C->param.iLen += 1 + nb;
  REALLOC(C->param.i, C->param.iLen);
  C->param.i[i] = nb;
  for (int j = 0; j < nb; ++j) {
    ++i;
    C->param.i[i] = 2;
  }
}

static void PutQueriesInCommand(command_data * C, int n, query * Qarray[n])
/* Place les requêtes de Qarray à la fin de C->param.Q. */
{
  REALLOC(C->param.Q, C->param.QLen + n);
  memcpy(C->param.Q + C->param.QLen, Qarray, n * sizeof(*Qarray));
  C->param.QLen += n;
}

static void PutTestsInCommand(command_data * C, int n, qtest_t * tests[n])
/* Place les tests du tableau fourni à la fin de C->param.t. */
{
  REALLOC(C->param.t, C->param.tLen + n);
  memcpy(C->param.t + C->param.tLen, tests, n * sizeof(*tests));
  C->param.tLen += n;
}


/*
  Déclaration anticipée des tableaux d'exécution d'une instruction de
  construction de commande.
*/
typedef void (* apply_param_t)(command_data * C, command_param param);

static apply_param_t applyParamCL[], applyParamAG[];


/*
  Fonctions pour l'exécution d'une instruction de construction de
  commande, instruction décrite par la structure command_param.
*/

static void CommandParamGenGroup(command_data * C, command_param param)
/*
  Configure la requête pour qu'elle génère un groupe plutôt qu'un seul
  graphe (CP_GEN_GROUP).
*/
{
  (void)param;
  C->isGroup = true;
}

static void CommandParamQueryMethods(command_data * C, command_param param)
/* Fournit des méthodes de requête (CP_QUERY_METHODS). */
{ C->queryMethods = param.queryMethods; }

static void CommandParamDirected(command_data * C, command_param param)
/* Rend le graphe orienté et avec boucles par défaut (CP_DIRECTED). */
{
  (void)param;
  C->directed = true;
  C->loop = true;
}

static void CommandParamLoop(command_data * C, command_param param)
/* Affecte une nouvelle valeur à C->loop (CP_LOOP). */
{ C->loop = param.loop; }

static void CommandParamMode(command_data * C, command_param param)
/* Fournit un mode (CP_MODE). */
{ C->mode = param.mode; }

static void CommandParamTestFunc(command_data * C, command_param param)
/* Fournit la fonction d'un test (CP_TEST_FUNC). */
{ C->fqtest = param.fqtest; }

static void CommandParamConstInts(command_data * C, command_param param)
/* Ajoute des constantes à C->param.i (CP_CONST_INTS). */
{
  size_t i = C->param.iLen;
  C->param.iLen += param.nbCstIntVals;
  REALLOC(C->param.i, C->param.iLen);
  for (int j = 0; j < param.nbCstIntVals; ++j) {
    C->param.i[i] = param.cstIntVals[j];
    ++i;
  }
}

static void CommandParamIntsCL(command_data * C, command_param param)
/* Lit un nombre fixe d'entiers sur la ligne de commande (CP_INTS). */
{
  size_t i = C->param.iLen;
  C->param.iLen += param.nbIntVals;
  REALLOC(C->param.i, C->param.iLen);
  for (int j = 0; j < param.nbIntVals; ++j) {
    ReadIntVal(C, param.intVals[j], &C->param.i[i]);
    ++i;
  }
}

static void CommandParamIntsAG(command_data * C, command_param param)
/* Génère un nombre fixe d'entiers (CP_INTS). */
{
  size_t i = C->param.iLen;
  C->param.iLen += param.nbIntVals;
  REALLOC(C->param.i, C->param.iLen);
  for (int j = 0; j < param.nbIntVals; ++j) {
    int_val_info info = param.intVals[j];
    C->param.i[i] = info.generator(info.data, (cc_info){ -1, -1, C });
    ++i;
  }
}

static void CommandParamIntModify(command_data * C, command_param param)
/* Modifie un entier en utilisant une fonction (CP_INT_MODIFY). */
{ C->param.i[param.intModify.index] = param.intModify.modify(C->param.i[param.intModify.index]); }

static void CommandParamIntListCL(command_data * C, command_param param)
/*
  Lit une liste de n-uplets d'entiers sur la ligne de commande. Met les
  entiers dans C->param.i précédés de leur nombre (CP_INT_LIST).
*/
{
  int_list_info info = param.intList;
  bool tuplesParamLen = info.item.tupleLenFromParamI >= 0;
  int tupleLen = tuplesParamLen ? C->param.i[info.item.tupleLenFromParamI] : info.item.tupleLen;
  int nbVals = GetListNbVals(C, info.nbItems, tupleLen);
  size_t i = C->param.iLen;
  C->param.iLen += nbVals + 1;
  REALLOC(C->param.i, C->param.iLen);

  C->param.i[i] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = j % tupleLen,
      tupleIndex = j / tupleLen,
      valIndex2 = tuplesParamLen ? 0 : valIndex;
    cc_info ccInfo = { tupleIndex, valIndex, C };
    char valName[32];
    info.item.getName(info.item.vals[valIndex2].name, valName, ccInfo);
    ++i;
    NextArg(valName, "%d", &C->param.i[i]);
    if (info.item.vals[valIndex2].checker != NULL &&
        !info.item.vals[valIndex2].checker(&C->param.i[i], info.item.vals[valIndex2].data, ccInfo)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, valName, ARGS.cur);
    }
  }
  int nextValIndex = nbVals % tupleLen;
  if (nextValIndex != 0) {
    char valName[32];
    info.item.getName(info.item.vals[nextValIndex].name, valName, (cc_info){ nbVals / tupleLen, nextValIndex, C });
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, valName);
  }
  NextArg(".");
  if (info.checker != NULL && !info.checker(C->param.i + i + 1 - nbVals, (cc_info){ nbVals / tupleLen, tupleLen, C })) {
    FatalErrorSeeHelp(GGERR_INVALID_LIST_SEE_HELP, ARGS.argi);
  }
}

static void CommandParamIntListAG(command_data * C, command_param param)
/*
  Génère une liste de n-uplets d'entiers sur la ligne de commande. Met
  les entiers dans C->param.i précédés de leur nombre (CP_INT_LIST).
*/
{
  int_list_info info = param.intList;
  bool tuplesParamLen = info.item.tupleLenFromParamI >= 0;
  int tupleLen = tuplesParamLen ? C->param.i[info.item.tupleLenFromParamI] : info.item.tupleLen;
  int nbTuples = info.nbItems.generator(info.nbItems.data, (cc_info){ -1, -1, C }),
    nbVals = nbTuples * tupleLen;
  size_t i = C->param.iLen;
  C->param.iLen += nbVals + 1;
  REALLOC(C->param.i, C->param.iLen);
  C->param.i[i] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = tuplesParamLen ? 0 : j % tupleLen;
    int_val_info valInfo = info.item.vals[valIndex];
    ++i;
    C->param.i[i] = valInfo.generator(valInfo.data, (cc_info){ j / tupleLen, j % tupleLen, C });
  }
}

static void CommandParamHypercubeCL(command_data * C, command_param param)
/*
  Lit un entier sur la ligne de commande et le transforme en autant de 2
  (CP_HYPERCUBE).
*/
{
  int_val_info info = param.intVal;
  int nb;
  NextArg(info.name, "%d", &nb);
  if (info.checker != NULL && !info.checker(&nb, info.data, (cc_info){ -1, -1, C })) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
  }
  AddHypercubeArgs(C, nb);
}

static void CommandParamHypercubeAG(command_data * C, command_param param)
/* Ajoute des 2 à C->param.i (CP_HYPERCUBE). */
{
  int_val_info info = param.intVal;
  int nb = info.generator(info.data, (cc_info){ -1, -1, C });
  AddHypercubeArgs(C, nb);
}

static void CommandParamConstFloats(command_data * C, command_param param)
/* Ajoute des constantes à C->param.d (CP_CONST_FLOATS). */
{
  size_t i = C->param.dLen;
  C->param.dLen += param.nbCstFloatVals;
  REALLOC(C->param.d, C->param.dLen);
  for (int j = 0; j < param.nbCstFloatVals; ++j) {
    C->param.d[i] = param.cstFloatVals[j];
    ++i;
  }
}

static void CommandParamFloatsCL(command_data * C, command_param param)
/*
  Lit un nombre fixe de flottants sur la ligne de commande (CP_FLOATS).
*/
{
  size_t i = C->param.dLen;
  C->param.dLen += param.nbFloatVals;
  REALLOC(C->param.d, C->param.dLen);
  for (int j = 0; j < param.nbFloatVals; ++j) {
    float_val_info info = param.floatVals[j];
    NextArg(info.name, "%lf", &C->param.d[i]);
    if (info.checker != NULL && !info.checker(&C->param.d[i], info.data, (cc_info){ -1, -1, C })) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
    }
    ++i;
  }
}

static void CommandParamFloatsAG(command_data * C, command_param param)
/*
  Lit un nombre fixe de flottants sur la ligne de commande (CP_FLOATS).
*/
{
  size_t i = C->param.dLen;
  C->param.dLen += param.nbFloatVals;
  REALLOC(C->param.d, C->param.dLen);
  for (int j = 0; j < param.nbFloatVals; ++j) {
    float_val_info info = param.floatVals[j];
    C->param.d[i] = info.generator(info.data, (cc_info){ -1, -1, C });
    ++i;
  }
}

static void CommandParamConstStrings(command_data * C, command_param param)
/* Ajoute des constantes à C->param.s (CP_CONST_STRINGS). */
{
  size_t i = C->param.sLen;
  C->param.sLen += param.nbCstStrVals;
  REALLOC(C->param.s, C->param.sLen);
  for (int j = 0; j < param.nbCstStrVals; ++j) {
    C->param.s[i] = StrDup(param.cstStrVals[j]);
    ++i;
  }
}

static void CommandParamStringsCL(command_data * C, command_param param)
/*
  Lit un nombre fixe de chaines de caractères sur la ligne de commande
  (CP_STRINGS).
*/
{
  size_t i = C->param.sLen;
  C->param.sLen += param.nbStrVals;
  REALLOC(C->param.s, C->param.sLen);
  for (int j = 0; j < param.nbStrVals; ++j) {
    str_val_info info = param.strVals[j];
    C->param.s[i] = StrDup(NextArg(info.name));
    ++i;
  }
}

static void CommandParamStringsAG(command_data * C, command_param param)
/*
  Ajoute un nombre fixe de chaines de caractères à C->param.s
  (CP_STRINGS). En l'occurrence, les chaines aussi sont fixes.
*/
{
  size_t i = C->param.sLen;
  C->param.sLen += param.nbStrVals;
  REALLOC(C->param.s, C->param.sLen);
  for (int j = 0; j < param.nbStrVals; ++j) {
    str_val_info info = param.strVals[j];
    C->param.s[i] = StrDup(info.genValue);
    ++i;
  }
}

static void CommandParamStringListCL(command_data * C, command_param param)
/*
  Lit une liste de n-uplets de chaines de caractères sur la ligne de
  commande. Les chaines sont mises dans C->param.s et leur nombre dans
  C->param.i (CP_STRING_LIST).
*/
{
  str_list_info info = param.strList;
  int nbVals = GetListNbVals(C, info.nbItems, info.item.tupleLen);
  size_t i = C->param.sLen;
  C->param.sLen += nbVals;
  REALLOC(C->param.s, C->param.sLen);
  ++C->param.iLen;
  REALLOC(C->param.i, C->param.iLen);

  C->param.i[C->param.iLen - 1] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = j % info.item.tupleLen,
      tupleIndex = j / info.item.tupleLen;
    char valName[32];
    info.item.getName(info.item.vals[valIndex].name, valName, (cc_info){ tupleIndex, valIndex, C });
    C->param.s[i] = StrDup(NextArg(valName));
    ++i;
  }
  int nextValIndex = nbVals % info.item.tupleLen;
  if (nextValIndex != 0) {
    char valName[32];
    cc_info ccInfo = { nbVals / info.item.tupleLen, nextValIndex, C };
    info.item.getName(info.item.vals[nextValIndex].name, valName, ccInfo);
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, valName);
  }
  NextArg(".");
}

static void CommandParamStringListAG(command_data * C, command_param param)
/*
  Génère une liste de n-uplets de chaines de caractères sur la ligne de
  commande. Met la longueur dans C->param.i (CP_STRING_LIST). En fait,
  c'est une liste fixe qui est utilisée.
*/
{
  str_list_info info = param.strList;
  int tupleLen = info.item.tupleLen,
    nbTuples = info.nbItems.generator(info.nbItems.data, (cc_info){ -1, -1, C }),
    nbVals = nbTuples * tupleLen;
  size_t i = C->param.sLen;
  C->param.sLen += nbVals;
  REALLOC(C->param.s, C->param.sLen);
  ++C->param.iLen;
  REALLOC(C->param.i, C->param.iLen);
  C->param.i[C->param.iLen - 1] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = j % tupleLen;
    C->param.s[i] = StrDup(info.item.vals[valIndex].genValue);
    ++i;
  }
}

static void CommandParamIntSelCL(command_data * C, command_param param)
/* Lit un sélecteur d'entiers (CP_INTSEL). */
{ C->param.sel = new_intsel(NextArg(param.valName)); }

static void CommandParamIntSelAG(command_data * C, command_param param)
/* Ajoute un sélecteur d'entiers (CP_INTSEL). */
{
  (void)param;
  C->param.sel = new_intsel("t");
}

static void CommandParamConstIntSel(command_data * C, command_param param)
/* Ajoute un sélecteur d'entiers constant (CP_CONST_INTSEL). */
{ C->param.sel = new_intsel(param.valName); }

static void CommandParamCommandModify(command_data * C, command_param param)
/*
  Exécute une fonction sur la commande, dans le but de la modifier
  arbitrairement (CP_COMMAND_MODIFY).
*/
{ param.commandModify.modify(C, param.commandModify.data); }

static void CommandParamQueryConfigCL(command_data * C, command_param param)
/*
  Ajoute une requête particulière, en configurant ses paramètres avec la
  ligne de commande (CP_QUERY_CONFIG).
*/
{
  command_data subC = CommandParamsCommandLine(param.commandConfig);
  query * subQ = CommandData2Query(&subC);
  PutQueriesInCommand(C, 1, &subQ);
}

static void CommandParamQueryConfigAG(command_data * C, command_param param)
/*
  Ajoute une requête particulière, en configurant ses paramètres
  aléatoirement (CP_QUERY_CONFIG).
*/
{
  command_data subC = CommandParamsAutoGen(param.commandConfig);
  query * subQ = CommandData2Query(&subC);
  PutQueriesInCommand(C, 1, &subQ);
}

static void CommandParamQueries(command_data * C, command_param param)
/* Prend un nombre fixe de requêtes sur la pile (CP_QUERIES). */
{
  int nbQueries = param.nbQueries;
  if (nbQueries > QSTACK.cur + 1) {
    FatalError(nbQueries == 1 ? GGERR_REQUIRES_GRAPH : GGERR_REQUIRES_MORE_GRAPHS,
      GetCurInstrStr().s, QSTACK.cur, nbQueries);
  }
  PutQueriesInCommand(C, nbQueries, QSTACK.stack + (QSTACK.cur - nbQueries + 1));
  QSTACK.cur -= nbQueries;
}

static void CommandParamQueryGroup(command_data * C, command_param param)
/*
  Prend un groupe de requêtes, ou un nombre maximum de requêtes, sur la
  pile (CP_QUERY_GROUP).
*/
{
  int nbTaken;
  if (HasClosedGroupAtEnd()) {
    --QSTACK.grpCur;
    group_info info = GetCurrentGroupInfo(false);
    nbTaken = info.nbQ;
    if (nbTaken < param.nbMinQueries) {
      FatalError(GGERR_REQUIRES_MORE_GRAPHS, GetCurInstrStr().s, nbTaken, param.nbMinQueries);
    }
    PutQueriesInCommand(C, info.nbQ, QSTACK.stack + info.firstQ);
    --QSTACK.grpCur;
    QSTACK.cur -= info.nbQ;
  } else {
    int nbAvail = QSTACK.grpCur < 0 ? QSTACK.cur + 1 : QSTACK.cur - QSTACK.groupSeps[QSTACK.grpCur].pos + 1;
    nbTaken = min(nbAvail, param.nbQueries);
    if (nbTaken < param.nbMinQueries) {
      FatalError(GGERR_REQUIRES_MORE_GRAPHS, GetCurInstrStr().s, nbTaken, param.nbMinQueries);
    }
    QSTACK.cur -= nbTaken;
    PutQueriesInCommand(C, nbTaken, QSTACK.stack + QSTACK.cur + 1);
  }
  ++C->param.iLen;
  REALLOC(C->param.i, C->param.iLen);
  C->param.i[C->param.iLen - 1] = nbTaken;
}

static void CommandParamQueryIdCL(command_data * C, command_param param)
/*
  Désalloue la requête au sommet de la pile en prenant son identifiant
  (CP_QUERY_ID).
*/
{
  (void)param;
  query * Q = GetLastQuery();
  ++C->param.iLen;
  REALLOC(C->param.i, C->param.iLen);
  C->param.i[C->param.iLen - 1] = Q->id;
  free_query(Q);
  --QSTACK.cur;
}

static void CommandParamQueryIdAG(command_data * C, command_param param)
/* Génère un seul entier (CP_QUERY_ID). */
{
  ++C->param.iLen;
  REALLOC(C->param.i, C->param.iLen);
  int_val_info info = param.intVal;
  C->param.i[C->param.iLen - 1] = info.generator(info.data, (cc_info){ -1, -1, C });
}

static void CommandParamFileStreamCL(command_data * C, command_param param)
/* Ouvre un fichier en lecture (CP_FILE_STREAM). */
{
  char const * path = NextArg(param.stream.name);
  HM_IStream * is = strcmp(path, "-") == 0 ? hm_use_i_file(stdin) : hm_open_i_file(path, false);
  if (is == NULL) {
    if (!param.stream.withSel) {
      FatalError(GGERR_CANNOT_ACCESS_FILE, path);
    }
    char const * colon = strrchr(path, ':'); // est-ce <fichier>:<sélecteur> ?
    if (colon == NULL) {
      FatalError(GGERR_CANNOT_ACCESS_FILE, path);
    }
    char path2[colon - path + 1];
    sprintf(path2, "%.*s", (int)(colon - path), path);
    is = strcmp(path2, "-") == 0 ? hm_use_i_file(stdin) : hm_open_i_file(path2, false);
    if (is == NULL) {
      FatalError(GGERR_CANNOT_ACCESS_FILE, path2);
    }
    C->param.sel = new_intsel(colon + 1);
  }
  C->param.is = is;
}

static void CommandParamFileStreamAG(command_data * C, command_param param)
/*
  Ouvre une chaîne de caractères donnée en lecture (CP_FILE_STREAM,
  CP_STRING_STREAM).
*/
{
  C->param.is = hm_open_i_string(param.stream.genValue, false);
  if (param.stream.withSel && param.stream.selGenValue != NULL) {
    C->param.sel = new_intsel(param.stream.selGenValue);
  }
}

static void CommandParamStringStreamCL(command_data * C, command_param param)
/* Ouvre une chaîne de caractères en lecture (CP_STRING_STREAM). */
{ C->param.is = hm_open_i_string(NextArg(param.stream.name), true); }

static void CommandParamVariantCL(command_data * C, command_param param)
/*
  Lit éventuellement le nom d'une variante sur la ligne de commande et
  stocke la valeur par défaut ou correspondante dans C->param.i
  (CP_VARIANT).
*/
{
  ++C->param.iLen;
  REALLOC(C->param.i, C->param.iLen);
  C->param.i[C->param.iLen - 1] = 0;
  if (ARGS.argi + 1 >= ARGS.argc) {
    return;
  }
  int index = index_in_str_array(NextArg("keyword"), param.variant.names, param.variant.nb);
  if (index >= 0) {
    if (param.variant.checkHelpIndex > 0 && CheckHelp(param.variant.checkHelpIndex)) {
      free_command_data(C);
      longjmp(ARGS.backToParsing, 1);
    }
    C->param.i[C->param.iLen - 1] = index;
  } else if (param.variant.mandatory) {
    FatalErrorSeeHelp(GGERR_INVALID_KEYWORD_SEE_HELP, ARGS.cur);
  } else {
    --ARGS.argi;
  }
}

static void CommandParamVariantAG(command_data * C, command_param param)
/* Choisit une variante au hasard (CP_VARIANT). */
{
  int nbNonNull = 0, nonNull[param.variant.nb];
  for (int i = 0; i < param.variant.nb; ++i) {
    if (param.variant.names[i] != NULL) {
      nonNull[nbNonNull] = i;
      ++nbNonNull;
    }
  }
  ++C->param.iLen;
  REALLOC(C->param.i, C->param.iLen);
  C->param.i[C->param.iLen - 1] = nonNull[randomu(nbNonNull)];
}

static void CommandParamRelIntVariantCL(command_data * C, command_param param)
/*
  Lit un entier, le stocke et passe la variante à 1 s'il est signé, à 0
  sinon (CP_RELINT_VARIANT).
*/
{
  C->param.iLen += 2;
  REALLOC(C->param.i, C->param.iLen);
  int * val = &C->param.i[C->param.iLen - 1];
  ReadIntVal(C, param.intVal, val);
  C->param.i[C->param.iLen - 2] = ARGS.cur[strspn(ARGS.cur, " \t\r\n")] == '+' || *val < 0 ? 1 : 0;
}

static void CommandParamRelIntVariantAG(command_data * C, command_param param)
/*
  Stocke un entier et passe la variante à 1 à deux chances sur trois, à
  0 sinon en rendant alors l'entier positif (CP_RELINT_VARIANT).
*/
{
  C->param.iLen += 2;
  REALLOC(C->param.i, C->param.iLen);
  int * val = &C->param.i[C->param.iLen - 1];
  int_val_info info = param.intVal;
  *val = info.generator(info.data, (cc_info){ -1, -1, C });
  int variant = randomu(3) >= 1 ? 1 : 0;
  if (variant == 0) {
    *val = abs(*val);
  }
  C->param.i[C->param.iLen - 2] = variant;
}

static void CommandParamProp(command_data * C, command_param param)
/* Trouve et affecte la propriété correspondante (CP_PROP). */
{ C->param.prop = &QPROPS[GetPropIndex(param.propName, true)]; }

static void CommandParamTestConfigCL(command_data * C, command_param param)
/*
  Ajoute un test particulier, en configurant ses paramètres avec la
  ligne de commande (CP_TEST_CONFIG).
*/
{
  command_data subC = CommandParamsCommandLine(param.commandConfig);
  qtest_t * test = CommandData2Test(&subC);
  PutTestsInCommand(C, 1, &test);
}

static void CommandParamTestConfigAG(command_data * C, command_param param)
/*
  Ajoute un test particulier, en configurant ses paramètres
  aléatoirement (CP_TEST_CONFIG).
*/
{
  command_data subC = CommandParamsAutoGen(param.commandConfig);
  qtest_t * test = CommandData2Test(&subC);
  PutTestsInCommand(C, 1, &test);
}

static void CommandParamTests(command_data * C, command_param param)
/* Prend un nombre fixe de tests sur la pile (CP_TESTS). */
{
  size_t nbNeededTests = param.nbQueries;
  if (nbNeededTests > TSTACK.len) {
    FatalError(GGERR_REQUIRES_MORE_TESTS, GetCurInstrStr().s, (int)TSTACK.len, (int)nbNeededTests);
  }
  PutTestsInCommand(C, nbNeededTests, TSTACK.tests + TSTACK.len - nbNeededTests);
  TSTACK.len -= nbNeededTests;
}

static void CommandParamXY(command_data * C, command_param param)
/*
  Met en place un positionnement des sommets avec un type donné (CP_XY).
*/
{ C->xyCmd.type = param.xy.type; }

static void CommandParamXYMesh(command_data * C, command_param param)
/*
  Met en place un positionnement des sommets avec un type donné et un
  entier en paramètre issu des entiers de C (CP_XY_WITH_INT).
*/
{
  C->xyCmd.type = param.xy.type;
  C->xyCmd.param.iLen = 1;
  ALLOC(C->xyCmd.param.i, 1);
  C->xyCmd.param.i[0] = C->param.i[param.xy.paramIndex];
}

static void CommandParamConditionalCL(command_data * C, command_param param)
/*
  Traite l'une ou l'autre liste de paramètres de commande en fonction de
  la présence d'un mot clef (CP_COND_KEYWORD).
*/
{
  int nbCP = param.cond.nbElseCP;
  command_param * cp = param.cond.elseCP;
  bool condIsSat = false;
  switch (param.cond.type) {
  case CPARAM_COND_KEYWORD:
    condIsSat = HasThisNextArg(param.cond.kwOrSel);
    break;
  case CPARAM_COND_INT_VALUE:
    condIsSat = C->param.i[param.cond.index] == param.cond.value;
    break;
  case CPARAM_COND_INT_SEL: {
    intsel_t * sel = new_intsel(param.cond.kwOrSel);
    condIsSat = IntSelMatch(sel, C->param.i[param.cond.index]);
    free_intsel(sel);
  } break;
  }
  if (condIsSat) {
    nbCP = param.cond.nbIfCP;
    cp = param.cond.ifCP;
  }
  for (int i = 0; i < nbCP; ++i) {
    command_param param = cp[i];
    applyParamCL[param.type](C, param);
  }
}

static void CommandParamConditionalAG(command_data * C, command_param param)
/*
  Traite l'une ou l'autre liste de paramètres de commande en fonction de
  la présence d'un mot clef (CP_COND_KEYWORD).
*/
{
  int nbCP = param.cond.nbElseCP;
  command_param * cp = param.cond.elseCP;
  if (HasThisNextArg(param.cond.kwOrSel)) {
    nbCP = param.cond.nbIfCP;
    cp = param.cond.ifCP;
  }
  for (int i = 0; i < nbCP; ++i) {
    command_param param = cp[i];
    applyParamAG[param.type](C, param);
  }
}


/*
  Fonctions de création de données de commande à partir d'une
  configuration de commande.
*/

static apply_param_t applyParamCL[] = {
    [CPARAM_GEN_GROUP] = CommandParamGenGroup,
    [CPARAM_QUERY_METHODS] = CommandParamQueryMethods,
    [CPARAM_DIRECTED] = CommandParamDirected,
    [CPARAM_LOOP] = CommandParamLoop,
    [CPARAM_MODE] = CommandParamMode,
    [CPARAM_TEST_FUNC] = CommandParamTestFunc,
    [CPARAM_CONST_INTS] = CommandParamConstInts,
    [CPARAM_INTS] = CommandParamIntsCL,
    [CPARAM_INT_MODIFY] = CommandParamIntModify,
    [CPARAM_INT_LIST] = CommandParamIntListCL,
    [CPARAM_HYPERCUBE] = CommandParamHypercubeCL,
    [CPARAM_CONST_FLOATS] = CommandParamConstFloats,
    [CPARAM_FLOATS] = CommandParamFloatsCL,
    [CPARAM_CONST_STRINGS] = CommandParamConstStrings,
    [CPARAM_STRINGS] = CommandParamStringsCL,
    [CPARAM_STRING_LIST] = CommandParamStringListCL,
    [CPARAM_INTSEL] = CommandParamIntSelCL,
    [CPARAM_CONST_INTSEL] = CommandParamConstIntSel,
    [CPARAM_COMMAND_MODIFY] = CommandParamCommandModify,
    [CPARAM_QUERY_CONFIG] = CommandParamQueryConfigCL,
    [CPARAM_QUERIES] = CommandParamQueries,
    [CPARAM_QUERY_GROUP] = CommandParamQueryGroup,
    [CPARAM_QUERY_ID] = CommandParamQueryIdCL,
    [CPARAM_FILE_STREAM] = CommandParamFileStreamCL,
    [CPARAM_STRING_STREAM] = CommandParamStringStreamCL,
    [CPARAM_VARIANT] = CommandParamVariantCL,
    [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantCL,
    [CPARAM_PROP] = CommandParamProp,
    [CPARAM_TEST_CONFIG] = CommandParamTestConfigCL,
    [CPARAM_TESTS] = CommandParamTests,
    [CPARAM_XY] = CommandParamXY,
    [CPARAM_XY_WITH_INT] = CommandParamXYMesh,
    [CPARAM_CONDITIONAL] = CommandParamConditionalCL,
  },
  applyParamAG[] = {
    [CPARAM_GEN_GROUP] = CommandParamGenGroup,
    [CPARAM_QUERY_METHODS] = CommandParamQueryMethods,
    [CPARAM_DIRECTED] = CommandParamDirected,
    [CPARAM_LOOP] = CommandParamLoop,
    [CPARAM_MODE] = CommandParamMode,
    [CPARAM_TEST_FUNC] = CommandParamTestFunc,
    [CPARAM_CONST_INTS] = CommandParamConstInts,
    [CPARAM_INTS] = CommandParamIntsAG,
    [CPARAM_INT_MODIFY] = CommandParamIntModify,
    [CPARAM_INT_LIST] = CommandParamIntListAG,
    [CPARAM_HYPERCUBE] = CommandParamHypercubeAG,
    [CPARAM_CONST_FLOATS] = CommandParamConstFloats,
    [CPARAM_FLOATS] = CommandParamFloatsAG,
    [CPARAM_CONST_STRINGS] = CommandParamConstStrings,
    [CPARAM_STRINGS] = CommandParamStringsAG,
    [CPARAM_STRING_LIST] = CommandParamStringListAG,
    [CPARAM_INTSEL] = CommandParamIntSelAG,
    [CPARAM_CONST_INTSEL] = CommandParamConstIntSel,
    [CPARAM_COMMAND_MODIFY] = CommandParamCommandModify,
    [CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
    [CPARAM_QUERIES] = CommandParamQueries,
    [CPARAM_QUERY_GROUP] = CommandParamQueryGroup,
    [CPARAM_QUERY_ID] = CommandParamQueryIdAG,
    [CPARAM_FILE_STREAM] = CommandParamFileStreamAG,
    [CPARAM_STRING_STREAM] = CommandParamFileStreamAG,
    [CPARAM_VARIANT] = CommandParamVariantAG,
    [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
    [CPARAM_PROP] = CommandParamProp,
    [CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
    [CPARAM_TESTS] = CommandParamTests,
    [CPARAM_XY] = CommandParamXY,
    [CPARAM_XY_WITH_INT] = CommandParamXYMesh,
    [CPARAM_CONDITIONAL] = CommandParamConditionalAG,
  };

command_data CommandParamsCommandLine(command_config conf)
/*
  Prépare la commande correspondant à la configuration fournie et aux
  arguments de la ligne de commande. Le nom de la commande a déjà été
  passé, on ne gère ici que les paramètres.
*/
{
  command_data C = {};
  for (int i = 0; i < conf.nbParams; ++i) {
    command_param param = conf.params[i];
    applyParamCL[param.type](&C, param);
  }
  return C;
}

command_data CommandParamsAutoGen(command_config conf)
/*
  Prépare la commande correspondant à la configuration fournie et à un
  paramétrage aléatoire (génération automatique, utile pour tester).
*/
{
  command_data C = {};
  for (int i = 0; i < conf.nbParams; ++i) {
    command_param param = conf.params[i];
    applyParamAG[param.type](&C, param);
  }
  return C;
}
