#include "configs.h"
#include "../util.h"
#include "../args/args.h"


query * CommandData2Query(command_data * C, bool inheritedSeed)
/*
  Crée et renvoie la requête correspondant aux données de commande
  fournies. Après l'appel, C est invalidée et ne doit plus être
  utilisée.

  "inheritedSeed" indique si la graine du générateur d'aléatoire est
  héritée, ou si la requête doit avoir sa propre graine, qui est alors
  générée par cette fonction (par l'appel InitQuerySeeds(Q)).
*/
{
  query * Q = new_query();

  Q->methods = C->queryMethods;
  Q->directed = C->directed;
  Q->loop = C->loop;
  Q->isGroup = C->isGroup;
  if (C->xyCmd.type != XY_NONE) {
    Q->xy = new_query_xy(Q);
    Q->xy->xyMain = C->xyCmd;
    if (C->norm != NORM_FAIL) {
      Q->xy->norm = C->norm;
    }
  }

  dynarr_shrink(&C->param.i);
  Q->param.i = C->param.i.data;
  Q->param.iLen = C->param.i.len;
  dynarr_shrink(&C->param.d);
  Q->param.d = C->param.d.data;
  Q->param.dLen = C->param.d.len;
  dynarr_shrink(&C->param.s);
  Q->param.s = C->param.s.data;
  Q->param.sLen = C->param.s.len;
  dynarr_shrink(&C->param.Q);
  Q->param.Q = C->param.Q.data;
  Q->param.QLen = C->param.Q.len;
  Q->param.sel = C->param.sel;

  if (!inheritedSeed) {
    InitQuerySeeds(Q);
  }

  return Q;
}


static query * ParseQueryArgs(size_t nbConfs, command_config const confs[nbConfs])
/*
  Cherche si l'argument actuel de la ligne de commande correspond à
  l'une des configurations de requête fournies. Si oui, retourne la
  requête préparée avec les arguments suivants.
*/
{
  for (size_t i = 0; i < nbConfs; ++i) {
    for (int j = 0; j < confs[i].nbNames; ++j) {
      if (ARG_EQ(confs[i].names[j])) {
        command_data C = (HasThisNextArg("autogen") ? CommandParamsAutoGen : CommandParamsCommandLine)(confs[i]);
        return CommandData2Query(&C, false);
      }
    }
  }
  return NULL;
}


query * ParseGraphArgs(void)
/*
  Renvoie la requête de graphe correspondant aux arguments de la ligne
  de commande.
*/
{
  query * Q = ParseAlkaneArgs();
  if (Q != NULL) {
    return Q;
  }

  Q = ParseQueryArgs(NB_BASE_GRAPHS, BASE_GRAPHS);
  if (Q != NULL) {
    return Q;
  }

  return ParseQueryArgs(NB_COMPOUND_GRAPHS, COMPOUND_GRAPHS);
}


query * ParseOperationArgs(void)
/*
  Renvoie l'opération correspondant aux arguments de la ligne de
  commande.
*/
{
  NextArg("opération"); // va sur l'argument juste après -op
  if (CheckHelp(1)) {
    longjmp(ARGS.backToParsing, 1);
  }

  return ParseQueryArgs(NB_OPS, OPS);
}
