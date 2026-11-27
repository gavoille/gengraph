#include "command.h"
#include "configs.h"
#include "args.h"
#include "../util.h"
#include "../args/args.h"
#include "../algos/tests.h"


static void TakeQueries(command_data * C, int nbQueries);

void free_command_data(command_data * C)
{
  free(C->param.i.data);
  free(C->param.d.data);
  FREE2(C->param.s.data, C->param.s.len);
  for (size_t Qnum = 0; Qnum < C->param.Q.len; ++Qnum) {
    free_query(C->param.Q.data[Qnum]);
  }
  free(C->param.Q.data);
  free_intsel(C->param.sel);
  for (size_t tNum = 0; tNum < C->param.t.len; ++tNum) {
    free_test(C->param.t.data[tNum]);
  }
  free(C->param.t.data);
}

void FinalizeCommandData(command_data * C)
/*
  Finalise des données de commande : traite les actions différées et
  prévient d'erreurs éventuelles.
*/
{
  TakeQueries(C, C->param.nDeferredQ);
  C->param.nDeferredQ = 0;
}


/*
  Vérificateurs et générateurs pour les structures *_info.

  - *val est la valeur à contrôler et adapter.
  - data sont d'éventuelles données de paramétrage.
  - C fournit la commande concernée, incluant la position de la valeur.
*/

bool IntBoundsChecker(int * val, void * data, command_data * C)
{
  (void)C;
  int * bounds = data;
  return bounds[0] <= *val && *val <= bounds[1];
}

int IntBoundsGenerator(void * data, command_data * C)
{
  (void)C;
  int * bounds = data;
  return randomu((int64_t)bounds[3] - bounds[2] + 1) + bounds[2];
}

bool IntBounds2Checker(int * val, void * data, command_data * C)
{
  struct { int minVal, paramIndex, shift; } * info = data;
  return info->minVal <= *val && *val <= C->param.i.data[info->paramIndex] + info->shift;
}

int IntBounds2Generator(void * data, command_data * C)
{
  struct { int minVal, paramIndex, shift; } * info = data;
  return randomu(C->param.i.data[info->paramIndex] + info->shift - info->minVal + 1) + info->minVal;
}

bool NotZeroChecker(int * val, void * data, command_data * C)
{
  (void)C;
  int * bounds = data;
  return *val != 0 && bounds[0] <= *val && *val <= bounds[1];
}

int NotZeroGenerator(void * data, command_data * C)
{
  (void)C;
  int * bounds = data;
  int result = randomu(bounds[3] - bounds[2]) + bounds[2];
  return result >= 0 ? result + 1 : result;
}

static query * GetSubQ(command_data * C, int queryIndex)
{
  if ((size_t)queryIndex < C->param.Q.len) {
    return C->param.Q.data[queryIndex];
  } else if ((size_t)queryIndex < C->param.Q.len + C->param.nDeferredQ && QSTACK.cur >= queryIndex - (int)C->param.Q.len) {
    return QSTACK.stack[queryIndex - (int)C->param.Q.len];
  }
  return NULL;
}

bool VertexNumChecker(int * val, void * data, command_data * C)
{
  struct { int queryIndex, shift; } * info = data;
  query * subQ = GetSubQ(C, info->queryIndex);
  return 0 <= *val && (subQ == NULL || !subQ->initialized || *val <= subQ->n + info->shift);
}

int VertexNumGenerator(void * data, command_data * C)
{
  struct { int queryIndex, shift; } * info = data;
  query * subQ = GetSubQ(C, info->queryIndex);
  return randomu(subQ != NULL && subQ->initialized ? subQ->n + 1 + info->shift : 16);
}

bool VertexNumGroupChecker(int * val, void * data, command_data * C)
{
  (void)data;
  query * subQ = C->param.Q.data[C->valIndex];
  return 0 <= *val && (!subQ->initialized || *val < subQ->n);
}

int VertexNumGroupGenerator(void * data, command_data * C)
{
  (void)data;
  query * subQ = C->param.Q.data[C->valIndex];
  return randomu(subQ->initialized ? subQ->n : 16);
}


bool FloatBoundsChecker(double * val, void * data, command_data * C)
{
  (void)C;
  cc_float_bounds_data * bounds = data;
  bool minValGood = bounds->excludeMin ? bounds->minVal < *val : bounds->minVal <= *val,
    maxValGood = bounds->excludeMax ? *val < bounds->maxVal : *val <= bounds->maxVal;
  return minValGood && maxValGood;
}

double FloatBoundsGenerator(void * data, command_data * C)
{
  (void)C;
  cc_float_bounds_data * bounds = data;
  double minShift = bounds->excludeMin ? 1. : 0.,
    maxShift = bounds->excludeMax ? 1. : 0.;
  return ((double)RAND64() + minShift) / ((double)UINT64_MAX + minShift + maxShift) *
    (bounds->genMaxVal - bounds->genMinVal) + bounds->genMinVal;
}


void ListValueNameFrom1(char const * format, char buf[], command_data * C)
{ sprintf(buf, format, C->tupleIndex + 1, C->valIndex + 1); }

void ListValueNameFrom0(char const * format, char buf[], command_data * C)
{ sprintf(buf, format, C->tupleIndex, C->valIndex); }

/* Fin des vérificateurs et générateurs */


/* Fonctions utilitaires */

static int ReadIntVal(command_data * C, command_param param)
/* Lit sur la ligne de commande un entier et le vérifie. */
{
  int_val_info info = param.intVal;
  char name[32];
  if (param.getName == NULL) {
    strcpy(name, info.name);
  } else {
    param.getName(info.name, name, C);
  }
  int val;
  NextArg(name, "%d", &val);
  if (info.checker != NULL && !info.checker(&val, info.data, C)) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, name, ARGS.cur);
  }
  return val;
}

static int GenIntVal(command_data * C, int_val_info info)
/*
  Génère et vérifie une valeur entière. Rappel : la vérification peut
  modifier la valeur.
*/
{
  int val = info.generator(info.data, C);
  if (info.checker != NULL) {
    assert_or_do(info.checker(&val, info.data, C));
  }
  return val;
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
  if (tupleLen <= 0) {
    if (nbVals > 0) {
      FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, ".");
    }
  } else {
    int nbTuples = nbVals / tupleLen;
    if (info.checker != NULL && !info.checker(&nbTuples, info.data, C)) {
      char nbTuplesStr[32];
      sprintf(nbTuplesStr, "%d", nbTuples);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, nbTuplesStr);
    }
  }
  ARGS.argi -= nbVals + 1;
  return nbVals;
}

void AddHypercubeArgs(command_data * C, int nb)
/* Ajoute des 2 (quantité nb) à C->param.i. */
{
  C->param.i.len += 1 + nb;
  dynarr_grow(&C->param.i);
  C->param.i.data[C->param.i.len - 1 - nb] = nb;
  for (int j = 0; j < nb; ++j) {
    C->param.i.data[C->param.i.len - nb + j] = 2;
  }
}

static void PutQueriesInCommand(command_data * C, int n, query * Qarray[n])
/* Place les requêtes de Qarray à la fin de C->param.Q. */
{
  C->param.Q.len += n;
  dynarr_grow(&C->param.Q);
  hm_memcpy(C->param.Q.data + C->param.Q.len - n, Qarray, n);
}

static void TakeQueries(command_data * C, int nbQueries)
/*
  Prend nbQueries requêtes sur la pile et les place à la fin de
  C->param.Q, en affichant une erreur si la pile est trop petite.
*/
{
  if (nbQueries > QSTACK.cur + 1) {
    FatalError(nbQueries == 1 ? GGERR_REQUIRES_GRAPH : GGERR_REQUIRES_MORE_GRAPHS,
      GetCurInstrStr().s, QSTACK.cur, nbQueries);
  }
  PutQueriesInCommand(C, nbQueries, QSTACK.stack + (QSTACK.cur - nbQueries + 1));
  QSTACK.cur -= nbQueries;
}


/*
  Déclaration anticipée du tableau d'exécution d'une instruction de
  construction de commande.
*/
static apply_param_t applyParamCL[];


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
  C->param.i.len += param.nbCstIntVals;
  dynarr_grow(&C->param.i);
  hm_memcpy(C->param.i.data + C->param.i.len - param.nbCstIntVals, param.cstIntVals, param.nbCstIntVals);
}

static void CommandParamIntCL(command_data * C, command_param param)
/* Lit un entier sur la ligne de commande (CP_INT). */
{
  dynarr_push(&C->param.i, ReadIntVal(C, param));
}

static void CommandParamIntAG(command_data * C, command_param param)
/* Génère un simple entier (CP_INT). */
{ dynarr_push(&C->param.i, GenIntVal(C, param.intVal)); }

static void CommandParamIntModify(command_data * C, command_param param)
/* Modifie un entier en utilisant une fonction (CP_INT_MODIFY). */
{ C->param.i.data[param.intModify.index] = param.intModify.modify(C->param.i.data[param.intModify.index]); }

static void CommandParamIntTuplesVarLenCL(command_data * C, command_param param)
/*
  Lit une liste de n-uplets d'entiers sur la ligne de commande. Met les
  entiers dans C->param.i précédés de leur nombre
  (CP_INT_TUPLES_VAR_LEN).
*/
{
  int_tuples_var_len_info info = param.intTuplesVarLen;
  int tupleLen = C->param.i.data[info.item.indexOfLen],
    nbVals = GetListNbVals(C, info.nbItems, tupleLen);
  size_t i = C->param.i.len;
  C->param.i.len += nbVals + 1;
  dynarr_grow(&C->param.i);
  if (tupleLen <= 0) {
    NextArg(".");
    return;
  }

  C->param.i.data[i] = nbVals / tupleLen;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = j % tupleLen,
      tupleIndex = j / tupleLen;
    C->tupleIndex = tupleIndex;
    C->valIndex = valIndex;
    char valName[32];
    info.item.getName(info.item.val.name, valName, C);
    ++i;
    NextArg(valName, "%d", &C->param.i.data[i]);
    if (info.item.val.checker != NULL &&
        !info.item.val.checker(&C->param.i.data[i], info.item.val.data, C)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, valName, ARGS.cur);
    }
  }
  int nextValIndex = nbVals % tupleLen;
  C->tupleIndex = nbVals / tupleLen;
  C->valIndex = nextValIndex;
  if (nextValIndex != 0) {
    char valName[32];
    info.item.getName(info.item.val.name, valName, C);
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, valName);
  }
  NextArg(".");
  C->tupleIndex = C->valIndex = 0;
}

static void CommandParamIntTuplesVarLenAG(command_data * C, command_param param)
/*
  Génère une liste de n-uplets d'entiers sur la ligne de commande. Met
  les entiers dans C->param.i précédés de leur nombre
  (CP_INT_TUPLES_VAR_LEN).
*/
{
  int_tuples_var_len_info info = param.intTuplesVarLen;
  int tupleLen = C->param.i.data[info.item.indexOfLen],
    nbTuples = GenIntVal(C, info.nbItems),
    nbVals = nbTuples * tupleLen;
  size_t i = C->param.i.len;
  C->param.i.len += nbVals + 1;
  dynarr_grow(&C->param.i);
  C->param.i.data[i] = nbTuples;
  for (int j = 0; j < nbVals; ++j) {
    int_val_info valInfo = info.item.val;
    ++i;
    C->tupleIndex = j / tupleLen;
    C->valIndex = j % tupleLen;
    C->param.i.data[i] = GenIntVal(C, valInfo);
  }
  C->tupleIndex = C->valIndex = 0;
}

static void CommandParamHypercubeCL(command_data * C, command_param param)
/*
  Lit un entier sur la ligne de commande et le transforme en autant de 2
  (CP_HYPERCUBE).
*/
{ AddHypercubeArgs(C, ReadIntVal(C, param)); }

static void CommandParamHypercubeAG(command_data * C, command_param param)
/* Ajoute des 2 à C->param.i (CP_HYPERCUBE). */
{ AddHypercubeArgs(C, GenIntVal(C, param.intVal)); }

static void CommandParamConstFloats(command_data * C, command_param param)
/* Ajoute des constantes à C->param.d (CP_CONST_FLOATS). */
{
  size_t i = C->param.d.len;
  C->param.d.len += param.nbCstFloatVals;
  dynarr_grow(&C->param.d);
  for (int j = 0; j < param.nbCstFloatVals; ++j) {
    C->param.d.data[i] = param.cstFloatVals[j];
    ++i;
  }
}

static void CommandParamFloatCL(command_data * C, command_param param)
/* Lit un flottant sur la ligne de commande (CP_FLOAT). */
{
  float_val_info info = param.floatVal;
  dynarr_push(&C->param.d, 0.);
  double * val = &C->param.d.data[C->param.d.len - 1];
  NextArg(info.name, "%lf", val);
  if (info.checker != NULL && !info.checker(val, info.data, C)) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
  }
}

static void CommandParamFloatAG(command_data * C, command_param param)
/* Ajoute un simple flottant (CP_FLOAT). */
{
  float_val_info info = param.floatVal;
  dynarr_push(&C->param.d, info.generator(info.data, C));
  if (info.checker != NULL) {
    assert_or_do(info.checker(&C->param.d.data[C->param.d.len - 1], info.data, C));
  }
}

static void CommandParamConstStrings(command_data * C, command_param param)
/* Ajoute des constantes à C->param.s (CP_CONST_STRINGS). */
{
  C->param.s.len += param.nbCstStrVals;
  dynarr_grow(&C->param.s);
  for (int i = 0; i < param.nbCstStrVals; ++i) {
    C->param.s.data[C->param.s.len - param.nbCstStrVals + i] = StrDup(param.cstStrVals[i]);
  }
}

static void CommandParamStringCL(command_data * C, command_param param)
/* Lit une chaine de caractères sur la ligne de commande (CP_STRING). */
{
  char name[32];
  if (param.getName == NULL) {
    strcpy(name, param.strVal.name);
  } else {
    param.getName(param.strVal.name, name, C);
  }
  dynarr_push(&C->param.s, StrDup(NextArg(name)));
}

static void CommandParamStringAG(command_data * C, command_param param)
/*
  Ajoute une chaine de caractères à C->param.s (CP_STRING). En
  l'occurrence, la chaine est fixe.
*/
{ dynarr_push(&C->param.s, StrDup(param.strVal.genValue)); }

static void CommandParamConstIntSel(command_data * C, command_param param)
/* Ajoute un sélecteur d'entiers constant (CP_CONST_INTSEL). */
{ C->param.sel = new_intsel(param.valName); }

static void CommandParamIntSelCL(command_data * C, command_param param)
/* Lit un sélecteur d'entiers (CP_INTSEL). */
{ C->param.sel = new_intsel(NextArg(param.valName)); }

static void CommandParamIntSelAG(command_data * C, command_param param)
/* Ajoute un sélecteur d'entiers (CP_INTSEL). */
{
  (void)param;
  C->param.sel = new_intsel("t");
}

static void CommandParamListCL(command_data * C, command_param param)
/*
  Lit une liste sur la ligne de commande, avec sous-paramètres
  arbitraires (CP_LIST).
*/
{
  int nbVals = 0;
  while (strcmp(NextArg("."), ".") != 0) {
    ++nbVals;
  }
  int oldArgc = ARGS.argc;
  ARGS.argc = ARGS.argi;
  ARGS.argi -= nbVals + 1;

  list_val_info info = param.listVal;
  dynarr_push(&C->param.i, 0);
  int nbTuplesIndex = C->param.i.len - 1;
  while (ARGS.argi + 1 < ARGS.argc) {
    C->tupleIndex = 0;
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      info.params[C->valIndex].getName = info.getName;
      applyParamCL[info.params[C->valIndex].type](C, info.params[C->valIndex]);
    }
    ++C->tupleIndex;
    ++C->param.i.data[nbTuplesIndex];
  }

  if (info.nbItems.checker != NULL && !info.nbItems.checker(&C->param.i.data[nbTuplesIndex], info.nbItems.data, C)) {
    char nbTuplesStr[32];
    sprintf(nbTuplesStr, "%d", C->param.i.data[nbTuplesIndex]);
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.nbItems.name, nbTuplesStr);
  }

  ARGS.argc = oldArgc;
  NextArg(".");
  if (info.checker != NULL && !info.checker(C->param.i.data + nbTuplesIndex, C)) {
    FatalErrorSeeHelp(GGERR_INVALID_LIST_SEE_HELP, ARGS.argi);
  }
  C->tupleIndex = C->valIndex = 0;
}

static void CommandParamListAG(command_data * C, command_param param)
/*
  Ajoute une liste de longueur aléatoire, avec sous-paramètres
  arbitraires (CP_LIST).
*/
{
  list_val_info info = param.listVal;
  int nbTuples = GenIntVal(C, info.nbItems);
  dynarr_push(&C->param.i, nbTuples);
  for (C->tupleIndex = 0; C->tupleIndex < nbTuples; ++C->tupleIndex) {
    for (C->valIndex = 0; C->valIndex < info.nbParams; ++C->valIndex) {
      APPLY_COMMAND_PARAM_AG[info.params[C->valIndex].type](C, info.params[C->valIndex]);
    }
  }
  C->tupleIndex = C->valIndex = 0;
}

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
  query * subQ = CommandData2Query(&subC, true);
  dynarr_push(&C->param.Q, subQ);
}

static void CommandParamQueryConfigAG(command_data * C, command_param param)
/*
  Ajoute une requête particulière, en configurant ses paramètres
  aléatoirement (CP_QUERY_CONFIG).
*/
{
  command_data subC = CommandParamsAutoGen(param.commandConfig);
  query * subQ = CommandData2Query(&subC, true);
  dynarr_push(&C->param.Q, subQ);
}

static void CommandParamQueries(command_data * C, command_param param)
/* Prend un nombre fixe de requêtes sur la pile (CP_QUERIES). */
{
  if (param.deferred) {
    C->param.nDeferredQ += param.nbQueries;
  } else {
    TakeQueries(C, param.nbQueries);
  }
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
  dynarr_push(&C->param.i, nbTaken);
}

static void CommandParamQueryIdCL(command_data * C, command_param param)
/*
  Désalloue la requête au sommet de la pile en prenant son identifiant
  (CP_QUERY_ID).
*/
{
  (void)param;
  query * Q = GetLastQuery();
  dynarr_push(&C->param.i, Q->id);
  free_query(Q);
  --QSTACK.cur;
}

static void CommandParamFileStreamCL(command_data * C, command_param param)
/*
  Lit un chemin vers un fichier et un indicateur comme quoi c'est un
  fichier (CP_FILE_STREAM).
*/
{
  char const * path = NextArg(param.stream.name);
  dynarr_push(&C->param.s, StrDup(path));
  dynarr_push(&C->param.i, 0);
}

static void CommandParamStringStreamCL(command_data * C, command_param param)
/*
  Lit une chaîne de caractères donnée faite pour être ouverte comme un
  fichier, et un indicateur comme quoi ce n'est pas un chemin vers un
  fichier (CP_STRING_STREAM).
*/
{
  char const * desc = NextArg(param.stream.name);
  dynarr_push(&C->param.s, StrDup(desc));
  dynarr_push(&C->param.i, 1);
}

static void CommandParamStringStreamAG(command_data * C, command_param param)
/*
  Ajoute une chaîne de caractères donnée faite pour être ouverte comme
  un fichier, et un indicateur comme quoi ce n'est pas un chemin vers un
  fichier (CP_FILE_STREAM, CP_STRING_STREAM).
*/
{
  dynarr_push(&C->param.s, StrDup(param.stream.genValue));
  dynarr_push(&C->param.i, 1);
  if (param.stream.withSel && param.stream.selGenValue != NULL) {
    C->param.sel = new_intsel(param.stream.selGenValue);
  }
}

static void CommandParamVariantCL(command_data * C, command_param param)
/*
  Lit éventuellement le nom d'une variante sur la ligne de commande et
  stocke la valeur par défaut ou correspondante dans C->param.i
  (CP_VARIANT).
*/
{
  dynarr_push(&C->param.i, 0);
  if (ARGS.argi + 1 >= ARGS.argc && !param.variant.mandatory) {
    return;
  }
  int index = index_in_str_array(NextArg(param.variant.name), param.variant.names, param.variant.nb);
  if (index >= 0) {
    if (param.variant.checkHelpIndex > 0 && CheckHelp(param.variant.checkHelpIndex)) {
      free_command_data(C);
      longjmp(ARGS.backToParsing, 1);
    }
    C->param.i.data[C->param.i.len - 1] = index;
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
  dynarr_push(&C->param.i, nonNull[randomu(nbNonNull)]);
}

static void CommandParamRelIntVariantCL(command_data * C, command_param param)
/*
  Lit un entier, le stocke et passe la variante à 1 s'il est signé, à 0
  sinon (CP_RELINT_VARIANT).
*/
{
  int val = ReadIntVal(C, param);
  dynarr_push(&C->param.i, ARGS.cur[strspn(ARGS.cur, " \t\r\n")] == '+' || val < 0 ? 1 : 0, val);
}

static void CommandParamRelIntVariantAG(command_data * C, command_param param)
/*
  Stocke un entier et passe la variante à 1 à deux chances sur trois, à
  0 sinon en rendant alors l'entier positif (CP_RELINT_VARIANT).
*/
{
  C->param.i.len += 2;
  dynarr_grow(&C->param.i);
  int * val = &C->param.i.data[C->param.i.len - 1];
  int_val_info info = param.intVal;
  *val = info.generator(info.data, C);
  int variant = randomu(3) >= 1 ? 1 : 0;
  if (variant == 0) {
    *val = abs(*val);
  }
  if (info.checker != NULL) {
    assert_or_do(info.checker(val, info.data, C));
  }
  C->param.i.data[C->param.i.len - 2] = variant;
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
  dynarr_push(&C->param.t, test);
}

static void CommandParamTestConfigAG(command_data * C, command_param param)
/*
  Ajoute un test particulier, en configurant ses paramètres
  aléatoirement (CP_TEST_CONFIG).
*/
{
  command_data subC = CommandParamsAutoGen(param.commandConfig);
  qtest_t * test = CommandData2Test(&subC);
  dynarr_push(&C->param.t, test);
}

static void CommandParamTests(command_data * C, command_param param)
/* Prend un nombre fixe de tests sur la pile (CP_TESTS). */
{
  size_t nbNeededTests = param.nbQueries;
  if (nbNeededTests > TSTACK.len) {
    FatalError(GGERR_REQUIRES_MORE_TESTS, GetCurInstrStr().s, (int)TSTACK.len, (int)nbNeededTests);
  }
  C->param.t.len += nbNeededTests;
  dynarr_grow(&C->param.t);
  hm_memcpy(C->param.t.data + C->param.t.len - nbNeededTests, TSTACK.tests + TSTACK.len - nbNeededTests, nbNeededTests);
  TSTACK.len -= nbNeededTests;
}

static void CommandParamXY(command_data * C, command_param param)
/*
  Met en place un positionnement des sommets avec un type donné (CP_XY).
*/
{ C->xyCmd.type = param.xy.type; }

static void CommandParamXYWithInt(command_data * C, command_param param)
/*
  Met en place un positionnement des sommets avec un type donné et un
  entier en paramètre issu des entiers de C (CP_XY_WITH_INT).
*/
{
  C->xyCmd.type = param.xy.type;
  C->xyCmd.param.iLen = 1;
  ALLOC(C->xyCmd.param.i, 1);
  C->xyCmd.param.i[0] = C->param.i.data[param.xy.paramIndex];
}

static void CommandParamConditionalCL(command_data * C, command_param param)
/*
  Traite l'une ou l'autre liste de paramètres de commande en fonction de
  la présence d'un mot clef (CP_COND_KEYWORD).
*/
{
  bool condIsSat = false;
  switch (param.cond.type) {
  case CPARAM_COND_KEYWORD:
    condIsSat = HasThisNextArg(param.cond.kwOrSel);
    break;
  case CPARAM_COND_INT_VALUE:
    condIsSat = C->param.i.data[param.cond.index] == param.cond.value;
    break;
  case CPARAM_COND_INT_SEL: {
    intsel_t * sel = new_intsel(param.cond.kwOrSel);
    condIsSat = IntSelMatch(sel, C->param.i.data[param.cond.index]);
    free_intsel(sel);
  } break;
  }
  int nbCP;
  command_param * cp;
  if (condIsSat) {
    nbCP = param.cond.nbIfCP;
    cp = param.cond.ifCP;
  } else {
    nbCP = param.cond.nbElseCP;
    cp = param.cond.elseCP;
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
  bool condIsSat = false;
  switch (param.cond.type) {
  case CPARAM_COND_KEYWORD:
    condIsSat = RANDbit() == 1;
    break;
  case CPARAM_COND_INT_VALUE:
    condIsSat = C->param.i.data[param.cond.index] == param.cond.value;
    break;
  case CPARAM_COND_INT_SEL: {
    intsel_t * sel = new_intsel(param.cond.kwOrSel);
    condIsSat = IntSelMatch(sel, C->param.i.data[param.cond.index]);
    free_intsel(sel);
  } break;
  }
  int nbCP;
  command_param * cp;
  if (condIsSat) {
    nbCP = param.cond.nbIfCP;
    cp = param.cond.ifCP;
  } else {
    nbCP = param.cond.nbElseCP;
    cp = param.cond.elseCP;
  }
  for (int i = 0; i < nbCP; ++i) {
    command_param param = cp[i];
    APPLY_COMMAND_PARAM_AG[param.type](C, param);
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
  [CPARAM_INT] = CommandParamIntCL,
  [CPARAM_INT_MODIFY] = CommandParamIntModify,
  [CPARAM_INT_TUPLES_VAR_LEN] = CommandParamIntTuplesVarLenCL,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeCL,
  [CPARAM_CONST_FLOATS] = CommandParamConstFloats,
  [CPARAM_FLOAT] = CommandParamFloatCL,
  [CPARAM_CONST_STRINGS] = CommandParamConstStrings,
  [CPARAM_STRING] = CommandParamStringCL,
  [CPARAM_CONST_INTSEL] = CommandParamConstIntSel,
  [CPARAM_INTSEL] = CommandParamIntSelCL,
  [CPARAM_LIST] = CommandParamListCL,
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
  [CPARAM_XY_WITH_INT] = CommandParamXYWithInt,
  [CPARAM_CONDITIONAL] = CommandParamConditionalCL,
};

apply_param_t APPLY_COMMAND_PARAM_AG[] = {
  [CPARAM_GEN_GROUP] = CommandParamGenGroup,
  [CPARAM_QUERY_METHODS] = CommandParamQueryMethods,
  [CPARAM_DIRECTED] = CommandParamDirected,
  [CPARAM_LOOP] = CommandParamLoop,
  [CPARAM_MODE] = CommandParamMode,
  [CPARAM_TEST_FUNC] = CommandParamTestFunc,
  [CPARAM_CONST_INTS] = CommandParamConstInts,
  [CPARAM_INT] = CommandParamIntAG,
  [CPARAM_INT_MODIFY] = CommandParamIntModify,
  [CPARAM_INT_TUPLES_VAR_LEN] = CommandParamIntTuplesVarLenAG,
  [CPARAM_HYPERCUBE] = CommandParamHypercubeAG,
  [CPARAM_CONST_FLOATS] = CommandParamConstFloats,
  [CPARAM_FLOAT] = CommandParamFloatAG,
  [CPARAM_CONST_STRINGS] = CommandParamConstStrings,
  [CPARAM_STRING] = CommandParamStringAG,
  [CPARAM_CONST_INTSEL] = CommandParamConstIntSel,
  [CPARAM_INTSEL] = CommandParamIntSelAG,
  [CPARAM_LIST] = CommandParamListAG,
  [CPARAM_COMMAND_MODIFY] = CommandParamCommandModify,
  [CPARAM_QUERY_CONFIG] = CommandParamQueryConfigAG,
  [CPARAM_QUERIES] = CommandParamQueries,
  [CPARAM_QUERY_GROUP] = CommandParamQueryGroup,
  [CPARAM_QUERY_ID] = CommandParamIntAG,
  [CPARAM_FILE_STREAM] = CommandParamStringStreamAG,
  [CPARAM_STRING_STREAM] = CommandParamStringStreamAG,
  [CPARAM_VARIANT] = CommandParamVariantAG,
  [CPARAM_RELINT_VARIANT] = CommandParamRelIntVariantAG,
  [CPARAM_PROP] = CommandParamProp,
  [CPARAM_TEST_CONFIG] = CommandParamTestConfigAG,
  [CPARAM_TESTS] = CommandParamTests,
  [CPARAM_XY] = CommandParamXY,
  [CPARAM_XY_WITH_INT] = CommandParamXYWithInt,
  [CPARAM_CONDITIONAL] = CommandParamConditionalAG,
};

static command_data CommandParamsApply(apply_param_t const funcs[], command_config conf)
/*
  Prépare la commande correspondant à la configuration fournie en
  utilisant les fonctions fournies.
*/
{
  command_data C = {};
  for (int i = 0; i < conf.nbParams; ++i) {
    command_param param = conf.params[i];
    funcs[param.type](&C, param);
  }
  return C;
}

command_data CommandParamsCommandLine(command_config conf)
/*
  Prépare la commande correspondant à la configuration fournie et aux
  arguments de la ligne de commande. Le nom de la commande a déjà été
  passé, on ne gère ici que les paramètres.
*/
{ return CommandParamsApply(applyParamCL, conf); }

command_data CommandParamsAutoGen(command_config conf)
/*
  Prépare la commande correspondant à la configuration fournie et à un
  paramétrage aléatoire (génération automatique, utile pour tester).
*/
{ return CommandParamsApply(APPLY_COMMAND_PARAM_AG, conf); }
