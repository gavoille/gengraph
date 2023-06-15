#include "cli_options.h"
#include "settings.h"
#include "query_xy.h"


/* Utilisé en interne par les macros PARAM et PARAM_FIXED */

enum { TYPE_INT, TYPE_DOUBLE, TYPE_BOOL, TYPE_STR };

#define TYPE_VALUE(val) _Generic(val, int: TYPE_INT, double: TYPE_DOUBLE, bool: TYPE_BOOL, cstring: TYPE_STR)

typedef union {
  int i; double d; bool b; cstring s;
} FixedValue;

#define FIXED_VAL(value) \
  _Generic(value, int: (FixedValue){ .i = value }, double: (FixedValue){ .d = value }, bool: (FixedValue){ .b = value })

typedef struct {
  int type;
  union { void * any; int * i; double * d; bool * b; cstring * s; };
  cstring name;
  bool fixed;
  FixedValue val;
} Param;


/* Pour un paramètre à lire depuis la ligne de commande :
   - le pointeur dans lequel mettre la valeur,
   - le nom du paramètre correspondant dans le manuel.
*/
#define PARAM(ptr, name_) { TYPE_VALUE(*ptr), .any = ptr, .name = name_ }

/* Pour une affectation de valeur fixe :
   - le pointeur dans lequel mettre la valeur,
   - la valeur à y mettre.
*/
#define PARAM_FIXED(ptr, value) { TYPE_VALUE(*ptr), .any = ptr, .fixed = true, .val = FIXED_VAL(value) }

// Configuration à appliquer pour une option -xy
typedef struct {
  cstring name;
  int nbParams;
  Param * params;
  int XYtype;
  bool special; // sert surtout comme commentaire
} XYConfig;


static void PutXYConfig(XYConfig conf)
{
  if (conf.XYtype != XY_NONE) {
    SETT.XYtype = conf.XYtype;
  }

  for (int paramNum = 0; paramNum < conf.nbParams; ++paramNum) {
    Param prm = conf.params[paramNum];
    switch (prm.type) {
    case TYPE_INT:
      if (prm.fixed) *prm.i = prm.val.i;
      else NextArg(prm.name, "%d", prm.i);
      break;
    case TYPE_BOOL:
      *prm.b = prm.val.b;
      break;
    case TYPE_DOUBLE:
      if (prm.fixed) *prm.d = prm.val.d;
      else NextArg(prm.name, "%lf", prm.d);
      break;
    case TYPE_STR:
      *prm.s = prm.fixed ? prm.val.s : NextArg(prm.name);
      break;
    }
  }

  if (conf.special) {
    if (streq(conf.name, "round")) {
      SETT.round = min(SETT.round, DBL_DIG);

    } else if (streq(conf.name, "surface")) {
      cstring sig = *conf.params[0].s; // sig = signature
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
        if (g >= SURFACEMAX) FatalError(GGERR_INVALID_XY_SURFACE); // trop grand
        else if (sig[g] == 'b') v = 0;  // border
        else if (sig[g] == 'h') v = 1;  // handle
        else if (sig[g] == 'c') v = -1; // crosscap
        else FatalError(GGERR_INVALID_XY_SURFACE); // caractère non reconnu
        SETT.XYsurface[g] = v;
      }
      if (g % 2 == 1) FatalError(GGERR_INVALID_XY_SURFACE); // problème si g est impaire
      SETT.XYsurfacesize = g;
      SETT.XYpoly = 2 * g; // nombre de côtés du polygone = genre
      SETT.XYratio = 1.; // polygone régulier

    } else {
      DEBUG(
        printf("[DEBUG] Le cas -xy %s est censé avoir des paramètres spéciaux…!!!\n", conf.name);
      );
    }
  }
}


void ParseXYArgs(void)
{
  NextArg("option"); // va sur le paramètre juste après -xy
  CheckHelp(1);

  SETT.pos = true;

  cstring surface;

  #define XY_CONF(name, params, ...) \
    { #name, sizeof((Param[]){ va_args(params) }) / sizeof(Param), (Param[]){ va_args(params) }, __VA_ARGS__ }

  XYConfig const xyConfs[] = {
    // mot-clé de la ligne de commande, liste de paramètres (voir PARAM ci-dessus), type XY correspondant
    XY_CONF(unif, (), XY_UNIF),
    XY_CONF(load, (PARAM(&SETT.fileXY, "fichier")), XY_FILE),
    XY_CONF(noise, (PARAM(&SETT.XYnoiser, "r"), PARAM(&SETT.XYnoisep, "p"))),
    XY_CONF(box, (PARAM(&SETT.boxX, "a"), PARAM(&SETT.boxY, "b"))),
    XY_CONF(seed, (PARAM(&SETT.XYseedk, "k"), PARAM(&SETT.XYpower, "p")), XY_PLAW),
    XY_CONF(hyper, (PARAM(&SETT.XYpower, "p")), XY_HYPER),
    XY_CONF(round, (PARAM(&SETT.round, "p")), .special = true), 
    XY_CONF(mesh, (PARAM_FIXED(&SETT.round, 0), // à priori coordonnées entières dans ce cas
        PARAM(&SETT.Xmesh, "x"), PARAM(&SETT.Ymesh, "y")), XY_MESH),
    XY_CONF(grid, (PARAM(&SETT.XYgrid, "p"))),
    XY_CONF(ratio, (PARAM(&SETT.XYratio, "r"))),
    XY_CONF(vsize, (PARAM(&SETT.XYvsize, "f"))),
    XY_CONF(polygon, (PARAM(&SETT.XYpoly, "p")), XY_RPOLY),
    XY_CONF(surface, (PARAM(&surface, "s"), PARAM_FIXED(&SETT.XYratio, 1.)), XY_RPOLY, .special = true),
    XY_CONF(zero, (PARAM_FIXED(&SETT.XYzero, true))),
    XY_CONF(border, (PARAM_FIXED(&SETT.XYborder, true))),
    XY_CONF(permutation, (PARAM_FIXED(&SETT.round, 0)), // à priori coordonnées entières dans ce cas
        XY_PERM),
    XY_CONF(circle, (), XY_CIRCLE),
    XY_CONF(cycle, (), XY_CYCLE),
    XY_CONF(disk, (), XY_DISK),
    XY_CONF(convex, (), XY_CONVEX),
    XY_CONF(convex2, (), XY_CONVEX2),
    XY_CONF(unique, (PARAM_FIXED(&SETT.XYunique, true))),
  };

  for (int xyNum = 0; xyNum < ARRAY_SIZE(xyConfs); ++xyNum) {
    if (streq(CLI.curArg, xyConfs[xyNum].name)) {
      PutXYConfig(xyConfs[xyNum]);
      return;
    }
  }

  FatalError(GGERR_UNKNOWN_PARAMETER, "-xy", CLI.curArg); // l'option après -xy n'a pas été trouvée
}
