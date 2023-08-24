#ifndef GENGRAPH_GRAPHS_GRAPHS_H
#define GENGRAPH_GRAPHS_GRAPHS_H


#include "common.h"


/*
  Une fonction d'adjacence de graphe, disons adj(Q), effectue un
  calcul en fonction de la requête Q->code et des divers paramètres
  contenus dans Q. Le code typique ressemble donc à un switch(Q->code)
  comme ci-dessous.

  int adj
  {
    switch(Q->code){
    case QUERY_INIT: Q->n=...; return 0; // ou RET_n(...);
    case QUERY_ADJ:  Q->a=...; return 0; // ou RET_a(...);
    }
    return 1;
  }

  Toutes les fonctionnalités ne sont pas forcément disponibles.
  A minima, QUERY_INIT (pour déterminer Q->n) et QUERY_ADJ
  (pour déterminer Q->a) doivent être implémentées. La fonction doit
  renvoyer 0 si tout s'est bien passé, et 1 sinon. Dans ce cas, il
  est possible de renseigner Q->error. On s'aperçoit donc si une
  fonctionnalité est codée en testant si le code de retour est 0 ou 1.

  Rem1 : Plutôt que d'utiliser "return 0" à la fin de chaque "case", on
  pourrait mettre un "break" puis un "return 0" en dehors du "switch"
  avec aussi un "default: return 1". Cependant un "return" direct est
  plus rapide, ce qui peut être important pour QUERY_ADJ et QUERY_NAME
  par exemple.

  (TODO : Chaque "case" contenant des déclarations doit avoir son bloc.)
  Rem2 : Attention aux subtilités de l'instruction "switch". Les
  différents "case" correspondent à des étiquettes comme un "goto". En
  particulier, les déclarations avec initialisation ne sont pas
  valides juste après un "case" (avant C23). Une solution est de déplacer
  (plus loin) la déclaration ou d'inserer une instruction (éventuellement
  vide ";") entre le "case" et la déclaration, ou encore de créer un
  block. Voici un résumé :

    (incorrect)        (correct)          (correct)           (correct)

  case QUERY_ADJ:    case QUERY_ADJ:    case QUERY_ADJ:;    case QUERY_ADJ:
    int k=42;          int k;             int k=42;           { int k=42;
    ...;               k=42;              ...;                  ...;
                       ...;                                     }

  (TODO : Vraiment utile ? On a le débogueur pour savoir d'où vient l'erreur.)
  Rem3 : Il faut éviter de traiter l'erreur directement dans QUERY_INIT
  avec FatalError(...) car les fonctions peuvent s'appeler en cascade, et
  on peut ne plus comprendre d'où vient l'erreur. C'est à l'appelant
  de gérer l'erreur en récupérant le code d'erreur et en prenant la
  décision qui s'impose. Dans la plupart des cas on peut se contenter
  de renvoyer le graphe vide avec RET_n(0) si les paramètres sont
  incorrects. Si l'on souhaite renvoyer une erreur particulière on
  peut (devrait) faire :

    case QUERY_INIT:
      ...
      if (...) RET_error(GGERR_*);
      ...

  Les différentes fonctionnalités sont (pour Q->code) :

    QUERY_INIT: détermine Q->n, initialise la fonction
    QUERY_END: termine la fonction
    QUERY_ADJ: détermine Q->a en fonction de Q->i, Q->j et des paramètres
    QUERY_NAME: détermine Q->name, le nom du sommet Q->i
    QUERY_GRAPH: construit le graphe Q->G

    [et à finaliser ...]

    QUERY_LIST: détermine la liste des voisins de Q->i
    QUERY_DOT: détermine le dessin d'une arête au format dot
    QUERY_DEG: détermine le degré du sommet Q->i
    QUERY_LNAME: pour la liste des noms des sommets

  Certaines fonctions d'adjacence supposent Q->i < Q->j. Cela signifie
  que le résultat peut ne pas être correct, voire produire une erreur
  grave, si l'option -directed est présente.

  (TODO : Utiliser Q->data uniquement.)
  Les fonctions d'adjacence ne doivent pas utiliser de variables
  statiques, elles doivent être « réentrantes » pour le bon fonctionnement
  du système de requêtes. Si les pré-calculs sont les bienvenus dans
  QUERY_INIT pour optimiser QUERY_ADJ, il faut impérativement stocker
  leurs résultats dans les champs de la variable Q.

  On devrait systématiquement, lors de l'initialisation avec
  QUERY_INIT, avoir le test "if(Q->n<1){ Q->n=0; return 0; }" ou
  encore utiliser la macro "TEST_n;" (le cas "Q->n=0" dans le
  "if(Q->n<1)" est important) permettant de générer le graphe nul
  sans rien faire d'autre surtout pour les graphes allouant de la
  mémoire (Q->rep, Q->pos...) et qui nécessitent que Q->n>0.

  Les graphes utilisant le tableau Q->rep[u] (représentation
  implicite) pour chaque sommet u devraient se terminer par la
  libération des tableaux comme ceci :

    case QUERY_END:
      return free_rep(Q);

  De même, les graphes géométriques qui utilisent le tableau Q->pos
  devraient se terminer par leur libération comme ceci :

    case QUERY_END:
      return free_pos(Q);

  Et si la fonction utilise les types de tableaux :

    case QUERY_END:
      return free_rep(Q)||free_pos(Q);

  Pour les graphes géométriques, ce n'est pas la peine de définir
  QUERY_NAME. Les coordonnées des sommets pouvent être affichées par
  l'option -label -3.

  (TODO : Pourquoi ? free_query() s'en occupe…)
  Pour les graphes supportant l'option -fast, on devrait ajouter :

  case QUERY_END:
      free_graph(Q->G); Q->G=NULL;
      ...;
*/


// Graphes externes
adjacency_t loaded, load, graphgroup_load;


// Graphes fixes
adjacency_t
  tutte, icosahedron, rdodecahedron, herschel, goldner_harary, triplex, jaws, starfish, fritsch, soifer, poussin, errera, kittell,
  frucht, moser, markstrom, robertson, heawood4, wiener_araya, zamfirescu, hatzel, harborth, doily, cricket, moth, dart, antenna,
  suzuki, bull, hgraph, rgraph;


// Graphes de base
adjacency_t
  prime, paley, comb, sunlet, mycielski, windmill, matching, ring, cage, gear, crown, fan, parachute, split, chess, klein, rplg,
    butterfly, barbell, shuffle, thetagone, udg, hanoi, banana, flower_snark, biggs, linegraph, permutation, interval, circle, sat,
    gpetersen, antiprism, deltohedron, helm, haar, turan, kneser, rig, kout, expander, margulis,
  alkane,
  grid, clebsch,
  debruijn, kautz,
  ggosset, schlafli,
  linial, linialc,
  gpstar, pstar, pancake, bpancake,
  gabriel, sgabriel,
  mst,
  pat,
  uno, unok,
  wpsl,
  ngon, ngon2,
  behrend,
  squashed,
  rng, knng,
  hexagon, whexagon,
  sierpinski,
  rpartite,
  arboricity, cactus, rarytree, ktree,
  kpage,
  planar,
  hyperbolic,
  flip,
  ringarytree,
  rectree,
  apollonian, polygon,
  treep, halin,
  bdrg, fdrg,
  tree_fibo, tree_part, tree_binom,
  rlt, mikado,
  caterpillar;


// Graphes orientés
adjacency_t
  collatz,
  aqua;


// Graphes opérations
adjacency_t
  graphop_not, graphop_not_wl, graphop_del_e, graphop_half, graphop_transpose, graphop_linegraph,
  graphop_accessible, graphop_maincc, graphgroup_cc,
  graphop_sum, graphop_union, graphop_v_union;


#endif
