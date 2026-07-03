#include "args_query.h"
#include "args.h"
#include "util.h"
#include <gengraph/xy.h>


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
  return randomu(bounds[1] - bounds[0] + 1) + bounds[0];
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


void IntListItemNameFrom1(int i, query * Q, char const * format, void * data, char buf[])
{
  (void)Q; (void)data;
  sprintf(buf, format, i + 1);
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


static void QueryParamConstIntsCL(query * Q, query_param param)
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
  int nbVals = 0;
  while (strcmp(NextArg("."), ".") != 0) {
    ++nbVals;
  }
  size_t i = Q->param.iLen;
  Q->param.iLen += nbVals;
  REALLOC(Q->param.i, Q->param.iLen);
  int_list_info info = param.intList;
  for (int j = 0; j < nbVals; ++j) {
    char valName[32];
    info.getName(j, Q, info.getNameFormat, info.data, valName);
    NextArg(valName, "%d", &Q->param.i[i]);
    if (info.checker != NULL && !info.checker(&Q->param.i[i], j, Q, info.data)) {
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, valName, ARGS.cur);
    }
    ++i;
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

static void QueryParamXYDflCL(query * Q, query_param param)
/* Met en place un positionnement des sommets par défaut. */
{
  (void)param;
  InitQueryXY(Q);
}

static void QueryParamXYMeshCL(query * Q, query_param param)
/*
  Met en place un positionnement des sommets sur filet avec largeur
  verticale.
*/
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
    [QPARAM_CONST_INTS] = &QueryParamConstIntsCL,
    [QPARAM_INTS] = &QueryParamIntsCL,
    [QPARAM_INT_LIST] = &QueryParamIntListCL,
    [QPARAM_FLOATS] = &QueryParamFloatsCL,
    [QPARAM_XY_DFL] = &QueryParamXYDflCL,
    [QPARAM_XY_MESH] = &QueryParamXYMeshCL,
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
