#ifndef GENGRAPH_QUERY_H
#define GENGRAPH_QUERY_H


#include "common.h"
#include "selectors.h"

#include <pcg_variants.h>


// nombre maximum de caractères pour un nom de sommet (y compris le '\0' terminal)
#define NAMEMAX 256


typedef struct graph graph;
typedef struct query query;
typedef struct query_xy query_xy;

typedef int query_methods(query * Q);

/* Paramètres et données d'une requête de la pile de requêtes. */
struct query {
  // utilisé par les générateurs
  query_methods * methods; // méthodes de la requête, gérées par une seule fonction
  int genMode; // une valeur GENMODE_*
  bool loop; // si les boucles sont activées en mode non -fast
  int label; // le mode d'étiquetage : 1=QUERY_NAME, 2=numéros, 3=positions

  // informations accessoires, pour l'interface
  cstring gName; // nom du graphe donné sur la ligne de commande
  cstring gType; // type du graphe : "" ou "-op " (à mettre en préfixe du nom)

  // informations de gestion
  bool isGroup; // vrai si methods n'est pas une fonction de méthodes mais génère un groupe de graphes
  bool initialized; // devient vrai après que QueryInit a été appelée
  int id; // l'identifiant (-id), négatif si aucun
  int refs; // le nombre de fois que la requête est référencée (voir free_query)

  // données sur le graphe
  bool directed; // graphe orienté ou non
  query_xy * xy; // données pour les graphes géométriques

  // utilisé par les méthodes
  uint64_t seed; // graine utilisée (définie à la création ou via -seed)
  bool inheritedSeed; // si la graine est héritée du parent (cas des graphes composés)
  pcg32_random_t rng; // générateur de nombres aléatoires, utilisé pour générer le graphe
  pcg32_random_t auxRng; // autre générateur, utilisé pour les graines héritées et -xy
  struct {
    int * i; size_t iLen; // paramètres entiers du graphe et leur nombre
    double * d; size_t dLen; // paramètres flottants du graphe et leur nombre
    string * s;  size_t sLen; // paramètres chaînes de caractères
    query * * Q; size_t QLen; // paramètres requêtes et leur nombre
    intsel_t * sel; // paramètre sélecteur
  } param; // paramètres fournis lors de la création de la requête
  int variant; // paramètre obtenu avec le mot clef variant

  // pour un appel particulier
  int code; // code QUERY_* correspondant à l'énumération ci-dessous
  int i, j; // paire/couple de sommets interrogé, ou retourné (QUERY_EDGE)

  // données remises par les méthodes
  int error; // code d'erreur, 0 si tout est ok, >0 sinon
  int n, d; // nombre de sommets du graphe (QUERY_INIT), degré du sommet demandé (QUERY_LIST)
  int * L; // voisins du sommet demandé (QUERY_LIST)
  int a; // adjacence : combien y a-t-il d'arcs de i vers j ? (QUERY_ADJ)
  graph * G; // graphe (utilisé par les graphes basés sur stored)
  char name[NAMEMAX]; // nom du sommet i (QUERY_NAME)

  // données internes des méthodes
  void * data; // free_query() appelle free(data), ce qui aide dans la plupart des cas
};

// Modes de génération (du plus lent et plus complet au plus rapide et plus limité)
enum {
  GENMODE_NORMAL, // valeur par défaut : parcours de la matrice d'adjacence
  GENMODE_FAST,   // -fast : génération des arêtes
};

// Codes de requête pour identifier la méthode de Q->methods, utilisés aussi par Out()
enum {
  QUERY_INIT,   // résultat dans ->n, initialise la requête
  QUERY_END,    // déinitialise la requête (appelé par free_query)
  QUERY_REINIT, // réinitialise (pour QUERY_EDGE)

  QUERY_ADJ,    // résultat dans ->a
  QUERY_EDGE,   // résultat dans ->i et ->j
  QUERY_LIST,   // résultat dans ->L et ->d

  QUERY_NAME,   // résultat dans ->name
};

/*
  Données du générateur QueryEdge(). Une instance de ce type, initialisée
  avec {}, doit être fournie à QueryEdge() pour que les arêtes soient
  générées correctement.
*/
typedef struct {
  int mode; // mode utilisé par le générateur, correspond à un des codes ci-dessus
  int i, j; // dernière arête renvoyée par le générateur, en mode QUERY_ADJ
  int * L; // voisinage du sommet en cours, pour le mode QUERY_LIST
  int d, a; // degré et indice de voisin, pour le mode QUERY_LIST
            // avec le mode QUERY_ADJ, .a est le nombre d'arêtes parallèles restantes
} query_edge_data;


// pour exécuter facilement une étape d'une requête, bas niveau ;
// en général, il faut utiliser les fonctions haut niveau ci-dessous
#define QueryCall(Q, step) ((Q)->code = QUERY_##step, (Q)->methods(Q))

inline int QueryAdj(query * Q, int i, int j)
/* Exécute l'étape QUERY_ADJ. */
{
  Q->code = QUERY_ADJ;
  Q->i = i, Q->j = j;
  if (!Q->loop && i == j) {
    Q->a = 0;
  } else {
    Q->methods(Q);
  }
  return Q->a;
}

inline int QueryAdjOrdered(query * Q, int i, int j)
/* Exécute l'étape QUERY_ADJ, en réordonnant i et j si le graphe est non orienté. */
{
  if (!Q->directed && i > j) {
    return QueryAdj(Q, j, i); // inversion nécessaire pour beaucoup de graphes
  }
  return QueryAdj(Q, i, j);
}



query * new_query(void);
query * clone_query(query * Q);
void free_query(query * Q);

void QueryInit(query * Q);
void QueryReinit(query * Q, query_edge_data * data);
bool QueryEdge(query * Q, query_edge_data * data);
void QueryList(query * Q, int i);
string QueryName(query * Q, int i);

graph * GenQueryGraph(query * Q);
void MakeQueryStored(query * Q);


query_methods stored_noname, stored; // utilisé pour un graphe déjà chargé


#endif
