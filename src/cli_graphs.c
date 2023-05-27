#include "cli.h"
#include "settings.h"
#include "util.h"
#include "graphs/graphs.h"
#include "graph_output.h"


typedef struct {
  cstring name;
  adjacence * adjFct;
  int nbFixedIParams; int * iParams;
  int nbUserIParams, userIParamsFirstIndex;
  int nbDParams; double * dParams;
  bool directed;
  int loop;
  bool negate, pos;
  double delEdges;
  int XYtype;
  bool special; // sert surtout comme commentaire
} GraphParams;

enum {
  PARAMS_GRID = -100,
  PARAMS_HYPERCUBE,
  PARAMS_LOAD,
};


static int PutGraphParams(GraphParams par, query* Q, int argNum)
{
  Q->adj = par.adjFct;
  if (par.userIParamsFirstIndex <= 0) {
    memcpy(Q->param + par.nbUserIParams, par.iParams, sizeof(*Q->param) * par.nbFixedIParams);
  } else {
    memcpy(Q->param, par.iParams, sizeof(*Q->param) * par.userIParamsFirstIndex);
    memcpy(Q->param + par.userIParamsFirstIndex + par.nbUserIParams, par.iParams,
      sizeof(*Q->param) * (par.nbFixedIParams - par.userIParamsFirstIndex));
  }
  if (par.nbDParams > 0) memcpy(Q->dparam, par.dParams, sizeof(*Q->dparam) * par.nbDParams);

  if (par.directed) Q->directed = true;
  if (par.loop != 0) Q->loop = par.loop;
  if (par.negate) Q->not = !Q->not;

  if (par.pos) SETT.pos = true;
  if (par.delEdges != 0.) SETT.dele = par.delEdges;
  if (par.XYtype != XY_NONE) SETT.XYtype = par.XYtype;

  ++argNum;
  switch (par.nbUserIParams) {
  case 0:
    --argNum;
    CheckHelp(&argNum);
    break;
  case PARAMS_GRID: { // "n p_1 ... p_n ."
    int k = argNum;
    while (strcmp(GetArgInc(&argNum), ".") != 0);
    int n = argNum - 1 - k;
    if (1 + n > PARMAX) REALLOC(Q->param, 1 + n);
    Q->param[0] = n;
    for (int t = 0; t < n; ++t) {
      Q->param[1 + t] = atoi(CLI.argv[k + t]);
    }
  } break;
  case PARAMS_HYPERCUBE: {
    int d = atoi(GetArgInc(&argNum));
    if (d + 1 > PARMAX) REALLOC(Q->param, d + 1);
    Q->param[0] = d;
    for (int k = 1; k <= d; ++k) Q->param[k] = 2;
  } break;
  case PARAMS_LOAD:
    Q->sparam = strdup(GetArgInc(&argNum));
    break;
  default: {
      int endUserParams = par.userIParamsFirstIndex + par.nbUserIParams;
      for (int paramNum = par.userIParamsFirstIndex; paramNum < endUserParams; ++paramNum) {
        Q->param[paramNum] = atoi(GetArgInc(&argNum));
      }
    }
  }

  if (par.special) {
    if (false) {
    #define CASE_GRAPH(theName) else if (strcmp(par.name, #theName) == 0)

    // Graphes simples
    } CASE_GRAPH(udg) {
      Q->dparam[0] = atof(GetArgInc(&argNum));
      if (Q->dparam[0] < 0.) {
        Q->dparam[0] = sqrt(log((double)Q->param[0]) / Q->param[0]);
      }
      /* Seuil théorique rc (cf. [EMY07], Theorem 6 avec d=p=2) :
         pour n=10,    rc=0.4798
         pour n=100,   rc=0.2145
         pour n=1000,  rc=0.08311
         pour n=10000, rc=0.03034
       */

    } CASE_GRAPH(squashed) {
      Q->dparam[0] = atof(GetArgInc(&argNum));
      if (Q->dparam[0] < 0) Q->dparam[0] = 1. / 3.; // proba par défaut
      CheckProba(Q->dparam[0]);

    } CASE_GRAPH(rig) {
      Q->param[0] = max(1, Q->param[0]); // n>0
      Q->param[1] = max(1, Q->param[1]); // k>0
      Q->dparam[0] = atof(GetArgInc(&argNum));
      if (Q->dparam[0] < 0) {
        Q->dparam[0] = log((double)Q->param[0]) / Q->param[1];
        if (Q->param[1] > Q->param[0]) {
          Q->dparam[0] = sqrt(Q->dparam[0] / Q->param[0]);
        }
      }
      CheckProba(Q->dparam[0]);

    } CASE_GRAPH(rplg) {
      Q->dparam[0] = atof(GetArgInc(&argNum));

    } CASE_GRAPH(thetagone) {
      CheckProba(Q->dparam[0] = atof(GetArgInc(&argNum)));

    } CASE_GRAPH(deltohedron) {
      Q->param[0] /= 2;

    } CASE_GRAPH(ngon2) {
      Q->sparam = strdup(GetArgInc(&argNum));
      Q->param[0] = strlen(Q->sparam) / 2 + 1;
      int t = Q->param[0] + 1;
      if (t > PARMAX) REALLOC(Q->param, t);
      for (int k = 1; k <= Q->param[0]; ++k) Q->param[k] = atoi(GetArgInc(&argNum));

    } CASE_GRAPH(rlt) {
      SETT.round = 0;
      SETT.Ymesh = Q->param[0]; // nb de colonnes
      SETT.Xmesh = Q->param[1]; // nb de lignes

    } CASE_GRAPH(loadc) {
      SETT.loadc = 1;
      SETT.format = F_no;

    // Graphes composés
    } CASE_GRAPH(theta) {
      Q->param[2] = max(1, atoi(GetArgInc(&argNum)));
      Q->dparam[0] = 6. / Q->param[2];

    } CASE_GRAPH(dtheta) {
      Q->param[2] = max(1, atoi(GetArgInc(&argNum)));
      Q->dparam[0] = 3. / Q->param[2];

    } CASE_GRAPH(yao) {
      Q->param[2] = max(1, atoi(GetArgInc(&argNum)) / 2);
      Q->dparam[0] = 2. / Q->param[2];

    } CASE_GRAPH(torus) {
      Q->param[1] *= -1;
      Q->param[2] *= -1;

    } CASE_GRAPH(mobius) {
      Q->param[3] = Q->param[1] / 2;

    } CASE_GRAPH(johnson) {
      Q->param[2] = Q->param[1] - 2;

    } CASE_GRAPH(odd) {
      int n = atoi(GetArgInc(&argNum));
      Q->param[0] = 2 * n - 1;
      Q->param[1] = n - 1;

    } CASE_GRAPH(random) {
      SETT.dele = 1. - atof(GetArgInc(&argNum));

    } CASE_GRAPH(cylinder) {
      Q->param[2] *= -1;

      /*
    } CASE_GRAPH(caterpillar) {
      int k = Q->param[1]; // nb de sommets total
      STAR = randomu(k); // entre 0...k-1 sommets de deg=1. Active l'opération star()
      Q->param[1] = k-STAR; // Q->param[0]=nb de sommets du chemin, qui est >=1
      */

    } CASE_GRAPH(sunflower) {
      Q->param[1] *= 2;

    } CASE_GRAPH(dragon) {
      Q->param[0] = -atoi(GetArgInc(&argNum));
      Q->param[2] = atoi(GetArgInc(&argNum));

    } CASE_GRAPH(pan) {
      Q->param[0] *= -1;

    } CASE_GRAPH(web) {
      Q->param[2] = atoi(GetArgInc(&argNum));
      Q->param[0] = atoi(GetArgInc(&argNum));

    } CASE_GRAPH(percolation) {
      SETT.round = 0;
      SETT.Xmesh = atoi(GetArgInc(&argNum));
      SETT.Ymesh = atoi(GetArgInc(&argNum));
      Q->param[0] = SETT.Xmesh * SETT.Ymesh; // nombre de sommets
      CheckProba(SETT.dele = 1. - atof(GetArgInc(&argNum))); // proba existence arête
      SETT.norm = NORM_L1;

    } CASE_GRAPH(hudg) { // paramétrage à revoir
      SETT.XYpower = Q->dparam[0] = atof(GetArgInc(&argNum));
      SETT.norm = NORM_HYPER;

    } CASE_GRAPH(plrg) {
      int n = atoi(GetArgInc(&argNum));
      double t = atof(GetArgInc(&argNum));
      free(Q->param);
      Q->param = power_law_seq(n, t, NULL);
      if (Q->param == NULL) FatalError(6);
      if (Q->param[0] + 1 < PARMAX) REALLOC(Q->param, PARMAX);

    } else {
      DEBUG(
        printf("[DEBUG] Le graphe est censé avoir des paramètres spéciaux…!!!\n");
      );
    }
  }

  return argNum;
}


static bool GraphParamsAlkane(query* Q, int* argNum)
{
  int argLen = strlen(CLI.argv[*argNum]);

  // On ne s'embête pas si on n'a pas le suffixe "ane"
  if (argLen < 3 || strcmp(CLI.argv[*argNum] + argLen - 3, "ane") != 0) {
    return false;
  }

  cstring typeArg, specArg;
  char typeArgBuf[argLen + 1], specArgBuf[argLen + 1];
  if (sscanf(CLI.argv[*argNum], "%[^-]-%s", typeArgBuf, specArgBuf) == 2) {
    typeArg = typeArgBuf;
    specArg = specArgBuf;
  } else {
    specArg = CLI.argv[*argNum];
    if (strcmp(specArg, "alkane") == 0) {
      NextArg(argNum);
      typeArg = CLI.argv[*argNum];
    } else {
      Q->param[0] = ALK_NOR;
      goto alk1Done;
    }
  }
  cstring const alkTypesStr[] = {
      [ALK_NOR] = "normal",
      [ALK_CYC] = "cyclo",
      [ALK_ISO] = "iso",
      [ALK_NEO] = "neo",
      [ALK_SEC] = "sec",
      [ALK_TER] = "tert",
    };
  int typeArgLen = strlen(typeArg);
  for (int alkType = 0; alkType < ARRAY_SIZE(alkTypesStr); ++alkType) {
    if (strcmp(typeArg, alkTypesStr[alkType]) == 0 || (typeArgLen == 2 && strncmp(typeArg, alkTypesStr[alkType], 2) == 0)) {
      Q->param[0] = alkType;
      goto alk1Done;
    }
  }
  CheckError(strcmp(typeArg, "n") != 0, 6);
  Q->param[0] = ALK_NOR;
alk1Done:

  if (strcmp(specArg, "alkane") == 0) {
    NextArg(argNum);
    Q->param[1] = atoi(CLI.argv[*argNum]);
    goto alk2Done;
  }
  cstring const alkSpecsStr[] =
      { NULL, "methane", "ethane", "propane", "butane", "pentane", "hexane", "heptane", "octane", "nonane" };
  for (int nbAtoms = 1; nbAtoms < ARRAY_SIZE(alkSpecsStr); ++nbAtoms) {
    if (strcmp(specArg, alkSpecsStr[nbAtoms]) == 0) {
      Q->param[1] = nbAtoms;
      goto alk2Done;
    }
  }
  return false;
alk2Done:

  Q->adj = alkane;
  SETT.label = 1;
  ++*argNum;
  return true;
}


int ParseGraphArgs(query* Q, int argNum)
{
  #define GRAPH_ALIAS(name, adjFct, iParams, ...) \
    { #name, &adjFct, ARRAY_SIZE((int[]){ va_args(iParams) }), (int[]){ va_args(iParams) }, __VA_ARGS__ }
  #define GRAPH_PARAMS(name, ...) GRAPH_ALIAS(name, name, __VA_ARGS__)
  #define SAME_AS_NEXT(name) { #name }
  #define D_PARAMS(...) \
    .nbDParams = ARRAY_SIZE((double[]){ __VA_ARGS__ }), (double[]){ __VA_ARGS__ }

  GraphParams const graphsPar[] = {
    // Graphes de base
    GRAPH_PARAMS(tutte, (), 0),
    GRAPH_PARAMS(prime, (), 1),
    GRAPH_PARAMS(arboricity, (), 2),
    GRAPH_PARAMS(sat, (), 3),
    GRAPH_PARAMS(ringarytree, (), 4),
    GRAPH_PARAMS(unok, (), 5, .pos = true),
    GRAPH_PARAMS(grid, (), PARAMS_GRID),
    GRAPH_ALIAS(hypercube, grid, (), PARAMS_HYPERCUBE),
    GRAPH_PARAMS(udg, (), 1, .pos = true, .special = true),
    GRAPH_PARAMS(squashed, (), 2, .special = true),
    GRAPH_PARAMS(rig, (), 2, .special = true),
    GRAPH_PARAMS(rplg, (), 1, .special = true),
    GRAPH_PARAMS(thetagone, (), 3, .pos = true, .special = true),
    SAME_AS_NEXT(trapezohedron),
      GRAPH_PARAMS(deltohedron, (), 1, .special = true),
    GRAPH_PARAMS(load, (), PARAMS_LOAD),
    GRAPH_PARAMS(ngon2, (), .pos = true, .special = true),
    GRAPH_PARAMS(rlt, (), 3, .XYtype = XY_MESH, .special = true),
      // Avec types de paramètres déjà rencontrés
    GRAPH_PARAMS(clebsch, (), PARAMS_HYPERCUBE),
    GRAPH_ALIAS(loadc, load, (), PARAMS_LOAD),
        // Grilles
    GRAPH_PARAMS(ring, (), PARAMS_GRID),
    GRAPH_PARAMS(cage, (), PARAMS_GRID),
    GRAPH_PARAMS(bdrg, (), PARAMS_GRID),
    GRAPH_PARAMS(fdrg, (), PARAMS_GRID),
    GRAPH_PARAMS(ggosset, (), PARAMS_GRID),
    GRAPH_PARAMS(rectree, (), PARAMS_GRID),
    GRAPH_PARAMS(rpartite, (), PARAMS_GRID),
    GRAPH_PARAMS(aqua, (), PARAMS_GRID, .directed = true),
    GRAPH_PARAMS(collatz, (), PARAMS_GRID, .directed = true, .loop = 1),
      // 0 paramètre utilisateur
    GRAPH_PARAMS(icosahedron, ()),
    GRAPH_PARAMS(rdodecahedron, ()),
    GRAPH_PARAMS(herschel, ()),
    GRAPH_ALIAS(goldner-harary, goldner_harary, ()),
    GRAPH_PARAMS(triplex, ()),
    GRAPH_PARAMS(jaws, ()),
    GRAPH_PARAMS(starfish, ()),
    GRAPH_PARAMS(fritsch, ()),
    GRAPH_PARAMS(zamfirescu, ()),
    GRAPH_PARAMS(hatzel, ()),
    GRAPH_PARAMS(soifer, ()),
    GRAPH_PARAMS(poussin, ()),
    GRAPH_PARAMS(errera, ()),
    GRAPH_PARAMS(kittell, ()),
    GRAPH_PARAMS(frucht, ()),
    GRAPH_PARAMS(moser, ()),
    GRAPH_PARAMS(markstrom, ()),
    GRAPH_PARAMS(robertson, ()),
    GRAPH_PARAMS(heawood4, ()),
    GRAPH_ALIAS(wiener-araya, wiener_araya, ()),
    GRAPH_PARAMS(hgraph, ()),
    SAME_AS_NEXT(fish),
      GRAPH_PARAMS(rgraph, ()),
    GRAPH_PARAMS(cricket, ()),
    GRAPH_PARAMS(moth, ()),
    GRAPH_PARAMS(dart, ()),
    GRAPH_PARAMS(antenna, ()),
    GRAPH_PARAMS(suzuki, ()),
    GRAPH_PARAMS(bull, ()),
    GRAPH_PARAMS(harborth, ()),
    GRAPH_PARAMS(doily, ()),
    GRAPH_PARAMS(schlafli, ()),
      // 1
    GRAPH_PARAMS(gear, (), 1),
    GRAPH_PARAMS(pstar, (2), 1),
    GRAPH_PARAMS(paley, (), 1),
    SAME_AS_NEXT(centipede),
      GRAPH_PARAMS(comb, (), 1),
    GRAPH_PARAMS(sunlet, (), 1),
    GRAPH_PARAMS(mycielski, (), 1),
    GRAPH_PARAMS(treep, (), 1),
    GRAPH_PARAMS(halin, (), 1),
    GRAPH_PARAMS(windmill, (), 1),
    GRAPH_PARAMS(interval, (), 1),
    GRAPH_PARAMS(circle, (), 1),
    GRAPH_PARAMS(permutation, (), 1),
    GRAPH_PARAMS(pancake, (), 1),
    GRAPH_PARAMS(bpancake, (), 1),
    GRAPH_PARAMS(crown, (), 1),
    GRAPH_PARAMS(shuffle, (), 1),
    GRAPH_PARAMS(flip, (), 1),
    GRAPH_PARAMS(apollonian, (), 1),
    GRAPH_PARAMS(flower_snark, (), 1),
    GRAPH_PARAMS(gabriel, (), 1, .pos = true),
    GRAPH_PARAMS(sgabriel, (), 1, .pos = true),
    GRAPH_PARAMS(rng, (), 1, .pos = true),
    GRAPH_PARAMS(mst, (), 1, .pos = true),
    GRAPH_PARAMS(mikado, (), 1, .pos = true),
    GRAPH_PARAMS(antiprism, (1), 1),
    GRAPH_PARAMS(butterfly, (), 1),
    GRAPH_PARAMS(matching, (), 1),
    GRAPH_PARAMS(polygon, (), 1),
    GRAPH_PARAMS(cactus, (), 1),
    GRAPH_PARAMS(helm, (), 1),
    GRAPH_PARAMS(haar, (), 1),
    GRAPH_PARAMS(margulis, (), 1),
    GRAPH_PARAMS(parachute, (), 1),
    GRAPH_PARAMS(biggs, (), 1),
    GRAPH_PARAMS(tree_fibo, (), 1, .directed = true),
      // 2
    GRAPH_PARAMS(kout, (), 2),
    GRAPH_PARAMS(ktree, (0), 2),
    GRAPH_PARAMS(gpetersen, (), 2),
    GRAPH_PARAMS(debruijn, (), 2),
    GRAPH_PARAMS(kautz, (), 2),
    GRAPH_PARAMS(gpstar, (), 2),
    GRAPH_PARAMS(hexagon, (), 2),
    GRAPH_PARAMS(whexagon, (), 2),
    GRAPH_PARAMS(hanoi, (), 2),
    GRAPH_PARAMS(sierpinski, (), 2),
    GRAPH_PARAMS(banana, (), 2),
    GRAPH_PARAMS(kpage, (), 2),
    GRAPH_ALIAS(line-graph, linegraph, (), 2),
    GRAPH_PARAMS(linial, (), 2),
    GRAPH_PARAMS(linialc, (), 2),
    GRAPH_PARAMS(expander, (), 2),
    GRAPH_PARAMS(fan, (), 2),
    GRAPH_PARAMS(split, (), 2),
    GRAPH_PARAMS(behrend, (), 2),
    GRAPH_PARAMS(turan, (), 2),
    GRAPH_PARAMS(klein, (), 2, .pos = true),
    GRAPH_PARAMS(knng, (), 2, .pos = true),
    GRAPH_PARAMS(tree_part, (), 2, .directed = true),
    GRAPH_PARAMS(tree_binom, (), 2, .directed = true),
      // 3
    GRAPH_PARAMS(rarytree, (), 3),
    GRAPH_PARAMS(barbell, (), 3),
    GRAPH_PARAMS(planar, (), 3),
    GRAPH_PARAMS(hyperbolic, (), 3),
    GRAPH_PARAMS(kneser, (), 3),
    GRAPH_PARAMS(pat, (), 3, .pos = true),
    GRAPH_PARAMS(uno, (), 3, .pos = true),
    GRAPH_PARAMS(ngon, (), 3, .pos = true),
    GRAPH_PARAMS(      wpsl, (0), 3, .pos = true),
    GRAPH_ALIAS(wpsld, wpsl, (1), 3, .pos = true),
    GRAPH_ALIAS(upsl,  wpsl, (2), 3, .pos = true),
    GRAPH_ALIAS(upsld, wpsl, (3), 3, .pos = true),
    GRAPH_ALIAS(wdis,  wpsl, (4), 3, .pos = true),
    GRAPH_ALIAS(wdisd, wpsl, (5), 3, .pos = true),
    GRAPH_ALIAS(udis,  wpsl, (6), 3, .pos = true),
    GRAPH_ALIAS(udisd, wpsl, (7), 3, .pos = true),
      // 4
    GRAPH_PARAMS(chess, (), 4),

    // Graphes composés
    GRAPH_ALIAS(theta, thetagone, (3), 1, .pos = true, .special = true),
    GRAPH_ALIAS(dtheta, thetagone, (3), 1, .pos = true, .special = true),
    GRAPH_ALIAS(yao, thetagone, (0), 1, .pos = true, .special = true),
    GRAPH_ALIAS(path, grid, (1), 1, 1),
    GRAPH_ALIAS(torus, grid, (2), 2, 1, .special = true),
    GRAPH_ALIAS(mesh, grid, (2), 2, 1),
    GRAPH_ALIAS(mobius, ring, (3, 1), 1, 1, .special = true),
    GRAPH_ALIAS(ladder, grid, (0, 2), 1, 2),
    GRAPH_ALIAS(johnson, kneser, (), 2, .negate = true, .special = true),
    GRAPH_ALIAS(odd, kneser, ([2] = 0), .special = true),
    GRAPH_ALIAS(star, rpartite, (2, 1), 1, 2),
    GRAPH_ALIAS(bipartite, rpartite, (2), 2, 1),
    GRAPH_ALIAS(clique, ring, (1), 1, 1, .negate = true),
    GRAPH_ALIAS(cycle, ring, (2, 1), 1, 1),
    GRAPH_ALIAS(star-polygon, ring, (2, 1), 1, 1, .pos = true, .XYtype = XY_DISK),
    GRAPH_ALIAS(convex-polygon, ring, (2, 1), 1, 1, .pos = true, .XYtype = XY_CONVEX),
    SAME_AS_NEXT(stable),
      GRAPH_ALIAS(empty, ring, (1), 1, 1),
    GRAPH_ALIAS(point, ring, (1), 1, 1, .pos = true),
    GRAPH_ALIAS(random, ring, (1), 1, 1, .negate = true, .special = true),
    GRAPH_ALIAS(cylinder, grid, (2), 2, 1, .special = true),
    //GRAPH_ALIAS(caterpillar, grid, (1), 1, 1, .special = true),
    GRAPH_ALIAS(sunflower, cage, (3, 2, 0), 1, 1, .special = true),
    GRAPH_ALIAS(wheel, ringarytree, (1, 0, 2), 1, 2),
    SAME_AS_NEXT(tadpole),
      GRAPH_ALIAS(dragon, barbell, ([1] = 1), .special = true),
    GRAPH_ALIAS(pan, barbell, (1, 1), 1, .special = true),
    GRAPH_ALIAS(web, ringarytree, ([1] = 1, [3] = 2), .special = true),
    GRAPH_ALIAS(percolation, udg, (), D_PARAMS(1.), .pos = true, .XYtype = XY_MESH, .special = true),
    GRAPH_ALIAS(hudg, udg, (), 1, .pos = true, .XYtype = XY_HYPER, .special = true),
    GRAPH_ALIAS(plrg, bdrg, (), .special = true),
    GRAPH_ALIAS(cubic, fdrg, (2, 3), 1, 1),
    GRAPH_ALIAS(regular, fdrg, (2), 2, 1),
    GRAPH_ALIAS(syracuse, collatz, (5, 1, 0, 3, 1), 1, 1, .directed = true, .loop = 1),

      // Kakutami
    GRAPH_ALIAS(kakutami_3x+1, collatz, (5, 1, 0, 6, 2), 1, 1, .directed = true, .loop = 1),
    GRAPH_ALIAS(kakutami_5x+1, collatz, (13,
        //       mod6  relation
         3, 0, //  0    div2
        30, 6, //  1    5x+1
         3, 0, //  2    div2
         2, 0, //  3    div3
         3, 0, //  4    div2
        30, 6, //  5    5x+1
      ), 1, 1, .directed = true, .loop = 1),
    GRAPH_ALIAS(kakutami_7x+1, collatz, (61,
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
      ), 1, 1, .directed = true, .loop = 1),
    GRAPH_ALIAS(farkas, collatz, (25,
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
      ), 1, 1, .directed = true, .loop = 1),

      // Avec types de paramètres déjà rencontrés
        // 1 paramètre utilisateur
    GRAPH_ALIAS(tree, arboricity, (1), 1),
    GRAPH_ALIAS(rbinary, rarytree, (2, 0), 1),
    GRAPH_ALIAS(rbinaryz, rarytree, (2, 1), 1),
    GRAPH_ALIAS(outerplanar, kpage, (1), 1),
    GRAPH_ALIAS(squaregraph, planar, (4, 4), 1),
    GRAPH_ALIAS(prism, gpetersen, (1), 1),
    GRAPH_ALIAS(d-octahedron, matching, (), 1, .negate = true),
    GRAPH_ALIAS(nng, knng, (1), 1, .pos = true),
    GRAPH_ALIAS(biggs-smith, biggs, (17), 1),
    GRAPH_ALIAS(binary, ringarytree, (2, 2, 0), 1),
    GRAPH_ALIAS(td-delaunay, thetagone, (3, 3), 1, D_PARAMS(1.), .pos = true),
        // 2
    GRAPH_ALIAS(kpath, ktree, (1), 2),
    GRAPH_ALIAS(kstar, ktree, (2), 2),
    GRAPH_ALIAS(tw, ktree, (0), 2, .delEdges = .5),
    GRAPH_ALIAS(pw, ktree, (1), 2, .delEdges = .5),
    GRAPH_ALIAS(knight, chess, (1, 2), 2),
    GRAPH_ALIAS(camel, chess, (1, 3), 2),
    GRAPH_ALIAS(giraffe, chess, (1, 4), 2),
    GRAPH_ALIAS(zebra, chess, (2, 3), 2),
    GRAPH_ALIAS(antelope, chess, (2, 4), 2),
    GRAPH_ALIAS(lollipop, barbell, (0), 2),
        // 3
    GRAPH_ALIAS(arytree, ringarytree, (0), 3),
        // 0
          // 0 paramètre fixe
    GRAPH_ALIAS(parapluie, parachute, (), .negate = true),
          // 1
    SAME_AS_NEXT(cube),
      GRAPH_ALIAS(hexahedron, crown, (4)),
    GRAPH_ALIAS(octahedron, antiprism, (3)),
    GRAPH_ALIAS(dodecahedron, gpetersen, (10, 2)),
    GRAPH_ALIAS(associahedron, flip, (6)),
    GRAPH_ALIAS(tietze, flower_snark, (3)),
    GRAPH_ALIAS(grotzsch, mycielski, (4)),
    GRAPH_ALIAS(egraph, comb, (3)),
          // 2
    GRAPH_ALIAS(nauru, pstar, (4, 2)),
    GRAPH_ALIAS(hajos, sierpinski, (2, 3)),
    GRAPH_ALIAS(netgraph, sierpinski, (2, 3), .negate = true),
    GRAPH_ALIAS(house, grid, (1, 5), .negate = true),
    GRAPH_ALIAS(tetrahedron, ring, (4, 0), .negate = true),
    GRAPH_ALIAS(desargues, gpetersen, (10, 3)),
    GRAPH_ALIAS(durer, gpetersen, (6, 2)),
    GRAPH_ALIAS(mobius-kantor, gpetersen, (8, 3)),
    GRAPH_ALIAS(gem, fan, (4, 1)),
    GRAPH_ALIAS(diamond, fan, (2, 2)),
    GRAPH_ALIAS(cross, banana, (1, 4)),
    SAME_AS_NEXT(tgraph),
      GRAPH_ALIAS(fork, banana, (1, 3)),
    GRAPH_ALIAS(ygraph, banana, (3, 1)),
    GRAPH_ALIAS(cuboctahedron, linial, (4, 2)),
    GRAPH_ALIAS(kite, banana, (1, 3), .negate = true),
          // 3
    GRAPH_ALIAS(claw, rpartite, (2, 1, 3)),
    GRAPH_ALIAS(petersen, kneser, (5, 2, 0)),
    GRAPH_ALIAS(banner, barbell, (-4, 1, 1)),
    GRAPH_ALIAS(paw, barbell, (-3, 1, 1)),
    GRAPH_ALIAS(theta0, barbell, (-5, -5, -2)),
    GRAPH_ALIAS(utility, rpartite, (2, 3, 3)),
    GRAPH_ALIAS(domino, grid, (2, 2, 3)),
    GRAPH_ALIAS(hourglass, barbell, (3, 3, 0)),
          // 4
    GRAPH_ALIAS(wagner, ring, (3, 8, 1, 4)),
    GRAPH_ALIAS(heawood, cage, (3, 14, 5, -5)),
    GRAPH_ALIAS(franklin, cage, (3, 12, 5, -5)),
          // 5
    GRAPH_ALIAS(mcgee, cage, (4, 24, 12, 7, -7)),
    GRAPH_ALIAS(bidiakis, cage, (4, 12, -4, 6, 4)),
          // 6
    GRAPH_ALIAS(dyck, cage, (5, 32, 5, 0, 13, -13)),
    GRAPH_ALIAS(gosset, ggosset, (5, 8, 2, 3, 6, -1)),
          // 8
    GRAPH_ALIAS(pappus, cage, (7, 18, 5, 7, -7, 7, -7, -5)),
    GRAPH_ALIAS(tutte-coexter, cage, (7, 30, -7, 9, 13, -13, -9, 7)),
    GRAPH_ALIAS(gray, cage, (7, 54, 7, -7, 25, -25, 13, -13)),
          // 14
    GRAPH_ALIAS(chvatal, cage, (13, 12, 3, 6, 3, 6, 6, 3, 6, -3, 3, -3, 3, 3)),
  };

  for (int graphNum = 0; graphNum < ARRAY_SIZE(graphsPar); ++graphNum) {
    if (EQUAL(graphsPar[graphNum].name)) {
      while (graphsPar[graphNum].adjFct == NULL) ++graphNum;
      return PutGraphParams(graphsPar[graphNum], Q, argNum);
    }
  }

  GraphParamsAlkane(Q, &argNum);

  return argNum;
}
