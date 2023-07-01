#include "cli_options.h"
#include "settings.h"
#include "query_xy.h"


/* Utilisé en interne par les macros PARAM et PARAM_FIXED */

enum { TYPE_INT, TYPE_DOUBLE, TYPE_BOOL, TYPE_STR };

#define TYPE_VALUE(val) _Generic(val, int: TYPE_INT, double: TYPE_DOUBLE, cstring: TYPE_STR)

typedef struct {
  int type;
  union { void * any; int * i; double * d; cstring * s; };
  cstring name;
} Param;


/*
  Macro pour un paramètre à lire depuis la ligne de commande.
  - ptr = pointeur dans lequel mettre la valeur
  - name_ = le nom du paramètre correspondant dans le manuel (pour NextArg())
*/
#define PARAM(ptr, name_) { TYPE_VALUE(*ptr), .any = ptr, .name = name_ }

// Configuration à appliquer pour une option -xy (similaire à GraphConfig dans cli_graphs.c)
typedef struct {
  int XYtype;
  int nbParams;
  Param * params;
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
      NextArg(prm.name, "%d", prm.i);
      break;
    case TYPE_DOUBLE:
      NextArg(prm.name, "%lf", prm.d);
      break;
    case TYPE_STR:
      *prm.s = NextArg(prm.name);
      break;
    }
  }
}


void ParseXYArgs(void)
{
  NextArg("option"); // va sur le paramètre juste après -xy
  CheckHelp(1);

  SETT.pos = true;

  cstring surface;

  /*
    - name = mot-clé de la ligne de commande
    - type = type XY correspondant (éventuellement rien)
    - params = liste de paramètres (voir PARAM ci-dessus)
    - ... = instructions supplémentaires
  */
  #define XY_CONF(name, type, params, ...) \
    CASE_ARG(#name) { \
      XYConfig conf = { \
        (int[1]){ type }[0], \
        sizeof((Param[]){ va_args(params) }) / sizeof(Param), (Param[]){ va_args(params) }, \
      }; \
      PutXYConfig(conf); \
      __VA_ARGS__ \
    }

  if (false);

  XY_CONF(unif, XY_UNIF, ())
  XY_CONF(load, XY_FILE, (PARAM(&SETT.fileXY, "fichier")))
  XY_CONF(noise, , (PARAM(&SETT.XYnoiser, "r"), PARAM(&SETT.XYnoisep, "p")))
  XY_CONF(box, , (PARAM(&SETT.boxX, "a"), PARAM(&SETT.boxY, "b")))
  XY_CONF(seed, XY_PLAW, (PARAM(&SETT.XYseedk, "k"), PARAM(&SETT.XYpower, "p")))
  XY_CONF(hyper, XY_HYPER, (PARAM(&SETT.XYpower, "p")))
  XY_CONF(round, , (PARAM(&SETT.round, "p")), {
      SETT.round = min(SETT.round, DBL_DIG);
    })
  XY_CONF(mesh, XY_MESH, (PARAM(&SETT.Xmesh, "x"), PARAM(&SETT.Ymesh, "y")), {
      SETT.round = 0; // à priori coordonnées entières dans ce cas
    })
  XY_CONF(grid, , (PARAM(&SETT.XYgrid, "p")))
  XY_CONF(ratio, , (PARAM(&SETT.XYratio, "r")))
  XY_CONF(vsize, , (PARAM(&SETT.XYvsize, "f")))
  XY_CONF(polygon, XY_RPOLY, (PARAM(&SETT.XYpoly, "p")))
  XY_CONF(surface, XY_RPOLY, (PARAM(&surface, "s")), {
      SETT.XYratio = 1.;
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
    })
  XY_CONF(zero, , (), { SETT.XYzero = true; })
  XY_CONF(border, , (), { SETT.XYborder = true; })
  XY_CONF(permutation, XY_PERM, (), {
      SETT.round = 0; // à priori coordonnées entières dans ce cas
    })
  XY_CONF(circle, XY_CIRCLE, ())
  XY_CONF(cycle, XY_CYCLE, ())
  XY_CONF(disk, XY_DISK, ())
  XY_CONF(convex, XY_CONVEX, ())
  XY_CONF(convex2, XY_CONVEX2, ())
  XY_CONF(unique, , (), { SETT.XYunique = true; })

  else {
    FatalError(GGERR_UNKNOWN_PARAMETER, "-xy", CLI.curArg); // l'option après -xy n'a pas été trouvée
  }
}
