#ifndef GENGRAPH_QUERY_H
#define GENGRAPH_QUERY_H


#include "graph.h"


#define PARMAX      64
/* Nombre maximum de paramètres (dans param et dparam)
   pour un graphe ayant un nombre de paramètres fixés.
   À ce jour, le graphe kakutami_7x+1 a 62 paramètres. */

// nombre maximum de caractères pour un nom de sommet (y compris le '\0' terminal)
#define NAMEMAX    256


// pour exécuter facilement une étape d'une requête
#define QueryCall(Q, step) (Q->code = QUERY_##step, Q->adj(Q))


typedef struct query query;

typedef int adjacency_t(query*);

/*
  Paramètres d'une requête de la pile de requêtes. Utilisés par le générateur
  et le rendu avec Out().
  Ailleurs, il y a des paramètres globaux (settings.h) ou spécifiques à une option
  (check.h, filters.h).
*/
struct query {
  adjacency_t *adj; // fonction d'adjacence
  int genMode; // une valeur GENMODE_*
  int genProd; // union de valeurs GENPROD_*

  cstring gName; // nom du graphe donné sur la ligne de commande
  unsigned seed; // valeur SEED au moment où le graphe est initialisé par QUERY_INIT

  bool directed; // graphe orienté ou non (non par défaut)
  int loop; // supprime (=0 par défaut), autorise (=1) ou force (=2) les boucles
  bool not; // complément du graphe (=1) ou pas (=0 par défaut)
  bool permute; // vrai ssi -permute
  double dele; // proba de supprimer une arête
  double delv; // proba de supprimer un sommet
  int delv_n; // nombre de sommets à supprimer
  double redirect; // proba de rediriger une arête
  int star, apex; // paramètres de -star et -apex
  point *pos; // coordonnées des points pour les graphes géométriques

  int code; // code QUERY_* correspondant à l'énumération ci-dessous
  int i, j; // paire/couple de sommets interrogé

  // Les paramètres du graphe, param[] et dparam[], sont des tableaux
  // de taille PARMAX sauf pour les graphes ayant un nombre de
  // paramètres variable (tels bdrg). Dans ce cas, ils sont
  // réalloués. Ils seront libérés dans le free_query() final.

  int *param; // paramètres entiers du graphe, alloués/libérés par new/free_query()
  size_t paramLen; // nombre d'entiers alloués dans param (sert au clonage de requête)
  double *dparam; // paramètres flottants du graphe, alloués/libérés par new/free_query()
  string sparam; // paramètre chaîne de caractères, libéré par free_query()
  query **Qparam; int QparamLen; // paramètres requêtes et leur nombre
  union {
    cstring s;
    int i;
  } variant; // paramètre obtenu par l'option -variant

  /* utilisés pour une valeur de retour */

  graph* G; // graphe complet ou partiel
  int n; // nombre de sommets du graphe
  int a; // adjacence : est-ce que i a un arc vers j ?
  char name[NAMEMAX]; // nom du sommet i
  int **rep; // pour la représentation implicite du graphe
  double **drep; // comme rep mais avec des doubles
  int k; // pour la taille maximum de rep[u] ou drep[u]
  int *wrap; // tableau annexe (cf. grid, rpartite, permutation...)
  int error; // code d'erreur, 0 si tout est ok, >0 sinon

  /* pas encore utilisés

  int deg; // degré du sommet i
  int *list; // liste des voisins du sommet i
  */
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
  QUERY_NAME,  // résultat dans ->name
  QUERY_GRAPH, // résultat dans ->G (pas forcément supporté)

  QUERY_ISOL,  // pour l'affichage de sommets isolés dans Out()

  // à finir...
  QUERY_DEG,   // résultat dans ->d[Q->i] ?
  QUERY_LIST,  // résultat dans ->L[Q->i] ?
  QUERY_DOT,   // pour le dessin des arêtes
  QUERY_LNAME, // pour la liste des noms des sommets
};


query *new_query(void);
query *clone_query(query const *Q);
void free_query(query* Q);

void name_vector(string S, const int* R, int n, cstring sep, cstring par, int d, cstring f);
void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d);


#endif
