#include "args_query.h"
#include "args.h"
#include "util.h"
#include <gengraph/xy.h>


/* Vérificateurs et générateurs pour les structures *_info */

bool IntBoundsChecker(int * val, int i, query * Q, void * data)
{
  (void)i; (void)Q;
  int * bounds = data;
  return bounds[0] <= *val && *val <= bounds[1];
}

int IntBoundsGenerator(int i, query * Q, void * data)
{
  (void)i; (void)Q;
  int * bounds = data;
  return randomu(bounds[3] - bounds[2] + 1) + bounds[2];
}

bool IntBoundsChecker2(int * val, int i, query * Q, void * data)
{
  (void)i; (void)Q;
  struct { int minVal, paramIndex, shift; } * info = data;
  return info->minVal <= *val && *val <= Q->param.i[info->paramIndex] + info->shift;
}

int IntBoundsGenerator2(int i, query * Q, void * data)
{
  (void)i; (void)Q;
  struct { int minVal, paramIndex, shift; } * info = data;
  return randomu(Q->param.i[info->paramIndex] + info->shift - info->minVal + 1) + info->minVal;
}


void IntListItemNameFrom1(int i, query * Q, char const * format, char buf[])
{
  (void)Q;

  // format peut contenir plusieurs variables, par exemple "d_%d v_%d"
  int nbTokens = 1;
  for (int j = 0; format[j] != '\0'; ++j) {
    if (format[j] == ' ') {
      ++nbTokens;
    }
  }
  int tokenIndex = i % nbTokens, indexInList = i / nbTokens;

  char const * tokenBeg = format;
  for (int j = 0; j < tokenIndex; ++j) {
    tokenBeg = strchr(tokenBeg, ' ') + 1;
  }

  if (tokenIndex == nbTokens - 1) {
    sprintf(buf, tokenBeg, indexInList + 1);
  } else {
    char const * tokenEnd = strchr(tokenBeg, ' ');
    char subFormat[tokenEnd - tokenBeg + 1];
    sprintf(subFormat, "%.*s", (int)(tokenEnd - tokenBeg), tokenBeg);
    sprintf(buf, subFormat, indexInList + 1);
  }
}


bool FloatBoundsChecker(double * val, int i, query * Q, void * data)
{
  (void)i; (void)Q;
  double * bounds = data;
  return bounds[0] <= *val && *val <= bounds[1];
}

double FloatBoundsGenerator(int i, query * Q, void * data)
{
  (void)i; (void)Q;
  double * bounds = data;
  return (double)RAND64() / UINT64_MAX * (bounds[3] - bounds[2]) + bounds[2];
}

bool ProbaChecker(double * val, int i, query * Q, void * data)
{
  (void)i; (void)Q; (void)data;
  return 0. <= *val && *val <= 1.;
}

double ProbaGenerator(int i, query * Q, void * data)
{
  (void)i; (void)Q; (void)data;
  return (double)RAND64() / UINT64_MAX;
}


static void InitQueryXY(query * Q)
{
  if (Q->xy != NULL) {
  } else if (default_xy != NULL) {
    Q->xy = clone_query_xy(default_xy, 0);
  } else {
    Q->xy = new_query_xy();
  }
}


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
    int_val_info info = param.intVals[j];
    NextArg(info.name, "%d", &Q->param.i[i]);
    if (info.checker != NULL && !info.checker(&Q->param.i[i], -1, Q, info.data)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
    }
    ++i;
  }
}

static void QueryParamIntListCL(query * Q, query_param param)
/* Lit une liste d'entiers sur la ligne de commande (QP_INT_LIST). */
{
  int_list_info info = param.intList;

  // getNameFormat peut contenir plusieurs variables, par exemple "d_%d v_%d"
  int nbTokens = 1;
  for (int i = 0; info.item.getNameFormat[i] != 0; ++i) {
    if (info.item.getNameFormat[i] == ' ') {
      ++nbTokens;
    }
  }

  int nbVals = 0;
  while (strcmp(NextArg("."), ".") != 0) {
    ++nbVals;
  }
  if (info.nbVals.checker != NULL && !info.nbVals.checker(&nbVals, -1, Q, info.nbVals.data)) {
    char nbValsStr[32];
    sprintf(nbValsStr, "%d", nbVals);
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.nbVals.name, nbValsStr);
  }
  ARGS.argi -= nbVals + 1;
  size_t i = Q->param.iLen;
  Q->param.iLen += nbVals + 1;
  REALLOC(Q->param.i, Q->param.iLen);

  Q->param.i[i] = nbVals;
  for (int j = 0; j < nbVals; ++j) {
    char valName[32];
    info.item.getName(j, Q, info.item.getNameFormat, valName);
    ++i;
    NextArg(valName, "%d", &Q->param.i[i]);
    if (info.item.checker != NULL && !info.item.checker(&Q->param.i[i], j, Q, info.item.data)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, valName, ARGS.cur);
    }
  }
  if (nbVals % nbTokens != 0) {
    char valName[32];
    info.item.getName(nbVals, Q, info.item.getNameFormat, valName);
    FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, valName);
  }
  NextArg(".");
}

static void QueryParamHypercubeCL(query * Q, query_param param)
/*
  Lit un entier sur la ligne de commande et le transforme en autant de 2
  (QP_HYPERCUBE).
*/
{
  int_val_info info = param.intVals[0];
  int nb;
  NextArg(info.name, "%d", &nb);
  if (info.checker != NULL && !info.checker(&nb, -1, Q, info.data)) {
    FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
  }

  size_t i = Q->param.iLen;
  Q->param.iLen += 1 + nb;
  REALLOC(Q->param.i, Q->param.iLen);
  Q->param.i[i] = nb;
  for (int j = 0; j < nb; ++j) {
    ++i;
    Q->param.i[i] = 2;
  }
}

static void QueryParamFloatsCL(query * Q, query_param param)
/*
  Lit un nombre fixe de flottants sur la ligne de commande (QP_FLOATS).
*/
{
  size_t i = Q->param.iLen;
  Q->param.dLen += param.nbFloatVals;
  REALLOC(Q->param.d, Q->param.dLen);
  for (int j = 0; j < param.nbFloatVals; ++j) {
    float_val_info info = param.floatVals[j];
    NextArg(info.name, "%lf", &Q->param.d[i]);
    if (info.checker != NULL && !info.checker(&Q->param.d[i], -1, Q, info.data)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, info.name, ARGS.cur);
    }
    ++i;
  }
}

static void QueryParamStringsCL(query * Q, query_param param)
/*
  Lit un nombre fixe de chaine de caractères sur la ligne de commande
  (QP_STRINGS).
*/
{
  size_t i = Q->param.sLen;
  Q->param.sLen += param.nbStrVals;
  REALLOC(Q->param.s, Q->param.sLen);
  for (int j = 0; j < param.nbStrVals; ++j) {
    str_val_info info = param.strVals[i];
    Q->param.s[i] = StrDup(NextArg(info.name));
    ++i;
  }
}

static void QueryParamVariantCL(query * Q, query_param param)
/*
  Lit le nom d'une variante sur la ligne de commande et stocke la valeur
  correspondante dans Q->variant (QP_VARIANT).
*/
{
  if (ARGS.argi + 1 >= ARGS.argc) {
    return;
  }
  int index = index_in_str_array(NextArg("variant"), param.variant.names, param.variant.nb);
  if (index >= 0) {
    Q->variant = index;
  } else {
    --ARGS.argi;
  }
}

static void QueryParamLoop(query * Q, query_param param)
/* Affecte une nouvelle valeur à Q->loop. */
{ Q->loop = param.loop; }

static void QueryParamXYDfl(query * Q, query_param param)
/* Met en place un positionnement des sommets par défaut (QP_XY_DFL). */
{
  (void)param;
  InitQueryXY(Q);
}

static void QueryParamXYMesh(query * Q, query_param param)
/* Met en place un positionnement des sommets sur filet (QP_XY_MESH). */
{
  InitQueryXY(Q);
  Q->xy->type = param.xyMesh.type;
  Q->xy->mesh = Q->param.i[param.xyMesh.paramIndex];
  Q->xy->round = param.xyMesh.round;
}


static query * QueryParamsCommandLine(query_config conf)
/*
  Prépare la requête correspondant à la configuration fournie et aux
  arguments de la ligne de commande. Le nom du graphe est déjà fixé, on
  ne gère ici que les paramètres.
*/
{
  static void (* applyParam[])(query * Q, query_param param) = {
    [QPARAM_CONST_INTS] = QueryParamConstInts,
    [QPARAM_INTS] = QueryParamIntsCL,
    [QPARAM_INT_LIST] = QueryParamIntListCL,
    [QPARAM_HYPERCUBE] = QueryParamHypercubeCL,
    [QPARAM_FLOATS] = QueryParamFloatsCL,
    [QPARAM_STRINGS] = QueryParamStringsCL,
    [QPARAM_VARIANT] = QueryParamVariantCL,
    [QPARAM_LOOP] = QueryParamLoop,
    [QPARAM_XY_DFL] = QueryParamXYDfl,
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
