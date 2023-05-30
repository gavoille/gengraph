#ifndef GENGRAPH_QUERY_H
#define GENGRAPH_QUERY_H


#include "graph.h"


#define PARMAX      64
/* C'est le nombre maximum de paramètres (dans param et dparam)
   pour un graphe ayant un nombre de paramètres fixés.
   Le plus grand nombre de paramètres pour un tel graphe
   est de 62 (graphe kakutami_7x+1). */

#define NAMEMAX    256
/* C'est le nombre maximum de caractères pour un nom de sommet
   y compris le "\0" terminal. Il faut que cela soit suffisament grand
   pour contenir un double, un entier ou des caractères simples ;
   en pratique, 20 caractères suffisent. */


typedef struct _query query;

typedef int adjacency_t(query*);

/*
  Structure utilisée pour l'évaluation d'un graphe et aussi le rendu
  avec Out(). Tous les calculs, notamment les entrées/sorties,
  effectués par les fonctions d'adjacence ne devraient utiliser que
  les éléments de cette structure. Ce n'est pas encore le cas à 100 %.
*/
struct _query {
  short code; // type de requête, voir enum{ QUERY_... }
  adjacency_t *adj; // fonction d'adjacence
  unsigned seed; // valeur SEED au moment où le graphe est initialisé par QUERY_INIT
  int i,j; // sommet i et sommet j
  bool directed; // graphe orienté ou non (non par défaut)
  int loop; // supprime (=0 par défaut), autorise (=1) ou force (=2) les boucles
  bool not; // complément du graphe (=1) ou pas (=0 par défaut)
  double *xpos,*ypos; // coordonnées des points pour les graphes géométriques

  // Les paramètres du graphes, param[] et dparam[], sont des tableaux
  // de taille PARMAX sauf pour les graphes ayant un nombre de
  // paramètres variables (bdrg, ...). Dans ce cas ils sont
  // réalloués. Ils seront libérés dans le free_query() final.

  int *param; // paramètres entiers du graphes, alloué/libéré par new/free_query()
  double *dparam; // paramètres réels du graphes, alloué/libéré par new/free_query()
  string sparam; // paramètre chaînes de caractères, libérer par free_query()

  /* utilisée pour une valeur de retour */

  int n; // nombre de sommets du graphe
  int a; // adjacence : est-ce que i est voisin de j ?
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

/* codes de requête/erreur pour les fonctions d'adjacence */
enum {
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
void free_query(query* Q);

int InitXY(query* Q);
int LoadXY(query* Q, cstring file);

double PosAspect(query const* Q);
void BoundingBox(query const* Q);

void name_vector(string S, const int* R, int n, cstring sep, cstring par, int d, cstring f);
void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d);


#endif
