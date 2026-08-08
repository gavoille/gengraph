#ifndef GENGRAPH_COMMON_H
#define GENGRAPH_COMMON_H


#include "debug.h"
#include "errors.h"

#include <handymacros.h>

#include <stdio.h>
#include <math.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <time.h>


/*
  À mettre dans les switch, avant les cas non précédés de break ou return.
  Par exemple :

    switch (something) {
    case 1:
      printf("OK\n");
      FALLTHROUGH;
    case 2:
      printf("OK\n");
      break;
    case 3:
      printf("KO\n");
      break;
    }
*/
#if __STDC_VERSION__ >= 202311L
  #define FALLTHROUGH [[fallthrough]]
#elif (defined __GNUC__ && __GNUC__ >= 7) || defined __clang__
  #define FALLTHROUGH __attribute__((fallthrough))
#else
  #define FALLTHROUGH (void)0
#endif


/*
  Renvoie la valeur de T[index] si présente, sinon dfl.
  T doit être un tableau déclaré dans le bloc, pour que sa taille soit connue.
*/
#define TAKE_IF_PRESENT(T, index, dfl) \
  (0 <= (index) && (index) < (int)array_len(T) && (T)[index] != NULL ? (T)[index] : (dfl))


/*
  Alloue à la variable T un tableau de n>=0 valeurs du type de
  T[]. Sort une erreur en cas de dépassement mémoire.
  calloc() est plus efficace que malloc() + memset().
*/
#define ALLOC(T, n) ((void)(T = MallocChecked(n, sizeof(*T))))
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


typedef char const * cstring;

// Chaine à longueur maximale fixe, utilisée notamment pour le retour de certaines fonctions
typedef struct {
  char s[1024];
} fixed_str;


inline double our_fmin(double x, double y) { return x < y ? x : y; } // les fonctions fmin/fmax de math.h ne sont pas « inline »
inline double our_fmax(double x, double y) { return x > y ? x : y; }
#define min(x, y) _Generic((x) + (y), int: imin, long: lmin, double: our_fmin)(x, y)
#define max(x, y) _Generic((x) + (y), int: imax, long: lmax, double: our_fmax)(x, y)


// Utilisé par ALLOC() et cie

inline void * MallocChecked(size_t nMemb, size_t membSz)
/* Un calloc() sécurisé et à comportement défini. */
{
  if (nMemb == 0 || membSz == 0) {
    return NULL; // on préfère éviter l'allocation dans ce cas
  } else if (INTPTR_MAX / nMemb < membSz) { // la multiplication causerait un dépassement de capacité
    FatalError(GGERR_NOT_ENOUGH_MEMORY);
  }
  void * buf = malloc(nMemb * membSz);
  if (buf == NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  return buf;
}

inline void * CallocChecked(size_t nMemb, size_t membSz)
/* Un calloc() sécurisé et à comportement défini. */
{
  if (nMemb == 0 || membSz == 0) return NULL; // on préfère éviter l'allocation dans ce cas
  void * buf = calloc(nMemb, membSz);
  if (buf == NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  return buf;
}

inline void * ReallocChecked(void * buf, size_t nMemb, size_t membSz)
/*
  Un realloc() sécurisé et à comportement défini. On peut l'appeler avec
  buf=NULL pour faire un simple malloc().
*/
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

void * Malloc2Checked(size_t dim1, size_t dim2, size_t membSz, size_t align);
void Free2(void * * buf, size_t dim1);


char * StrDup(char const * str);


void InitLibraries(void);


#endif
