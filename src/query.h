#ifndef GENGRAPH_QUERY_H
#define GENGRAPH_QUERY_H


#include "graph.h"
#include "cli.h"


/*
  Structure utilisée pour l'évaluation d'un graphe et aussi le rendu
  avec Out(). Tous les calculs, notamment les entrées/sorties,
  effectués par les fonctions d'adjacence ne devraient utiliser que
  les éléments de cette structure. Ce n'est pas encore le cas à 100%.
*/

typedef struct _query query;
struct _query {
  short code; // type de requête, voir enum{ QUERY_... }
  int (*adj)(query* const); // fonction d'adjacence
  unsigned seed; // valeur SEED au moment où le graphe est initialisé par QUERY_INIT
  int i,j; // sommet i et sommet j
  int directed; // graphe orienté ou non, =0 par défaut
  int loop; // supprime (=0 par défaut), autorise (=1) ou force (=2) les boucles
  int not; // complément du graphe (=1) ou pas (=0 par défaut)
  double *xpos,*ypos; // coordonnées des points pour les graphes géométriques

  // Les paramètres du graphes, param[] et dparam[], sont des tableaux
  // de taille PARMAX sauf pour les graphes ayant un nombre de
  // paramètres variables (bdrg, ...). Dans ce cas ils sont
  // réalloués. Ils seront libérés dans le free_query() final.

  int *param; // paramètres entiers du graphes, alloué/libéré par new/free_query()
  double *dparam; // paramètres réels du graphes, alloué/libéré par new/free_query()
  string sparam; // paramètre chaînes de caractères, libérer par free_query()

  /* utilisée pour une valeur de retour */

  int n; // nombre de sommet du graphe
  int a; // adjacence: est-ce que i est voisin de j ?
  char name[NAMEMAX]; // nom du sommet i
  int **rep; // pour la représentation implicite du graphe
  double **drep; // comme rep mais avec des doubles
  int k; // pour la taille maximum de rep[u] ou drep[u]
  int *wrap; // tableau annexe (cf. grid, rpartite, permutation,...)
  graph* G;  // graphe complet ou partiel

  /* pas encore utilisés */

  int deg; // degré du sommet i
  int *list; // liste des voisins du sommet i
  int error; // code d'erreur, 0 si tout est ok, >0 sinon
};


typedef int adjacence(query* const);


/* codes de requête/erreur pour les fonctions d'adjacence */

enum{
  QUERY_INIT,  // résultat dans ->n, initialise la fonction
  QUERY_END,   // termine la fonction
  QUERY_ADJ,   // résultat dans ->a
  QUERY_NAME,  // résultat dans ->name
  QUERY_ISOL,  // pour l'affichage de sommets isolés dans Out()
  QUERY_GRAPH, // résultat dans ->G (pas forcément suporté)

  // à finir ...
  QUERY_DEG,   // résutlat dans ->d[Q->i] ?
  QUERY_LIST,  // résultat dans ->L[Q->i] ?
  QUERY_DOT,   // pour le dessin des arêtes
  QUERY_LNAME, // pour la liste des noms des sommets
};


query *new_query(void);
void free_query(query* const Q);

int InitXY(query* const Q);
int LoadXY(query* const Q, cstring file);

double PosAspect(const query* Q);
void BoundingBox(const query* Q);


#endif
