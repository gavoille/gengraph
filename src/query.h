#ifndef GENGRAPH_QUERY_H
#define GENGRAPH_QUERY_H


#include "graph.h"


/*
  Nombre maximum de paramètres (dans param et dparam) pour un graphe
  ayant un nombre de paramètres fixés. À ce jour, le graphe kakutami_7x+1
  a le plus grand nombre de paramètres : 62 (dont 61 constants).

  TODO : maintenant que le code est factorisé, on ne devrait plus avoir
  besoin de cette constante et on devrait simplement allouer au besoin.
*/
#define PARMAX 64

// nombre maximum de caractères pour un nom de sommet (y compris le '\0' terminal)
#define NAMEMAX 256


// pour exécuter facilement une étape d'une requête
#define QueryCall(Q, step) (Q->code = QUERY_##step, Q->adj(Q))


typedef struct query query;

typedef int adjacency_t(query * Q);

/*
  Paramètres d'une requête de la pile de requêtes.

  Ailleurs, il y a des paramètres globaux (settings.h), spécifiques à une option
  (check.h, routing_schemes.h) ou spécifiques à une fonctionnalité
  (format_color.h, format.h). Pour tout dire, c'est encore un peu le bazar.
  Mais avec query, au moins, on n'a pas de variable globale.
*/
struct query {
  // éléments principaux pour le générateur
  adjacency_t * adj; // fonction d'adjacence
  int genMode; // une valeur GENMODE_*
  int genProd; // union de valeurs GENPROD_*

  // informations accessoires, pour l'interface
  cstring gName; // nom du graphe donné sur la ligne de commande
  unsigned seed; // valeur SEED au moment où le graphe est initialisé par QUERY_INIT

  // pour identifier la requête au sein de la pile
  int id;
  bool isGroup; // adj n'est pas une fonction d'adjacence mais génère un groupe de graphes

  // utilisé par les fonctions d'adjacence et le générateur
  bool directed; // graphe orienté ou non (non par défaut)
  point *pos; // coordonnées des points pour les graphes géométriques

  // utilisé seulement par le générateur
  // TODO : se débarrasser de tout ça et utiliser plutôt des graphes opérations ?
  int loop; // supprime (=0 par défaut), autorise (=1) ou force (=2) les boucles
  bool not; // complément du graphe (=1) ou pas (=0 par défaut)
  bool permute; // vrai ssi -permute
  double dele; // proba de supprimer une arête
  double delv; // proba de supprimer un sommet
  int delv_n; // nombre de sommets à supprimer
  double redirect; // proba de rediriger une arête
  int star, apex; // paramètres de -star et -apex

  // utilisé seulement par les fonctions d'adjacence
  /*
    Les paramètres du graphe, param[] et dparam[], sont des tableaux de taille PARMAX,
    sauf pour les graphes ayant un nombre de paramètres variable (tels bdrg), auquel cas
    ils sont réalloués. Ils seront libérés dans le free_query() final.
    TODO : remplacer tous les « param » par un seul tableau « param » d'un type union ?
  */
  int * param; // paramètres entiers du graphe, alloués/libérés par new/free_query()
  size_t paramLen; // nombre d'entiers alloués dans param (sert au clonage de requête)
  double * dparam; // paramètres flottants du graphe, alloués/libérés par new/free_query()
  string sparam; // paramètre chaîne de caractères, libéré par free_query()
  query * * Qparam; int QparamLen; // paramètres requêtes et leur nombre
  union {
    cstring s;
    int i;
  } variant; // paramètre obtenu par l'option -variant
  int norm, normPoly; // norme pour les graphes géométriques ; nombre de côtés pour une norme polygonale

  // pour un appel particulier
  int code; // code QUERY_* correspondant à l'énumération ci-dessous
  int i, j; // paire/couple de sommets interrogé
    // TODO : utiliser plutôt une structure telle que « couple »
    /* TODO : i et j sont parfois modifiés par les fonctions pour faire un autre appel (« effet de bord »),
       c'est déroutant, on devrait plutôt recevoir des « query const * » en paramètre, et faire des copies
       superficielles des requêtes si nécessaire */

  // données remises par les fonctions d'adjacence
  /* TODO : mettre cela dans une structure, et adopter la mode du « query const * ».
     Deux possibilités : soit la structure est mutable (pointeur vers non constant),
     soit on a une structure enveloppe (peu recommandable), soit on définit un type union
     séparé que les fonctions utiliseront pour renvoyer leurs valeurs au lieu de mettre
     leurs réponses là-dedans.
  */
  int error; // code d'erreur, 0 si tout est ok, >0 sinon
  int n; // nombre de sommets du graphe
  int a; // adjacence : est-ce que i a un arc vers j ?
  graph* G; // graphe complet ou partiel
  char name[NAMEMAX]; // nom du sommet i

  // données internes des fonctions d'adjacence
  // TODO : on ne devrait avoir que « data » de type void *
  int **rep; // pour la représentation implicite du graphe
  double **drep; // comme rep mais avec des doubles
  int k; // pour la taille maximum de rep[u] ou drep[u]
  int *wrap; // tableau annexe (cf. grid, rpartite, permutation...)
  void *data; // données arbitraires de la fonction d'adjacence, libérées par free_query()
};

// Modes de génération (du plus lent et plus complet au plus rapide et plus limité)
enum {
  GENMODE_MATRIX,   // valeur par défaut : parcours de la matrice d'adjacence
  GENMODE_LIST,     // parcours de la liste d'adjacence (-fast)
  GENMODE_INITONLY, // initialisation seulement (loadc, -genc)
};

// Produits de la génération
enum {
  GENPROD_OUTPUT = 1, // valeur par défaut : écriture du graphe sur la sortie
  GENPROD_MEM = 2,    // stockage du graphe en mémoire, dans Q->G (notamment pour -check, -algo et -gen)
};

// Codes de requête donnés aux fonctions d'adjacence ainsi qu'à Out()
enum {
  QUERY_INIT,  // résultat dans ->n, initialise la fonction
  QUERY_END,   // termine la fonction

  QUERY_ADJ,   // résultat dans ->a
  QUERY_GRAPH, // résultat dans ->G (pas forcément supporté)
  QUERY_NAME,  // résultat dans ->name
  QUERY_ISOL,  // pour l'affichage de sommets isolés dans Out()

  /* // projets
  QUERY_DOT,   // pour le dessin des arêtes
  QUERY_DEG,   // résultat dans ->d[Q->i] ?
  QUERY_LIST,  // résultat dans ->L[Q->i] ?
  QUERY_LNAME, // pour la liste des noms des sommets
  */
};


query * new_query(void);
query * clone_query(query const * Q);
void free_query(query * Q);


// query_gen.c
void ExecQuery(query * Q);
void GenQueryGraph(query * Q);


#endif
