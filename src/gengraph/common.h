#ifndef GENGRAPH_COMMON_H
#define GENGRAPH_COMMON_H


#include "debug.h"
#include "errors.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdalign.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <time.h>


#define SWAP(x, y)         \
  do {                     \
    typeof(x) _inv = (x);  \
    (x) = (y), (y) = _inv; \
  } while (false)

#define streq(s1, s2) (strcmp(s1, s2) == 0)

// permet de transformer un seul paramètre de macro en plusieurs
#define va_args(args) just_va_args args
#define just_va_args(...) __VA_ARGS__


/*
  Donne la taille d'un tableau lorsqu'elle est dans sa déclaration.
  Par exemple, après « int tab[32] », on a ARRAY_SIZE(tab)==32.
  Utiliser __VA_ARGS__ permet d'éviter d'avoir à mettre des parenthèses
  autour de littéraux composés comme (int[]){ 1, 2, 3 }, utilisés par des macros.
*/
#define ARRAY_SIZE(...) (sizeof(__VA_ARGS__) / sizeof(*(__VA_ARGS__)))

/*
  Permet d'éviter d'écrire à la main la longueur de chaines de caractères
  constantes. Par exemple, STRING_LEN("texte") vaut 5.
*/
#define STRING_LEN(str) (sizeof(str) / sizeof(*(str)) - 1)

/*
  Renvoie la valeur de T[index] si présente, sinon dfl.
  T doit être un tableau déclaré dans le bloc, pour que sa taille soit connue.
*/
#define TAKE_IF_PRESENT(T, index, dfl) \
  (0 <= (index) && (index) < ARRAY_SIZE(T) && (T)[index] != NULL ? (T)[index] : (dfl))


/*
  Alloue à la variable T un tableau de n>=0 valeurs du type de
  T[]. Sort une erreur en cas de dépassement mémoire.
  calloc() est plus efficace que malloc() + memset().
*/
#define ALLOC(T, n) ((void)(T = ReallocChecked(NULL, n, sizeof(*T))))
#define ALLOC0(T, n) ((void)(T = CallocChecked(n, sizeof(*T))))

/*
  Comme ALLOC(T, n) mais initialise en plus le tableau T avec le terme
  z qui peut comporter l'indice _i, en posant T[_i]=(z).
*/
#define ALLOCZ(T, n, z)                             \
  do {                                              \
    size_t const _n = (n);                          \
    ALLOC(T, _n);                                   \
    for (size_t _i = 0; _i < _n; ++_i) T[_i] = (z); \
  } while (false)

#define REALLOC(T, n) ((void)(T = ReallocChecked(T, n, sizeof(*T))))

/*
  Alloue à la variable T la place pour une matrice de n × s valeurs,
  c'est-à-dire un tableau de n tableaux de s valeurs du type de
  T[][]. En fait, on alloue d'abord n adresses, puis n × s éléments.

  On utilise un seul malloc() pour simplifier les choses :
  pour le libérer, un seul et simple free(T) suffit. Les éléments
  sont stockés à la suite, si bien qu'on peut accéder à tous
  les éléments soit par T[0..n[[0..s[ soit par (*T)[0..n*s[.
  Cela a pour conséquence qu'il ne faut pas utiliser FREE2() pour une
  matrice tableau de tableaux allouée via ALLOC2()…!!

  Ceci est utile pour une variable qui ne contient pas forcément
  une matrice carrée. Si on sait qu'on aura toujours une matrice carrée,
  il vaut mieux utiliser NALLOC2B(), ou ALLOC() sur un simple pointeur
  que l'on convertit en pointeur sur tableaux.
*/
#define ALLOC2(T, n, s) ((void)(T = Malloc2Checked(n, s, sizeof(**T), alignof(typeof(**T)))))

/*
  Comme ALLOC2(T, n, s) mais initialise en plus le tableau avec le terme
  z qui ne peut utiliser qu'un seul indice _i.
*/
#define ALLOC2Z(T, n, s, z)                    \
  do {                                         \
    size_t _n = (n), _s = (s), _tot = _n * _s; \
    ALLOC2(T, _n, _s);                         \
    for (size_t _i = 0; _i < _tot; ++_i) {     \
      (*T)[_i] = (z);                          \
    }                                          \
  } while (false)

/*
  Les variantes NALLOC() permettent de déclarer le pointeur T sur des
  valeurs de type t avant de faire un ALLOC().
*/
#define NALLOC(t, T, n)         t * T; ALLOC(T, n)
#define NALLOC0(t, T, n)        t * T; ALLOC0(T, n)
#define NALLOCZ(t, T, n, z)     t * T; ALLOCZ(T, n, z)
#define NALLOCO(t, o, ...)      t * o; ALLOC(o, 1); *o = (t)__VA_ARGS__ // « O » pour « object »

#define NALLOC2(t, T, n, s)     t * * T; ALLOC2(T, n, s)
#define NALLOC2Z(t, T, n, s, z) t * * T; ALLOC2Z(T, n, s, z)
#define NALLOC2B(t, T, n, s)    t (* T)[s]; ALLOC(T, n) // « B » pour « block »
#define NALLOC2B0(t, T, n, s)   t (* T)[s]; ALLOC0(T, n)


/*
  Libère un tableau T de n pointeurs. Attention : ALLOC2() et
  FREE2() ne sont en fait pas à utiliser conjointement.
*/
#define FREE2(T, n) Free2((void * *)(T), n)


typedef char * string; // chaînes de caractères terminées par '\0'
typedef char const * cstring;


/*** Dans util/misc.c ***/

inline int imin(int x, int y) { return x < y ? x : y; }
inline int imax(int x, int y) { return x > y ? x : y; }
inline long lmin(long x, long y) { return x < y ? x : y; }
inline long lmax(long x, long y) { return x > y ? x : y; }
inline double our_fmin(double x, double y) { return x < y ? x : y; } // les fonctions fmin/fmax de math.h ne sont pas « inline »
inline double our_fmax(double x, double y) { return x > y ? x : y; }
#define min(x, y) _Generic((x) + (y), int: imin, long: lmin, double: our_fmin)(x, y)
#define max(x, y) _Generic((x) + (y), int: imax, long: lmax, double: our_fmax)(x, y)

// Utilisé par ALLOC() et cie
inline void * ReallocChecked(void * buf, size_t nMemb, size_t membSz)
{
  if (nMemb == 0 || membSz == 0) { // comportement de realloc() indéfini
    free(buf);
    return NULL;
  } else if (INTPTR_MAX / nMemb < membSz) { // la multiplication causerait un dépassement de capacité
    FatalError(GGERR_NOT_ENOUGH_MEMORY);
  }
  buf = realloc(buf, nMemb * membSz);
  if (buf == NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  return buf;
}
inline void * CallocChecked(size_t nMemb, size_t membSz)
{
  if (nMemb == 0 || membSz == 0) return NULL; // on préfère éviter l'allocation dans ce cas
  void * buf = calloc(nMemb, membSz);
  if (buf == NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  return buf;
}
void * Malloc2Checked(size_t dim1, size_t dim2, size_t membSz, size_t align);
void Free2(void * * buf, size_t dim1);

int _StrPosIn(cstring str, int nbStrs, cstring const strs[nbStrs]);
#define StrPosIn(str, ...) _StrPosIn(str, ARRAY_SIZE((cstring[])__VA_ARGS__), (cstring[])__VA_ARGS__)

bool has_prefix(cstring str, cstring prefix); // dans ../clih/parsing.c


#endif
