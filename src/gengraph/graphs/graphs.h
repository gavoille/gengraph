#ifndef GENGRAPH_GRAPHS_GRAPHS_H
#define GENGRAPH_GRAPHS_GRAPHS_H


#include "../query.h"
#include "decl.h"


/*
  Une fonction d'adjacence de graphe, disons adj(Q), effectue un
  calcul en fonction de la requête Q->code et des divers paramètres
  contenus dans Q. Le code typique ressemble donc à un switch(Q->code)
  comme ci-dessous.

  int adj(query * Q)
  {
    switch (Q->code) {
    case QUERY_INIT: Q->n = ...; return 0; // ou RET_n(...);
    case QUERY_ADJ:  Q->a = ...; return 0; // ou RET_a(...);
    }
    return 1;
  }

  Toutes les fonctionnalités ne sont pas forcément disponibles.
  A minima, QUERY_INIT (pour déterminer Q->n) et QUERY_ADJ
  (pour déterminer Q->a) doivent être implémentées. La fonction doit
  renvoyer 0 si tout s'est bien passé, et 1 sinon. Dans ce cas, il
  est possible de renseigner Q->error. On s'aperçoit donc si une
  fonctionnalité est codée en testant si le code de retour est 0 ou 1.

  Les différentes fonctionnalités sont (pour Q->code) :

    QUERY_INIT : détermine Q->n, initialise la fonction
    QUERY_REINIT : réinitialise QUERY_EDGE
    QUERY_ADJ : détermine Q->a en fonction de Q->i, Q->j et des paramètres
    QUERY_EDGE : fournit l'arête suivante
    QUERY_LIST : détermine la liste des voisins de Q->i
    QUERY_NAME : détermine Q->name, le nom du sommet Q->i
    QUERY_END : termine la fonction

  Certaines fonctions d'adjacence supposent Q->i < Q->j.
  Cela signifie que le résultat peut ne pas être correct, voire produire
  une erreur grave, si l'option -directed est présente.

  Les fonctions d'adjacence ne doivent pas utiliser de variables
  statiques, elles doivent être « réentrantes » pour le bon
  fonctionnement du système de requêtes. Si les pré-calculs sont les
  bienvenus dans QUERY_INIT pour optimiser QUERY_ADJ, leurs résultats
  doivent être stockés dans Q. Le champ Q->data est prévu pour recevoir
  ces données. Les macros INIT_OPTIM() et NEW_REP() sont conçues pour
  aider (voir leur utilisation dans les fonctions existantes).

  Il faut le plus souvent, lors de l'initialisation avec QUERY_INIT,
  avoir le test "if(Q->n<1){ Q->n=0; return 0; }" ou encore utiliser la
  macro "TEST_n();" (le cas "Q->n=0" dans le "if(Q->n<1)" est important)
  permettant de générer le graphe vide sans rien faire d'autre surtout
  pour les graphes allouant de la mémoire (rep, pos...) et qui
  nécessitent que Q->n>0.
*/


// Graphes fixes (non orientés)
query_methods
  tutte, icosahedron, rdodecahedron, herschel, goldner_harary, triplex,
  jaws, starfish, fritsch, soifer, poussin, errera, kittell, frucht,
  moser, markstrom, robertson, heawood4, wiener_araya, zamfirescu,
  hatzel, harborth, doily, cricket, moth, antenna, suzuki, bull, hgraph,
  rgraph;


// Graphes non orientés
query_methods
  prime, paley, mycielski, ring, crown, halfgraph, sumgraph, parachute,
  chess, klein, rplg, butterfly, barbell, shuffle, thetagone, udg,
  hanoi, banana, flower_snark, biggs, permutation, sat, gpetersen,
  antiprism, deltohedron, helm, haar, turan, kneser, rig, kout,
  expander, margulis,
  alkane,
  grid, clebsch,
  cage, gear,
  ggosset, schlafli,
  linial, linialc,
  gpstar, pstar, pancake, bpancake,
  gabriel, sgabriel,
  td_delaunay,
  pat,
  linegraph,
  uno, unok,
  wpsl,
  ngon, ngon2,
  behrend,
  squashed,
  rng, knng,
  hexagon, whexagon,
  sierpinski,
  rpartite,
  arboricity, cactus, rarytree, ktree, kpage,
  planar,
  hyperbolic,
  flip,
  ringarytree,
  rectree,
  apollonian, polygon,
  treep, halin,
  bdrg, fdrg,
  interval, circle,
  rlt,
  mikado,
  caterpillar,
  for_graph,
  cycle_univ;


// Graphes orientés
query_methods
  aqua,
  collatz,
  calls_tree,
  debruijn, kautz,
  pascal_triangle,
  random_permutation;


// Opérations
query_methods
  op_not, op_loop, op_simplify, op_sort, op_choice,
  op_del_e, op_del_v, op_filter_v, op_filter_deg, op_unique_xy,
  op_prune, op_redirect,
  op_half, op_transpose,
  op_linegraph, op_linegraph_root,
  op_star, op_apex,
  op_subst_e, op_subst_v, op_blowup, op_subdiv,
  op_cartesian_prod, op_tensor_prod,
  op_accessible, op_maincc, group_op_cc, op_power,
  op_union, op_union_s, op_union_de, op_inter, op_diff, op_sym_diff,
  op_apply_giso, op_giso_names, op_iso, op_span, op_isub, op_minor,
  op_concat_names, op_names,
  op_mst;


#endif
