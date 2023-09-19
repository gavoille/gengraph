#include "args.h"
#include <gengraph/util/math.h>
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph-formats/format.h>


// Types de paramètres attendus par les graphes, qui reviennent plusieurs fois
enum {
  PARAMS_GRID = -100,
  PARAMS_HYPERCUBE,
  PARAMS_LOAD,
  PARAMS_QUERIES,
  PARAMS_NONE = 0,
  // un entier positif représente une quantité de paramètres utilisateur entiers
};

/*
  Configuration de base à appliquer à la requête pour une classe de graphes.
  Certaines classes de graphes y ajoutent des instructions de configuration spécifiques.
  L'idée derrière cette structure et la fonction PutGraphConfig() qui l'utilise
  est de pouvoir décrire les paramétrages courants par une liste de paramètres très concise.
*/
typedef struct {
  adjacency_t * adjFct;

  int nbFixedInts; int * iParams; // valeurs fixes déterminées par une liste entre parenthèses « (1, 2, 3, ...) » pour Q->param
  int nbUserInts, userIntsFirstIndex; // nombre d'entiers à prendre sur la ligne de commande, et leur position dans Q->param
  int nbFloats; double * dParams; // valeurs fixes fournies par « D_PARAMS(1.2, 3.4, ...) » pour Q->dparam
  int nbQueries; // nombre de requêtes précédentes à mettre dans Q->Qparam

  // si les valeurs suivantes sont différentes de zéro, elles déterminent la valeur par défaut dans la requête
  bool directed, not, pos;
  int XYtype;
  bool isGroup;
} GraphConfig;

// Génère une instance de GraphConfig pour PutGraphConfig()
#define PUT_GRAPH_CONFIG(adjFct, Qstack, ...) \
  PutGraphConfig((GraphConfig){ \
    adjFct, \
    sizeof((int[]){ va_args(HEAD_ARG(__VA_ARGS__)) }) / sizeof(int), (int[]){ va_args(HEAD_ARG(__VA_ARGS__)) }, \
    TAIL_ARGS(__VA_ARGS__) \
  }, va_args(Qstack))
#define D_PARAMS(...) \
  .nbFloats = sizeof((double[]){ __VA_ARGS__ }) / sizeof(double), (double[]){ __VA_ARGS__ }
#define QUERIES(...) \
  ((query *[]){ __VA_ARGS__ }, (int[]){ sizeof((query *[]){ __VA_ARGS__ }) / sizeof(query *) })


static void PutQueriesInQuery(query * Q, int n, query * Qstack[], int * Qlen)
{
  if (n > *Qlen) FatalError(GGERR_REQUIRES_MORE_GRAPHS, GetCurInstrStr().s, n, *Qlen);
  ALLOC(Q->Qparam, n);
  int firstQ = *Qlen - n;
  for (int i = 0; i < n; ++i) {
    query * subQ = Qstack[firstQ + i];
    Q->Qparam[i] = subQ;
    if (subQ->not || subQ->permute || subQ->dele != 0. || subQ->delv != 0. || subQ->delv_n != 0 || subQ->redirect != 0. ||
        subQ->star != 0 || subQ->apex != 0) {
      CustomWarning("le graphe « %s » absorbé a au moins une option ignorée.", subQ->gName);
    }
  }
  Q->QparamLen = n;
  *Qlen = firstQ;
}


static query * PutGraphConfig(GraphConfig conf, query * Qstack[], int * Qlen)
{
  query * Q = new_query();

  Q->adj = conf.adjFct;
  if (conf.nbFixedInts > 0) {
    if (conf.userIntsFirstIndex <= 0) {
      memcpy(Q->param + max(0, conf.nbUserInts), conf.iParams, sizeof(*Q->param) * conf.nbFixedInts);
    } else {
      memcpy(Q->param, conf.iParams, sizeof(*Q->param) * conf.userIntsFirstIndex);
      memcpy(Q->param + conf.userIntsFirstIndex + conf.nbUserInts, conf.iParams + conf.userIntsFirstIndex,
        sizeof(*Q->param) * (conf.nbFixedInts - conf.userIntsFirstIndex));
    }
  }
  if (conf.nbFloats > 0) memcpy(Q->dparam, conf.dParams, sizeof(*Q->dparam) * conf.nbFloats);
  if (conf.nbQueries > 0 && conf.nbUserInts != PARAMS_QUERIES) PutQueriesInQuery(Q, conf.nbQueries, Qstack, Qlen);

  switch (conf.nbUserInts) {
  case PARAMS_GRID: { // "n p_1 ... p_n ."
    int k = ARGS.argi;
    while (!streq(NextArg("."), "."));
    int n = ARGS.argi - 1 - k;
    if (1 + n > PARMAX) REALLOC(Q->param, Q->paramLen = 1 + n);
    Q->param[0] = n;
    ARGS.argi = k;
    for (int t = 1; t <= n; ++t) {
      NextArg("entier_i", "%d", &Q->param[t]);
    }
    NextArg(".");
  } break;
  case PARAMS_HYPERCUBE: {
    int d; NextArg("d", "%d", &d);
    if (d + 1 > PARMAX) REALLOC(Q->param, Q->paramLen = d + 1);
    Q->param[0] = d;
    for (int k = 1; k <= d; ++k) Q->param[k] = 2;
  } break;
  case PARAMS_LOAD:
    Q->sparam = strdup(NextArg("fichier"));
    Q->loop = 1;
    break;
  case PARAMS_QUERIES: {
    int n; NextArg("n", "%d", &n);
    n += conf.nbQueries;
    PutQueriesInQuery(Q, n, Qstack, Qlen);
  } break;
  default: {
    int endUserParams = conf.userIntsFirstIndex + conf.nbUserInts;
    for (int paramNum = conf.userIntsFirstIndex; paramNum < endUserParams; ++paramNum) {
      NextArg("entier", "%d", &Q->param[paramNum]);
    }
  }
  }

  if (conf.not) {
    Q = PUT_GRAPH_CONFIG(&graphop_not, QUERIES(Q), (), .nbQueries = 1);
  }

  if (conf.directed) {
    Q->directed = true;
    Q->loop = 1;
  }
  Q->isGroup = conf.isGroup;

  if (conf.pos) SETT.pos = true;
  if (conf.XYtype != XY_NONE) SETT.XYtype = conf.XYtype;

  return Q;
}


static query * GraphConfigAlkane(void)
{
  int argLen = strlen(ARGS.curArg);

  // on ne s'embête pas si on n'a pas le suffixe "ane"
  if (argLen < 3 || !streq(ARGS.curArg + argLen - 3, "ane")) {
    return NULL;
  }

  cstring typeArg, specArg = ARGS.curArg;
  char typeArgBuf[argLen + 1], specArgBuf[argLen + 1];
  int typeVal, nbAtoms;
  if (streq(specArg, "alkane")) {
    typeArg = NextArg("type");
  } else if (sscanf(ARGS.curArg, "%[^-]-%[^\n]", typeArgBuf, specArgBuf) == 2) {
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
    if (streq(typeArg, alkTypesStr[alkType]) || (typeArgLen == 2 && strncmp(typeArg, alkTypesStr[alkType], 2) == 0)) {
      typeVal = alkType;
      goto alk1Done;
    }
  }
  if (!streq(typeArg, "n")) FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, ARGS.curArg, "type");
  typeVal = ALK_NOR;
alk1Done:

  if (streq(specArg, "alkane")) {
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
  Q->param[0] = typeVal;
  Q->param[1] = nbAtoms;
  SETT.label = 1;
  return Q;
}


query * ParseGraphArgs(void)
{
  query * Q = NULL;

  Q = GraphConfigAlkane();
  if (Q != NULL) return Q;

  /*
    Si le graphe demandé est « name », ces macros appellent PUT_GRAPH_CONFIG(), éventuellement suivi d'autres instructions.
    Afin de distinguer entre ces « éventuelles autres instructions » et les champs à mettre dans la GraphConfig,
    la liste de ces derniers (à l'exclusion du nom de la fonction d'adjacence) doit être entourée de parenthèses.
    Le premier champ (liste des paramètres entiers fixes) est obligatoire (c-à-d doit au moins être
    un couple de parenthèses vides) ; il en est déduit à la fois la longueur du tableau et son contenu.
    La macro D_PARAMS() permet d'avoir la même chose pour les paramètres flottants fixes.
  */
  #define GRAPH_ALIAS(name, adjFct, confFields, ...) \
    CASE_ARG(GRAPH_FORMAT(name)) { \
      Q = PUT_GRAPH_CONFIG(GRAPH_FCT(adjFct), (QSTACK.stack + 1, &QSTACK.cur), va_args(confFields)); \
      __VA_ARGS__ \
    }
  #define GRAPH_ALIAS_2(name1, name2, adjFct, confFields, ...) \
    CASE_ARG_IN(GRAPH_FORMAT(name1), GRAPH_FORMAT(name2)) { \
      Q = PUT_GRAPH_CONFIG(GRAPH_FCT(adjFct), (QSTACK.stack + 1, &QSTACK.cur), va_args(confFields)); \
      __VA_ARGS__ \
    }
  #define GRAPH_CONF(name, ...) GRAPH_ALIAS(name, name, __VA_ARGS__)
  #define GRAPH_CONF_2(name, altName, ...) GRAPH_ALIAS_2(name, altName, name, __VA_ARGS__)

  // deux macros pouvant être redéfinies pour modifier le format du nom et de la fonction
  #define GRAPH_FORMAT(name) #name
  #define GRAPH_FCT(adjFct) adjFct

  if (false);

  // Graphes externes
  GRAPH_CONF(load, ((0), PARAMS_LOAD))
  GRAPH_ALIAS(loadc, load, ((0), PARAMS_LOAD), {
      Q->genMode = GENMODE_INITONLY;
    })
  GRAPH_ALIAS(load-str, load, ((1), PARAMS_LOAD))
  GRAPH_ALIAS(load+, graphgroup_load, ((0), PARAMS_LOAD, .isGroup = true), {
      NextArg("delta-id", "%d", &Q->param[1]);
    })
  GRAPH_ALIAS(load-str+, graphgroup_load, ((1, 0), PARAMS_LOAD, .isGroup = true))

  // Graphes de base
    // 0 paramètre utilisateur
  GRAPH_CONF(tutte, (()))
  GRAPH_CONF(icosahedron, (()))
  GRAPH_CONF(rdodecahedron, (()))
  GRAPH_CONF(herschel, (()))
  GRAPH_ALIAS(goldner-harary, goldner_harary, (()))
  GRAPH_CONF(triplex, (()))
  GRAPH_CONF(jaws, (()))
  GRAPH_CONF(starfish, (()))
  GRAPH_CONF(fritsch, (()))
  GRAPH_CONF(zamfirescu, (()))
  GRAPH_CONF(hatzel, (()))
  GRAPH_CONF(soifer, (()))
  GRAPH_CONF(poussin, (()))
  GRAPH_CONF(errera, (()))
  GRAPH_CONF(kittell, (()))
  GRAPH_CONF(frucht, (()))
  GRAPH_CONF(moser, (()))
  GRAPH_CONF(markstrom, (()))
  GRAPH_CONF(robertson, (()))
  GRAPH_CONF(heawood4, (()))
  GRAPH_ALIAS(wiener-araya, wiener_araya, (()))
  GRAPH_CONF(hgraph, (()))
  GRAPH_CONF_2(rgraph, fish, (()))
  GRAPH_CONF(cricket, (()))
  GRAPH_CONF(moth, (()))
  GRAPH_CONF(dart, (()))
  GRAPH_CONF(antenna, (()))
  GRAPH_CONF(suzuki, (()))
  GRAPH_CONF(bull, (()))
  GRAPH_CONF(harborth, (()))
  GRAPH_CONF(doily, (()))
  GRAPH_CONF(schlafli, (()))
  /*GRAPH_CONF(ngon2, ((), .pos = true), {
      Q->sparam = strdup(NextArg("s"));
      Q->param[0] = strlen(Q->sparam) / 2 + 1;
      int t = Q->param[0] + 1;
      if (t > PARMAX) REALLOC(Q->param, Q->paramLen = t);
      for (int k = 1; k <= Q->param[0]; ++k) NextArg("l_i", "%d", &Q->param[k]);
    })*/
    // 1
  GRAPH_CONF(prime, ((), 1))
  GRAPH_CONF(gear, ((), 1))
  GRAPH_CONF(pstar, ((2), 1))
  GRAPH_CONF(paley, ((), 1))
  GRAPH_CONF_2(comb, centipede, ((), 1))
  GRAPH_CONF(sunlet, ((), 1))
  GRAPH_CONF(mycielski, ((), 1))
  GRAPH_CONF(treep, ((), 1))
  GRAPH_CONF(halin, ((), 1))
  GRAPH_CONF(windmill, ((), 1))
  GRAPH_CONF(interval, ((), 1))
  GRAPH_CONF(circle, ((), 1))
  GRAPH_CONF(permutation, ((), 1))
  GRAPH_CONF(pancake, ((), 1))
  GRAPH_CONF(bpancake, ((), 1))
  GRAPH_CONF(crown, ((), 1))
  GRAPH_CONF(shuffle, ((), 1))
  GRAPH_CONF(flip, ((), 1))
  GRAPH_CONF(apollonian, ((), 1))
  GRAPH_CONF(flower_snark, ((), 1))
  GRAPH_CONF(gabriel, ((), 1, .pos = true))
  //GRAPH_CONF(sgabriel, ((), 1, .pos = true))
  GRAPH_CONF(rng, ((), 1, .pos = true))
  GRAPH_CONF(mst, ((), 1, .pos = true))
  //GRAPH_CONF(mikado, ((), 1, .pos = true))
  GRAPH_CONF(antiprism, ((1), 1))
  GRAPH_CONF(butterfly, ((), 1))
  GRAPH_CONF(matching, ((), 1))
  GRAPH_CONF(polygon, ((), 1))
  GRAPH_CONF(cactus, ((), 1))
  GRAPH_CONF(helm, ((), 1))
  GRAPH_CONF(haar, ((), 1))
  GRAPH_CONF(margulis, ((), 1))
  GRAPH_CONF(parachute, ((), 1))
  GRAPH_CONF(biggs, ((), 1))
  GRAPH_CONF(tree_fibo, ((), 1, .directed = true))
  GRAPH_CONF(caterpillar, ((), 1))
  GRAPH_CONF_2(deltohedron, trapezohedron, ((), 1), {
      Q->param[0] /= 2;
    })
  GRAPH_CONF(udg, ((), 1, .pos = true), {
      NextArg("r", "%lf", &Q->dparam[0]);
      if (Q->dparam[0] < 0.) {
        Q->dparam[0] = sqrt(log(Q->param[0]) / Q->param[0]);
        /* Seuil théorique rc (cf. [EMY07], Theorem 6 avec d=p=2) :
           pour n=10,    rc=0.4798
           pour n=100,   rc=0.2145
           pour n=1000,  rc=0.08311
           pour n=10000, rc=0.03034 */
      }
    })
  GRAPH_CONF(rplg, ((), 1), {
      NextArg("t", "%lf", &Q->dparam[0]);
    })
    // 2
  GRAPH_CONF(arboricity, ((), 2))
  GRAPH_CONF(kout, ((), 2))
  GRAPH_CONF(ktree, ((0), 2))
  GRAPH_CONF(gpetersen, ((), 2))
  GRAPH_CONF(debruijn, ((), 2))
  GRAPH_CONF(kautz, ((), 2))
  GRAPH_CONF(gpstar, ((), 2))
  GRAPH_CONF(hexagon, ((), 2))
  GRAPH_CONF(whexagon, ((), 2))
  GRAPH_CONF(hanoi, ((), 2))
  GRAPH_CONF(sierpinski, ((), 2))
  GRAPH_CONF(banana, ((), 2))
  GRAPH_CONF(kpage, ((), 2))
  GRAPH_ALIAS(line-graph, linegraph, ((), 2))
  GRAPH_CONF(linial, ((), 2))
  GRAPH_CONF(linialc, ((), 2))
  GRAPH_CONF(expander, ((), 2))
  GRAPH_CONF(fan, ((), 2))
  GRAPH_CONF(split, ((), 2))
  GRAPH_CONF(behrend, ((), 2))
  GRAPH_CONF(turan, ((), 2))
  GRAPH_CONF(klein, ((), 2, .pos = true))
  GRAPH_CONF(knng, ((), 2, .pos = true))
  GRAPH_CONF(tree_part, ((), 2, .directed = true), {
      if (Q->variant.s != NULL) {
        Q->variant.i = atoi(Q->variant.s);
      }
    })
  GRAPH_CONF(tree_binom, ((), 2, .directed = true))
  GRAPH_CONF(squashed, ((), 2), {
      NextArg("p", "%lf", &Q->dparam[0]);
      if (Q->dparam[0] < 0) Q->dparam[0] = 1. / 3.; // proba par défaut
      CheckProba(Q->dparam[0]);
    })
  GRAPH_CONF(rig, ((), 2), {
      Q->param[0] = max(1, Q->param[0]); // n>0
      Q->param[1] = max(1, Q->param[1]); // k>0
      NextArg("p", "%lf", &Q->dparam[0]);
      if (Q->dparam[0] < 0) {
        Q->dparam[0] = log((double)Q->param[0]) / Q->param[1];
        if (Q->param[1] > Q->param[0]) {
          Q->dparam[0] = sqrt(Q->dparam[0] / Q->param[0]);
        }
      }
      CheckProba(Q->dparam[0]);
    })
    // 3
  GRAPH_CONF(sat, ((), 3))
  GRAPH_CONF(rarytree, ((), 3))
  GRAPH_CONF(barbell, ((), 3))
  GRAPH_CONF(planar, ((), 3))
  GRAPH_CONF(hyperbolic, ((), 3))
  GRAPH_CONF(kneser, ((), 3))
  GRAPH_CONF(pat, ((), 3, .pos = true))
  GRAPH_CONF(uno, ((), 3, .pos = true))
  GRAPH_CONF(ngon, ((), 3, .pos = true))
  GRAPH_CONF(        wpsl, ((0), 3, .pos = true))
  GRAPH_ALIAS(wpsld, wpsl, ((1), 3, .pos = true))
  GRAPH_ALIAS(upsl,  wpsl, ((2), 3, .pos = true))
  GRAPH_ALIAS(upsld, wpsl, ((3), 3, .pos = true))
  GRAPH_ALIAS(wdis,  wpsl, ((4), 3, .pos = true))
  GRAPH_ALIAS(wdisd, wpsl, ((5), 3, .pos = true))
  GRAPH_ALIAS(udis,  wpsl, ((6), 3, .pos = true))
  GRAPH_ALIAS(udisd, wpsl, ((7), 3, .pos = true))
  GRAPH_CONF(thetagone, ((), 3, .pos = true), {
      NextArg("w", "%lf", &Q->dparam[0]);
      CheckProba(Q->dparam[0]);
    })
  GRAPH_CONF(rlt, ((), 3, .XYtype = XY_MESH), {
      SETT.round = 0;
      SETT.Ymesh = Q->param[0]; // nb de colonnes
      SETT.Xmesh = Q->param[1]; // nb de lignes
    })
    // 4
  GRAPH_CONF(ringarytree, ((), 4))
  GRAPH_CONF(chess, ((), 4))
    // 5
  GRAPH_CONF(unok, ((), 5, .pos = true))
    // Grilles
  GRAPH_CONF(grid, ((), PARAMS_GRID))
  GRAPH_CONF(ring, ((), PARAMS_GRID))
  GRAPH_CONF(cage, ((), PARAMS_GRID))
  GRAPH_CONF(bdrg, ((), PARAMS_GRID))
  GRAPH_CONF(fdrg, ((), PARAMS_GRID))
  GRAPH_CONF(ggosset, ((), PARAMS_GRID))
  GRAPH_CONF(rectree, ((), PARAMS_GRID))
  GRAPH_CONF(rpartite, ((), PARAMS_GRID))
  GRAPH_CONF(aqua, ((), PARAMS_GRID, .directed = true))
  GRAPH_CONF(collatz, ((), PARAMS_GRID, .directed = true))
    // Hypercubes
  GRAPH_ALIAS(hypercube, grid, ((), PARAMS_HYPERCUBE))
  GRAPH_CONF(clebsch, ((), PARAMS_HYPERCUBE))

  // Graphes composés
  GRAPH_ALIAS(theta, thetagone, ((3), 1, .pos = true), {
      NextArg("k", "%d", &Q->param[2]); Q->param[2] = max(1, Q->param[2]);
      Q->dparam[0] = 6. / Q->param[2];
    })
  GRAPH_ALIAS(dtheta, thetagone, ((3), 1, .pos = true), {
      NextArg("k", "%d", &Q->param[2]); Q->param[2] = max(1, Q->param[2]);
      Q->dparam[0] = 3. / Q->param[2];
    })
  GRAPH_ALIAS(yao, thetagone, ((0), 1, .pos = true), {
      NextArg("k", "%d", &Q->param[2]); Q->param[2] = max(1, Q->param[2]);
      Q->dparam[0] = 2. / Q->param[2];
    })
  GRAPH_ALIAS(path, grid, ((1), 1, 1))
  GRAPH_ALIAS(torus, grid, ((2), 2, 1), {
      Q->param[1] *= -1;
      Q->param[2] *= -1;
    })
  GRAPH_ALIAS(mesh, grid, ((2), 2, 1))
  GRAPH_ALIAS(mobius, ring, ((3, 1), 1, 1), {
      Q->param[3] = Q->param[1] / 2;
    })
  GRAPH_ALIAS(ladder, grid, ((0, 2), 1, 2))
  GRAPH_ALIAS(johnson, kneser, ((), 2, .not = true), {
      Q->param[2] = Q->param[1] - 2;
    })
  GRAPH_ALIAS(odd, kneser, (([2] = 0)), {
      int n; NextArg("n", "%d", &n);
      Q->param[0] = 2 * n - 1;
      Q->param[1] = n - 1;
    })
  GRAPH_ALIAS(star, rpartite, ((2, 1), 1, 2))
  GRAPH_ALIAS(bipartite, rpartite, ((2), 2, 1))
  GRAPH_ALIAS_2(clique, complete, ring, ((1), 1, 1, .not = true))
  GRAPH_ALIAS(cycle, ring, ((2, 1), 1, 1))
  GRAPH_ALIAS(star-polygon, ring, ((2, 1), 1, 1, .pos = true, .XYtype = XY_DISK))
  GRAPH_ALIAS(convex-polygon, ring, ((2, 1), 1, 1, .pos = true, .XYtype = XY_CONVEX))
  GRAPH_ALIAS_2(stable, empty, ring, ((1), 1, 1))
  GRAPH_ALIAS(point, ring, ((1), 1, 1, .pos = true))
  GRAPH_ALIAS(random, ring, ((1), 1, 1, .not = true), {
      double p; NextArg("p", "%lf", &p);
      CheckProba(p);
      Q = PUT_GRAPH_CONFIG(&graphop_del_e, QUERIES(Q), (), D_PARAMS(1. - p), .nbQueries = 1);
    })
  GRAPH_ALIAS(cylinder, grid, ((2), 2, 1), {
      Q->param[2] *= -1;
    })
  GRAPH_ALIAS(sunflower, cage, ((3, 2, 0), 1, 1), {
      Q->param[1] *= 2;
    })
  GRAPH_ALIAS(wheel, ringarytree, ((1, 0, 2), 1, 2))
  GRAPH_ALIAS_2(tadpole, dragon, barbell, (([1] = 1)), {
      NextArg("n", "%d", &Q->param[0]); Q->param[0] *= -1;
      NextArg("p", "%d", &Q->param[2]);
    })
  GRAPH_ALIAS(pan, barbell, ((1, 1), 1), {
      Q->param[0] *= -1;
    })
  GRAPH_ALIAS(web, ringarytree, (([1] = 1, [3] = 2)), {
      NextArg("n", "%d", &Q->param[2]);
      NextArg("r", "%d", &Q->param[0]);
    })
  GRAPH_ALIAS(percolation, udg, ((), D_PARAMS(1.), .pos = true, .XYtype = XY_MESH), {
      SETT.round = 0;
      NextArg("a", "%d", &SETT.Xmesh);
      NextArg("b", "%d", &SETT.Ymesh);
      Q->param[0] = SETT.Xmesh * SETT.Ymesh; // nombre de sommets
      double p; NextArg("p", "%lf", &p);
      CheckProba(p);
      Q = PUT_GRAPH_CONFIG(&graphop_del_e, QUERIES(Q), (), D_PARAMS(1. - p), .nbQueries = 1);
      Q->norm = NORM_L1;
    })
  GRAPH_ALIAS(hudg, udg, ((), 1, .pos = true, .XYtype = XY_HYPER), { // paramétrage à revoir
      NextArg("r", "%lf", &Q->dparam[0]);
      SETT.XYpower = Q->dparam[0];
      Q->norm = NORM_HYPER;
    })
  GRAPH_ALIAS(plrg, bdrg, (()), {
      int n; NextArg("n", "%d", &n);
      double t; NextArg("t", "%lf", &t);
      free(Q->param);
      Q->param = power_law_seq(n, t, NULL);
      if (Q->param == NULL) {
        cstring prevArg = ARGS.argv[ARGS.argi - 1];
        char vals[strlen(prevArg) + strlen(ARGS.curArg) + 2];
        sprintf(vals, "%s %s", prevArg, ARGS.curArg);
        FatalErrorSeeHelp(GGERR_INVALID_VALUES_SEE_HELP, vals, "n t");
      }
      if (Q->param[0] + 1 < PARMAX) REALLOC(Q->param, PARMAX);
    })
  GRAPH_ALIAS(cubic, fdrg, ((2, 3), 1, 1))
  GRAPH_ALIAS(regular, fdrg, ((2), 2, 1))
  GRAPH_ALIAS(syracuse, collatz, ((5, 1, 0, 3, 1), 1, 1, .directed = true))
    // Kakutami
  GRAPH_ALIAS(kakutami_3x+1, collatz, ((5, 1, 0, 6, 2), 1, 1, .directed = true))
  GRAPH_ALIAS(kakutami_5x+1, collatz, ((13,
      //       mod6  relation
       3, 0, //  0    div2
      30, 6, //  1    5x+1
       3, 0, //  2    div2
       2, 0, //  3    div3
       3, 0, //  4    div2
      30, 6, //  5    5x+1
    ), 1, 1, .directed = true))
  GRAPH_ALIAS(kakutami_7x+1, collatz, ((61,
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
  GRAPH_ALIAS(farkas, collatz, ((25,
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
  GRAPH_ALIAS(tree, arboricity, ((1), 1))
  GRAPH_ALIAS(rbinary, rarytree, ((2, 0), 1))
  GRAPH_ALIAS(rbinaryz, rarytree, ((2, 1), 1))
  GRAPH_ALIAS(outerplanar, kpage, ((1), 1))
  GRAPH_ALIAS(squaregraph, planar, ((4, 4), 1))
  GRAPH_ALIAS(prism, gpetersen, ((1), 1))
  GRAPH_ALIAS(d-octahedron, matching, ((), 1, .not = true))
  GRAPH_ALIAS(nng, knng, ((1), 1, .pos = true))
  GRAPH_ALIAS(biggs-smith, biggs, ((17), 1))
  GRAPH_ALIAS(binary, ringarytree, ((2, 2, 0), 1))
  GRAPH_ALIAS(td-delaunay, thetagone, ((3, 3), 1, D_PARAMS(1.), .pos = true))
  GRAPH_ALIAS(parapluie, parachute, ((), 1, .not = true))
    // 2
  GRAPH_ALIAS(kpath, ktree, ((1), 2))
  GRAPH_ALIAS(kstar, ktree, ((2), 2))
  GRAPH_ALIAS(tw, ktree, ((0), 2), {
      Q = PUT_GRAPH_CONFIG(&graphop_del_e, QUERIES(Q), (), D_PARAMS(.5), .nbQueries = 1);
    })
  GRAPH_ALIAS(pw, ktree, ((1), 2), {
      Q = PUT_GRAPH_CONFIG(&graphop_del_e, QUERIES(Q), (), D_PARAMS(.5), .nbQueries = 1);
    })
  GRAPH_ALIAS(knight, chess, ((1, 2), 2))
  GRAPH_ALIAS(camel, chess, ((1, 3), 2))
  GRAPH_ALIAS(giraffe, chess, ((1, 4), 2))
  GRAPH_ALIAS(zebra, chess, ((2, 3), 2))
  GRAPH_ALIAS(antelope, chess, ((2, 4), 2))
  GRAPH_ALIAS(lollipop, barbell, ((0), 2))
    // 3
  GRAPH_ALIAS(arytree, ringarytree, ((0), 3))
    // 0
      // 1 paramètre fixe
  GRAPH_ALIAS_2(cube, hexahedron, crown, ((4)))
  GRAPH_ALIAS(octahedron, antiprism, ((3)))
  GRAPH_ALIAS(dodecahedron, gpetersen, ((10, 2)))
  GRAPH_ALIAS(associahedron, flip, ((6)))
  GRAPH_ALIAS(tietze, flower_snark, ((3)))
  GRAPH_ALIAS(grotzsch, mycielski, ((4)))
  GRAPH_ALIAS(egraph, comb, ((3)))
      // 2
  GRAPH_ALIAS(nauru, pstar, ((4, 2)))
  GRAPH_ALIAS(hajos, sierpinski, ((2, 3)))
  GRAPH_ALIAS(netgraph, sierpinski, ((2, 3), .not = true))
  GRAPH_ALIAS(house, grid, ((1, 5), .not = true))
  GRAPH_ALIAS(tetrahedron, ring, ((1, 4), .not = true))
  GRAPH_ALIAS(desargues, gpetersen, ((10, 3)))
  GRAPH_ALIAS(durer, gpetersen, ((6, 2)))
  GRAPH_ALIAS(mobius-kantor, gpetersen, ((8, 3)))
  GRAPH_ALIAS(gem, fan, ((4, 1)))
  GRAPH_ALIAS(diamond, fan, ((2, 2)))
  GRAPH_ALIAS(cross, banana, ((1, 4)))
  GRAPH_ALIAS_2(tgraph, fork, banana, ((1, 3)))
  GRAPH_ALIAS(ygraph, banana, ((3, 1)))
  GRAPH_ALIAS(cuboctahedron, linial, ((4, 2)))
  GRAPH_ALIAS(kite, banana, ((1, 3), .not = true))
  GRAPH_ALIAS(triangle, ring, ((2, 3, 1)))
      // 3
  GRAPH_ALIAS(claw, rpartite, ((2, 1, 3)))
  GRAPH_ALIAS(petersen, kneser, ((5, 2, 0)))
  GRAPH_ALIAS(banner, barbell, ((-4, 1, 1)))
  GRAPH_ALIAS(paw, barbell, ((-3, 1, 1)))
  GRAPH_ALIAS(theta0, barbell, ((-5, -5, -2)))
  GRAPH_ALIAS(utility, rpartite, ((2, 3, 3)))
  GRAPH_ALIAS(domino, grid, ((2, 2, 3)))
  GRAPH_ALIAS(hourglass, barbell, ((3, 3, 0)))
      // 4
  GRAPH_ALIAS(wagner, ring, ((3, 8, 1, 4)))
  GRAPH_ALIAS(heawood, cage, ((3, 14, 5, -5)))
  GRAPH_ALIAS(franklin, cage, ((3, 12, 5, -5)))
      // 5
  GRAPH_ALIAS(mcgee, cage, ((4, 24, 12, 7, -7)))
  GRAPH_ALIAS(bidiakis, cage, ((4, 12, -4, 6, 4)))
      // 6
  GRAPH_ALIAS(dyck, cage, ((5, 32, 5, 0, 13, -13)))
  GRAPH_ALIAS(gosset, ggosset, ((5, 8, 2, 3, 6, -1)))
      // 8
  GRAPH_ALIAS(pappus, cage, ((7, 18, 5, 7, -7, 7, -7, -5)))
  GRAPH_ALIAS(tutte-coexter, cage, ((7, 30, -7, 9, 13, -13, -9, 7)))
  GRAPH_ALIAS(gray, cage, ((7, 54, 7, -7, 25, -25, 13, -13)))
      // 14
  GRAPH_ALIAS(chvatal, cage, ((13, 12, 3, 6, 3, 6, 6, 3, 6, -3, 3, -3, 3, 3)))

  // Graphes opérations
  #undef GRAPH_FORMAT
  #undef GRAPH_FCT
  #define GRAPH_FORMAT(name) #name "*"
  #define GRAPH_FCT(adjFct) graphop_##adjFct
  GRAPH_CONF(not, ((), .nbQueries = 1))
  GRAPH_ALIAS(not-wl, not_wl, ((), .nbQueries = 1))
  GRAPH_ALIAS(del-e, del_e, ((), .nbQueries = 1), {
      NextArg("p", "%lf", &Q->dparam[0]);
      CheckProba(Q->dparam[0]);
    })
  GRAPH_CONF(half, ((), .directed = true, .nbQueries = 1))
  GRAPH_CONF(transpose, ((), .directed = true, .nbQueries = 1))
  GRAPH_CONF(accessible, ((), PARAMS_GRID, .nbQueries = 1))
  GRAPH_CONF(maincc, ((), .nbQueries = 1))
  GRAPH_ALIAS(line-graph, linegraph, ((), .nbQueries = 1))
  GRAPH_CONF(sum, ((), PARAMS_QUERIES))
  GRAPH_CONF(union, ((), PARAMS_QUERIES))
  GRAPH_ALIAS(v-union, v_union, ((), PARAMS_QUERIES))

  // Groupes de graphes
  #undef GRAPH_FORMAT
  #undef GRAPH_FCT
  #define GRAPH_FORMAT(name) #name "+"
  #define GRAPH_FCT(adjFct) graphgroup_##adjFct
  GRAPH_ALIAS(cc*, cc, ((), .nbQueries = 1, .isGroup = true))

  return Q;
}
