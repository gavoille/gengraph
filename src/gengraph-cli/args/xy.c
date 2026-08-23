#include "args.h"
#include <gengraph/xy.h>
#include <gengraph/graph.h>
#include <gengraph/query.h>


// Utilisé en interne par la macro PARAM

enum { TYPE_INT, TYPE_DOUBLE, TYPE_BOOL, TYPE_STR };

#define TYPE_VALUE(val) _Generic(val, int: TYPE_INT, double: TYPE_DOUBLE, cstring: TYPE_STR)

typedef struct {
  int type; // type de l'énumération ci-dessus
  size_t fieldOffset; // position du champ dans la structure query_xy
  cstring name; // nom à indiquer à l'utilisateur si le paramètre est manquant
} Param;

/*
  Macro pour un paramètre à lire depuis la ligne de commande.
  - field = nom du champ de xy dans lequel mettre la valeur
  - name_ = le nom du paramètre correspondant dans le manuel (pour NextArg())
*/
#define PARAM(field, name_) { TYPE_VALUE(Q->xy->field), offsetof(query_xy, field), .name = name_ }

// Configuration à appliquer pour une option -xy (similaire à GraphConfig dans args_graphs.c)
typedef struct {
  int xyType;
  int nbParams;
  Param * params;
} XYConfig;


static void PutXYConfig(query * Q, XYConfig conf)
/* Met en place les données d'une option -xy à partir de la configuration conf. */
{
  if (Q->xy == NULL) {
    Q->xy = new_query_xy();
  }
  if (conf.xyType != XY_NONE) {
    Q->xy->type = conf.xyType;
  }

  for (int paramNum = 0; paramNum < conf.nbParams; ++paramNum) {
    Param prm = conf.params[paramNum];
    union { void * any; int * i; double * d; cstring * s; } ptr = { (char *)Q->xy + prm.fieldOffset };
    switch (prm.type) {
    case TYPE_INT:
      NextArg(prm.name, "%d", ptr.i);
      break;
    case TYPE_DOUBLE:
      NextArg(prm.name, "%lf", ptr.d);
      break;
    case TYPE_STR:
      *ptr.s = NextArg(prm.name);
      break;
    }
  }
}


void ParseXYArgs(void)
/*
  Fait un switch sur l'argument de la ligne de commande suivant -xy
  pour choisir la configuration à appliquer. ARGS.argi doit être sur
  "-xy" quand cette fonction est appelée.
*/
{
  NextArg("option"); // va sur le paramètre juste après -xy
  if (CheckHelp(1)) {
    return;
  }

  query * Q = GetLastQNonInit(false);

  /*
    - name = mot-clé de la ligne de commande
    - type = type XY correspondant (éventuellement rien)
    - params = liste de paramètres (voir PARAM() ci-dessus)
    - ... = instructions supplémentaires
  */
  #define XY_CONFIG(name, type, params, ...) \
    if (ARG_EQ(#name)) { \
      XYConfig conf = { \
        (int[1]){ type }[0], \
        lit_array_len(Param, { va_args(params) }), (Param[]){ va_args(params) }, \
      }; \
      PutXYConfig(Q, conf); \
      __VA_ARGS__ \
      return; \
    }

  XY_CONFIG(unif, XY_UNIF, ())
  XY_CONFIG(load, XY_FILE, (PARAM(file, "fichier")))
  XY_CONFIG(noise, , (PARAM(noise.r, "r"), PARAM(noise.p, "p")))
  XY_CONFIG(box, , (PARAM(bbox.xMax, "w"), PARAM(bbox.yMax, "h")), {
      Q->xy->customBox = true;
    })
  XY_CONFIG(seed, XY_SEED, (PARAM(seed.k, "k"), PARAM(power, "p")), {
      if (Q->xy->seed.k <= 0) {
        FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "k", "", GetCurInstrStr().s, Q->xy->seed.k);
      }
    })
  XY_CONFIG(hyper, XY_HYPER, (PARAM(power, "p")))
  XY_CONFIG(round, , (PARAM(round, "p")), {
      Q->xy->round = min(Q->xy->round, DBL_DIG);
    })
  XY_CONFIG(mesh-x, XY_MESH_X, (PARAM(width, "x")), {
      if (Q->xy->width <= 0) {
        FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "x", "", GetCurInstrStr().s, Q->xy->width);
      }
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(mesh-y, XY_MESH_Y, (PARAM(width, "y")), {
      if (Q->xy->width <= 0) {
        FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "y", "", GetCurInstrStr().s, Q->xy->width);
      }
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(hexa-x, XY_HEXA_X, (PARAM(width, "x")), {
      if (Q->xy->width <= 0) {
        FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "x", "", GetCurInstrStr().s, Q->xy->width);
      }
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(hexa-y, XY_HEXA_Y, (PARAM(width, "y")), {
      if (Q->xy->width <= 0) {
        FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "y", "", GetCurInstrStr().s, Q->xy->width);
      }
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(bricks-x, XY_BRICKS_X, (PARAM(width, "x")), {
      if (Q->xy->width <= 0) {
        FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "x", "", GetCurInstrStr().s, Q->xy->width);
      }
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(bricks-y, XY_BRICKS_Y, (PARAM(width, "y")), {
      if (Q->xy->width <= 0) {
        FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "y", "", GetCurInstrStr().s, Q->xy->width);
      }
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(mesh, XY_MESH, (), {
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(ratio, , (PARAM(ratio, "r")), {
      if (Q->xy->ratio <= 0.) {
        FatalError(GGERR_FLOAT_NEGATIVE_OR_ZERO, "r", "", GetCurInstrStr().s, Q->xy->ratio);
      }
    })
  XY_CONFIG(polygon, XY_RPOLY, (PARAM(poly, "p")))
  XY_CONFIG(surface, XY_RPOLY, (), {
      cstring sig = NextArg("s"); // sig = signature
      Q->xy->ratio = 1.;
      cstring const aliases[][2] = {
          { "square", "bb" }, { "plane", "bb" }, { "cylinder", "hb" }, { "mobius", "cb" },
          { "torus", "hh" }, { "klein", "ch" }, { "projective", "cc" },
        };
      for (size_t aliasNum = 0; aliasNum < array_len(aliases); ++aliasNum) {
        if (strcmp(sig, aliases[aliasNum][0]) == 0) {
          sig = aliases[aliasNum][1];
          break;
        }
      }
      int g; // taille de la signature
      for (g = 0; sig[g] != '\0'; ++g) {
        int v;
        if (g >= SURFACE_MAX) FatalError(GGERR_INVALID_XY_SURFACE); // trop grand
        else if (sig[g] == 'b') v = 0;  // border
        else if (sig[g] == 'h') v = 1;  // handle
        else if (sig[g] == 'c') v = -1; // crosscap
        else FatalError(GGERR_INVALID_XY_SURFACE); // caractère non reconnu
        Q->xy->surface.sig[g] = v;
      }
      if (g % 2 == 1) FatalError(GGERR_INVALID_XY_SURFACE); // problème si g est impaire
      Q->xy->surface.size = g;
      Q->xy->poly = 2 * g; // nombre de côtés du polygone = genre
      Q->xy->ratio = 1.; // polygone régulier
    })
  XY_CONFIG(permutation, XY_PERM, (), {
      Q->xy->round = 0; // a priori coordonnées entières dans ce cas
    })
  XY_CONFIG(circle, XY_CIRCLE, ())
  XY_CONFIG(cycle, XY_CYCLE, ())
  XY_CONFIG(disk, XY_DISK, ())
  XY_CONFIG(convex, XY_CONVEX, ())
  XY_CONFIG(convex2, XY_CONVEX2, ())
  XY_CONFIG(unique, , (), { Q->xy->unique = true; })
  if (ARG_EQ("tree")) {
    if (QSTACK.cur < 1) {
      FatalError(GGERR_REQUIRES_MORE_GRAPHS, GetCurInstrStr().s, QSTACK.cur + 1, 2);
    }
    graph * G = GenQueryGraph(Q);
    free_query(Q);
    --QSTACK.cur;
    Q = QSTACK.stack[QSTACK.cur];
    Param params[] = { PARAM(vertex, "r"), PARAM(direction, "d") };
    XYConfig conf = { XY_TREE, array_len(params), params };
    PutXYConfig(Q, conf);
    free_graph(Q->xy->G);
    Q->xy->G = G;
    return;
  }
  if (ARG_EQ("none")) {
    free(Q->xy), Q->xy = NULL;
    return;
  }

  FatalError(GGERR_UNKNOWN_SUBOPTION, "-xy", ARGS.cur); // l'option après -xy n'a pas été trouvée
}
