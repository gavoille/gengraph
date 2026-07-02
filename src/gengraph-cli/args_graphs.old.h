#include "args.h"
#include "util.h"
#include <gengraph/util/math.h>
#include <gengraph/xy.h>
#include <gengraph/graphs/graphs.h>
#include <gengraph-formats/format.h>


/*
  Groupes de paramètres spéciaux attendus par les graphes, qui
  reviennent plusieurs fois. Ce sont des drapeaux qui peuvent être
  combinés avec |.
*/
enum {
  PARAMS_USERINTS = 1,  // une liste d’entiers terminée par « . », placée dans Q->param.i et précédée de sa longueur
  PARAMS_HYPERCUBE = 2, // un entier transformé en autant de « 2 », placés dans Q->param.i et précédés de l'entier
  PARAMS_LOAD = 4,      // un nom de fichier, placé dans Q->param.s[0]
  PARAMS_GROUP = 8,     // un groupe de graphes (ou les deux derniers graphes hors groupe), placé dans Q->param.Q
};

/*
  Configuration de base à appliquer à la requête pour une classe de
  graphes. Certaines classes de graphes y ajoutent des instructions de
  configuration spécifiques. L'idée derrière cette structure et la
  fonction PutGraphConfig() qui l'utilise est de pouvoir décrire les
  paramétrages courants par une liste de paramètres très concise.
*/
typedef struct {
  query_methods * adjFct;

  int nbFixedInts1; int * iConst1;  // valeurs fixes déterminées par « I_CONST1(1, 2, 3, ...) » pour Q->param.i
  int nbUserInts; // nombre d'entiers à prendre sur la ligne de commande
  char const * * userIntsNames; // leurs noms donnés par « I_USER("n", "m", ...) » pour afficher en cas d'erreur
  int nbFixedInts2; int * iConst2; // valeurs fixes déterminées par « I_CONST2(1, 2, 3, ...) » pour Q->param.i
  int nbFloats; double * dConst; // valeurs fixes fournies par « D_CONST(1.2, 3.4, ...) » pour Q->param.d
  int nbUserQueries; // nombre de requêtes précédentes à mettre dans Q->param.Q
  int nbFixedQueries; query * * Qarray; // liste de requêtes à absorber, pouvant se substituer à la pile (voir la macro QUERIES)
  int nbStrs; char const * * sConst; // chaînes fixes fournies par « S_CONST("…", ...) » pour Q->param.s
  int special; // type de l'énumération ci-dessus
  char const * userIntsFormat; // nom utilisé avec PARAMS_USERINTS, affiché en cas d'erreur

  // si les valeurs suivantes sont différentes de zéro, elles déterminent la valeur par défaut dans la requête
  int variant; // numéro de variante, mettre -1 pour lire sur la ligne de commande (avec le mot clef « variant »)
  bool directed;
  int loop; // -1 pour forcer Q->loop=false, 1 pour forcer Q->loop=true
  bool not, pos;
  int xyType;
  bool isGroup;
} GraphConfig;

/*
  Macros pour mettre facilement des tableaux statiques dans une
  GraphConfig. Un tableau de taille correspondante sera alloué dans
  Q->param, si bien que souvent, des valeurs seront données à ces macros
  non pas pour mettre une valeur fixe mais pour allouer une place dans
  laquelle écrire avec NextArg().
*/
#define I_CONST1(...) \
  .nbFixedInts1 = lit_array_len(int, { __VA_ARGS__ }), (int[]){ __VA_ARGS__ }
#define I_USER(...) \
  .nbUserInts = lit_array_len(char const *, { __VA_ARGS__ }), (char const *[]){ __VA_ARGS__ }
#define I_CONST2(...) \
  .nbFixedInts2 = lit_array_len(int, { __VA_ARGS__ }), (int[]){ __VA_ARGS__ }
#define D_CONST(...) \
  .nbFloats = lit_array_len(double, { __VA_ARGS__ }), (double[]){ __VA_ARGS__ }
#define S_CONST(...) \
  .nbStrs = lit_array_len(char const *, { __VA_ARGS__ }), (char const *[]){ __VA_ARGS__ }
#define QUERIES(...) \
  .nbFixedQueries = lit_array_len(query *, { __VA_ARGS__ }), (query *[]){ __VA_ARGS__ }


static void PutQueriesInQuery(query * Q, int n, query * Qarray[n])
/* Absorbe les requêtes de Qarray dans Q. */
{
  REALLOC(Q->param.Q, Q->param.QLen + n);
  for (int i = 0; i < n; ++i) {
    Q->param.Q[Q->param.QLen] = Qarray[i];
    ++Q->param.QLen;
  }
}


int * GetUserInts(int * userInts, size_t * len, char const * userName)
/*
  Lit sur la ligne de commande une liste d'entiers terminée par "." et
  l'ajoute à la fin d'userInts qui doit être de taille *len. userInts
  est réalloué et renvoyé. userInts et len peuvent tous les deux être
  NULL. userName est le nom de paramètre, affiché en cas d'erreur. Il
  peut contenir "%d", remplacé par le numéro d'entier lu.
*/
{
  int k = ARGS.argi;
  while (strcmp(NextArg("."), ".") != 0);
  int n = ARGS.argi - 1 - k, s = 0;
  if (len != NULL) {
    s = *len;
    *len += 1 + n;
  }
  REALLOC(userInts, s + 1 + n);
  userInts[s] = n;
  ARGS.argi = k;
  char argName[strlen(userName) + 16];
  for (int t = 1; t <= n; ++t) {
    sprintf(argName, userName, t);
    NextArg(argName, "%d", &userInts[s + t]);
  }
  NextArg(".");
  return userInts;
}


static query * PutGraphConfig(GraphConfig conf)
#define PutGraphConfig(...) PutGraphConfig((GraphConfig){ __VA_ARGS__ })
/*
  Met en place les données d'un graphe ou d'une option à partir de la
  configuration conf.
*/
{
  query * Q = new_query();

  Q->methods = conf.adjFct;

  Q->param.iLen = conf.nbFixedInts1 + conf.nbUserInts + conf.nbFixedInts2;
  ALLOC(Q->param.i, Q->param.iLen);
  if (conf.nbFixedInts1 > 0) {
    hm_memcpy(Q->param.i, conf.iConst1, conf.nbFixedInts1);
  }
  for (int paramNum = 0; paramNum < conf.nbUserInts; ++paramNum) {
    NextArg(conf.userIntsNames[paramNum], "%d", &Q->param.i[conf.nbFixedInts1 + paramNum]);
  }
  if (conf.nbFixedInts2 > 0) {
    hm_memcpy(Q->param.i + conf.nbFixedInts1 + conf.nbUserInts, conf.iConst2, conf.nbFixedInts2);
  }

  if (conf.nbFloats > 0) {
    Q->param.dLen = conf.nbFloats;
    ALLOC(Q->param.d, Q->param.dLen);
    hm_memcpy(Q->param.d, conf.dConst, conf.nbFloats);
  }

  if (conf.nbStrs > 0) {
    Q->param.sLen = conf.nbStrs;
    ALLOCZ(Q->param.s, Q->param.sLen, StrDup(conf.sConst[_i]));
  }

  if (conf.nbUserQueries > 0) {
    if (conf.nbUserQueries > QSTACK.cur + 1) {
      FatalError(conf.nbUserQueries == 1 ? GGERR_REQUIRES_GRAPH : GGERR_REQUIRES_MORE_GRAPHS,
        GetCurInstrStr().s, QSTACK.cur, conf.nbUserQueries);
    }
    PutQueriesInQuery(Q, conf.nbUserQueries, QSTACK.stack + (QSTACK.cur - conf.nbUserQueries + 1));
    QSTACK.cur -= conf.nbUserQueries;
  }
  if (conf.nbFixedQueries > 0) {
    PutQueriesInQuery(Q, conf.nbFixedQueries, conf.Qarray);
  }

  if ((conf.special & PARAMS_USERINTS) == PARAMS_USERINTS) {
    char const * argFormat = conf.userIntsFormat == NULL ? "entier_%d" : conf.userIntsFormat;
    Q->param.i = GetUserInts(Q->param.i, &Q->param.iLen, argFormat);
  }
  if ((conf.special & PARAMS_HYPERCUBE) == PARAMS_HYPERCUBE) {
    int d; NextArg("d", "%d", &d);
    int s = Q->param.iLen;
    Q->param.iLen += d + 1;
    REALLOC(Q->param.i, Q->param.iLen);
    Q->param.i[s] = d;
    for (int k = 1; k <= d; ++k) Q->param.i[s + k] = 2;
  }
  if ((conf.special & PARAMS_LOAD) == PARAMS_LOAD) {
    ++Q->param.sLen;
    REALLOC(Q->param.s, Q->param.sLen);
    Q->param.s[Q->param.sLen - 1] = StrDup(NextArg("fichier"));
  }
  if ((conf.special & PARAMS_GROUP) == PARAMS_GROUP) {
    if (HasClosedGroupAtEnd()) {
      --QSTACK.grpCur;
      group_info info = GetCurrentGroupInfo();
      PutQueriesInQuery(Q, info.nbQ, QSTACK.stack + info.firstQ);
      --QSTACK.grpCur;
      QSTACK.cur -= info.nbQ;
    } else {
      int nbAvailQ = QSTACK.grpCur < 0 ? QSTACK.cur + 1 : QSTACK.cur - QSTACK.groupSeps[QSTACK.grpCur].pos + 1,
        nbTakenQ = min(nbAvailQ, 2);
      QSTACK.cur -= nbTakenQ;
      PutQueriesInQuery(Q, nbTakenQ, QSTACK.stack + QSTACK.cur + 1);
    }
  }

  if (conf.not) {
    Q = PutGraphConfig(op_not, QUERIES(Q));
  }

  Q->variant = conf.variant;
  if (conf.directed) {
    Q->directed = Q->loop = true;
  }
  if (conf.loop != 0) {
    Q->loop = conf.loop > 0;
  }
  Q->isGroup = conf.isGroup;

  if (default_xy != NULL) {
    Q->xy = clone_query_xy(default_xy, 0);
  } else if (conf.pos || conf.xyType != XY_NONE) {
    Q->xy = new_query_xy();
  }
  if (conf.xyType != XY_NONE) {
    Q->xy->type = conf.xyType;
  }

  return Q;
}


static void ReadVariant(query * Q, int minV, int maxV)
/*
  Lit l'éventuel mot-clé « variant » après une commande de graphe ou
  d'opération, pour définir le numéro de variante à utiliser. Seuls
  quelques graphes et opérations l'acceptent : il faut mettre leur champ
  variant à -1 dans la GraphConfig. Si minV<maxV, une vérification est
  faite sur la valeur lue.
*/
{
  if (Q->variant >= 0) {
    return;
  }
  if (HasThisNextArg("variant")) {
    NextArg("v", "%d", &Q->variant);
    if (minV < maxV && (Q->variant < minV || maxV < Q->variant)) {
      FatalError(GGERR_INVALID_VARIANT_NUM, Q->variant, Q->gType, Q->gName);
    }
  } else {
    Q->variant = 0;
  }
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
  for (size_t alkType = 0; alkType < array_len(alkTypesStr); ++alkType) {
    if (strcmp(typeArg, alkTypesStr[alkType]) == 0 || (typeArgLen == 2 && has_prefix(alkTypesStr[alkType], typeArg))) {
      typeVal = alkType;
      goto alk1Done;
    }
  }
  if (strcmp(typeArg, "n") != 0) FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "type", ARGS.cur);
  typeVal = ALK_NOR;
alk1Done:

  if (strcmp(specArg, "alkane") == 0) {
    NextArg("n", "%d", &nbAtoms);
    goto alk2Done;
  }
  nbAtoms = index_of_str(specArg,
      { NULL, "methane", "ethane", "propane", "butane", "pentane", "hexane", "heptane", "octane", "nonane" });
  if (nbAtoms < 0) {
    return NULL;
  }
alk2Done: ;

  query * Q = new_query();
  Q->methods = alkane;
  ALLOC(Q->param.i, Q->param.iLen = 2);
  Q->param.i[0] = typeVal;
  Q->param.i[1] = nbAtoms;
  return Q;
}


/*
  Si le graphe demandé est dans « names », cette macro appelle
  PutGraphConfig(), éventuellement suivi d'autres instructions. Afin
  de distinguer entre ces « éventuelles autres instructions » et les
  champs à mettre dans la GraphConfig, la liste de ces derniers (à
  l'exclusion du nom de la fonction d'adjacence) doit être entourée de
  parenthèses.
*/
#define GRAPH_CONFIG(names, adjFunction, confFields, ...)   \
  if (ARG_IN names) {                                \
    Q = PutGraphConfig(.adjFct = adjFunction, va_args(confFields)); \
    __VA_ARGS__                                      \
    break;                                           \
  }

/*
  Voici un manuel complet sur l'utilisation de la macro GRAPH_CONFIG
  pour les personnes préférant avoir toutes les explications centrées à
  un endroit, plutôt que réparties dans différents bouts de code.

  GRAPH_CONFIG facilite la construction d'une requête Q prête à être
  utilisée pour générer un graphe, en utilisant les arguments de la
  ligne de commande. Elle utilise la fonction PutGraphConfig et place la
  requête ainsi créée dans la variable Q. Il est possible d'ajouter des
  instructions arbitraires supplémentaires après cette construction
  normalisée.

  Voici l'explication des arguments à fournir à GRAPH_CONFIG.

  Le premier argument (names) est une liste de noms entre parenthèses,
  qui sont les noms acceptés sur la ligne de commande pour le graphe. La
  plupart du temps, il n'y en a qu'un seul.

  Le deuxième argument (adjFct) est la fonction d'adjacence du graphe.

  Le troisième argument est le contenu à fournir pour remplir la
  structure de type GraphConfig (définie plus haut) qui est fournie à la
  fonction PutGraphConfig pour savoir comment remplir la requête Q. Le
  premier champ de GraphConfig est en fait adjFct, le seul champ
  obligatoire. Tous les autres champs sont optionnels (initialisés à 0
  ou NULL par défaut), c'est pourquoi on peut indiquer des parenthèses
  vides. Voici l'explication des différents éléments que l'on peut
  fournir.
  - Il y a trois tableaux de paramètres à remplir : Q->param.i,
    Q->param.d et Q->param.Q. GRAPH_CONFIG permet d'allouer et remplir
    facilement ces tableaux, à l'aide de diverses macros. Les macros en
    question sont variadiques. Elles permettent d'éviter d'avoir à
    rentrer séparément la liste des valeurs et sa longueur, ce qu'on est
    obligé de faire en C si on n'utilise pas de macro. Il y a aussi les
    drapeaux du champ .special, voir ci-après.
  - Pour Q->param.i (les entiers, « int »), il y a trois macros I_* :
    - I_CONST1(...) est une première liste d'entiers constants (plutôt
      utile pour les graphes composés) ;
    - I_USER(...) est une liste de noms de paramètres à lire sur la
      ligne de commande, seul leur nombre importe pour préparer la
      requête, les noms ne sont utilisés que dans les messages d'erreur
      et devraient être les mêmes que ceux utilisés dans le manuel ;
    - I_CONST2(...) est une seconde liste d'entiers constants, placés
      après les entiers I_USER.
    Ces trois macros permettent d'avoir des entiers fixes et lus sur la
    ligne de commande, ordonnés comme suit :
    { I_CONST1, I_USER, I_CONST2 }
    Par exemple : I_CONST1(3, 5), I_USER("n", "k"), I_CONST2(8, 12)
    donne : Q->param.i = (int[]){ 3, 5, n, k, 8, 12 }
    (mais alloué sur le tas).
  - Pour Q->param.d (les flottants, « double »), la macro D_CONST(...)
    permet d'allouer une liste de flottants constants. Parfois, on
    alloue des cases avec la valeur 0. pour pouvoir y placer après la
    valeur d'un argument de la ligne de commande.
  - Pour Q->param.Q (les requêtes), on peut utiliser :
    - soit la macro QUERIES, à laquelle on fournit une liste de requêtes
      à utiliser en paramètres (par exemple : QUERIES(Q1, Q2), où Q1 et
      Q2 sont deux requêtes déjà préparées, probablement à l'aide de
      PutGraphConfig) ;
    - soit le champ .nbQueries, de type entier, qui spécifie un nombre
      de requêtes à prendre sur la pile.
    Notons qu'il n'est pas prévu de pouvoir combiner l'utilisation de
    requêtes listées dans QUERIES, et l'utilisation de requêtes de la
    pile.
  - Le champ .special peut être la combinaison de quatre drapeaux, voir
    leur déclaration en début de fichier :
    - PARAMS_USERINTS permet de placer à la fin de Q->param.i une liste
      d'entiers terminée par « . » sur la ligne de commande, précédée de
      sa longueur ;
    - PARAMS_HYPERCUBE permet de placer à la fin de Q->param.i une
      séquence de 2 précédée de sa longueur, déterminée par le prochain
      argument de la ligne de commande ;
    - PARAMS_LOAD copie le prochain argument de la ligne de commande
      dans Q->param.s ;
    - PARAMS_GROUP place à la fin de Q->param.Q le groupe au sommet de
      la pile de requêtes, ou les deux derniers graphes s'ils ne sont
      pas inclus dans un groupe.
  - Le champ .not permet d'envelopper la requête dans une opération
    -op not après tous les traitements précédents et avant les suivants.
  - Les valeurs des champs .directed, .loop et .isGroup sont transmises
    aux champs correspondants dans Q. En fait, loop est un entier : -1
    pour forcer l'absence de boucle (avec les graphes orientés), 1 pour
    forcer la prise en compte des boucles (avec les graphes non
    orientés).
  - Si .pos est mis à true, cela cause l'allocation de Q->xy, conduisant
    le graphe à être reconnu comme géométrique. Si une valeur est donnée
    à .xyType, le comportement est le même, mais la valeur est en plus
    copiée dans le champ Q->xy->type.

  Le quatrième argument (argument variadique) de GRAPH_CONFIG est une
  liste d'instructions arbitraires, spécialisées, à exécuter pour
  transformer la requête Q après l'exécution de GraphConfig. Parfois, le
  simple fait que l'ordre dans lequel PutGraphConfig fait les choses ne
  convient pas peut pousser à avoir recours à ces instructions
  spécialisées. Une autre utilisation notable est l'utilisation
  d'opérations (pour des graphes composés). Ces instructions
  spécialisées sont préférablement écrites entre accolades.
*/


query * ParseGraphArgs(void)
/*
  Fait un switch sur l'argument actuel de la ligne de commande pour
  déterminer à quel graphe il correspond, et choisit la configuration à
  appliquer. La configuration donnée à PutGraphConfig() fait la majorité
  du travail, mais certains graphes ont des instructions spécifiques.

  Voir ci-dessus pour l'utilisation de la macro GRAPH_CONFIG et tous ses
  paramètres.
*/
{
  query * Q = NULL;

  do {

    if ((Q = GraphConfigAlkane()) != NULL) break;

    // Graphes externes
    GRAPH_CONFIG(("load"), load, (I_CONST1(0), .special = PARAMS_LOAD, .loop = 1));
    GRAPH_CONFIG(("load-str"), load, (I_CONST1(1), .special = PARAMS_LOAD, .loop = 1));
    GRAPH_CONFIG(("load+"), group_load, (I_CONST1(0), .special = PARAMS_LOAD, .isGroup = true));
    GRAPH_CONFIG(("load-str+"), group_load, (I_CONST1(1, 0), .special = PARAMS_LOAD, .isGroup = true));

    // Graphes de base
      // 0 paramètre utilisateur
    GRAPH_CONFIG(("tutte"), tutte, ());
    GRAPH_CONFIG(("icosahedron"), icosahedron, ());
    GRAPH_CONFIG(("rdodecahedron"), rdodecahedron, ());
    GRAPH_CONFIG(("herschel"), herschel, ());
    GRAPH_CONFIG(("goldner-harary"), goldner_harary, ());
    GRAPH_CONFIG(("triplex"), triplex, ());
    GRAPH_CONFIG(("jaws"), jaws, ());
    GRAPH_CONFIG(("starfish"), starfish, ());
    GRAPH_CONFIG(("fritsch"), fritsch, ());
    GRAPH_CONFIG(("zamfirescu"), zamfirescu, ());
    GRAPH_CONFIG(("hatzel"), hatzel, ());
    GRAPH_CONFIG(("soifer"), soifer, ());
    GRAPH_CONFIG(("poussin"), poussin, ());
    GRAPH_CONFIG(("errera"), errera, ());
    GRAPH_CONFIG(("kittell"), kittell, ());
    GRAPH_CONFIG(("frucht"), frucht, ());
    GRAPH_CONFIG(("moser"), moser, ());
    GRAPH_CONFIG(("markstrom"), markstrom, ());
    GRAPH_CONFIG(("robertson"), robertson, ());
    GRAPH_CONFIG(("heawood4"), heawood4, ());
    GRAPH_CONFIG(("wiener-araya"), wiener_araya, ());
    GRAPH_CONFIG(("hgraph"), hgraph, ());
    GRAPH_CONFIG(("rgraph", "fish"), rgraph, ());
    GRAPH_CONFIG(("cricket"), cricket, ());
    GRAPH_CONFIG(("moth"), moth, ());
    GRAPH_CONFIG(("antenna"), antenna, ());
    GRAPH_CONFIG(("suzuki"), suzuki, ());
    GRAPH_CONFIG(("bull"), bull, ());
    GRAPH_CONFIG(("harborth"), harborth, ());
    GRAPH_CONFIG(("doily"), doily, ());
    GRAPH_CONFIG(("schlafli"), schlafli, (I_CONST1(8, 4, 2, 3, 6, -1)));
    /*GRAPH_CONFIG(("ngon2"), ngon2, (S_CONST(NULL), .pos = true), {
      Q->param.s[0] = StrDup(NextArg("s"));
      int t = strlen(Q->param.s[0]) / 2 + 1;
      REALLOC(Q->param.i, Q->param.iLen = t + 1);
      Q->param.i[0] = t;
      for (int k = 1; k <= t; ++k) NextArg("l_i", "%d", &Q->param.i[k]);
      });*/

      // 1 paramètre utilisateur
    GRAPH_CONFIG(("prime"), prime, (I_USER("n")));
    GRAPH_CONFIG(("gear"), gear, (I_USER("n"), I_CONST2(2, 2, 0)));
    GRAPH_CONFIG(("pstar"), pstar, (I_USER("n"), I_CONST2(2)));
    GRAPH_CONFIG(("paley"), paley, (I_USER("n")));
    GRAPH_CONFIG(("mycielski"), mycielski, (I_USER("k")));
    GRAPH_CONFIG(("treep"), treep, (I_USER("p")));
    GRAPH_CONFIG(("halin"), halin, (I_USER("p")));
    GRAPH_CONFIG(("interval"), interval, (I_USER("n")));
    GRAPH_CONFIG(("circle"), circle, (I_USER("n")));
    GRAPH_CONFIG(("permutation"), permutation, (I_USER("n")));
    GRAPH_CONFIG(("pancake"), pancake, (I_USER("n")));
    GRAPH_CONFIG(("bpancake"), bpancake, (I_USER("n")));
    GRAPH_CONFIG(("crown"), crown, (I_USER("n")));
    GRAPH_CONFIG(("half-graph"), halfgraph, (I_USER("n")));
    GRAPH_CONFIG(("sum-graph"), sumgraph, (I_USER("n")));
    GRAPH_CONFIG(("shuffle"), shuffle, (I_USER("d")));
    GRAPH_CONFIG(("flip"), flip, (I_USER("n")));
    GRAPH_CONFIG(("apollonian"), apollonian, (I_USER("n")));
    GRAPH_CONFIG(("flower-snark"), flower_snark, (I_USER("n")));
    GRAPH_CONFIG(("gabriel"), gabriel, (I_USER("n"), .pos = true));
    //GRAPH_CONFIG(("sgabriel"), sgabriel, (I_USER("n"), .pos = true));
    GRAPH_CONFIG(("rng"), rng, (I_USER("n"), .pos = true));
    GRAPH_CONFIG(("mst"), mst, (I_USER("n"), .pos = true));
    GRAPH_CONFIG(("mikado"), mikado, (I_USER("n"), .pos = true));
    GRAPH_CONFIG(("antiprism"), antiprism, (I_USER("n"), I_CONST2(1)));
    GRAPH_CONFIG(("butterfly"), butterfly, (I_USER("d")));
    GRAPH_CONFIG(("polygon"), polygon, (I_USER("n")));
    GRAPH_CONFIG(("cactus"), cactus, (I_USER("n")));
    GRAPH_CONFIG(("helm"), helm, (I_USER("n")));
    GRAPH_CONFIG(("haar"), haar, (I_USER("n")));
    GRAPH_CONFIG(("margulis"), margulis, (I_USER("n")));
    GRAPH_CONFIG(("parachute"), parachute, (I_USER("n")));
    GRAPH_CONFIG(("biggs"), biggs, (I_USER("n")));
    GRAPH_CONFIG(("tree-fibo"), calls_tree, (I_CONST1(1), I_USER("n"),
        .variant = -1, .directed = true,
        S_CONST("f(0) = 0; f(1) = 1; f(n) = f(n - 1) + f(n - 2)", "f")));
    GRAPH_CONFIG(("caterpillar"), caterpillar, (I_USER("n")));
    GRAPH_CONFIG(("deltohedron", "trapezohedron"), deltohedron, (I_USER("n")), {
        Q->param.i[0] /= 2;
      });
    GRAPH_CONFIG(("udg"), udg, (I_USER("n"), D_CONST(0.), .pos = true), {
        NextArg("r", "%lf", &Q->param.d[0]);
      });
    GRAPH_CONFIG(("rplg"), rplg, (I_USER("n"), D_CONST(0.)), {
        NextArg("t", "%lf", &Q->param.d[0]);
      });
    GRAPH_CONFIG(("random-permutation"), random_permutation, (I_USER("n"), .directed = true));
      // 2 paramètres utilisateur
    GRAPH_CONFIG(("arboricity"), arboricity, (I_USER("n", "k")));
    GRAPH_CONFIG(("kout"), kout, (I_USER("n", "k")));
    GRAPH_CONFIG(("ktree"), ktree, (I_USER("n", "k"), I_CONST2(0)));
    GRAPH_CONFIG(("kpath"), ktree, (I_USER("n", "k"), I_CONST2(1)));
    GRAPH_CONFIG(("kstar"), ktree, (I_USER("n", "k"), I_CONST2(2)));
    GRAPH_CONFIG(("gpetersen"), gpetersen, (I_USER("n", "r")));
    GRAPH_CONFIG(("debruijn"), debruijn, (I_USER("d", "b")));
    GRAPH_CONFIG(("kautz"), kautz, (I_USER("d", "b")));
    GRAPH_CONFIG(("gpstar"), gpstar, (I_USER("n", "d")));
    GRAPH_CONFIG(("hexagon"), hexagon, (I_USER("p", "q")));
    GRAPH_CONFIG(("whexagon"), whexagon, (I_USER("p", "q")));
    GRAPH_CONFIG(("hanoi"), hanoi, (I_USER("n", "b")));
    GRAPH_CONFIG(("sierpinski"), sierpinski, (I_USER("n", "b")));
    GRAPH_CONFIG(("banana"), banana, (I_USER("n", "k")));
    GRAPH_CONFIG(("kpage"), kpage, (I_USER("n", "k")));
    GRAPH_CONFIG(("line-graph"), linegraph, (I_USER("n", "k"), .variant = -1, .loop = 1));
    GRAPH_CONFIG(("linial"), linial, (I_USER("n", "t")));
    GRAPH_CONFIG(("linialc"), linialc, (I_USER("m", "t")));
    GRAPH_CONFIG(("expander"), expander, (I_USER("n", "k")));
    GRAPH_CONFIG(("behrend"), behrend, (I_USER("p", "k")));
    GRAPH_CONFIG(("turan"), turan, (I_USER("n", "r")));
    GRAPH_CONFIG(("klein"), klein, (I_USER("p", "q"), .pos = true));
    GRAPH_CONFIG(("knng"), knng, (I_USER("n", "k"), .pos = true));
    GRAPH_CONFIG(("tree-part"), calls_tree, (I_CONST1(2), I_USER("n", "k"),
        .variant = -1, .directed = true, S_CONST(NULL, "p"),
      ), {
        ReadVariant(Q, 0, 2);
        char const * funcDefs[] = {
            "p(n, 1) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
            "p(n, k) [n < k] = 0; p(n, 1) = 1; p(n, n) = 1; p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
            "p(n, 1) = 1; p(n, n) = 1; p(n, k) [n < 2 * k] = p(n - 1, k - 1); p(n, k) = p(n - 1, k - 1) + p(n - k, k)",
          };
        Q->param.s[0] = StrDup(funcDefs[Q->variant]);
        Q->variant = -1;
      });
    GRAPH_CONFIG(("tree-binom"), calls_tree, (I_CONST1(2), I_USER("n", "k"),
        .variant = -1, .directed = true,
        S_CONST("binom(n, 0) = 1; binom(n, n) = 1; binom(n, k) = binom(n - 1, k - 1) + binom(n - 1, k)", "binom")));
    GRAPH_CONFIG(("squashed"), squashed, (I_USER("n", "k"), D_CONST(0.)), {
        NextArg("p", "%lf", &Q->param.d[0]);
        if (Q->param.d[0] < 0) Q->param.d[0] = 1. / 3.; // proba par défaut
        CheckProba(Q->param.d[0]);
      });
    GRAPH_CONFIG(("rig"), rig, (I_USER("n", "k"), D_CONST(0.)), {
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
      });
      // 3 paramètres utilisateur
    GRAPH_CONFIG(("sat"), sat, (I_USER("n", "m", "k")));
    GRAPH_CONFIG(("rarytree"), rarytree, (I_USER("n", "b", "z")));
    GRAPH_CONFIG(("barbell"), barbell, (I_USER("n_1", "n_2", "p")));
    GRAPH_CONFIG(("planar"), planar, (I_USER("n", "f", "d")));
    GRAPH_CONFIG(("hyperbolic"), hyperbolic, (I_USER("p", "k", "h")));
    GRAPH_CONFIG(("kneser"), kneser, (I_USER("n", "k", "r")));
    GRAPH_CONFIG(("pat"), pat, (I_USER("p", "q", "r"), .pos = true));
    GRAPH_CONFIG(("uno"), uno, (I_USER("n", "p", "q"), .pos = true));
    GRAPH_CONFIG(("ngon"), ngon, (I_USER("p", "c", "x"), .pos = true));
    GRAPH_CONFIG(("wpsl"),  wpsl, (I_USER("n", "p", "q"), I_CONST2(0), .pos = true));
    GRAPH_CONFIG(("wpsld"), wpsl, (I_USER("n", "p", "q"), I_CONST2(1), .pos = true));
    GRAPH_CONFIG(("upsl"),  wpsl, (I_USER("n", "p", "q"), I_CONST2(2), .pos = true));
    GRAPH_CONFIG(("upsld"), wpsl, (I_USER("n", "p", "q"), I_CONST2(3), .pos = true));
    GRAPH_CONFIG(("wdis"),  wpsl, (I_USER("n", "p", "q"), I_CONST2(4), .pos = true));
    GRAPH_CONFIG(("wdisd"), wpsl, (I_USER("n", "p", "q"), I_CONST2(5), .pos = true));
    GRAPH_CONFIG(("udis"),  wpsl, (I_USER("n", "p", "q"), I_CONST2(6), .pos = true));
    GRAPH_CONFIG(("udisd"), wpsl, (I_USER("n", "p", "q"), I_CONST2(7), .pos = true));
    GRAPH_CONFIG(("thetagone"), thetagone, (I_USER("n", "p", "k"), D_CONST(0.), .pos = true), {
        NextArg("w", "%lf", &Q->param.d[0]);
        CheckProba(Q->param.d[0]);
      });
    GRAPH_CONFIG(("rlt"), rlt, (I_USER("p", "q", "d"), .xyType = XY_MESH_Y), {
        Q->xy->round = 0; // coordonnées entières
        Q->xy->mesh = Q->param.i[1]; // nb de lignes
      });
    GRAPH_CONFIG(("ringarytree"), ringarytree, (I_USER("h", "k", "r", "p")));
      // 4 paramètres utilisateur
    GRAPH_CONFIG(("chess"), chess, (I_USER("p", "q", "u", "v"), .xyType = XY_MESH_X), {
        Q->xy->mesh = Q->param.i[0];
      });
      // 5 paramètres utilisateur
    GRAPH_CONFIG(("unok"), unok, (I_USER("n", "p", "q", "k_p", "k_q"), .pos = true));
      // Liste de paramètres
    GRAPH_CONFIG(("grid"), grid, (.special = PARAMS_USERINTS, "n_%d"));
    GRAPH_CONFIG(("ring"), ring, (I_USER("n"), .special = PARAMS_USERINTS, "c_%d"));
    GRAPH_CONFIG(("cage"), cage, (I_USER("n"), .special = PARAMS_USERINTS, "c_%d"));
    GRAPH_CONFIG(("bdrg"), bdrg, (.special = PARAMS_USERINTS, "n|d_i"));
    GRAPH_CONFIG(("fdrg"), fdrg, (.special = PARAMS_USERINTS, "n|d_i"));
    GRAPH_CONFIG(("ggosset"), ggosset, (I_USER("p"), .special = PARAMS_USERINTS, "d|v_i"));
    GRAPH_CONFIG(("rectree"), rectree, (I_USER("h"), .special = PARAMS_USERINTS, "f_%d"));
    GRAPH_CONFIG(("rpartite"), rpartite, (.special = PARAMS_USERINTS, "a_%d"));
    GRAPH_CONFIG(("aqua"), aqua, (.special = PARAMS_USERINTS, "c_%d", .directed = true));
    GRAPH_CONFIG(("collatz"), collatz, (I_USER("n"), .special = PARAMS_USERINTS, "a|b_i", .directed = true));
      // Hypercube
    GRAPH_CONFIG(("hypercube"), grid, (.special = PARAMS_HYPERCUBE));
    GRAPH_CONFIG(("clebsch"), clebsch, (.special = PARAMS_HYPERCUBE));
      // Expressions
    GRAPH_CONFIG(("calls-tree"), calls_tree, (S_CONST(NULL, NULL), .variant = -1, .directed = true), {
        Q->param.s[0] = StrDup(NextArg("définition"));
        Q->param.s[1] = StrDup(NextArg("f"));
        Q->param.i = GetUserInts(Q->param.i, &Q->param.iLen, "n_%d");
      });
    GRAPH_CONFIG(("for-graph"), for_graph, (I_CONST1(0)), {
        char const * argNames[] = { "name", "begin", "end", "step" };
        int const varSlots = 4;
        int oldArgI1 = ARGS.argi; // on détermine la longueur de la première liste
        while (strcmp(NextArg("."), ".") != 0);
        int varsListLen = ARGS.argi - 1 - oldArgI1, nbVars = varsListLen / varSlots;
        if (varsListLen % varSlots != 0) { // on s'assure de sa validité
          char argName[32];
          snprintf(argName, array_len(argName), "%s_%d", argNames[varsListLen % varSlots], nbVars + 1);
          FatalErrorSeeHelp(GGERR_MISSING_PARAMETER_SEE_HELP, argName);
        }
        int oldArgI2 = ARGS.argi; // on détermine la longueur de la seconde liste
        while (strcmp(NextArg("."), ".") != 0);
        int guardsListLen = ARGS.argi - 1 - oldArgI2;
        ARGS.argi = oldArgI1;
        Q->param.sLen = varsListLen + guardsListLen + 2;
        ALLOC(Q->param.s, Q->param.sLen); // on stocke les chaines
        int k = 0;
        for (int i = 0; i < varsListLen; ++i) {
          Q->param.s[k] = StrDup(NextArg(argNames[i % varSlots]));
          ++k;
        }
        NextArg(".");
        for (int i = 0; i < guardsListLen; ++i) {
          Q->param.s[k] = StrDup(NextArg("guard_i"));
          ++k;
        }
        NextArg(".");
        Q->param.s[k] = StrDup(NextArg("u"));
        ++k;
        Q->param.s[k] = StrDup(NextArg("v"));
        Q->param.i[0] = varsListLen / varSlots;
      });

    // Graphes composés
    GRAPH_CONFIG(("theta"), thetagone, (I_USER("n"), I_CONST2(3, 0), D_CONST(0.), .pos = true), {
        NextArg("k", "%d", &Q->param.i[2]); Q->param.i[2] = max(1, Q->param.i[2]);
        Q->param.d[0] = 6. / Q->param.i[2];
      });
    GRAPH_CONFIG(("dtheta"), thetagone, (I_USER("n"), I_CONST2(3, 0), D_CONST(0.), .pos = true), {
        NextArg("k", "%d", &Q->param.i[2]); Q->param.i[2] = max(1, Q->param.i[2]);
        Q->param.d[0] = 3. / Q->param.i[2];
      });
    GRAPH_CONFIG(("yao"), thetagone, (I_USER("n"), I_CONST2(0, 0), D_CONST(0.), .pos = true), {
        NextArg("k", "%d", &Q->param.i[2]); Q->param.i[2] = max(1, Q->param.i[2]);
        Q->param.d[0] = 2. / Q->param.i[2];
      });
    GRAPH_CONFIG(("path"), grid, (I_CONST1(1), I_USER("n")));
    GRAPH_CONFIG(("torus"), grid, (I_CONST1(2), I_USER("p", "q")), {
        Q->param.i[1] *= -1;
        Q->param.i[2] *= -1;
      });
    GRAPH_CONFIG(("mesh"), grid, (I_CONST1(2), I_USER("p", "q")));
    GRAPH_CONFIG(("mobius"), ring, (I_USER("n"), I_CONST2(2, 1, 0)), {
        Q->param.i[3] = Q->param.i[1] / 2;
      });
    GRAPH_CONFIG(("ladder"), grid, (I_CONST1(2, 2), I_USER("n")));
    GRAPH_CONFIG(("matching"), ring, (I_USER("n"), I_CONST2(0)), {
        Q = PutGraphConfig(op_star, I_CONST1(-1), QUERIES(Q));
      });
    GRAPH_CONFIG(("fan"), grid, (I_CONST1(1), I_USER("p")), {
        Q = PutGraphConfig(op_apex, I_USER("q"), QUERIES(Q));
      });
    GRAPH_CONFIG(("windmill"), ring, (I_USER("n"), I_CONST2(0)), {
        Q = PutGraphConfig(op_star, I_CONST1(-1), QUERIES(Q));
        Q = PutGraphConfig(op_apex, I_CONST1(1), QUERIES(Q));
      });
    GRAPH_CONFIG(("gem"), grid, (I_CONST1(1, 4)), {
        Q = PutGraphConfig(op_apex, I_CONST1(1), QUERIES(Q));
      });
    GRAPH_CONFIG(("diamond"), grid, (I_CONST1(1, 2)), {
        Q = PutGraphConfig(op_apex, I_CONST1(2), QUERIES(Q));
      });
    GRAPH_CONFIG(("comb", "centipede"), grid, (I_CONST1(1), I_USER("n")), {
        Q = PutGraphConfig(op_star, I_CONST1(-1), QUERIES(Q));
      });
    GRAPH_CONFIG(("egraph"), grid, (I_CONST1(1, 3)), {
        Q = PutGraphConfig(op_star, I_CONST1(-1), QUERIES(Q));
      });
    GRAPH_CONFIG(("sunlet"), grid, (I_CONST1(1), I_USER("n")), {
        Q->param.i[1] = -Q->param.i[1];
        Q = PutGraphConfig(op_star, I_CONST1(-1), QUERIES(Q));
      });
    GRAPH_CONFIG(("johnson"), kneser, (I_USER("n", "k"), I_CONST2(0)), {
        if (Q->param.i[1] > 1) Q->param.i[2] = Q->param.i[1] - 2;
        else Q->param.i[1] = Q->param.i[0]-1;
        Q = PutGraphConfig(op_not, QUERIES(Q));
      });
    GRAPH_CONFIG(("odd"), kneser, (I_CONST1(0, 0, 0)), {
        int n; NextArg("n", "%d", &n);
        Q->param.i[0] = 2 * n - 1;
        Q->param.i[1] = n - 1;
      });
    GRAPH_CONFIG(("star"), rpartite, (I_CONST1(2, 1), I_USER("n")));
    GRAPH_CONFIG(("bipartite"), rpartite, (I_CONST1(2), I_USER("p", "q")));
    GRAPH_CONFIG(("clique", "complete"), ring, (I_USER("n"), I_CONST2(0), .not = true));
    GRAPH_CONFIG(("tournament"), ring, (I_USER("n"), I_CONST2(0), .directed = true, .loop = -1, .not = true), {
        Q = PutGraphConfig(op_half, QUERIES(Q), .directed = true);
      });
    GRAPH_CONFIG(("split"), ring, (I_CONST1(0), I_USER("n", "k")), {
        Q->param.i[0] = Q->param.i[1] - Q->param.i[2]; // n <- n-k
        Q->param.i[1] = 0;
        Q = PutGraphConfig(op_apex, I_CONST1(-Q->param.i[2]), QUERIES(Q));
      });
    GRAPH_CONFIG(("cycle"), ring, (I_USER("n"), I_CONST2(1, 1)));
    GRAPH_CONFIG(("star-polygon"), ring, (I_USER("n"), I_CONST2(1, 1), .xyType = XY_DISK));
    GRAPH_CONFIG(("convex-polygon"), ring, (I_USER("n"), I_CONST2(1, 1), .xyType = XY_CONVEX));
    GRAPH_CONFIG(("stable", "empty"), ring, (I_USER("n"), I_CONST2(0)));
    GRAPH_CONFIG(("null"), ring, (I_CONST1(0, 0)));
    GRAPH_CONFIG(("point"), ring, (I_USER("n"), I_CONST2(0), .pos = true));
    GRAPH_CONFIG(("random"), ring, (I_USER("n"), I_CONST2(0), .variant = -1, .not = true), {
        double p; NextArg("p", "%lf", &p);
        CheckProba(p);
        ReadVariant(Q, 0, 1);
        p = Q->variant == 0 ? 1. - p : p - 1.;
        Q->variant = 0;
        Q = PutGraphConfig(op_del_e, D_CONST(p), QUERIES(Q));
      });
    GRAPH_CONFIG(("cylinder"), grid, (I_CONST1(2), I_USER("p", "q")), {
        Q->param.i[2] *= -1;
      });
    GRAPH_CONFIG(("sunflower"), cage, (I_USER("n"), I_CONST2(2, 2, 0)), {
        Q->param.i[1] *= 2;
      });
    GRAPH_CONFIG(("wheel"), ringarytree, (I_CONST1(1, 0), I_USER("n"), I_CONST2(2)));
    GRAPH_CONFIG(("tadpole", "dragon"), barbell, (I_CONST1(0, 1, 0)), {
        NextArg("n", "%d", &Q->param.i[0]); Q->param.i[0] *= -1;
        NextArg("p", "%d", &Q->param.i[2]);
      });
    GRAPH_CONFIG(("pan"), barbell, (I_USER("n"), I_CONST2(1, 1)), {
        Q->param.i[0] *= -1;
      });
    GRAPH_CONFIG(("web"), ringarytree, (I_CONST1(0, 1, 0, 2)), {
        NextArg("n", "%d", &Q->param.i[2]);
        NextArg("r", "%d", &Q->param.i[0]);
      });
    GRAPH_CONFIG(("percolation"), udg, (I_CONST1(0), D_CONST(1.), .xyType = XY_MESH_X), {
        Q->xy->round = 0;
        int a, b;
        NextArg("a", "%d", &a);
        NextArg("b", "%d", &b);
        Q->param.i[0] = a * b; // nombre de sommets
        double p; NextArg("p", "%lf", &p);
        CheckProba(p);
        Q->xy->mesh = a;
        Q->xy->norm = NORM_L1;
        Q = PutGraphConfig(op_del_e, QUERIES(Q), D_CONST(1. - p));
      });
    GRAPH_CONFIG(("hudg"), udg, (I_USER("n"), D_CONST(0.), .xyType = XY_HYPER), { // paramétrage à revoir
        NextArg("r", "%lf", &Q->param.d[0]);
        Q->xy->power = Q->param.d[0];
        Q->xy->norm = NORM_HYPER;
      });
    GRAPH_CONFIG(("plrg"), bdrg, (), {
        int n; NextArg("n", "%d", &n);
        double t; NextArg("t", "%lf", &t);
        Q->param.i = power_law_seq(n, t, NULL);
        if (Q->param.i == NULL) {
          cstring prevArg = ARGS.argv[ARGS.argi - 1];
          char vals[strlen(prevArg) + strlen(ARGS.cur) + 2];
          sprintf(vals, "%s %s", prevArg, ARGS.cur);
          FatalErrorSeeHelp(GGERR_INVALID_VALUES_SEE_HELP, "n t", vals);
        }
      });
    GRAPH_CONFIG(("cubic"), fdrg, (I_CONST1(2), I_USER("n"), I_CONST2(3)));
    GRAPH_CONFIG(("regular"), fdrg, (I_CONST1(2), I_USER("n", "d")));
    GRAPH_CONFIG(("syracuse"), collatz, (I_USER("n"), I_CONST2(4, 1, 0, 3, 1), .directed = true));
      // Kakutami
    GRAPH_CONFIG(("kakutami_3x+1"), collatz, (I_USER("n"), I_CONST2(4, 1, 0, 6, 2), .directed = true));
    GRAPH_CONFIG(("kakutami_5x+1"), collatz, (I_USER("n"), I_CONST2(12,
        //       mod6  relation
         3, 0, //  0    div2
        30, 6, //  1    5x+1
         3, 0, //  2    div2
         2, 0, //  3    div3
         3, 0, //  4    div2
        30, 6, //  5    5x+1
      ), .directed = true));
    GRAPH_CONFIG(("kakutami_7x+1"), collatz, (I_USER("n"), I_CONST2(60,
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
      ), .directed = true));
    GRAPH_CONFIG(("farkas"), collatz, (I_USER("n"), I_CONST2(24,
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
        ), .directed = true));
      // 1 paramètre utilisateur
    GRAPH_CONFIG(("tree"), arboricity, (I_USER("n"), I_CONST2(1), ));
    GRAPH_CONFIG(("rbinary"), rarytree, (I_USER("n"), I_CONST2(2, 0)));
    GRAPH_CONFIG(("rbinaryz"), rarytree, (I_USER("n"), I_CONST2(2, 1)));
    GRAPH_CONFIG(("outerplanar"), kpage, (I_USER("n"), I_CONST2(1)));
    GRAPH_CONFIG(("squaregraph"), planar, (I_USER("n"), I_CONST2(4, 4)));
    GRAPH_CONFIG(("prism"), gpetersen, (I_USER("n"), I_CONST2(1)));
    GRAPH_CONFIG(("d-octahedron"), ring, (I_USER("d"), I_CONST2(0)), {
        Q = PutGraphConfig(op_star, I_CONST1(-1), QUERIES(Q), .not = true);
      });
    GRAPH_CONFIG(("nng"), knng, (I_USER("n"), I_CONST2(1), .pos = true));
    GRAPH_CONFIG(("binary"), ringarytree, (I_USER("h"), I_CONST2(2, 2, 0)));
    GRAPH_CONFIG(("td-delaunay"), thetagone, (I_USER("n"), I_CONST2(3, 3), D_CONST(1.), .pos = true));
    GRAPH_CONFIG(("parapluie"), parachute, (I_USER("n"), .not = true));
      // 2
    GRAPH_CONFIG(("tw"), ktree, (I_USER("n", "k"), I_CONST2(0)), {
        Q = PutGraphConfig(op_del_e, QUERIES(Q), D_CONST(.5));
      });
    GRAPH_CONFIG(("pw"), ktree, (I_USER("n", "k"), I_CONST2(1)), {
        Q = PutGraphConfig(op_del_e, QUERIES(Q), D_CONST(.5));
      });
    GRAPH_CONFIG(("king"), udg, (I_USER("p", "q"), D_CONST(1.), .xyType = XY_MESH_X), {
        Q->xy->norm = NORM_LMAX;
        Q->xy->mesh = Q->param.i[0];
        Q->param.i[0] = Q->param.i[0] * Q->param.i[1];
      });
    GRAPH_CONFIG(("knight"), chess, (I_USER("p", "q"), I_CONST2(1, 2), .xyType = XY_MESH_X), {
        Q->xy->mesh = Q->param.i[0];
      });
    GRAPH_CONFIG(("camel"), chess, (I_USER("p", "q"), I_CONST2(1, 3), .xyType = XY_MESH_X), {
        Q->xy->mesh = Q->param.i[0];
      });
    GRAPH_CONFIG(("giraffe"), chess, (I_USER("p", "q"), I_CONST2(1, 4), .xyType = XY_MESH_X), {
        Q->xy->mesh = Q->param.i[0];
      });
    GRAPH_CONFIG(("zebra"), chess, (I_USER("p", "q"), I_CONST2(2, 3), .xyType = XY_MESH_X), {
        Q->xy->mesh = Q->param.i[0];
      });
    GRAPH_CONFIG(("antelope"), chess, (I_USER("p", "q"), I_CONST2(2, 4), .xyType = XY_MESH_X), {
        Q->xy->mesh = Q->param.i[0];
      });
    GRAPH_CONFIG(("lollipop"), barbell, (I_USER("n"), I_CONST2(1, 0)), {
        NextArg("p", "%d", &Q->param.i[2]);
      });
      // 3
    GRAPH_CONFIG(("arytree"), ringarytree, (I_USER("h", "k", "r"), I_CONST2(0)));
      // 0
        // 1 paramètre fixe
    GRAPH_CONFIG(("biggs-smith"), biggs, (I_CONST1(17)));
    GRAPH_CONFIG(("cube", "hexahedron"), crown, (I_CONST1(4)));
    GRAPH_CONFIG(("octahedron"), antiprism, (I_CONST1(3, 1)));
    GRAPH_CONFIG(("dodecahedron"), gpetersen, (I_CONST1(10, 2)));
    GRAPH_CONFIG(("associahedron"), flip, (I_CONST1(6)));
    GRAPH_CONFIG(("tietze"), flower_snark, (I_CONST1(3)));
    GRAPH_CONFIG(("grotzsch"), mycielski, (I_CONST1(4)));
    GRAPH_CONFIG(("dart"), sumgraph, (I_CONST1(5)));
      // 2
    GRAPH_CONFIG(("nauru"), pstar, (I_CONST1(4, 2)));
    GRAPH_CONFIG(("hajos"), sierpinski, (I_CONST1(2, 3)));
    GRAPH_CONFIG(("netgraph"), sierpinski, (I_CONST1(2, 3), .not = true));
    GRAPH_CONFIG(("house"), grid, (I_CONST1(1, 5), .not = true));
    GRAPH_CONFIG(("tetrahedron"), ring, (I_CONST1(4, 0), .not = true));
    GRAPH_CONFIG(("triangle"), ring, (I_CONST1(3, 1, 1)));
    GRAPH_CONFIG(("desargues"), gpetersen, (I_CONST1(10, 3)));
    GRAPH_CONFIG(("durer"), gpetersen, (I_CONST1(6, 2)));
    GRAPH_CONFIG(("mobius-kantor"), gpetersen, (I_CONST1(8, 3)));
    GRAPH_CONFIG(("cross"), banana, (I_CONST1(1, 4)));
    GRAPH_CONFIG(("tgraph", "fork"), banana, (I_CONST1(1, 3)));
    GRAPH_CONFIG(("ygraph"), banana, (I_CONST1(3, 1)));
    GRAPH_CONFIG(("cuboctahedron"), linial, (I_CONST1(4, 2)));
    GRAPH_CONFIG(("kite"), banana, (I_CONST1(1, 3), .not = true));
      // 3
    GRAPH_CONFIG(("claw"), rpartite, (I_CONST1(2, 1, 3)));
    GRAPH_CONFIG(("petersen"), kneser, (I_CONST1(5, 2, 0)));
    GRAPH_CONFIG(("banner"), barbell, (I_CONST1(-4, 1, 1)));
    GRAPH_CONFIG(("paw"), barbell, (I_CONST1(-3, 1, 1)));
    GRAPH_CONFIG(("theta0"), barbell, (I_CONST1(-5, -5, -2)));
    GRAPH_CONFIG(("utility"), rpartite, (I_CONST1(2, 3, 3)));
    GRAPH_CONFIG(("domino"), grid, (I_CONST1(2, 2, 3)));
    GRAPH_CONFIG(("hourglass"), barbell, (I_CONST1(3, 3, 0)));
      // 4
    GRAPH_CONFIG(("wagner"), ring, (I_CONST1(8, 2, 1, 4)));
    GRAPH_CONFIG(("heawood"), cage, (I_CONST1(14, 2, 5, -5)));
    GRAPH_CONFIG(("franklin"), cage, (I_CONST1(12, 2, 5, -5)));
      // 5 et plus
    GRAPH_CONFIG(("mcgee"), cage, (I_CONST1(24, 3, 12, 7, -7)));
    GRAPH_CONFIG(("bidiakis"), cage, (I_CONST1(12, 3, -4, 6, 4)));
    GRAPH_CONFIG(("dyck"), cage, (I_CONST1(32, 4, 5, 0, 13, -13)));
    GRAPH_CONFIG(("gosset"), ggosset, (I_CONST1(8, 4, 2, 3, 6, -1)));
    GRAPH_CONFIG(("pappus"), cage, (I_CONST1(18, 6, 5, 7, -7, 7, -7, -5)));
    GRAPH_CONFIG(("tutte-coexter"), cage, (I_CONST1(30, 6, -7, 9, 13, -13, -9, 7)));
    GRAPH_CONFIG(("gray"), cage, (I_CONST1(54, 6, 7, -7, 25, -25, 13, -13)));
    GRAPH_CONFIG(("chvatal"), cage, (I_CONST1(12, 12, 3, 6, 3, 6, 6, 3, 6, -3, 3, -3, 3, 3)));

    return NULL;

  } while (false);

  ReadVariant(Q, 0, 0);
  InitQuerySeeds(Q);
  return Q;
}


query * ParseOperationArgs(void)
/*
  Fait un switch sur l'argument de la ligne de commande suivant -op pour
  choisir la configuration à appliquer. ARGS.argi doit être sur "-op"
  quand cette fonction est appelée.

  Voir plus haut pour l'utilisation de la macro GRAPH_CONFIG.
*/
{
  NextArg("opération"); // va sur le paramètre juste après -op
  CheckHelp(1);

  query * Q = NULL;

  do {

    // Opérations de base
    GRAPH_CONFIG(("not"), op_not, (.nbUserQueries = 1));
    GRAPH_CONFIG(("loop"), op_loop, (I_USER("k|+d|-d"), .nbUserQueries = 1, .loop = 1), {
        if (ARGS.cur[strspn(ARGS.cur, " \t\r\n")] == '+' || Q->param.i[0] < 0) {
          Q->variant = 1;
        }
      });
    GRAPH_CONFIG(("del-e"), op_del_e, (D_CONST(0.), .nbUserQueries = 1), {
        NextArg("p", "%lf", &Q->param.d[0]);
        CheckProba(fabs(Q->param.d[0]));
      });
    GRAPH_CONFIG(("del-v"), op_del_v, (D_CONST(0.), .nbUserQueries = 1), {
        NextArg("p", "%lf", &Q->param.d[0]);
        if (Q->param.d[0] >= 0.) CheckProba(Q->param.d[0]);
      });
    GRAPH_CONFIG(("filter-v"), op_filter_v, (.nbUserQueries = 1), {
        Q->param.sel = new_intsel(NextArg("sélecteur"));
      });
    GRAPH_CONFIG(("filter-deg"), op_filter_deg, (.nbUserQueries = 1), {
        Q->param.sel = new_intsel(NextArg("sélecteur"));
      });
    GRAPH_CONFIG(("redirect"), op_redirect, (D_CONST(0.), .nbUserQueries = 1), {
        NextArg("p", "%lf", &Q->param.d[0]);
        CheckProba(Q->param.d[0]);
      });
    GRAPH_CONFIG(("half"), op_half, (.nbUserQueries = 1, .directed = true));
    GRAPH_CONFIG(("transpose"), op_transpose, (.nbUserQueries = 1, .directed = true));
    GRAPH_CONFIG(("simplify"), op_simplify, (.nbUserQueries = 1));
    GRAPH_CONFIG(("sort"), op_sort, (.nbUserQueries = 1));
    GRAPH_CONFIG(("subdiv-random"), op_subdiv, (I_USER("k", "z"), .nbUserQueries = 1));
    GRAPH_CONFIG(("prune"), op_prune, (I_USER("d"), .nbUserQueries = 1));
    GRAPH_CONFIG(("star"), op_star, (I_USER("n"), .nbUserQueries = 1));
    GRAPH_CONFIG(("apex"), op_apex, (I_USER("n"), .nbUserQueries = 1));
    GRAPH_CONFIG(("blow-up"), op_blowup, (I_USER("r"), .nbUserQueries = 1));
    GRAPH_CONFIG(("subst-e"), op_subst_e, (I_USER("u", "v"), .nbUserQueries = 2));
    GRAPH_CONFIG(("subst-v"), op_subst_v, (I_USER("v"), .nbUserQueries = 2));
    GRAPH_CONFIG(("cartesian-prod"), op_cartesian_prod, (.nbUserQueries = 2));
    GRAPH_CONFIG(("tensor-prod"), op_tensor_prod, (.nbUserQueries = 2));
    GRAPH_CONFIG(("accessible"), op_accessible, (.nbUserQueries = 1, .special = PARAMS_USERINTS, "u_%d"));
    GRAPH_CONFIG(("maincc"), op_maincc, (.nbUserQueries = 1));
    GRAPH_CONFIG(("line-graph"), op_linegraph, (.nbUserQueries = 1));
    GRAPH_CONFIG(("line-graph-root", "iligra"), op_linegraph_root, (.nbUserQueries = 1, .variant = -1));
    GRAPH_CONFIG(("union"), op_union, (.special = PARAMS_GROUP));
    GRAPH_CONFIG(("union-s"), op_union_s, (.special = PARAMS_GROUP | PARAMS_USERINTS, "v_i,j"));
    GRAPH_CONFIG(("union-de"), op_union_de, (.special = PARAMS_GROUP));
    GRAPH_CONFIG(("diff"), op_diff, (.special = PARAMS_GROUP));
    GRAPH_CONFIG(("inter"), op_inter, (.special = PARAMS_GROUP));
    GRAPH_CONFIG(("names"), op_names, (.nbUserQueries = 2));
    GRAPH_CONFIG(("apply-giso"), op_apply_giso, (.nbUserQueries = 2, .variant = -1));
    GRAPH_CONFIG(("giso-names"), op_giso_names, (.nbUserQueries = 1));
    GRAPH_CONFIG(("iso"), op_iso, (.nbUserQueries = 2, .directed = true));
    GRAPH_CONFIG(("span"), op_span, (.nbUserQueries = 2, .directed = true));
    GRAPH_CONFIG(("isub"), op_isub, (.nbUserQueries = 2, .directed = true));
    GRAPH_CONFIG(("minor"), op_minor, (.nbUserQueries = 2, .directed = true));

    // Opérations composées
    GRAPH_CONFIG(("identity"), op_loop, (I_CONST1(0), .nbUserQueries = 1, .variant = 1));
    GRAPH_CONFIG(("subdiv"), grid, (I_CONST1(1), I_USER("k")), {
        Q->param.i[1] += 2;
        Q = PutGraphConfig(op_subst_e, I_CONST1(0, Q->param.i[1] - 1), .nbUserQueries = 1, QUERIES(Q));
      });
    GRAPH_CONFIG(("union-d"), op_union_s, (I_CONST1(0), .special = PARAMS_GROUP));
    GRAPH_CONFIG(("permute"), op_apply_giso, (.nbUserQueries = 1), {
        Q->param.QLen = 2;
        REALLOC(Q->param.Q, 2);
        Q->param.Q[1] = PutGraphConfig(random_permutation, I_CONST1(-1));
      });

    // Opérations générant un groupe
    GRAPH_CONFIG(("cc+"), group_op_cc, (.nbUserQueries = 1, .isGroup = true));

    return NULL;

  } while (false);

  ReadVariant(Q, 0, 0);
  InitQuerySeeds(Q);
  return Q;
}
