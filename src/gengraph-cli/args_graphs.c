#include "args.h"
#include <gengraph/util/math.h>
#include <gengraph/util/misc.h>
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph-formats/format.h>


// Types de paramètres attendus par les graphes, qui reviennent plusieurs fois
enum {
  PARAMS_NONE,      // rien de particulier
  PARAMS_USERINTS,  // une liste d’entiers terminée par « . »
  PARAMS_HYPERCUBE, // un entier transformé en autant de « 2 »
  PARAMS_LOAD,      // un nom de fichier
  PARAMS_GROUP,     // un groupe de graphes
};

/*
  Configuration de base à appliquer à la requête pour une classe de graphes.
  Certaines classes de graphes y ajoutent des instructions de configuration spécifiques.
  L'idée derrière cette structure et la fonction PutGraphConfig() qui l'utilise
  est de pouvoir décrire les paramétrages courants par une liste de paramètres très concise.
*/
typedef struct {
  adjacency_t * adjFct;

  int prmType; // type de l'énumération ci-dessus
  int nbQueries; // nombre de requêtes précédentes à mettre dans Q->param.Q
  query * * Qarray; // liste de requêtes à absorber, pouvant se substituer à la pile (voir la macro QUERIES)
  int nbFixedInts; int * iParams;  // valeurs fixes déterminées par une liste entre parenthèses « (1, 2, 3, ...) » pour Q->param.i
                                   // (voir la macro I_PARAMS)
  int nbUserInts, userIntsPos; // nombre d'entiers à prendre sur la ligne de commande, et leur position dans Q->param.i
  int nbFloats; double * dParams; // valeurs fixes fournies par « D_PARAMS(1.2, 3.4, ...) » pour Q->param.d

  // si les valeurs suivantes sont différentes de zéro, elles déterminent la valeur par défaut dans la requête
  bool directed, not, pos;
  int xyType;
  bool isGroup;
} GraphConfig;

// Macros pour mettre facilement des tableaux statiques dans une GraphConfig
#define QUERIES(...) \
  .nbQueries = sizeof((query *[]){ __VA_ARGS__ }) / sizeof(query *), (query *[]){ __VA_ARGS__ }
#define I_PARAMS(...) \
  .nbFixedInts = sizeof((int[]){ __VA_ARGS__ }) / sizeof(int), (int[]){ __VA_ARGS__ }
#define D_PARAMS(...) \
  .nbFloats = sizeof((double[]){ __VA_ARGS__ }) / sizeof(double), (double[]){ __VA_ARGS__ }


static void PutQueriesInQuery(query * Q, int n, query * Qarray[n])
/* Absorbe les requêtes de Qarray dans Q. */
{
  REALLOC(Q->param.Q, Q->param.QLen + n);
  for (int i = 0; i < n; ++i) {
    query * subQ = Qarray[i];
    Q->param.Q[Q->param.QLen + i] = subQ;
    if (subQ->not || subQ->permute || subQ->dele != 0. || subQ->delv != 0. || subQ->delv_n != 0 || subQ->redirect != 0.) {
      Warning(GGWARN_IGNORED_OPTION_ON_ABSORPTION, subQ->gType, subQ->gName);
    }
  }
  Q->param.QLen += n;
}


static query * PutGraphConfig(GraphConfig conf)
#define PutGraphConfig(...) PutGraphConfig((GraphConfig){ __VA_ARGS__ })
/*
  Met en place les données d'un graphe ou d'une option à partir de la
  configuration conf.
*/
{
  query * Q = new_query();

  Q->adj = conf.adjFct;
  Q->param.iLen = conf.nbFixedInts + conf.nbUserInts;
  ALLOC(Q->param.i, Q->param.iLen);
  if (conf.nbFixedInts > 0) {
    memcpy(Q->param.i, conf.iParams, conf.userIntsPos * sizeof(*Q->param.i));
    memcpy(Q->param.i + conf.userIntsPos + conf.nbUserInts, conf.iParams + conf.userIntsPos,
      (conf.nbFixedInts - conf.userIntsPos) * sizeof(*Q->param.i));
  }
  if (conf.nbFloats > 0) {
    Q->param.dLen = conf.nbFloats;
    ALLOC(Q->param.d, Q->param.dLen);
    memcpy(Q->param.d, conf.dParams, sizeof(*Q->param.d) * conf.nbFloats);
  }
  if (conf.nbQueries > 0) {
    if (conf.Qarray == NULL) {
      if (conf.nbQueries > QSTACK.cur) {
        FatalError(conf.nbQueries == 1 ? GGERR_REQUIRES_GRAPH : GGERR_REQUIRES_MORE_GRAPHS,
          GetCurInstrStr().s, conf.nbQueries, QSTACK.cur);
      }
      PutQueriesInQuery(Q, conf.nbQueries, QSTACK.stack + (QSTACK.cur - conf.nbQueries + 1));
      QSTACK.cur -= conf.nbQueries;
    } else {
      PutQueriesInQuery(Q, conf.nbQueries, conf.Qarray);
    }
  }

  int endUserParams = conf.userIntsPos + conf.nbUserInts;
  for (int paramNum = conf.userIntsPos; paramNum < endUserParams; ++paramNum) {
    NextArg("entier", "%d", &Q->param.i[paramNum]);
  }

  switch (conf.prmType) {
  case PARAMS_USERINTS: { // "n p_1 ... p_n ."
    int k = ARGS.argi;
    while (strcmp(NextArg("."), ".") != 0);
    int n = ARGS.argi - 1 - k, s = Q->param.iLen;
    Q->param.iLen += 1 + n;
    REALLOC(Q->param.i, Q->param.iLen);
    Q->param.i[s] = n;
    ARGS.argi = k;
    for (int t = 1; t <= n; ++t) {
      NextArg("entier_i", "%d", &Q->param.i[s + t]);
    }
    NextArg(".");
  } break;
  case PARAMS_HYPERCUBE: {
    int d; NextArg("d", "%d", &d);
    int s = Q->param.iLen;
    Q->param.iLen += d + 1;
    REALLOC(Q->param.i, Q->param.iLen);
    Q->param.i[s] = d;
    for (int k = 1; k <= d; ++k) Q->param.i[s + k] = 2;
  } break;
  case PARAMS_LOAD:
    Q->param.s = strdup(NextArg("fichier"));
    Q->loop = 1;
    break;
  case PARAMS_GROUP: {
    TOP_GROUP_BOUNDS(firstQ, nbQ);
    PutQueriesInQuery(Q, nbQ, QSTACK.stack + firstQ);
    PopQStackGroup();
  } break;
  }

  if (conf.not) {
    Q = PutGraphConfig(&op_not, QUERIES(Q));
  }

  if (conf.directed) {
    Q->directed = true;
    Q->loop = 1;
  }
  Q->isGroup = conf.isGroup;

  if (conf.pos || conf.xyType != XY_NONE || QSTACK.stack[0]->xy != NULL) {
    Q->xy = new_query_xy();
  }
  if (QSTACK.stack[0]->xy != NULL) {
    *Q->xy = *QSTACK.stack[0]->xy;
  }
  if (conf.xyType != XY_NONE) {
    Q->xy->type = conf.xyType;
  }

  return Q;
}


static void InitSeedsAux(query * Q, pcg32_random_t * rng)
/*
  Fonction récursive pour initialiser les graines héritées. Chaque requête dont la graine
  n'est pas héritée fait barrage à la propagation de l'héritage de graine.
*/
{
  if (!Q->inheritedSeed) return;
  Q->seed = RAND64_r(rng);
  pcg32_srandom_r(&Q->rng, 0, Q->seed);
  pcg32_srandom_r(&Q->auxRng, 0, -Q->seed);
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    InitSeedsAux(Q->param.Q[i], &Q->auxRng);
  }
}

void InitSeeds(query * Q)
/* Utilise Q->seed pour générer des graines pour les sous-requêtes dont la graine est héritée. */
{
  pcg32_srandom_r(&Q->rng, 0, Q->seed); // arguments : position dans la séquence aléatoire, numéro de séquence
  pcg32_srandom_r(&Q->auxRng, 0, -Q->seed);
  for (size_t i = 0; i < Q->param.QLen; ++i) {
    InitSeedsAux(Q->param.Q[i], &Q->auxRng);
  }
}

static void FinishQueryInit(query * Q)
/* Termine l'initialisation d'une requête, en initialisant les générateurs d'aléatoire. */
{
  if (Q == NULL) return;
  Q->inheritedSeed = false;
  Q->seed = RAND() & 0xFFFF; // génération d'une graine aléatoire sur 16 bits (plus facile à recopier à la main)
  InitSeeds(Q);
}


static query * GraphConfigAlkane(void)
/* Analyse les arguments pour les graphes alkane. */
{
  int argLen = strlen(ARGS.cur);

  // on ne s'embête pas si on n'a pas le suffixe "ane"
  if (argLen < 3 || strcmp(ARGS.cur + argLen - 3, "ane") != 0) {
    return NULL;
  }

  cstring typeArg, specArg = ARGS.cur;
  char typeArgBuf[argLen + 1], specArgBuf[argLen + 1];
  int typeVal, nbAtoms;
  if (strcmp(specArg, "alkane") == 0) {
    typeArg = NextArg("type");
  } else if (sscanf(ARGS.cur, "%[^-]-%[^\n]", typeArgBuf, specArgBuf) == 2) {
    typeArg = typeArgBuf;
    specArg = specArgBuf;
  } else {
    typeVal = ALK_NOR;
    goto alk1Done;
  }
  cstring const alkTypesStr[] = {
      [ALK_NOR] = "normal", [ALK_CYC] = "cyclo", [ALK_ISO] = "iso",
      [ALK_NEO] = "neo", [ALK_SEC] = "sec", [ALK_TER] = "tert",
    }; // on accepte soit le mot complet, soit juste les deux premières lettres, soit juste "n"
  int typeArgLen = strlen(typeArg);
  for (int alkType = 0; alkType < ARRAY_SIZE(alkTypesStr); ++alkType) {
    if (strcmp(typeArg, alkTypesStr[alkType]) == 0 || (typeArgLen == 2 && has_prefix(alkTypesStr[alkType], typeArg))) {
      typeVal = alkType;
      goto alk1Done;
    }
  }
  if (strcmp(typeArg, "n") != 0) FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, ARGS.cur, "type");
  typeVal = ALK_NOR;
alk1Done:

  if (strcmp(specArg, "alkane") == 0) {
    NextArg("n", "%d", &nbAtoms);
    goto alk2Done;
  }
  nbAtoms = StrPosIn(specArg,
      { NULL, "methane", "ethane", "propane", "butane", "pentane", "hexane", "heptane", "octane", "nonane" });
  if (nbAtoms < 0) {
    return NULL;
  }
alk2Done: ;

  query * Q = new_query();
  Q->adj = alkane;
  ALLOC(Q->param.i, Q->param.iLen = 2);
  Q->param.i[0] = typeVal;
  Q->param.i[1] = nbAtoms;
  FORMAT.label = 1;
  return Q;
}


query * ParseGraphArgs(void)
/*
  Fait un switch sur l'argument actuel de la ligne de commande pour déterminer
  à quel graphe il correspond, et choisit la configuration à appliquer. La
  configuration donnée à PutGraphConfig() fait la majorité du travail, mais
  certains graphes ont des instructions spécifiques.
*/
{
  query * Q = NULL;

  if ((Q = GraphConfigAlkane()) != NULL);

  /*
    Si le graphe demandé est dans « names », ces deux macros appellent PutGraphConfig(),
    éventuellement suivi d'autres instructions. Afin de distinguer entre ces « éventuelles
    autres instructions » et les champs à mettre dans la GraphConfig, la liste de ces
    derniers (à l'exclusion du nom de la fonction d'adjacence) doit être entourée de parenthèses.
  */
  #define GRAPH_CONF_2(names, adjFct, confFields, ...) \
    CASE_ARG_IN(va_args(names)) { \
      Q = PutGraphConfig(GRAPH_FCT(adjFct), va_args(confFields)); \
      __VA_ARGS__ \
    }
  #define GRAPH_CONF(adjFct, altNames, ...) GRAPH_CONF_2((#adjFct, va_args(altNames)), adjFct, __VA_ARGS__)

  // une macro pouvant être redéfinie pour modifier le format de la fonction
  #define GRAPH_FCT(adjFct) adjFct

  // Graphes externes
  GRAPH_CONF(load, (), (PARAMS_LOAD, I_PARAMS(0)))
  GRAPH_CONF_2(("loadc"), load, (PARAMS_LOAD, I_PARAMS(0)), {
      Q->genMode = GENMODE_INITONLY;
    })
  GRAPH_CONF_2(("load-str"), load, (PARAMS_LOAD, I_PARAMS(1)))
  GRAPH_CONF_2(("load+"), group_load, (PARAMS_LOAD, I_PARAMS(0), .isGroup = true))
  GRAPH_CONF_2(("load-str+"), group_load, (PARAMS_LOAD, I_PARAMS(1, 0), .isGroup = true))

  // Graphes de base
    // 0 paramètre utilisateur
  GRAPH_CONF(tutte, (), ())
  GRAPH_CONF(icosahedron, (), ())
  GRAPH_CONF(rdodecahedron, (), ())
  GRAPH_CONF(herschel, (), ())
  GRAPH_CONF_2(("goldner-harary"), goldner_harary, ())
  GRAPH_CONF(triplex, (), ())
  GRAPH_CONF(jaws, (), ())
  GRAPH_CONF(starfish, (), ())
  GRAPH_CONF(fritsch, (), ())
  GRAPH_CONF(zamfirescu, (), ())
  GRAPH_CONF(hatzel, (), ())
  GRAPH_CONF(soifer, (), ())
  GRAPH_CONF(poussin, (), ())
  GRAPH_CONF(errera, (), ())
  GRAPH_CONF(kittell, (), ())
  GRAPH_CONF(frucht, (), ())
  GRAPH_CONF(moser, (), ())
  GRAPH_CONF(markstrom, (), ())
  GRAPH_CONF(robertson, (), ())
  GRAPH_CONF(heawood4, (), ())
  GRAPH_CONF_2(("wiener-araya"), wiener_araya, ())
  GRAPH_CONF(hgraph, (), ())
  GRAPH_CONF(rgraph, ("fish"), ())
  GRAPH_CONF(cricket, (), ())
  GRAPH_CONF(moth, (), ())
  GRAPH_CONF(dart, (), ())
  GRAPH_CONF(antenna, (), ())
  GRAPH_CONF(suzuki, (), ())
  GRAPH_CONF(bull, (), ())
  GRAPH_CONF(harborth, (), ())
  GRAPH_CONF(doily, (), ())
  GRAPH_CONF(schlafli, (), (I_PARAMS(5, 8, 2, 3, 6, -1)))
  /*GRAPH_CONF(ngon2, (), (.pos = true), {
      Q->param.s = strdup(NextArg("s"));
      int t = strlen(Q->param.s) / 2 + 1;
      REALLOC(Q->param.i, Q->param.iLen = t + 1);
      Q->param.i[0] = t;
      for (int k = 1; k <= t; ++k) NextArg("l_i", "%d", &Q->param.i[k]);
    })*/
    // 1
  GRAPH_CONF(prime, (), (I_PARAMS(), 1))
  GRAPH_CONF(gear, (), (I_PARAMS(), 1))
  GRAPH_CONF(pstar, (), (I_PARAMS(2), 1))
  GRAPH_CONF(paley, (), (I_PARAMS(), 1))
  GRAPH_CONF(comb, ("centipede"), (I_PARAMS(), 1))
  GRAPH_CONF(sunlet, (), (I_PARAMS(), 1))
  GRAPH_CONF(mycielski, (), (I_PARAMS(), 1))
  GRAPH_CONF(treep, (), (I_PARAMS(), 1))
  GRAPH_CONF(halin, (), (I_PARAMS(), 1))
  GRAPH_CONF(windmill, (), (I_PARAMS(), 1))
  GRAPH_CONF(interval, (), (I_PARAMS(), 1))
  GRAPH_CONF(circle, (), (I_PARAMS(), 1))
  GRAPH_CONF(permutation, (), (I_PARAMS(), 1))
  GRAPH_CONF(pancake, (), (I_PARAMS(), 1))
  GRAPH_CONF(bpancake, (), (I_PARAMS(), 1))
  GRAPH_CONF(crown, (), (I_PARAMS(), 1))
  GRAPH_CONF_2(("half-graph"), halfgraph, (I_PARAMS(), 1))
  GRAPH_CONF(shuffle, (), (I_PARAMS(), 1))
  GRAPH_CONF(flip, (), (I_PARAMS(), 1))
  GRAPH_CONF(apollonian, (), (I_PARAMS(), 1))
  GRAPH_CONF(flower_snark, (), (I_PARAMS(), 1))
  GRAPH_CONF(gabriel, (), (I_PARAMS(), 1, .pos = true))
  //GRAPH_CONF(sgabriel, (), (I_PARAMS(), 1, .pos = true))
  GRAPH_CONF(rng, (), (I_PARAMS(), 1, .pos = true))
  GRAPH_CONF(mst, (), (I_PARAMS(), 1, .pos = true))
  //GRAPH_CONF(mikado, (), (I_PARAMS(), 1, .pos = true))
  GRAPH_CONF(antiprism, (), (I_PARAMS(1), 1))
  GRAPH_CONF(butterfly, (), (I_PARAMS(), 1))
  GRAPH_CONF(matching, (), (I_PARAMS(), 1))
  GRAPH_CONF(polygon, (), (I_PARAMS(), 1))
  GRAPH_CONF(cactus, (), (I_PARAMS(), 1))
  GRAPH_CONF(helm, (), (I_PARAMS(), 1))
  GRAPH_CONF(haar, (), (I_PARAMS(), 1))
  GRAPH_CONF(margulis, (), (I_PARAMS(), 1))
  GRAPH_CONF(parachute, (), (I_PARAMS(), 1))
  GRAPH_CONF(biggs, (), (I_PARAMS(), 1))
  GRAPH_CONF(tree_fibo, (), (I_PARAMS(), 1, .directed = true))
  GRAPH_CONF(caterpillar, (), (I_PARAMS(), 1))
  GRAPH_CONF(deltohedron, ("trapezohedron"), (I_PARAMS(), 1), {
      Q->param.i[0] /= 2;
    })
  GRAPH_CONF(udg, (), (I_PARAMS(), 1, D_PARAMS(0.), .pos = true), {
      NextArg("r", "%lf", &Q->param.d[0]);
      if (Q->param.d[0] < 0.) {
        Q->param.d[0] = sqrt(log(Q->param.i[0]) / Q->param.i[0]);
        /* Seuil théorique rc (cf. [EMY07], Theorem 6 avec d=p=2) :
           pour n=10,    rc=0.4798
           pour n=100,   rc=0.2145
           pour n=1000,  rc=0.08311
           pour n=10000, rc=0.03034 */
      }
    })
  GRAPH_CONF(rplg, (), (I_PARAMS(), 1, D_PARAMS(0.)), {
      NextArg("t", "%lf", &Q->param.d[0]);
    })
    // 2
  GRAPH_CONF(arboricity, (), (I_PARAMS(), 2))
  GRAPH_CONF(kout, (), (I_PARAMS(), 2))
  GRAPH_CONF(ktree, (), (I_PARAMS(0), 2))
  GRAPH_CONF(gpetersen, (), (I_PARAMS(), 2))
  GRAPH_CONF(debruijn, (), (I_PARAMS(), 2))
  GRAPH_CONF(kautz, (), (I_PARAMS(), 2))
  GRAPH_CONF(gpstar, (), (I_PARAMS(), 2))
  GRAPH_CONF(hexagon, (), (I_PARAMS(), 2))
  GRAPH_CONF(whexagon, (), (I_PARAMS(), 2))
  GRAPH_CONF(hanoi, (), (I_PARAMS(), 2))
  GRAPH_CONF(sierpinski, (), (I_PARAMS(), 2))
  GRAPH_CONF(banana, (), (I_PARAMS(), 2))
  GRAPH_CONF(kpage, (), (I_PARAMS(), 2))
  GRAPH_CONF_2(("line-graph"), linegraph, (I_PARAMS(), 2))
  GRAPH_CONF(linial, (), (I_PARAMS(), 2))
  GRAPH_CONF(linialc, (), (I_PARAMS(), 2))
  GRAPH_CONF(expander, (), (I_PARAMS(), 2))
  GRAPH_CONF(fan, (), (I_PARAMS(), 2))
  GRAPH_CONF(split, (), (I_PARAMS(), 2))
  GRAPH_CONF(behrend, (), (I_PARAMS(), 2))
  GRAPH_CONF(turan, (), (I_PARAMS(), 2))
  GRAPH_CONF(klein, (), (I_PARAMS(), 2, .pos = true))
  GRAPH_CONF(knng, (), (I_PARAMS(), 2, .pos = true))
  GRAPH_CONF(tree_part, (), (I_PARAMS(), 2, .directed = true))
  GRAPH_CONF(tree_binom, (), (I_PARAMS(), 2, .directed = true))
  GRAPH_CONF(squashed, (), (I_PARAMS(), 2, D_PARAMS(0.)), {
      NextArg("p", "%lf", &Q->param.d[0]);
      if (Q->param.d[0] < 0) Q->param.d[0] = 1. / 3.; // proba par défaut
      CheckProba(Q->param.d[0]);
    })
  GRAPH_CONF(rig, (), (I_PARAMS(), 2, D_PARAMS(0.)), {
      Q->param.i[0] = max(1, Q->param.i[0]); // n>0
      Q->param.i[1] = max(1, Q->param.i[1]); // k>0
      NextArg("p", "%lf", &Q->param.d[0]);
      if (Q->param.d[0] < 0) {
        Q->param.d[0] = log((double)Q->param.i[0]) / Q->param.i[1];
        if (Q->param.i[1] > Q->param.i[0]) {
          Q->param.d[0] = sqrt(Q->param.d[0] / Q->param.i[0]);
        }
      }
      CheckProba(Q->param.d[0]);
    })
    // 3
  GRAPH_CONF(sat, (), (I_PARAMS(), 3))
  GRAPH_CONF(rarytree, (), (I_PARAMS(), 3))
  GRAPH_CONF(barbell, (), (I_PARAMS(), 3))
  GRAPH_CONF(planar, (), (I_PARAMS(), 3))
  GRAPH_CONF(hyperbolic, (), (I_PARAMS(), 3))
  GRAPH_CONF(kneser, (), (I_PARAMS(), 3))
  GRAPH_CONF(pat, (), (I_PARAMS(), 3, .pos = true))
  GRAPH_CONF(uno, (), (I_PARAMS(), 3, .pos = true))
  GRAPH_CONF(ngon, (), (I_PARAMS(), 3, .pos = true))
  GRAPH_CONF(         wpsl, (), (I_PARAMS(0), 3, .pos = true))
  GRAPH_CONF_2(("wpsld"), wpsl, (I_PARAMS(1), 3, .pos = true))
  GRAPH_CONF_2(("upsl"),  wpsl, (I_PARAMS(2), 3, .pos = true))
  GRAPH_CONF_2(("upsld"), wpsl, (I_PARAMS(3), 3, .pos = true))
  GRAPH_CONF_2(("wdis"),  wpsl, (I_PARAMS(4), 3, .pos = true))
  GRAPH_CONF_2(("wdisd"), wpsl, (I_PARAMS(5), 3, .pos = true))
  GRAPH_CONF_2(("udis"),  wpsl, (I_PARAMS(6), 3, .pos = true))
  GRAPH_CONF_2(("udisd"), wpsl, (I_PARAMS(7), 3, .pos = true))
  GRAPH_CONF(thetagone, (), (I_PARAMS(), 3, D_PARAMS(0.), .pos = true), {
      NextArg("w", "%lf", &Q->param.d[0]);
      CheckProba(Q->param.d[0]);
    })
  GRAPH_CONF(rlt, (), (I_PARAMS(), 3, .xyType = XY_MESH), {
      Q->xy->round = 0;
      Q->xy->mesh.w = Q->param.i[0]; // nb de colonnes
      Q->xy->mesh.h = Q->param.i[1]; // nb de lignes
    })
    // 4
  GRAPH_CONF(ringarytree, (), (I_PARAMS(), 4))
  GRAPH_CONF(chess, (), (I_PARAMS(), 4))
    // 5
  GRAPH_CONF(unok, (), (I_PARAMS(), 5, .pos = true))
    // Grilles
  GRAPH_CONF(grid, (), (PARAMS_USERINTS))
  GRAPH_CONF(ring, (), (PARAMS_USERINTS))
  GRAPH_CONF(cage, (), (PARAMS_USERINTS))
  GRAPH_CONF(bdrg, (), (PARAMS_USERINTS))
  GRAPH_CONF(fdrg, (), (PARAMS_USERINTS))
  GRAPH_CONF(ggosset, (), (PARAMS_USERINTS))
  GRAPH_CONF(rectree, (), (PARAMS_USERINTS))
  GRAPH_CONF(rpartite, (), (PARAMS_USERINTS))
  GRAPH_CONF(aqua, (), (PARAMS_USERINTS, .directed = true))
  GRAPH_CONF(collatz, (), (PARAMS_USERINTS, .directed = true))
    // Hypercubes
  GRAPH_CONF_2(("hypercube"), grid, (PARAMS_HYPERCUBE))
  GRAPH_CONF(clebsch, (), (PARAMS_HYPERCUBE))

  // Graphes composés
  GRAPH_CONF_2(("theta"), thetagone, (I_PARAMS(3, 0), 1, D_PARAMS(0.), .pos = true), {
      NextArg("k", "%d", &Q->param.i[2]); Q->param.i[2] = max(1, Q->param.i[2]);
      Q->param.d[0] = 6. / Q->param.i[2];
    })
  GRAPH_CONF_2(("dtheta"), thetagone, (I_PARAMS(3, 0), 1, D_PARAMS(0.), .pos = true), {
      NextArg("k", "%d", &Q->param.i[2]); Q->param.i[2] = max(1, Q->param.i[2]);
      Q->param.d[0] = 3. / Q->param.i[2];
    })
  GRAPH_CONF_2(("yao"), thetagone, (I_PARAMS(0, 0), 1, D_PARAMS(0.), .pos = true), {
      NextArg("k", "%d", &Q->param.i[2]); Q->param.i[2] = max(1, Q->param.i[2]);
      Q->param.d[0] = 2. / Q->param.i[2];
    })
  GRAPH_CONF_2(("path"), grid, (I_PARAMS(1), 1, 1))
  GRAPH_CONF_2(("torus"), grid, (I_PARAMS(2), 2, 1), {
      Q->param.i[1] *= -1;
      Q->param.i[2] *= -1;
    })
  GRAPH_CONF_2(("mesh"), grid, (I_PARAMS(2), 2, 1))
  GRAPH_CONF_2(("mobius"), ring, (I_PARAMS(3, 1, 0), 1, 1), {
      Q->param.i[3] = Q->param.i[1] / 2;
    })
  GRAPH_CONF_2(("ladder"), grid, (I_PARAMS(0, 2), 1, 2))
  GRAPH_CONF_2(("johnson"), kneser, (I_PARAMS(0), 2, .not = true), {
      Q->param.i[2] = Q->param.i[1] - 2;
    })
  GRAPH_CONF_2(("odd"), kneser, (I_PARAMS([2] = 0)), {
      int n; NextArg("n", "%d", &n);
      Q->param.i[0] = 2 * n - 1;
      Q->param.i[1] = n - 1;
    })
  GRAPH_CONF_2(("star"), rpartite, (I_PARAMS(2, 1), 1, 2))
  GRAPH_CONF_2(("bipartite"), rpartite, (I_PARAMS(2), 2, 1))
  GRAPH_CONF_2(("clique", "complete"), ring, (I_PARAMS(1), 1, 1, .not = true))
  GRAPH_CONF_2(("clique-wl", "complete-wl"), ring, (I_PARAMS(1), 1, 1), {
      Q = PutGraphConfig(&op_not_wl, QUERIES(Q));
    })
  GRAPH_CONF_2(("cycle"), ring, (I_PARAMS(2, 1), 1, 1))
  GRAPH_CONF_2(("star-polygon"), ring, (I_PARAMS(2, 1), 1, 1, .pos = true, .xyType = XY_DISK))
  GRAPH_CONF_2(("convex-polygon"), ring, (I_PARAMS(2, 1), 1, 1, .pos = true, .xyType = XY_CONVEX))
  GRAPH_CONF_2(("stable", "empty"), ring, (I_PARAMS(1), 1, 1))
  GRAPH_CONF_2(("point"), ring, (I_PARAMS(1), 1, 1, .pos = true))
  GRAPH_CONF_2(("random"), ring, (I_PARAMS(1), 1, 1, .not = true), {
      double p; NextArg("p", "%lf", &p);
      CheckProba(p);
      Q = PutGraphConfig(&op_del_e, QUERIES(Q), D_PARAMS(1. - p));
    })
  GRAPH_CONF_2(("random-wl"), ring, (I_PARAMS(1), 1, 1), {
      double p; NextArg("p", "%lf", &p);
      CheckProba(p);
      Q = PutGraphConfig(&op_not_wl, QUERIES(Q));
      Q = PutGraphConfig(&op_del_e, QUERIES(Q), D_PARAMS(1. - p));
    })
  GRAPH_CONF_2(("cylinder"), grid, (I_PARAMS(2), 2, 1), {
      Q->param.i[2] *= -1;
    })
  GRAPH_CONF_2(("sunflower"), cage, (I_PARAMS(3, 2, 0), 1, 1), {
      Q->param.i[1] *= 2;
    })
  GRAPH_CONF_2(("wheel"), ringarytree, (I_PARAMS(1, 0, 2), 1, 2))
  GRAPH_CONF_2(("tadpole", "dragon"), barbell, (I_PARAMS(0, 1, 0)), {
      NextArg("n", "%d", &Q->param.i[0]); Q->param.i[0] *= -1;
      NextArg("p", "%d", &Q->param.i[2]);
    })
  GRAPH_CONF_2(("pan"), barbell, (I_PARAMS(1, 1), 1), {
      Q->param.i[0] *= -1;
    })
  GRAPH_CONF_2(("web"), ringarytree, (I_PARAMS([1] = 1, [3] = 2)), {
      NextArg("n", "%d", &Q->param.i[2]);
      NextArg("r", "%d", &Q->param.i[0]);
    })
  GRAPH_CONF_2(("percolation"), udg, (I_PARAMS(0), D_PARAMS(1.), .pos = true, .xyType = XY_MESH), {
      Q->xy->round = 0;
      NextArg("a", "%d", &Q->xy->mesh.w);
      NextArg("b", "%d", &Q->xy->mesh.h);
      Q->param.i[0] = Q->xy->mesh.w * Q->xy->mesh.h; // nombre de sommets
      double p; NextArg("p", "%lf", &p);
      CheckProba(p);
      Q = PutGraphConfig(&op_del_e, QUERIES(Q), D_PARAMS(1. - p));
      Q->xy->norm = NORM_L1;
    })
  GRAPH_CONF_2(("hudg"), udg, (I_PARAMS(), 1, D_PARAMS(0.), .pos = true, .xyType = XY_HYPER), { // paramétrage à revoir
      NextArg("r", "%lf", &Q->param.d[0]);
      Q->xy->power = Q->param.d[0];
      Q->xy->norm = NORM_HYPER;
    })
  GRAPH_CONF_2(("plrg"), bdrg, (), {
      int n; NextArg("n", "%d", &n);
      double t; NextArg("t", "%lf", &t);
      Q->param.i = power_law_seq(n, t, NULL);
      if (Q->param.i == NULL) {
        cstring prevArg = ARGS.argv[ARGS.argi - 1];
        char vals[strlen(prevArg) + strlen(ARGS.cur) + 2];
        sprintf(vals, "%s %s", prevArg, ARGS.cur);
        FatalErrorSeeHelp(GGERR_INVALID_VALUES_SEE_HELP, vals, "n t");
      }
    })
  GRAPH_CONF_2(("cubic"), fdrg, (I_PARAMS(2, 3), 1, 1))
  GRAPH_CONF_2(("regular"), fdrg, (I_PARAMS(2), 2, 1))
  GRAPH_CONF_2(("syracuse"), collatz, (I_PARAMS(5, 1, 0, 3, 1), 1, 1, .directed = true))
    // Kakutami
  GRAPH_CONF_2(("kakutami_3x+1"), collatz, (I_PARAMS(5, 1, 0, 6, 2), 1, 1, .directed = true))
  GRAPH_CONF_2(("kakutami_5x+1"), collatz, (I_PARAMS(13,
      //       mod6  relation
       3, 0, //  0    div2
      30, 6, //  1    5x+1
       3, 0, //  2    div2
       2, 0, //  3    div3
       3, 0, //  4    div2
      30, 6, //  5    5x+1
    ), 1, 1, .directed = true))
  GRAPH_CONF_2(("kakutami_7x+1"), collatz, (I_PARAMS(61,
      //         mod30  relation
       15,  0, //  0     div2
      210, 30, //  1     7x+1
       15,  0, //  2     div2
       10,  0, //  3     div3
       15,  0, //  4     div2
        6,  0, //  5     div5
       15,  0, //  6     div2
      210, 30, //  7     7x+1
       15,  0, //  8     div2
       10,  0, //  9     div3
       15,  0, // 10     div2
      210, 30, // 11     7x+1
       15,  0, // 12     div2
      210, 30, // 13     7x+1
       15,  0, // 14     div2
       10,  0, // 15     div3
       15,  0, // 16     div2
      210, 30, // 17     7x+1
       15,  0, // 18     div2
      210, 30, // 19     7x+1
       15,  0, // 20     div2
       10,  0, // 21     div3
       15,  0, // 22     div2
      210, 30, // 23     7x+1
       15,  0, // 24     div2
        6,  0, // 25     div5
       15,  0, // 26     div2
       10,  0, // 27     div3
       15,  0, // 28     div2
      210, 30, // 29     7x+1
    ), 1, 1, .directed = true))
  GRAPH_CONF_2(("farkas"), collatz, (I_PARAMS(25,
      //       mod12 relation
       6, 0, //  0    div2
       6, 6, //  1    (x+1)/2
       6, 0, //  2    div2
       4, 0, //  3    div3
       6, 0, //  4    div2
       6, 6, //  5    (x+1)/2
       6, 0, //  6    div2
      18, 6, //  7    (3x+1)/2
       6, 0, //  8    div2
       4, 0, //  9    div3
       6, 0, // 10    div2
      18, 6, // 11    (3x+1)/2
    ), 1, 1, .directed = true))
    // 1 paramètre utilisateur
  GRAPH_CONF_2(("tree"), arboricity, (I_PARAMS(1), 1))
  GRAPH_CONF_2(("rbinary"), rarytree, (I_PARAMS(2, 0), 1))
  GRAPH_CONF_2(("rbinaryz"), rarytree, (I_PARAMS(2, 1), 1))
  GRAPH_CONF_2(("outerplanar"), kpage, (I_PARAMS(1), 1))
  GRAPH_CONF_2(("squaregraph"), planar, (I_PARAMS(4, 4), 1))
  GRAPH_CONF_2(("prism"), gpetersen, (I_PARAMS(1), 1))
  GRAPH_CONF_2(("d-octahedron"), matching, (I_PARAMS(), 1, .not = true))
  GRAPH_CONF_2(("nng"), knng, (I_PARAMS(1), 1, .pos = true))
  GRAPH_CONF_2(("biggs-smith"), biggs, (I_PARAMS(17), 1))
  GRAPH_CONF_2(("binary"), ringarytree, (I_PARAMS(2, 2, 0), 1))
  GRAPH_CONF_2(("td-delaunay"), thetagone, (I_PARAMS(3, 3), 1, D_PARAMS(1.), .pos = true))
  GRAPH_CONF_2(("parapluie"), parachute, (I_PARAMS(), 1, .not = true))
    // 2
  GRAPH_CONF_2(("kpath"), ktree, (I_PARAMS(1), 2))
  GRAPH_CONF_2(("kstar"), ktree, (I_PARAMS(2), 2))
  GRAPH_CONF_2(("tw"), ktree, (I_PARAMS(0), 2), {
      Q = PutGraphConfig(&op_del_e, QUERIES(Q), D_PARAMS(.5));
    })
  GRAPH_CONF_2(("pw"), ktree, (I_PARAMS(1), 2), {
      Q = PutGraphConfig(&op_del_e, QUERIES(Q), D_PARAMS(.5));
    })
  GRAPH_CONF_2(("knight"), chess, (I_PARAMS(1, 2), 2))
  GRAPH_CONF_2(("camel"), chess, (I_PARAMS(1, 3), 2))
  GRAPH_CONF_2(("giraffe"), chess, (I_PARAMS(1, 4), 2))
  GRAPH_CONF_2(("zebra"), chess, (I_PARAMS(2, 3), 2))
  GRAPH_CONF_2(("antelope"), chess, (I_PARAMS(2, 4), 2))
  GRAPH_CONF_2(("lollipop"), barbell, (I_PARAMS(0), 2))
    // 3
  GRAPH_CONF_2(("arytree"), ringarytree, (I_PARAMS(0), 3))
    // 0
      // 1 paramètre fixe
  GRAPH_CONF_2(("cube", "hexahedron"), crown, (I_PARAMS(4)))
  GRAPH_CONF_2(("octahedron"), antiprism, (I_PARAMS(3)))
  GRAPH_CONF_2(("dodecahedron"), gpetersen, (I_PARAMS(10, 2)))
  GRAPH_CONF_2(("associahedron"), flip, (I_PARAMS(6)))
  GRAPH_CONF_2(("tietze"), flower_snark, (I_PARAMS(3)))
  GRAPH_CONF_2(("grotzsch"), mycielski, (I_PARAMS(4)))
  GRAPH_CONF_2(("egraph"), comb, (I_PARAMS(3)))
      // 2
  GRAPH_CONF_2(("nauru"), pstar, (I_PARAMS(4, 2)))
  GRAPH_CONF_2(("hajos"), sierpinski, (I_PARAMS(2, 3)))
  GRAPH_CONF_2(("netgraph"), sierpinski, (I_PARAMS(2, 3), .not = true))
  GRAPH_CONF_2(("house"), grid, (I_PARAMS(1, 5), .not = true))
  GRAPH_CONF_2(("tetrahedron"), ring, (I_PARAMS(1, 4), .not = true))
  GRAPH_CONF_2(("desargues"), gpetersen, (I_PARAMS(10, 3)))
  GRAPH_CONF_2(("durer"), gpetersen, (I_PARAMS(6, 2)))
  GRAPH_CONF_2(("mobius-kantor"), gpetersen, (I_PARAMS(8, 3)))
  GRAPH_CONF_2(("gem"), fan, (I_PARAMS(4, 1)))
  GRAPH_CONF_2(("diamond"), fan, (I_PARAMS(2, 2)))
  GRAPH_CONF_2(("cross"), banana, (I_PARAMS(1, 4)))
  GRAPH_CONF_2(("tgraph", "fork"), banana, (I_PARAMS(1, 3)))
  GRAPH_CONF_2(("ygraph"), banana, (I_PARAMS(3, 1)))
  GRAPH_CONF_2(("cuboctahedron"), linial, (I_PARAMS(4, 2)))
  GRAPH_CONF_2(("kite"), banana, (I_PARAMS(1, 3), .not = true))
  GRAPH_CONF_2(("triangle"), ring, (I_PARAMS(2, 3, 1)))
      // 3
  GRAPH_CONF_2(("claw"), rpartite, (I_PARAMS(2, 1, 3)))
  GRAPH_CONF_2(("petersen"), kneser, (I_PARAMS(5, 2, 0)))
  GRAPH_CONF_2(("banner"), barbell, (I_PARAMS(-4, 1, 1)))
  GRAPH_CONF_2(("paw"), barbell, (I_PARAMS(-3, 1, 1)))
  GRAPH_CONF_2(("theta0"), barbell, (I_PARAMS(-5, -5, -2)))
  GRAPH_CONF_2(("utility"), rpartite, (I_PARAMS(2, 3, 3)))
  GRAPH_CONF_2(("domino"), grid, (I_PARAMS(2, 2, 3)))
  GRAPH_CONF_2(("hourglass"), barbell, (I_PARAMS(3, 3, 0)))
      // 4
  GRAPH_CONF_2(("wagner"), ring, (I_PARAMS(3, 8, 1, 4)))
  GRAPH_CONF_2(("heawood"), cage, (I_PARAMS(3, 14, 5, -5)))
  GRAPH_CONF_2(("franklin"), cage, (I_PARAMS(3, 12, 5, -5)))
      // 5
  GRAPH_CONF_2(("mcgee"), cage, (I_PARAMS(4, 24, 12, 7, -7)))
  GRAPH_CONF_2(("bidiakis"), cage, (I_PARAMS(4, 12, -4, 6, 4)))
      // 6
  GRAPH_CONF_2(("dyck"), cage, (I_PARAMS(5, 32, 5, 0, 13, -13)))
  GRAPH_CONF_2(("gosset"), ggosset, (I_PARAMS(5, 8, 2, 3, 6, -1)))
      // 8
  GRAPH_CONF_2(("pappus"), cage, (I_PARAMS(7, 18, 5, 7, -7, 7, -7, -5)))
  GRAPH_CONF_2(("tutte-coexter"), cage, (I_PARAMS(7, 30, -7, 9, 13, -13, -9, 7)))
  GRAPH_CONF_2(("gray"), cage, (I_PARAMS(7, 54, 7, -7, 25, -25, 13, -13)))
      // 14
  GRAPH_CONF_2(("chvatal"), cage, (I_PARAMS(13, 12, 3, 6, 3, 6, 6, 3, 6, -3, 3, -3, 3, 3)))

  FinishQueryInit(Q);

  return Q;
}


query * ParseOperationArgs(void)
/*
  Fait un switch sur l'argument de la ligne de commande suivant -op pour
  choisir la configuration à appliquer. ARGS.argi doit être sur "-op"
  quand cette fonction est appelée.
*/
{
  NextArg("opération"); // va sur le paramètre juste après -op
  CheckHelp(1);

  query * Q = NULL;

  if (false);

  // Opérations
  #undef GRAPH_FCT
  #define GRAPH_FCT(adjFct) op_##adjFct
  GRAPH_CONF(not, (), (.nbQueries = 1))
  GRAPH_CONF_2(("not-wl"), not_wl, (.nbQueries = 1))
  GRAPH_CONF(loop, (), (.nbQueries = 1))
  GRAPH_CONF(noloop, (), (.nbQueries = 1))
  GRAPH_CONF_2(("del-e"), del_e, (.nbQueries = 1, D_PARAMS(0.)), {
      NextArg("p", "%lf", &Q->param.d[0]);
      CheckProba(Q->param.d[0]);
    })
  GRAPH_CONF_2(("del-v"), del_v, (.nbQueries = 1, D_PARAMS(0.)), {
      NextArg("p", "%lf", &Q->param.d[0]);
      if (Q->param.d[0] >= 0) CheckProba(Q->param.d[0]);
    })
  GRAPH_CONF(permute, (), (.nbQueries = 1))
  GRAPH_CONF(redirect, (), (.nbQueries = 1, D_PARAMS(0.)), {
      NextArg("p", "%lf", &Q->param.d[0]);
      CheckProba(Q->param.d[0]);
    })
  GRAPH_CONF(half, (), (.directed = true, .nbQueries = 1))
  GRAPH_CONF(transpose, (), (.directed = true, .nbQueries = 1))
  GRAPH_CONF(simplify, (), (.nbQueries = 1))
  GRAPH_CONF(subdiv, (), (.nbQueries = 1, I_PARAMS(), 1))
  GRAPH_CONF(prune, (), (.nbQueries = 1, I_PARAMS(), 1))
  GRAPH_CONF(star, (), (.nbQueries = 1, I_PARAMS(), 1))
  GRAPH_CONF(apex, (), (.nbQueries = 1, I_PARAMS(), 1))
  GRAPH_CONF(accessible, (), (PARAMS_USERINTS, .nbQueries = 1))
  GRAPH_CONF(maincc, (), (.nbQueries = 1))
  GRAPH_CONF_2(("line-graph"), linegraph, (.nbQueries = 1))
  GRAPH_CONF_2(("line-graph-root"), linegraph_root, (.nbQueries = 1))
  GRAPH_CONF(union, (), (PARAMS_GROUP))
  GRAPH_CONF_2(("union-d"), union_d, (PARAMS_GROUP))
  GRAPH_CONF_2(("union-de"), union_de, (PARAMS_GROUP))

  // Opérations générant un groupe
  #undef GRAPH_FCT
  #define GRAPH_FCT(adjFct) group_op_##adjFct
  GRAPH_CONF_2(("cc+"), cc, (.nbQueries = 1, .isGroup = true))

  FinishQueryInit(Q);

  return Q;
}
