#ifndef GENGRAPH_COMMON_H
#define GENGRAPH_COMMON_H


#include "debug.h"
#include "errors.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdalign.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <time.h>


#define PARAMSIZE 1024 // taille mémoire (en octets) des paramètres pour -check et -filter


/*
  Macros min/max. Les paramètres sont évalués une seule fois comme une fonction inline.
  Le résultat est l'une des deux valeurs fournies.
  Cela utilise une extension GNU (expression contenant des instructions entre accolades).
*/
#define better(op, x, y) \
  ({                     \
    typeof(x) _x = (x);  \
    typeof(y) _y = (y);  \
    _x op _y ? _x : _y;  \
  })
#define min(x, y) better(<, x, y)
#define max(x, y) better(>, x, y)

#define SWAP(x, y)          \
  do {                      \
    typeof(x) _SWAP = (x);  \
    (x) = (y), (y) = _SWAP; \
  } while(false)

#define PLURAL(n) ((n) >= 2 ? "s" : "")

#define strclr(s) ((void)(s[0] = '\0'))
#define strempty(s) (s[0] == '\0')
#define streq(s1, s2) (strcmp(s1, s2) == 0)

// permet l'expansion d'une macro. Ex : scanf("%"xstr(DMAX)"s", buffer);
#define xstr(s) _xstr(s)
#define _xstr(s) #s

// permet de transformer un seul paramètre de macro en plusieurs
#define va_args(args) arg_with_comma args
#define arg_with_comma(...) __VA_ARGS__


/*
  Donne la taille d'un tableau lorsqu'elle est dans sa déclaration.
  Par exemple, après « int tab[32] », on a ARRAY_SIZE(tab)==32.
  Utiliser __VA_ARGS__ permet d'éviter d'avoir à mettre des parenthèses
  autour de littéraux composés comme (int[]){ 1, 2, 3 }, utilisés par des macros.
*/
#define ARRAY_SIZE(...) (sizeof(__VA_ARGS__) / sizeof(*(__VA_ARGS__)))

/*
  Alloue à la variable T un tableau de n>=0 valeurs du type de
  T[]. Sort une erreur en cas de dépassement mémoire. Si n=0, alors T
  est modifié et alloué à une zone de sorte que free(T) ne fera pas
  d'erreur.
*/
#define ALLOC(T, n) \
  do { T=malloc((n)*sizeof(*T)); if(T==NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY); } while(false)

/*
  Comme ALLOC(T,n) mais initialise en plus le tableau T avec le terme
  z qui peut comporter l'indice _i, en posant T[_i]=(z).
*/
#define ALLOCZ(T, n, z)                         \
  do {                                          \
    size_t const _n=(n);                        \
    ALLOC(T,_n);                                \
    for(size_t _i=0;_i<_n;_i++) T[_i]=(z);      \
  } while(false)

#define REALLOC(P, n) ((void)(P=realloc(P,max(n,1)*sizeof(*P))))

/*
  Alloue à la variable T la place pour une matrice de n × s valeurs,
  c'est-à-dire un tableau de n tableaux de s valeurs du type de
  T[][]. En fait, on alloue d'abord n adresses, puis n × s éléments.

  On utilise un seul malloc() pour simplifier les choses :
  pour le libérer, un seul et simple free(T) suffit. Les éléments
  sont stockés à la suite, si bien qu'on peut accéder à tous
  les éléments soit par T[0..n[[0..s[ soit par (*T)[0..n*s[.

  Si _n*sizeof(*T) n'est pas un multiple d'alignof(**T), on décale
  la première adresse *T pour qu'elle soit correctement alignée
  (sur un système 64 bits, ce n'est normalement utile que pour
  le type long double ; sur 32 bits, c'est utile pour double et
  int64_t).

  Ceci est utile pour une variable qui ne contient pas forcément
  une matrice carrée. Si on sait qu'on aura toujours une matrice carrée,
  il vaut mieux utiliser NALLOC2E(), ou ALLOC() sur un simple pointeur
  que l'on convertit en pointeur sur tableaux.
*/
#define ALLOC2(T, n, s)                               \
  do {                                                \
    size_t _n=(n),_s=(s),_i=0,                        \
      _pad=(_n*sizeof(*T))%alignof(**T)!=0? alignof(**T)-(_n*sizeof(*T))%alignof(**T):0; \
    typeof(*T) _p;                                    \
    T=malloc(_n*sizeof(*T)+_pad+(_n*_s)*sizeof(**T)); \
    if(T==NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY);  \
    for(_p=(typeof(*T))((char*)(T+_n)+_pad);          \
      _i<_n;_i++,_p+=_s) T[_i]=_p;                    \
  } while(false)

/*
  Comme ALLOC2(T,n,s) mais initialise en plus le tableau avec le terme
  z qui peut ne comporter qu'un seul indice _i, en posant (*T)[_i]=z.
*/
#define ALLOC2Z(T, n, s, z)                   \
  do {                                        \
    ALLOC2(T,n,s);                            \
    size_t const _n=(n)*(s);                  \
    for(size_t _i=0;_i<_n;_i++) (*T)[_i]=(z); \
  } while(false)

/* Les variantes NALLOC permettent de déclarer le pointeur T sur des
   valeurs de type t avant de faire un ALLOC. Cela évite donc une
   déclaration de pointeur avant un ALLOC.

   Ex : int *T;      ->   NALLOC(int,T,n);
        ALLOC(T,n);
*/
#define NALLOC(t, T, n)         t*  T; ALLOC(T,n)
#define NALLOCZ(t, T, n, z)     t*  T; ALLOCZ(T,n,z)
#define NALLOC2(t, T, n, s)     t** T; ALLOC2(T,n,s)
#define NALLOC2Z(t, T, n, s, z) t** T; ALLOC2Z(T,n,s,z)
#define NALLOC2B(t, T, n, s)    t(* T)[s]; ALLOC(T,n); // « B » pour « block »

/*
  Libère un tableau T de n pointeurs. On ne peut pas faire de
  fonction, car le type de T n'étant pas pré-déterminé on ne peut
  écrire le prototype de la fonction. Attention! Il ne faut surtout
  pas faire FREE2(T,n) après avoir alloué T avec ALLOC2(T,n,s).
*/
#define FREE2(T, n)                             \
  do {                                          \
    if(T){                                      \
      for(int _i=0;_i<(n);_i++) free(T[_i]);    \
      free(T);                                  \
    }                                           \
  } while(false)


typedef char * string; // chaînes de caractères terminées par '\0'
typedef char const * cstring;


// Dans cli.c
inline void ruling(cstring s, int n)
{
  for (int i = 0; i < n; ++i) {
    printf("%s", s);
  }
}

inline void bar(void) // barre de séparation
{ ruling("―", 80); printf("\n"); }


/* Affiche un aperçu d'une suite de n valeurs V(_i), les
   indices étant dans _i=0..n. On affiche les K1 premières valeurs et
   les K2 dernières valeurs. La complexité est O(min(n, K1+K2)).

   Ex : SHOW_SEQ("%d", _i * _i, 10, 3, 2) affichera "[ 0 1 2 ... 64 81 ]".
*/
#define SHOW_SEQ(f, V, n, K1, K2)         \
  do {                                    \
    printf("[ ");                         \
    if (n > K1 + K2 + 1) {                \
      for (int _i = 0; _i < K1; ++_i)     \
        printf(f " ", V);                 \
      printf("... ");                     \
      for (int _i = n - K2; _i < n; ++_i) \
        printf(f " ", V);                 \
    } else {                              \
      for (int _i = 0; _i < n; ++_i)      \
        printf(f " ", V);                 \
    }                                     \
    printf("]\n");                        \
  } while (false)


#endif
