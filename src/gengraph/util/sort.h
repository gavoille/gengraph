#ifndef GENGRAPH_UTIL_SORT_H
#define GENGRAPH_UTIL_SORT_H


#include "../graph.h"


// Codes pour la fonction SortInt()
enum {
  SORT_INC,     // tri croissant selon les valeurs
  SORT_DEC,     // tri décroissant selon les valeurs
  SORT_INC_RANK,// donne le rang des valeurs de T dans l'ordre croissant
  SORT_DEC_RANK,// donne le rang des valeurs de T dans l'ordre décroissant
  SORT_FREQv,   // donne la fréquence des valeurs de T
  SORT_FREQe,   // donne la fréquence des éléments de T
  SORT_INDEXi,  // donne l'indice des éléments de T dans l'ordre croissant
  SORT_INDEXe,  // donne les éléments de T dans l'ordre croissant
};


typedef int (*fcmp_t)(void const* P, void const* Q);
typedef int (*fcmp_int_t)(int const* P, int const* Q);

/*
  Remarques sur la technique à utiliser :
  - `return p - q;` est proscrit car peut provoquer un dépassement de capacité.
    Dans le cas des flottants, (int)(p - q) serait pire puisque ne gère pas
    les cas où |p - q| < 1.
  - `return (p>q) - (q<p);` marche toujours, mais est sémantiquement peu agréable
    (les comparaisons, qui devraient être vues comme des valeurs booléennes,
    sont utilisées comme des valeurs arithmétiques).
  - `return p<q ? -1 : p>q ? 1 : 0;` s'avère être la solution la plus efficace,
    du moins sur les processeurs modernes. Il y a une instruction processeur
    qui permet de faire une affectation sous condition, donc aucun saut.
    Les autres solutions telles que p==q ? 0 : p<q ? -1 : 1 sont légèrement
    moins efficaces (similaires à (p>q) - (q<p)).

  Pour offrir une syntaxe concise générique, on a deux fonctions
  inline.  Elles acceptent une valeur par défaut pour le cas
  d'égalité, ce qui permet d'imbriquer des appels, pour des
  comparaisons sur plusieurs paramètres.  En l'absence
  d'optimisations, cela conduirait au calcul de la valeur par défaut
  même si elle n'est pas finalement utilisée — on y échappe grâce aux
  optimisations. Deux macros permettent d'omettre le troisième
  paramètre si c'est simplement zéro — cette technique un peu
  biscornue est également sans conséquence grâce aux optimisations.
*/
inline int _intcmp(int p, int q, int dfl)
{ return p < q ? -1 : p > q ? 1 : dfl; }
#define intcmp(p, q, ...) _intcmp(p, q, (int[1]){ __VA_ARGS__ }[0])

inline int _dblcmp(double p, double q, int dfl)
{ return p < q ? -1 : p > q ? 1 : dfl; }
#define dblcmp(p, q, ...) _dblcmp(p, q, (int[1]){ __VA_ARGS__ }[0])

int fcmp_int(int const *P, int const *Q);
int fcmp_int_inv(int const *P, int const *Q);
int fcmp_double(double const *P, double const *Q);
int fcmp_angle(double const *P, double const *Q);

fcmp_int_t fcmp_tabint(int const *T);
fcmp_int_t fcmp_tabinteq(int const *T);
fcmp_int_t fcmp_tabdbl(double const *T);

int fcmp_point(point const *P, point const *Q);
int fcmp_profile(int *const *P, int *const *Q);
int fcmp_stretch(triplet const *P, triplet const *Q);
int fcmp_edge(edge const *e1, edge const *e2);

void qsort2(void* T1, size_t w1, void* T2, size_t w2, size_t n, fcmp_t fcmp);

bool SortIfNeeded(void * T, size_t n, size_t w, fcmp_t fcmp);

// Appel de qsort, qsort2 et bsearch avec la bonne taille d'élément
#define QSORT(T, n, f) qsort(T,n,sizeof(*(T)),(fcmp_t)(f))
#define QSORT2(T1, T2, n, f) qsort2(T1,sizeof(*(T1)),T2,sizeof(*(T2)),n,(fcmp_t)(f))
#define BSEARCH(v, T, n, f) bsearch(v,T,n,sizeof(*(T)),(fcmp_t)(f))

#define SORT_IF_NEEDED(T, n, f) SortIfNeeded(T,n,sizeof(*(T)),(fcmp_t)(f))


int GetIndexLinear(int u, int const* T, int n);
int GetIndexDicho(int u, int const* T, int n);


int *SortInt(int const T[], int* R, int n, int a, int* m, int code);


#endif
