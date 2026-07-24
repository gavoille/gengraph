#include "query_config.h"
#include "../util.h"
#include "../args/args.h"
#include <gengraph/xy.h>


/*
  Vérificateurs et générateurs pour les structures *_info.

  - *val est la valeur à contrôler et adapter.
  - valIndex est la position éventuelle de la valeur dans un n-uplet, ou
    -1.
  - Q est la requête pour laquelle la valeur a été lue.
  - data sont des données de paramétrage.
*/

bool IntBoundsChecker(int * val, void * data, qc_info qcInfo)
{
  (void)qcInfo;
  int * bounds = data;
  return bounds[0] <= *val && *val <= bounds[1];
}

int IntBoundsGenerator(void * data, qc_info qcInfo)
{
  (void)qcInfo;
  int * bounds = data;
  return randomu(bounds[3] - bounds[2] + 1) + bounds[2];
}

bool IntBounds2Checker(int * val, void * data, qc_info qcInfo)
{
  struct { int minVal, paramIndex, shift; } * info = data;
  return info->minVal <= *val && *val <= qcInfo.Q->param.i[info->paramIndex] + info->shift;
}

int IntBounds2Generator(void * data, qc_info qcInfo)
{
  struct { int minVal, paramIndex, shift; } * info = data;
  return randomu(qcInfo.Q->param.i[info->paramIndex] + info->shift - info->minVal + 1) + info->minVal;
}

bool NotZeroChecker(int * val, void * data, qc_info qcInfo)
{
  (void)qcInfo;
  int * bounds = data;
  return *val != 0 && bounds[0] <= *val && *val <= bounds[1];
}

int NotZeroGenerator(void * data, qc_info qcInfo)
{
  (void)qcInfo;
  int * bounds = data;
  int result = randomu(bounds[3] - bounds[2]) + bounds[2];
  return result >= 0 ? result + 1 : result;
}

bool VertexNumChecker(int * val, void * data, qc_info qcInfo)
{
  int * queryIndex = data;
  query * subQ = qcInfo.Q->param.Q[*queryIndex];
  return 0 <= *val && (!subQ->initialized || *val < subQ->n);
}

int VertexNumGenerator(void * data, qc_info qcInfo)
{
  int * queryIndex = data;
  query * subQ = qcInfo.Q->param.Q[*queryIndex];
  return randomu(subQ->initialized ? subQ->n : 16);
}

bool VertexNumGroupChecker(int * val, void * data, qc_info qcInfo)
{
  (void)data;
  query * subQ = qcInfo.Q->param.Q[qcInfo.valIndex];
  return 0 <= *val && (!subQ->initialized || *val < subQ->n);
}

int VertexNumGroupGenerator(void * data, qc_info qcInfo)
{
  (void)data;
  query * subQ = qcInfo.Q->param.Q[qcInfo.valIndex];
  return randomu(subQ->initialized ? subQ->n : 16);
}


bool FloatBoundsChecker(double * val, void * data, qc_info qcInfo)
{
  (void)qcInfo;
  double * bounds = data;
  return bounds[0] <= *val && *val <= bounds[1];
}

double FloatBoundsGenerator(void * data, qc_info qcInfo)
{
  (void)qcInfo;
  double * bounds = data;
  return (double)RAND64() / (double)UINT64_MAX * (bounds[3] - bounds[2]) + bounds[2];
}

bool ProbaChecker(double * val, void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  return 0. <= *val && *val <= 1.;
}

double ProbaGenerator(void * data, qc_info qcInfo)
{
  (void)data; (void)qcInfo;
  return (double)RAND64() / (double)UINT64_MAX;
}


void ListValueNameFrom1(char const * format, char buf[], qc_info qcInfo)
{ sprintf(buf, format, qcInfo.tupleIndex + 1, qcInfo.valIndex + 1); }

void ListValueNameFrom0(char const * format, char buf[], qc_info qcInfo)
{ sprintf(buf, format, qcInfo.tupleIndex, qcInfo.valIndex); }

/* Fin des vérificateurs et générateurs */


static void InitQueryXY(query * Q)
/*
  Initialise Q->xy, en prenant la valeur par défaut si disponible.
  Fonction à appeler au besoin, pour les paramètres géométriques.
*/
{
  if (Q->xy != NULL) {
  } else if (default_xy != NULL) {
    Q->xy = clone_query_xy(default_xy, 0);
  } else {
    Q->xy = new_query_xy();
  }
}


/* Fonctions utilitaires */

static void ReadIntVal(query * Q, int_val_info info, int * val)
/* Lit sur la ligne de commande un entier placé dans *val. */
{
  NextArg(info.name, "%d", val);
  if (info.checker != NULL && !info.checker(val, info.data, (qc_info){ -1, -1, Q })) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
  }
}

static int GetListNbVals(query * Q, int_val_info info, int tupleLen)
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
  if (info.checker != NULL && !info.checker(&nbTuples, info.data, (qc_info){ -1, -1, Q })) {
    char nbTuplesStr[32];
    sprintf(nbTuplesStr, "%d", nbTuples);
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, nbTuplesStr);
  }
  ARGS.argi -= nbVals + 1;
  return nbVals;
}

static void AddHypercubeArgs(query * Q, int nb)
/* Ajoute des 2 à Q->param.i. */
{
  size_t i = Q->param.iLen;
  Q->param.iLen += 1 + nb;
  REALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[i] = nb;
  for (int j = 0; j < nb; ++j) {
    ++i;
    Q->param.i[i] = 2;
  }
}

static void PutQueriesInQuery(query * Q, int n, query * Qarray[n])
/* Place les requêtes de Qarray à la fin de Q->param.Q. */
{
  REALLOC(Q->param.Q, Q->param.QLen + n);
  memcpy(Q->param.Q + Q->param.QLen, Qarray, n * sizeof(*Qarray));
  Q->param.QLen += n;
}


/*
  Fonctions pour l'exécution d'une instruction de construction de
  requête décrite par la structure query_param
*/

static void QueryParamGenGroup(query * Q, query_param param)
/*
  Configure la requête pour qu'elle génère un groupe plutôt qu'un seul
  graphe (QP_GEN_GROUP).
*/
{
  (void)param;
  Q->isGroup = true;
}

static void QueryParamDirected(query * Q, query_param param)
/* Rend le graphe orienté et avec boucles par défaut (QP_DIRECTED). */
{
  (void)param;
  Q->directed = true;
  Q->loop = true;
}

static void QueryParamLoop(query * Q, query_param param)
/* Affecte une nouvelle valeur à Q->loop (QP_LOOP). */
{ Q->loop = param.loop; }

static void QueryParamConstInts(query * Q, query_param param)
/* Ajoute des constantes à Q->param.i (QP_CONST_INTS). */
{
  size_t i = Q->param.iLen;
  Q->param.iLen += param.nbCstIntVals;
  REALLOC(Q->param.i, Q->param.iLen);
  for (int j = 0; j < param.nbCstIntVals; ++j) {
    Q->param.i[i] = param.cstIntVals[j];
    ++i;
  }
}

static void QueryParamIntsCL(query * Q, query_param param)
/* Lit un nombre fixe d'entiers sur la ligne de commande (QP_INTS). */
{
  size_t i = Q->param.iLen;
  Q->param.iLen += param.nbIntVals;
  REALLOC(Q->param.i, Q->param.iLen);
  for (int j = 0; j < param.nbIntVals; ++j) {
    ReadIntVal(Q, param.intVals[j], &Q->param.i[i]);
    ++i;
  }
}

static void QueryParamIntsAG(query * Q, query_param param)
/* Génère un nombre fixe d'entiers (QP_INTS). */
{
  size_t i = Q->param.iLen;
  Q->param.iLen += param.nbIntVals;
  REALLOC(Q->param.i, Q->param.iLen);
  for (int j = 0; j < param.nbIntVals; ++j) {
    int_val_info info = param.intVals[j];
    Q->param.i[i] = info.generator(info.data, (qc_info){ -1, -1, Q });
    ++i;
  }
}

static void QueryParamIntModify(query * Q, query_param param)
/* Modifie un entier en utilisant une fonction (QP_INT_MODIFY). */
{ Q->param.i[param.intModify.index] = param.intModify.modify(Q->param.i[param.intModify.index]); }

static void QueryParamIntListCL(query * Q, query_param param)
/*
  Lit une liste de n-uplets d'entiers sur la ligne de commande. Met les
  entiers dans Q->param.i précédés de leur nombre (QP_INT_LIST).
*/
{
  int_list_info info = param.intList;
  bool tuplesParamLen = info.item.tupleLenFromParamI >= 0;
  int tupleLen = tuplesParamLen ? Q->param.i[info.item.tupleLenFromParamI] : info.item.tupleLen;
  int nbVals = GetListNbVals(Q, info.nbItems, tupleLen);
  size_t i = Q->param.iLen;
  Q->param.iLen += nbVals + 1;
  REALLOC(Q->param.i, Q->param.iLen);

  Q->param.i[i] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = j % tupleLen,
      tupleIndex = j / tupleLen,
      valIndex2 = tuplesParamLen ? 0 : valIndex;
    qc_info qcInfo = { tupleIndex, valIndex, Q };
    char valName[32];
    info.item.getName(info.item.vals[valIndex2].name, valName, qcInfo);
    ++i;
    NextArg(valName, "%d", &Q->param.i[i]);
    if (info.item.vals[valIndex2].checker != NULL &&
        !info.item.vals[valIndex2].checker(&Q->param.i[i], info.item.vals[valIndex2].data, qcInfo)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, valName, ARGS.cur);
    }
  }
  int nextValIndex = nbVals % tupleLen;
  if (nextValIndex != 0) {
    char valName[32];
    info.item.getName(info.item.vals[nextValIndex].name, valName, (qc_info){ nbVals / tupleLen, nextValIndex, Q });
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, valName);
  }
  NextArg(".");
  if (info.checker != NULL && !info.checker(Q->param.i + i + 1 - nbVals, (qc_info){ nbVals / tupleLen, tupleLen, Q })) {
    FatalErrorSeeHelp(GGERR_INVALID_LIST_SEE_HELP, ARGS.argi);
  }
}

static void QueryParamIntListAG(query * Q, query_param param)
/*
  Génère une liste de n-uplets d'entiers sur la ligne de commande. Met
  les entiers dans Q->param.i précédés de leur nombre (QP_INT_LIST).
*/
{
  int_list_info info = param.intList;
  bool tuplesParamLen = info.item.tupleLenFromParamI >= 0;
  int tupleLen = tuplesParamLen ? Q->param.i[info.item.tupleLenFromParamI] : info.item.tupleLen;
  int nbTuples = info.nbItems.generator(info.nbItems.data, (qc_info){ -1, -1, Q }),
    nbVals = nbTuples * tupleLen;
  size_t i = Q->param.iLen;
  Q->param.iLen += nbVals + 1;
  REALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[i] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = tuplesParamLen ? 0 : j % tupleLen;
    int_val_info valInfo = info.item.vals[valIndex];
    ++i;
    Q->param.i[i] = valInfo.generator(valInfo.data, (qc_info){ j / tupleLen, j % tupleLen, Q });
  }
}

static void QueryParamHypercubeCL(query * Q, query_param param)
/*
  Lit un entier sur la ligne de commande et le transforme en autant de 2
  (QP_HYPERCUBE).
*/
{
  int_val_info info = param.intVal;
  int nb;
  NextArg(info.name, "%d", &nb);
  if (info.checker != NULL && !info.checker(&nb, info.data, (qc_info){ -1, -1, Q })) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
  }
  AddHypercubeArgs(Q, nb);
}

static void QueryParamHypercubeAG(query * Q, query_param param)
/* Ajoute des 2 à Q->param.i (QP_HYPERCUBE). */
{
  int_val_info info = param.intVal;
  int nb = info.generator(info.data, (qc_info){ -1, -1, Q });
  AddHypercubeArgs(Q, nb);
}

static void QueryParamConstFloats(query * Q, query_param param)
/* Ajoute des constantes à Q->param.d (QP_CONST_FLOATS). */
{
  size_t i = Q->param.dLen;
  Q->param.dLen += param.nbCstFloatVals;
  REALLOC(Q->param.d, Q->param.dLen);
  for (int j = 0; j < param.nbCstFloatVals; ++j) {
    Q->param.d[i] = param.cstFloatVals[j];
    ++i;
  }
}

static void QueryParamFloatsCL(query * Q, query_param param)
/*
  Lit un nombre fixe de flottants sur la ligne de commande (QP_FLOATS).
*/
{
  size_t i = Q->param.dLen;
  Q->param.dLen += param.nbFloatVals;
  REALLOC(Q->param.d, Q->param.dLen);
  for (int j = 0; j < param.nbFloatVals; ++j) {
    float_val_info info = param.floatVals[j];
    NextArg(info.name, "%lf", &Q->param.d[i]);
    if (info.checker != NULL && !info.checker(&Q->param.d[i], info.data, (qc_info){ -1, -1, Q })) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
    }
    ++i;
  }
}

static void QueryParamFloatsAG(query * Q, query_param param)
/*
  Lit un nombre fixe de flottants sur la ligne de commande (QP_FLOATS).
*/
{
  size_t i = Q->param.dLen;
  Q->param.dLen += param.nbFloatVals;
  REALLOC(Q->param.d, Q->param.dLen);
  for (int j = 0; j < param.nbFloatVals; ++j) {
    float_val_info info = param.floatVals[j];
    Q->param.d[i] = info.generator(info.data, (qc_info){ -1, -1, Q });
    ++i;
  }
}

static void QueryParamConstStrings(query * Q, query_param param)
/* Ajoute des constantes à Q->param.s (QP_CONST_STRINGS). */
{
  size_t i = Q->param.sLen;
  Q->param.sLen += param.nbCstStrVals;
  REALLOC(Q->param.s, Q->param.sLen);
  for (int j = 0; j < param.nbCstStrVals; ++j) {
    Q->param.s[i] = StrDup(param.cstStrVals[j]);
    ++i;
  }
}

static void QueryParamStringsCL(query * Q, query_param param)
/*
  Lit un nombre fixe de chaines de caractères sur la ligne de commande
  (QP_STRINGS).
*/
{
  size_t i = Q->param.sLen;
  Q->param.sLen += param.nbStrVals;
  REALLOC(Q->param.s, Q->param.sLen);
  for (int j = 0; j < param.nbStrVals; ++j) {
    str_val_info info = param.strVals[j];
    Q->param.s[i] = StrDup(NextArg(info.name));
    ++i;
  }
}

static void QueryParamStringsAG(query * Q, query_param param)
/*
  Ajoute un nombre fixe de chaines de caractères à Q->param.s
  (QP_STRINGS). En l'occurrence, les chaines aussi sont fixes.
*/
{
  size_t i = Q->param.sLen;
  Q->param.sLen += param.nbStrVals;
  REALLOC(Q->param.s, Q->param.sLen);
  for (int j = 0; j < param.nbStrVals; ++j) {
    str_val_info info = param.strVals[j];
    Q->param.s[i] = StrDup(info.genValue);
    ++i;
  }
}

static void QueryParamStringListCL(query * Q, query_param param)
/*
  Lit une liste de n-uplets de chaines de caractères sur la ligne de
  commande. Les chaines sont mises dans Q->param.s et leur nombre dans
  Q->param.i (QP_STRING_LIST).
*/
{
  str_list_info info = param.strList;
  int nbVals = GetListNbVals(Q, info.nbItems, info.item.tupleLen);
  size_t i = Q->param.sLen;
  Q->param.sLen += nbVals;
  REALLOC(Q->param.s, Q->param.sLen);
  ++Q->param.iLen;
  REALLOC(Q->param.i, Q->param.iLen);

  Q->param.i[Q->param.iLen - 1] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = j % info.item.tupleLen,
      tupleIndex = j / info.item.tupleLen;
    char valName[32];
    info.item.getName(info.item.vals[valIndex].name, valName, (qc_info){ tupleIndex, valIndex, Q });
    Q->param.s[i] = StrDup(NextArg(valName));
    ++i;
  }
  int nextValIndex = nbVals % info.item.tupleLen;
  if (nextValIndex != 0) {
    char valName[32];
    qc_info qcInfo = { nbVals / info.item.tupleLen, nextValIndex, Q };
    info.item.getName(info.item.vals[nextValIndex].name, valName, qcInfo);
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, valName);
  }
  NextArg(".");
}

static void QueryParamStringListAG(query * Q, query_param param)
/*
  Génère une liste de n-uplets de chaines de caractères sur la ligne de
  commande. Met la longueur dans Q->param.i (QP_STRING_LIST). En fait,
  c'est une liste fixe qui est utilisée.
*/
{
  str_list_info info = param.strList;
  int tupleLen = info.item.tupleLen,
    nbTuples = info.nbItems.generator(info.nbItems.data, (qc_info){ -1, -1, Q }),
    nbVals = nbTuples * tupleLen;
  size_t i = Q->param.sLen;
  Q->param.sLen += nbVals;
  REALLOC(Q->param.s, Q->param.sLen);
  ++Q->param.iLen;
  REALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[Q->param.iLen - 1] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    int valIndex = j % tupleLen;
    Q->param.s[i] = StrDup(info.item.vals[valIndex].genValue);
    ++i;
  }
}

static void QueryParamIntSelCL(query * Q, query_param param)
/* Lit un sélecteur d'entiers (QP_INTSEL). */
{ Q->param.sel = new_intsel(NextArg(param.valName)); }

static void QueryParamIntSelAG(query * Q, query_param param)
/* Ajoute un sélecteur d'entiers (QP_INTSEL). */
{
  (void)param;
  Q->param.sel = new_intsel("t");
}

static void QueryParamQueryModify(query * Q, query_param param)
/*
  Exécute une fonction sur la requête, dans le but de la modifier
  arbitrairement (QP_QUERY_MODIFY).
*/
{ param.queryModify.modify(Q, param.queryModify.data); }

static void QueryParamQueryConfigCL(query * Q, query_param param)
/*
  Ajoute une requête particulière, en configurant ses paramètres avec la
  ligne de commande (QP_QUERY_CONFIG).
*/
{
  query * subQ = QueryParamsCommandLine(param.queryConfig);
  PutQueriesInQuery(Q, 1, &subQ);
}

static void QueryParamQueryConfigAG(query * Q, query_param param)
/*
  Ajoute une requête particulière, en configurant ses paramètres avec la
  ligne de commande (QP_QUERY_CONFIG).
*/
{
  query * subQ = QueryParamsAutoGen(param.queryConfig);
  PutQueriesInQuery(Q, 1, &subQ);
}

static void QueryParamQueries(query * Q, query_param param)
/* Prend un nombre fixe de requêtes sur la pile (QP_QUERIES). */
{
  int nbQueries = param.nbQueries;
  if (nbQueries > QSTACK.cur + 1) {
    FatalError(nbQueries == 1 ? GGERR_REQUIRES_GRAPH : GGERR_REQUIRES_MORE_GRAPHS,
      GetCurInstrStr().s, QSTACK.cur, nbQueries);
  }
  PutQueriesInQuery(Q, nbQueries, QSTACK.stack + (QSTACK.cur - nbQueries + 1));
  QSTACK.cur -= nbQueries;
}

static void QueryParamQueryGroup(query * Q, query_param param)
/*
  Prend un groupe de requêtes, ou un nombre maximum de requêtes, sur la
  pile (QP_QUERY_GROUP).
*/
{
  int nbTaken;
  if (HasClosedGroupAtEnd()) {
    --QSTACK.grpCur;
    group_info info = GetCurrentGroupInfo();
    PutQueriesInQuery(Q, info.nbQ, QSTACK.stack + info.firstQ);
    --QSTACK.grpCur;
    QSTACK.cur -= info.nbQ;
    nbTaken = info.nbQ;
  } else {
    int nbAvail = QSTACK.grpCur < 0 ? QSTACK.cur + 1 : QSTACK.cur - QSTACK.groupSeps[QSTACK.grpCur].pos + 1;
    nbTaken = min(nbAvail, param.nbQueries);
    QSTACK.cur -= nbTaken;
    PutQueriesInQuery(Q, nbTaken, QSTACK.stack + QSTACK.cur + 1);
  }
  ++Q->param.iLen;
  REALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[Q->param.iLen - 1] = nbTaken;
}

static void QueryParamVariantCL(query * Q, query_param param)
/*
  Lit éventuellement le nom d'une variante sur la ligne de commande et
  stocke la valeur par défaut ou correspondante dans Q->param.i
  (QP_VARIANT).
*/
{
  ++Q->param.iLen;
  REALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[Q->param.iLen - 1] = 0;
  if (ARGS.argi + 1 >= ARGS.argc) {
    return;
  }
  int index = index_in_str_array(NextArg("variant"), param.variant.names, param.variant.nb);
  if (index >= 0) {
    Q->param.i[Q->param.iLen - 1] = index;
  } else {
    --ARGS.argi;
  }
}

static void QueryParamVariantAG(query * Q, query_param param)
/* Choisit une variante au hasard (QP_VARIANT). */
{
  ++Q->param.iLen;
  REALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[Q->param.iLen - 1] = randomu(param.variant.nb);
}

static void QueryParamRelIntVariantCL(query * Q, query_param param)
/*
  Lit un entier, le stocke et passe la variante à 1 s'il est signé, à 0
  sinon (QP_RELINT_VARIANT).
*/
{
  Q->param.iLen += 2;
  REALLOC(Q->param.i, Q->param.iLen);
  int * val = &Q->param.i[Q->param.iLen - 1];
  ReadIntVal(Q, param.intVal, val);
  Q->param.i[Q->param.iLen - 2] = ARGS.cur[strspn(ARGS.cur, " \t\r\n")] == '+' || *val < 0 ? 1 : 0;
}

static void QueryParamRelIntVariantAG(query * Q, query_param param)
/*
  Stocke un entier et passe la variante à 1 à deux chances sur trois, à
  0 sinon en rendant alors l'entier positif (QP_RELINT_VARIANT).
*/
{
  Q->param.iLen += 2;
  REALLOC(Q->param.i, Q->param.iLen);
  int * val = &Q->param.i[Q->param.iLen - 1];
  int_val_info info = param.intVal;
  *val = info.generator(info.data, (qc_info){ -1, -1, Q });
  int variant = randomu(3) >= 1 ? 1 : 0;
  if (variant == 0) {
    *val = abs(*val);
  }
  Q->param.i[Q->param.iLen - 2] = variant;
}

static void QueryParamXY(query * Q, query_param param)
/*
  Met en place un positionnement des sommets avec un type donné (QP_XY).
*/
{
  (void)param;
  InitQueryXY(Q);
  Q->xy->type = param.xyType;
}

static void QueryParamXYMesh(query * Q, query_param param)
/* Met en place un positionnement des sommets sur filet (QP_XY_MESH). */
{
  InitQueryXY(Q);
  Q->xy->type = param.xyMesh.type;
  Q->xy->width = Q->param.i[param.xyMesh.paramIndex];
  Q->xy->round = param.xyMesh.round;
}


query * QueryParamsCommandLine(query_config conf)
/*
  Prépare la requête correspondant à la configuration fournie et aux
  arguments de la ligne de commande. Le nom du graphe est déjà fixé, on
  ne gère ici que les paramètres.
*/
{
  static void (* applyParam[])(query * Q, query_param param) = {
    [QPARAM_GEN_GROUP] = QueryParamGenGroup,
    [QPARAM_DIRECTED] = QueryParamDirected,
    [QPARAM_LOOP] = QueryParamLoop,
    [QPARAM_CONST_INTS] = QueryParamConstInts,
    [QPARAM_INTS] = QueryParamIntsCL,
    [QPARAM_INT_MODIFY] = QueryParamIntModify,
    [QPARAM_INT_LIST] = QueryParamIntListCL,
    [QPARAM_HYPERCUBE] = QueryParamHypercubeCL,
    [QPARAM_CONST_FLOATS] = QueryParamConstFloats,
    [QPARAM_FLOATS] = QueryParamFloatsCL,
    [QPARAM_CONST_STRINGS] = QueryParamConstStrings,
    [QPARAM_STRINGS] = QueryParamStringsCL,
    [QPARAM_STRING_LIST] = QueryParamStringListCL,
    [QPARAM_INTSEL] = QueryParamIntSelCL,
    [QPARAM_QUERY_MODIFY] = QueryParamQueryModify,
    [QPARAM_QUERY_CONFIG] = QueryParamQueryConfigCL,
    [QPARAM_QUERIES] = QueryParamQueries,
    [QPARAM_QUERY_GROUP] = QueryParamQueryGroup,
    [QPARAM_VARIANT] = QueryParamVariantCL,
    [QPARAM_RELINT_VARIANT] = QueryParamRelIntVariantCL,
    [QPARAM_XY] = QueryParamXY,
    [QPARAM_XY_MESH] = QueryParamXYMesh,
  };
  query * Q = new_query();
  Q->methods = conf.methods;
  for (int i = 0; i < conf.nbParams; ++i) {
    query_param param = conf.params[i];
    applyParam[param.type](Q, param);
  }
  InitQuerySeeds(Q);
  return Q;
}

query * QueryParamsAutoGen(query_config conf)
/*
  Prépare la requête correspondant à la configuration fournie et aux
  arguments de la ligne de commande. Le nom du graphe est déjà fixé, on
  ne gère ici que les paramètres.
*/
{
  static void (* applyParam[])(query * Q, query_param param) = {
    [QPARAM_GEN_GROUP] = QueryParamGenGroup,
    [QPARAM_DIRECTED] = QueryParamDirected,
    [QPARAM_LOOP] = QueryParamLoop,
    [QPARAM_CONST_INTS] = QueryParamConstInts,
    [QPARAM_INTS] = QueryParamIntsAG,
    [QPARAM_INT_MODIFY] = QueryParamIntModify,
    [QPARAM_INT_LIST] = QueryParamIntListAG,
    [QPARAM_HYPERCUBE] = QueryParamHypercubeAG,
    [QPARAM_CONST_FLOATS] = QueryParamConstFloats,
    [QPARAM_FLOATS] = QueryParamFloatsAG,
    [QPARAM_CONST_STRINGS] = QueryParamConstStrings,
    [QPARAM_STRINGS] = QueryParamStringsAG,
    [QPARAM_STRING_LIST] = QueryParamStringListAG,
    [QPARAM_INTSEL] = QueryParamIntSelAG,
    [QPARAM_QUERY_MODIFY] = QueryParamQueryModify,
    [QPARAM_QUERY_CONFIG] = QueryParamQueryConfigAG,
    [QPARAM_QUERIES] = QueryParamQueries,
    [QPARAM_QUERY_GROUP] = QueryParamQueryGroup,
    [QPARAM_VARIANT] = QueryParamVariantAG,
    [QPARAM_RELINT_VARIANT] = QueryParamRelIntVariantAG,
    [QPARAM_XY] = QueryParamXY,
    [QPARAM_XY_MESH] = QueryParamXYMesh,
  };
  query * Q = new_query();
  Q->methods = conf.methods;
  for (int i = 0; i < conf.nbParams; ++i) {
    query_param param = conf.params[i];
    applyParam[param.type](Q, param);
  }
  InitQuerySeeds(Q);
  return Q;
}


query * ParseQueryArgs(int nbConfs, query_config const confs[nbConfs])
/*
  Cherche si l'argument actuel de la ligne de commande correspond à
  l'une des configurations de requête fournies. Si oui, retourne la
  requête préparée avec les arguments suivants.
*/
{
  for (int i = 0; i < nbConfs; ++i) {
    for (int j = 0; j < confs[i].nbNames; ++j) {
      if (ARG_EQ(confs[i].names[j])) {
        return QueryParamsCommandLine(confs[i]);
      }
    }
  }
  return NULL;
}
