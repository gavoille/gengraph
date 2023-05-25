#include "cli.h"
#include "settings.h"
#include "util.h"
#include "graphs/graphs.h"
#include "graph_output.h"


int ParseGraphArg(query* Q, int i)
{
  int k, t;

  /*******************/
  /* graphes de base */
  /*******************/

  if EQUAL("tutte"){
      Q->adj=tutte;
      goto param0;
    }
  if EQUAL("prime"){
      Q->adj=prime;
      goto param1;
    }
  if EQUAL("arboricity"){
      Q->adj=arboricity;
      goto param2;
    }
  if EQUAL("sat"){
      Q->adj=sat;
      goto param3;
    }
  if EQUAL("ringarytree"){
      Q->adj=ringarytree;
      goto param4;
    }
  if EQUAL("unok"){
      Q->adj=unok; SETT.pos=1;
      goto param5;
    }
  if EQUAL("grid"){
      Q->adj=grid;
      goto param_grid;
    }
  if EQUAL("hypercube"){
      Q->adj=grid;
      goto param_hypercube;
    }
  if EQUAL("udg"){ i++;
      Q->adj=udg; SETT.pos=1;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->dparam[0]=atof(GetArgInc(&i));
      if(Q->dparam[0]<0) Q->dparam[0]=sqrt(log((double)Q->param[0])/(double)Q->param[0]);
      /* Threshold théorique rc (cf. [EMY07], Theorem 6 avec d=p=2):
         pour n=10,    rc=0.4798
         pour n=100,   rc=0.2145
         pour n=1000,  rc=0.08311
         pour n=10000, rc=0.03034
       */
      return i;
    }
  if EQUAL("squashed"){ i++;
      Q->adj=squashed;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->param[1]=atoi(GetArgInc(&i));
      Q->dparam[0]=atof(GetArgInc(&i));
      if(Q->dparam[0]<0) Q->dparam[0]=1.0/3; /* proba par défaut */
      Q->dparam[0]=CheckProba(Q->dparam[0]);
      return i;
    }
  if EQUAL("rig"){ i++;
      Q->adj=rig;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->param[0]=max(Q->param[0],1); /* n>0 */
      Q->param[1]=atoi(GetArgInc(&i));
      Q->param[1]=max(Q->param[1],1); /* k>0 */
      Q->dparam[0]=atof(GetArgInc(&i));
      if(Q->dparam[0]<0){
        Q->dparam[0]=log((double)Q->param[0])/(double)Q->param[1];
        if(Q->param[1]>Q->param[0]) Q->dparam[0]=sqrt(Q->dparam[0]/(double)Q->param[0]);
      }
      Q->dparam[0]=CheckProba(Q->dparam[0]); /* proba */
      return i;
    }
  if EQUAL("rplg"){ i++;
      Q->adj=rplg;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->dparam[0]=atof(GetArgInc(&i));
      return i;
    }
  if EQUAL("thetagone"){ i++;
      Q->adj=thetagone; SETT.pos=1;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->param[1]=atoi(GetArgInc(&i));
      Q->param[2]=atoi(GetArgInc(&i));
      Q->dparam[0]=CheckProba(atof(GetArgInc(&i)));
      return i;
    }
  if(EQUAL("deltohedron")||EQUAL("trapezohedron")){ i++;
      Q->adj=deltohedron;
      Q->param[0]=(atoi(GetArgInc(&i))<<1);
      return i;
    }
  if EQUAL("load"){
    param_load:
      i++;
      Q->adj=load;
      Q->sparam=strdup(GetArgInc(&i));
      return i;
    }
  if EQUAL("ngon2"){ i++;
      SETT.pos=1;
      Q->adj=ngon2;
      Q->sparam=strdup(GetArgInc(&i));
      Q->param[0]=strlen(Q->sparam)/2+1;
      int t=Q->param[0]+1;
      if(t>PARMAX){ free(Q->param); ALLOC(Q->param,t); }
      for(k=1;k<=Q->param[0];k++) Q->param[k]=atoi(GetArgInc(&i)); // lit les valeurs
      return i;
    }
  if EQUAL("rlt"){ i++;
      Q->adj=rlt;
      SETT.pos=1; SETT.round=0; SETT.XYtype=XY_MESH;
      Q->param[0]=SETT.Ymesh=atoi(GetArgInc(&i)); // nb de colonnes
      Q->param[1]=SETT.Xmesh=atoi(GetArgInc(&i)); // nb de lignes
      Q->param[2]=atoi(GetArgInc(&i));
      return i;
    }
  if EQUAL("alkane"){ NextArg(&i);
      Q->adj=alkane; SETT.label=1;
      Q->param[0]=-1;
      if(EQUAL("normal")||EQUAL("no")) Q->param[0]=ALK_NOR;
      if(EQUAL("cyclo") ||EQUAL("cy")) Q->param[0]=ALK_CYC;
      if(EQUAL("iso")   ||EQUAL("is")) Q->param[0]=ALK_ISO;
      if(EQUAL("neo")   ||EQUAL("ne")) Q->param[0]=ALK_NEO;
      if(EQUAL("sec")   ||EQUAL("se")) Q->param[0]=ALK_SEC;
      if(EQUAL("tert")  ||EQUAL("te")) Q->param[0]=ALK_TER;
      if(Q->param[0]<0) FatalError(6);
      i++;
      Q->param[1]=atoi(GetArgInc(&i));
      return i;
    }
  if SUFFIX("ane"){
      Q->param[0]=ALK_NOR; Q->param[1]=-1;
      if PREFIX("cyclo-")  Q->param[0]=ALK_CYC;
      if PREFIX("iso-")    Q->param[0]=ALK_ISO;
      if PREFIX("neo-")    Q->param[0]=ALK_NEO;
      if PREFIX("sec-")    Q->param[0]=ALK_SEC;
      if PREFIX("tert-")   Q->param[0]=ALK_TER;
      if SUFFIX("ethane")  Q->param[1]=2; // "ethane" prefix de "methane"
      if SUFFIX("methane") Q->param[1]=1; // attention à l'ordre
      if SUFFIX("propane") Q->param[1]=3;
      if SUFFIX("butane")  Q->param[1]=4;
      if SUFFIX("pentane") Q->param[1]=5;
      if SUFFIX("hexane")  Q->param[1]=6;
      if SUFFIX("heptane") Q->param[1]=7;
      if SUFFIX("octane")  Q->param[1]=8;
      if SUFFIX("nonane")  Q->param[1]=9;
      if SUFFIX("alkane"){ i++; Q->param[1]=atoi(GetArgInc(&i)); }
      if(Q->param[1]>=0){ Q->adj=alkane; SETT.label=1; goto param0; }
    }

  /* graphes de base avec type de paramètres déjà rencontrés */

  if EQUAL("clebsch"){ Q->adj=clebsch; goto param_hypercube; }
  if EQUAL("loadc"){ SETT.loadc=1; SETT.format=F_no; goto param_load; }
  //
  if EQUAL("ring"){ Q->adj=ring; goto param_grid; }
  if EQUAL("cage"){ Q->adj=cage; goto param_grid; }
  if EQUAL("bdrg"){ Q->adj=bdrg; goto param_grid; }
  if EQUAL("fdrg"){ Q->adj=fdrg; goto param_grid; }
  if EQUAL("ggosset"){ Q->adj=ggosset; goto param_grid; }
  if EQUAL("rectree"){ Q->adj=rectree; goto param_grid; }
  if EQUAL("rpartite"){ Q->adj=rpartite; goto param_grid; }
  if EQUAL("aqua"){ Q->adj=aqua; Q->directed=1; goto param_grid; }
  if EQUAL("collatz"){ Q->adj=collatz; Q->directed=1; Q->loop=1; goto param_grid; }
  //
  if EQUAL("icosahedron"){ Q->adj=icosahedron; goto param0; }
  if EQUAL("rdodecahedron"){ Q->adj=rdodecahedron; goto param0; }
  if EQUAL("herschel"){ Q->adj=herschel; goto param0; }
  if EQUAL("goldner-harary"){ Q->adj=goldner_harary; goto param0; }
  if EQUAL("triplex"){ Q->adj=triplex; goto param0; }
  if EQUAL("jaws"){ Q->adj=jaws; goto param0; }
  if EQUAL("starfish"){ Q->adj=starfish; goto param0; }
  if EQUAL("fritsch"){ Q->adj=fritsch; goto param0; }
  if EQUAL("zamfirescu"){ Q->adj=zamfirescu; goto param0; }
  if EQUAL("hatzel"){ Q->adj=hatzel; goto param0; }
  if EQUAL("soifer"){ Q->adj=soifer; goto param0; }
  if EQUAL("poussin"){ Q->adj=poussin; goto param0; }
  if EQUAL("errera"){ Q->adj=errera; goto param0; }
  if EQUAL("kittell"){ Q->adj=kittell; goto param0; }
  if EQUAL("frucht"){ Q->adj=frucht; goto param0; }
  if EQUAL("moser"){ Q->adj=moser; goto param0; }
  if EQUAL("markstrom"){ Q->adj=markstrom; goto param0; }
  if EQUAL("robertson"){ Q->adj=robertson; goto param0; }
  if EQUAL("heawood4"){ Q->adj=heawood4; goto param0; }
  if EQUAL("wiener-araya"){ Q->adj=wiener_araya; goto param0; }
  if EQUAL("hgraph"){ Q->adj=hgraph; goto param0; }
  if(EQUAL("rgraph")||EQUAL("fish")){ Q->adj=rgraph; goto param0; }
  if EQUAL("cricket"){ Q->adj=cricket; goto param0; }
  if EQUAL("moth"){ Q->adj=moth; goto param0; }
  if EQUAL("dart"){ Q->adj=dart; goto param0; }
  if EQUAL("antenna"){ Q->adj=antenna; goto param0; }
  if EQUAL("suzuki"){ Q->adj=suzuki; goto param0; }
  if EQUAL("bull"){ Q->adj=bull; goto param0; }
  if EQUAL("harborth"){ Q->adj=harborth; goto param0; }
  if EQUAL("doily"){ Q->adj=doily; goto param0; }
  if EQUAL("schlafli"){ Q->adj=schlafli; goto param0; }
  //
  if EQUAL("gear"){ Q->adj=gear; goto param1; }
  if EQUAL("pstar"){ Q->adj=pstar; Q->param[1]=2; goto param1; }
  if EQUAL("paley"){ Q->adj=paley; goto param1; }
  if(EQUAL("comb")||EQUAL("centipede")){ Q->adj=comb; goto param1; }
  if EQUAL("sunlet"){ Q->adj=sunlet; goto param1; }
  if EQUAL("mycielski"){ Q->adj=mycielski; goto param1; }
  if EQUAL("treep"){ Q->adj=treep; goto param1; }
  if EQUAL("halin"){ Q->adj=halin; goto param1; }
  if EQUAL("windmill"){ Q->adj=windmill; goto param1; }
  if EQUAL("interval"){ Q->adj=interval; goto param1; }
  if EQUAL("circle"){ Q->adj=circle; goto param1; }
  if EQUAL("permutation"){ Q->adj=permutation; goto param1; }
  if EQUAL("pancake"){ Q->adj=pancake; goto param1; }
  if EQUAL("bpancake"){ Q->adj=bpancake; goto param1; }
  if EQUAL("crown"){ Q->adj=crown; goto param1; }
  if EQUAL("shuffle"){ Q->adj=shuffle; goto param1; }
  if EQUAL("flip"){ Q->adj=flip; goto param1; }
  if EQUAL("apollonian"){ Q->adj=apollonian; goto param1; }
  if EQUAL("flower_snark"){ Q->adj=flower_snark; goto param1; }
  if EQUAL("gabriel"){ Q->adj=gabriel; SETT.pos=1; goto param1; }
  if EQUAL("sgabriel"){ Q->adj=sgabriel; SETT.pos=1; /*SETT.format=F_userdot;*/ goto param1; }
  if EQUAL("rng"){ Q->adj=rng; SETT.pos=1; goto param1; }
  if EQUAL("mst"){ Q->adj=mst; SETT.pos=1; goto param1; }
  if EQUAL("mikado"){ Q->adj=mikado; SETT.pos=1; goto param1; }
  if EQUAL("antiprism"){ Q->adj=antiprism; Q->param[1]=1; goto param1; }
  if EQUAL("butterfly"){ Q->adj=butterfly; goto param1; }
  if EQUAL("matching"){ Q->adj=matching; goto param1; }
  if EQUAL("polygon"){ Q->adj=polygon; goto param1; }
  if EQUAL("cactus"){ Q->adj=cactus; goto param1; }
  if EQUAL("helm"){ Q->adj=helm; goto param1; }
  if EQUAL("haar"){ Q->adj=haar; goto param1; }
  if EQUAL("margulis"){ Q->adj=margulis; goto param1; }
  if EQUAL("parachute"){ Q->adj=parachute; goto param1; }
  if EQUAL("biggs"){ Q->adj=biggs; goto param1; }
  if EQUAL("tree_fibo"){ Q->directed=1; Q->adj=tree_fibo; goto param1; }
  //
  if EQUAL("kout"){ Q->adj=kout; goto param2; }
  if EQUAL("ktree"){ Q->adj=ktree; Q->param[2]=0; goto param2; }
  if EQUAL("gpetersen"){ Q->adj=gpetersen; goto param2; }
  if EQUAL("debruijn"){ Q->adj=debruijn; goto param2; }
  if EQUAL("kautz"){ Q->adj=kautz; goto param2; }
  if EQUAL("gpstar"){ Q->adj=gpstar; goto param2; }
  if EQUAL("hexagon"){ Q->adj=hexagon; goto param2; }
  if EQUAL("whexagon"){ Q->adj=whexagon; goto param2; }
  if EQUAL("hanoi"){ Q->adj=hanoi; goto param2; }
  if EQUAL("sierpinski"){ Q->adj=sierpinski; goto param2; }
  if EQUAL("banana"){ Q->adj=banana; goto param2; }
  if EQUAL("kpage"){ Q->adj=kpage; goto param2; }
  if EQUAL("line-graph"){ Q->adj=linegraph; goto param2; }
  if EQUAL("linial"){ Q->adj=linial; goto param2; }
  if EQUAL("linialc"){ Q->adj=linialc; goto param2; }
  if EQUAL("expander"){ Q->adj=expander; goto param2; }
  if EQUAL("fan"){ Q->adj=fan; goto param2; }
  if EQUAL("split"){ Q->adj=split; goto param2; }
  if EQUAL("behrend"){ Q->adj=behrend; goto param2; }
  if EQUAL("turan"){ Q->adj=turan; goto param2; }
  if EQUAL("klein"){ Q->adj=klein; SETT.pos=1; goto param2; }
  if EQUAL("knng"){ Q->adj=knng; SETT.pos=1; goto param2; }
  if EQUAL("tree_part"){ Q->directed=1; Q->adj=tree_part; goto param2; }
  if EQUAL("tree_binom"){ Q->directed=1; Q->adj=tree_binom; goto param2; }
  //
  if EQUAL("rarytree"){ Q->adj=rarytree; goto param3; }
  if EQUAL("barbell"){ Q->adj=barbell; goto param3; }
  if EQUAL("planar"){ Q->adj=planar; goto param3; }
  if EQUAL("hyperbolic"){ Q->adj=hyperbolic; goto param3; }
  if EQUAL("kneser"){ Q->adj=kneser; goto param3; }
  if EQUAL("pat"){ Q->adj=pat; SETT.pos=1; goto param3; }
  if EQUAL("uno"){ Q->adj=uno; SETT.pos=1; goto param3; }
  if EQUAL("ngon"){ Q->adj=ngon; SETT.pos=1; goto param3; }
  if EQUAL("wpsl") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=0; goto param3; }
  if EQUAL("wpsld"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=1; goto param3; }
  if EQUAL("upsl") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=2; goto param3; }
  if EQUAL("upsld"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=3; goto param3; }
  if EQUAL("wdis") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=4; goto param3; }
  if EQUAL("wdisd"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=5; goto param3; }
  if EQUAL("udis") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=6; goto param3; }
  if EQUAL("udisd"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=7; goto param3; }
  //
  if EQUAL("chess"){ Q->adj=chess; goto param4; }


  #define GRAPH_ALIAS(name, adjFct, iParams, ...) \
    { #name, &adjFct, ARRAY_SIZE((int[]){ va_args(iParams) }), (int[]){ va_args(iParams) }, __VA_ARGS__ }
  #define GRAPH_PARAMS(name, ...) GRAPH_ALIAS(name, name, __VA_ARGS__)
  #define SAME_AS_NEXT(name) { #name }
  #define D_PARAMS(...) \
    .nbDParams = ARRAY_SIZE((double[]){ __VA_ARGS__ }), (double[]){ __VA_ARGS__ }

  struct GraphParams {
    char const * name;
    adjacence * adjFct;
    int nbFixedIParams; int * iParams;
    int nbUserIParams, nbUserIParamsShift;
    int nbDParams; double * dParams;
    bool directed;
    int loop;
    bool negate, pos;
    double delEdges;
    int XYtype;
    bool special;
  } const graphsPar[] = {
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

  #define CASE_GRAPH(the_name) else if (strcmp(par.name, #the_name) == 0)

  for (int graphNum = 0; graphNum < ARRAY_SIZE(graphsPar); ++graphNum) {
    struct GraphParams par = graphsPar[graphNum];
    if EQUAL(par.name) {
      while (par.adjFct == NULL) ++graphNum;

      Q->adj = par.adjFct;
      if (par.nbUserIParamsShift <= 0) {
        memcpy(Q->param + par.nbUserIParams, par.iParams, sizeof(*Q->param) * par.nbFixedIParams);
      } else {
        memcpy(Q->param, par.iParams, sizeof(*Q->param) * par.nbUserIParamsShift);
        memcpy(Q->param + par.nbUserIParamsShift + par.nbUserIParams, par.iParams,
          sizeof(*Q->param) * (par.nbFixedIParams - par.nbUserIParamsShift));
      }
      if (par.nbDParams > 0) memcpy(Q->dparam, par.dParams, sizeof(*Q->dparam) * par.nbDParams);
      if (par.directed) Q->directed = true;
      if (par.loop != 0) Q->loop = par.loop;
      if (par.negate) Q->not = !Q->not;
      if (par.pos) SETT.pos = true;
      if (par.delEdges != 0.) SETT.dele = par.delEdges;
      if (par.XYtype != XY_NONE) SETT.XYtype = par.XYtype;
      if (par.nbUserIParams == 0) {
        CheckHelp(&i);
      } else {
        ++i;
        int endUserParams = par.nbUserIParamsShift + par.nbUserIParams;
        for (int paramNum = par.nbUserIParamsShift; paramNum < endUserParams; ++paramNum) {
          Q->param[paramNum] = atoi(GetArgInc(&i));
        }
      }

      if (par.special) {
        if (false) {
        } CASE_GRAPH(theta) {
          Q->param[2] = max(1, atoi(GetArgInc(&i)));
          Q->dparam[0] = 6. / Q->param[2];
        } CASE_GRAPH(dtheta) {
          Q->param[2] = max(1, atoi(GetArgInc(&i)));
          Q->dparam[0] = 3. / Q->param[2];
        } CASE_GRAPH(yao) {
          Q->param[2] = max(1, atoi(GetArgInc(&i)) / 2);
          Q->dparam[0] = 2. / Q->param[2];
        } CASE_GRAPH(torus) {
          Q->param[1] *= -1;
          Q->param[2] *= -1;
        } CASE_GRAPH(mobius) {
          Q->param[3] = Q->param[1] / 2;
        } CASE_GRAPH(johnson) {
          Q->param[2] = Q->param[1] - 2;
        } CASE_GRAPH(odd) {
          int n = atoi(GetArgInc(&i));
          Q->param[0] = 2 * n - 1;
          Q->param[1] = n - 1;
        } CASE_GRAPH(random) {
          SETT.dele = 1 - atof(GetArgInc(&i));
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
          Q->param[0] = -atoi(GetArgInc(&i));
          Q->param[2] = atoi(GetArgInc(&i));
        } CASE_GRAPH(pan) {
          Q->param[0] *= -1;
        } CASE_GRAPH(web) {
          Q->param[2] = atoi(GetArgInc(&i));
          Q->param[0] = atoi(GetArgInc(&i));
        } CASE_GRAPH(percolation) {
          SETT.round = 0;
          SETT.Xmesh = atoi(GetArgInc(&i));
          SETT.Ymesh = atoi(GetArgInc(&i));
          Q->param[0] = SETT.Xmesh * SETT.Ymesh; // nombre de sommets
          SETT.dele = 1. - CheckProba(atof(GetArgInc(&i))); // proba existence arête
          SETT.norm = NORM_L1;
        } CASE_GRAPH(hudg) { // paramétrage à revoir
          Q->dparam[0] = atof(GetArgInc(&i));
          SETT.XYpower = Q->dparam[0];
          SETT.norm = NORM_HYPER;
        } CASE_GRAPH(plrg) {
          int n = atoi(GetArgInc(&i));
          double t = atof(GetArgInc(&i));
          free(Q->param);
          Q->param = power_law_seq(n, t, NULL);
          if (Q->param == NULL) FatalError(6);
          if (Q->param[0] + 1 < PARMAX) REALLOC(Q->param, PARMAX);
        } else {
          DEBUG(
            printf("Le graphe est censé avoir des paramètres spéciaux…!!!\n");
          );
        }
      }

      return i;
    }
  }

  if (false) {
    param0:
      CheckHelp(&i); /* CheckHelp() au lieu de i++ car aucun paramètre */
      return i;
    param1:
      i++;
      Q->param[0]=atoi(GetArgInc(&i));
      return i;
    param2:
      i++;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->param[1]=atoi(GetArgInc(&i));
      return i;
    param3:
      i++;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->param[1]=atoi(GetArgInc(&i));
      Q->param[2]=atoi(GetArgInc(&i));
      return i;
    param4:
      i++;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->param[1]=atoi(GetArgInc(&i));
      Q->param[2]=atoi(GetArgInc(&i));
      Q->param[3]=atoi(GetArgInc(&i));
      return i;
    param5:
      i++;
      Q->param[0]=atoi(GetArgInc(&i));
      Q->param[1]=atoi(GetArgInc(&i));
      Q->param[2]=atoi(GetArgInc(&i));
      Q->param[3]=atoi(GetArgInc(&i));
      Q->param[4]=atoi(GetArgInc(&i));
      return i;
    param_grid: // "p_1 ... p_n ." -> param[0]=n, param[1..n] = p_i
      k=++i; while(strcmp(GetArgInc(&i),".")); // NB: i-k = taille séquence avec "."
      if(i-k>PARMAX) REALLOC(Q->param,i-k); // extension du tableau
      for(t=k;t<i;t++) Q->param[t-k+1]=atoi(CLI.argv[t]); // lit les valeurs
      Q->param[0]=i-k-1; // nombre de valeurs sans le "."
      return i;
    param_hypercube:
      i++;
      int d=atoi(GetArgInc(&i));
      if(d+1>PARMAX){ free(Q->param); ALLOC(Q->param,d+1); }
      for(k=1;k<=d;k++) Q->param[k]=2;
      Q->param[0]=d;
      return i;
  }

  return i;
}
