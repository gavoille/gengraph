#include "cli.h"
#include "settings.h"


enum { TYPE_INT, TYPE_DOUBLE, TYPE_BOOL, TYPE_STR };

#define TYPE_VALUE(val) _Generic(val, int: TYPE_INT, double: TYPE_DOUBLE, bool: TYPE_BOOL, cstring: TYPE_STR)

typedef union {
  int i; double d; bool b;
} FixedValue;

#define FIXED_VAL(value) \
  _Generic(value, int: (FixedValue){ .i = value }, double: (FixedValue){ .d = value }, bool: (FixedValue){ .b = value })

typedef struct {
  int type;
  union { void * any; int * i; double * d; bool * b; cstring * s; };
  bool fixed;
  FixedValue val;
} Param;

#define PARAM(ptr) { TYPE_VALUE(*ptr), .any = ptr }
#define PARAM_FIXED(ptr, value) { TYPE_VALUE(*ptr), .any = ptr, .fixed = true, .val = FIXED_VAL(value) }

typedef struct {
  cstring name;
  int nbParams;
  Param * params;
  int XYtype;
  bool special; // sert surtout comme commentaire
} XYParams;


static int PutXYParams(XYParams par, int argNum)
{
  if (par.XYtype != XY_NONE) {
    SETT.XYtype = par.XYtype;
  }

  for (int paramNum = 0; paramNum < par.nbParams; ++paramNum) {
    Param prm = par.params[paramNum];
    switch (prm.type) {
    case TYPE_INT:
      *prm.i = prm.fixed ? prm.val.i : atoi(NextArg(&argNum));
      break;
    case TYPE_BOOL:
      *prm.b = prm.val.b;
      break;
    case TYPE_DOUBLE:
      *prm.d = atof(NextArg(&argNum));
      break;
    case TYPE_STR:
      *prm.s = NextArg(&argNum);
      break;
    }
  }

  if (par.special) {
    if (streq(par.name, "round")) {
      SETT.round = min(SETT.round, DBL_DIG);

    } else if (streq(par.name, "surface")) {
      cstring sig = *par.params[0].s; // sig = signature
      cstring const aliases[][2] = {
          { "square", "bb" }, { "plane", "bb" }, { "cylinder", "hb" }, { "mobius", "cb" },
          { "torus", "hh" }, { "klein", "ch" }, { "projective", "cc" },
        };
      for (int aliasNum = 0; aliasNum < ARRAY_SIZE(aliases); ++aliasNum) {
        if (streq(sig, aliases[aliasNum][0])) {
          sig = aliases[aliasNum][1];
          break;
        }
      }
      int g, v; // g = taille de la signature
      for (g = 0; sig[g] != '\0'; ++g) {
        if (g >= SURFACEMAX) FatalError(45); // trop grand
        else if (sig[g] == 'b') v = 0;  // border
        else if (sig[g] == 'h') v = 1;  // handle
        else if (sig[g] == 'c') v = -1; // crosscap
        else FatalError(45); // caractère non reconnu
        SETT.XYsurface[g] = v;
      }
      if (g % 2 == 1) FatalError(45); // problème si g est impaire
      SETT.XYsurfacesize = g;
      SETT.XYpoly = 2 * g; // nombre de cotés du polygone = genre
      SETT.XYratio = 1.; // polygone régulier

    } else {
      DEBUG(
        printf("[DEBUG] Le cas -xy %s est censé avoir des paramètres spéciaux…!!!\n", par.name);
      );
    }
  }

  return argNum;
}


int ParseXYArgs(int argNum)
{
  NextArg(&argNum);
  CheckHelp(argNum + 1);

  SETT.pos = true;

  cstring surface;

  #define XY_PARAMS(name, params, ...) \
    { #name, ARRAY_SIZE((Param[]){ va_args(params) }), (Param[]){ va_args(params) }, __VA_ARGS__ }

  XYParams const xyPar[] = {
    XY_PARAMS(unif, (), XY_UNIF),
    XY_PARAMS(load, (PARAM(&SETT.fileXY)), XY_FILE),
    XY_PARAMS(noise, (PARAM(&SETT.XYnoiser), PARAM(&SETT.XYnoisep))),
    XY_PARAMS(box, (PARAM(&SETT.boxX), PARAM(&SETT.boxY))),
    XY_PARAMS(seed, (PARAM(&SETT.XYseedk), PARAM(&SETT.XYpower)), XY_PLAW),
    XY_PARAMS(hyper, (PARAM(&SETT.XYpower)), XY_HYPER),
    XY_PARAMS(round, (PARAM(&SETT.round)), .special = true), 
    XY_PARAMS(mesh, (PARAM_FIXED(&SETT.round, 0), // à priori coordonnées entières dans ce cas
        PARAM(&SETT.Xmesh), PARAM(&SETT.Ymesh)), XY_MESH),
    XY_PARAMS(grid, (PARAM(&SETT.XYgrid))),
    XY_PARAMS(ratio, (PARAM(&SETT.XYratio))),
    XY_PARAMS(vsize, (PARAM(&SETT.XYvsize))),
    XY_PARAMS(polygon, (PARAM(&SETT.XYpoly)), XY_RPOLY),
    XY_PARAMS(surface, (PARAM(&surface), PARAM_FIXED(&SETT.XYratio, 1.)), XY_RPOLY, .special = true),
    XY_PARAMS(zero, (PARAM_FIXED(&SETT.XYzero, true))),
    XY_PARAMS(border, (PARAM_FIXED(&SETT.XYborder, true))),
    XY_PARAMS(permutation, (PARAM_FIXED(&SETT.round, 0)), // à priori coordonnées entières dans ce cas
        XY_PERM),
    XY_PARAMS(circle, (), XY_CIRCLE),
    XY_PARAMS(cycle, (), XY_CYCLE),
    XY_PARAMS(disk, (), XY_DISK),
    XY_PARAMS(convex, (), XY_CONVEX),
    XY_PARAMS(convex2, (), XY_CONVEX2),
    XY_PARAMS(unique, (PARAM_FIXED(&SETT.XYunique, true))),
  };

  for (int xyNum = 0; xyNum < ARRAY_SIZE(xyPar); ++xyNum) {
    if (streq(CLI.argv[argNum], xyPar[xyNum].name)) {
      return PutXYParams(xyPar[xyNum], argNum);
    }
  }

  FatalError(1); // l'option après -xy n'a pas été trouvée
  return argNum;
}
