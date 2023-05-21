#ifndef GENGRAPH_GRAPHS_GRAPHS_H
#define GENGRAPH_GRAPHS_GRAPHS_H


#include "common.h"


/*
  Une fonction d'adjacence de graphe, disons adj(Q), effectue un
  calcul en fonction de la requête Q->code et des divers paramètres
  contenus dans Q. Le code typique ressemble donc à un switch(Q->code)
  comme ci-dessous.

  int adj(query* Q)
  {
    switch(Q->code){
    case QUERY_INIT: Q->n=...; return 0; // ou RET_n(...);
    case QUERY_ADJ:  Q->a=...; return 0; // ou RET_a(...);
    }
    return 1;
  }

  Toutes les fonctionalités ne sont pas forcément implémentées.
  Cependant, a minima, QUERY_INIT (pour déterminer Q->n) et QUERY_ADJ
  (pour déterminer Q->a) doivent être implémentées. La fonction doit
  renvoyer 0 si tout c'est bien passée, et 1 sinon. Dans ce cas, il
  est possible de renseigner Q->error. On s'aperçoit donc si une
  fonctionalité est codé en testant si le code retour est 0 ou 1.

  Rem1: Plutôt que d'utiliser "return 0" à la fin de chaque "case", on
  pourrait mettre un "break" puis un "return 0" en dehors du "switch"
  avec aussi un "default: return 1". Cependant un "return" direct est
  plus rapide, ce qui peut être important pour QUERY_ADJ et QUERY_NAME
  par exemple.

  Rem2: Attention aux subtilités de l'instruction "switch". Les
  différents "case" correspondent à des étiquettes comme un "goto". En
  particulier, les déclarations avec initialisation ne sont pas
  valides juste après un "case". Une solution est de déplacer (plus
  loin) la déclaration ou d'inserer une instruction (éventuellement
  vide ";") entre le "case" et la déclaration, ou encore de créer un
  block. Voici un résumé:

    (incorrect)        (correct)          (correct)           (correct)

  case QUERY_ADJ:    case QUERY_ADJ:    case QUERY_ADJ:;    case QUERY_ADJ:
    int k=42;          int k;             int k=42;           { int k=42;
    ...;               k=42;              ...;                  ...;
                       ...;                                     }

  Rem3: Il faut éviter de traiter l'erreur directement dans QUERY_INIT
  avec FatalError(...) car les fonctions peuvent s'appeler en cascade, et
  on peut ne plus comprendre d'où vient l'erreur. C'est à l'appelant
  de gérer l'erreur (en récupérant le code d'erreur et en prenant la
  décision qui s'impose. Dans la plupart des cas on peut se contenter
  de renvoyer le graphe vide avec RET_n(0) si les paramètres sont
  incorrects. Si l'on souhaite renvoyer une erreur particulière on
  peut (devrait) faire:

    case QUERY_INIT:
      ...;
      if(...) RET_error(42);
      ...;

  Les différentes fonctionnalités sont (pour Q->code):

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
  que le résultat peut ne pas être correct, voir produire une erreur
  grave, si l'option -directed est présente.

  C'est une mauvaise idée que d'utiliser des variables statiques dans
  les fonctions d'ajacence car elles peuvent s'appeler entre elles
  pour factoriser des codes qui sont proches. Si les pré-calculs sont
  les bienvenus dans QUERY_INIT pour optimiser QUERY_ADJ, il faut
  impérativement stocker leurs résultats dans les champs de la
  variable Q.

  On devrait systématiquement, lors de l'initialisation avec
  QUERY_INIT, avoir le test "if(Q->n<1){ Q->n=0; return 0; }" ou
  encore utiliser la macro "TEST_n;" (le cas "Q->n=0" dans le
  "if(Q->n<1)" est important) permettant de générer le graphe vide
  sans rien faire d'autre surtout pour les graphes allouant de la
  mémoire (Q->rep, Q->xpos, ...) et qui nécessitent que Q->n>0.

  Les graphes utilisant le tableau Q->rep[u] (représentation
  implicite) pour chaque sommet u devraient se terminer par la
  libération des tableaux comme ceci:

    case QUERY_END:
      return free_rep(Q);

  De même, les graphes géométriques qui utilisent les tableaux Q->xpos et
  Q->ypos devraient se terminer par leur libération comme ceci:

    case QUERY_END:
      return free_pos(Q);

  Et si la fonction utilise les types de tableaux:

    case QUERY_END:
      return free_rep(Q)||free_pos(Q);

  Pour les graphes géométriques, ce n'est pas la peine de définir
  QUERY_NAME. Les coordonnées des sommets pouvent être affichées par
  l'option -label -3.

  Pour les graphes supportant l'option -fast, on devrait ajouter:

  case QUERY_END:
      free_graph(Q->G); Q->G=NULL;
      ...;
*/


// Graphes chargés depuis un fichier
int load(query* Q);


// Graphes fixes, sans paramètres
#include "fixed.h"


// Graphes de base
int prime(query* Q);
int paley(query* Q);
int comb(query* Q);
int sunlet(query* Q);
int mycielski(query* Q);
int windmill(query* Q);
int matching(query* Q);
int ring(query* Q);
int cage(query* Q);
int gear(query* Q);
int crown(query* Q);
int fan(query* Q);
int parachute(query* Q);
int split(query* Q);
int chess(query* Q);
int klein(query* Q);
int rplg(query* Q);
int butterfly(query* Q);
int barbell(query* Q);
int shuffle(query* Q);

int alkane(query* Q);

int grid(query* Q);
int clebsch(query* Q);

int debruijn(query* Q);
int kautz(query* Q);

int ggosset(query* Q);
int schlafli(query* Q);

int linial(query* Q);
int linialc(query* Q);

int gpstar(query* Q);
int pstar(query* Q);
int pancake(query* Q);
int bpancake(query* Q);

int gabriel(query* Q);
int sgabriel(query* Q);

int mst(query* Q);

int pat(query* Q);

int uno(query* Q);
int unok(query* Q);

int wpsl(query* Q);

int ngon(query* Q);
int ngon2(query* Q);

int behrend(query* Q);

int squashed(query* Q);

int rng(query* Q);
int knng(query* Q);

int hexagon(query* Q);
int whexagon(query* Q);

int sierpinski(query* Q);

int kpage(query* Q);

int planar(query* Q);

int hyperbolic(query* Q);

int ringarytree(query* Q);

int rectree(query* Q);

int apollonian(query* Q);
int polygon(query* Q);

int treep(query* Q);

int bdrg(query* Q);

int fdrg(query* Q);

int tree_fibo(query* Q);
int tree_part(query* Q);
int tree_binom(query* Q);

int rlt(query* Q);


// Graphes orientés
int collatz(query* Q);

int aqua(query* Q);


// Non triés
int thetagone(query* Q);
int udg(query* Q);
int hanoi(query* Q);
int banana(query* Q);
int rpartite(query* Q);
int flower_snark(query* Q);
int biggs(query* Q);
int arboricity(query* Q);
int cactus(query* Q);
int flip(query* Q);
int linegraph(query* Q);
int rarytree(query* Q);
int ktree(query* Q);
int halin(query* Q);
int permutation(query* Q);
int interval(query* Q);
int circle(query* Q);
int sat(query* Q);
int gpetersen(query* Q);
int antiprism(query* Q);
int deltohedron(query* Q);
int helm(query* Q);
int haar(query* Q);
int turan(query* Q);
int kneser(query* Q);
int rig(query* Q);
int mikado(query* Q);
int kout(query* Q);
int expander(query* Q);
int margulis(query* Q);


#endif
