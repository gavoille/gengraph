#ifndef GENGRAPH_COMMON_H
#define GENGRAPH_COMMON_H


#include "debug.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <time.h>


/*
  Macros min/max qui provoquent un avertissement à la compilation si les
  valeurs ne sont pas du même type, ce qui évite les erreurs comme
  "(2.3<=2.1)" évalué à vrai si jamais les arguments sont convertis en
  int comme le ferait une fonction inline. Les paramètres sont évalués
  une seule fois (si __auto_type existe) comme une fonction inline. Le
  résultat est du même type que les arguments.
*/
#define better(op, x, y) \
  ({                     \
    typeof(x) _x = (x);  \
    typeof(y) _y = (y);  \
    (void)(&_x == &_y);  \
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
#define BAR() do { ruling("―", 80); printf("\n"); } while(false) // barre de séparation

#define strclr(s) ((void)(s[0] = '\0'))
#define strempty(s) (s[0] == '\0')
#define streq(s1, s2) (strcmp(s1, s2) == 0)

#define HAS_PREFIX(str, prefix)                                     \
  ({                                                                \
    cstring _s = (str), _pf = (prefix);                             \
    while (*_s != '\0' && *_pf != '\0' && *_s == *_pf) ++_s, ++_pf; \
    *_pf == '\0';                                                   \
  })
#define STR_POS_IN(str, ...)                                    \
  ({                                                            \
    cstring _s = (str), strs[] = __VA_ARGS__;                   \
    int found = -1;                                             \
    for (int strNum = 0; strNum < ARRAY_SIZE(strs); ++strNum) { \
      if (strs[strNum] != NULL && streq(strs[strNum], _s)) {    \
        found = strNum;                                         \
        break;                                                  \
      }                                                         \
    }                                                           \
    found;                                                      \
  })

#define RAND01     ((double)random() / RAND_MAX) // réel aléatoire dans [0;1]
#define RAND62     (random() * ((int64_t)RAND_MAX + 1) + random()) // entier aléatoire sur 62 bits
#define RANDbit    (random() & 1) // bit aléatoire

// permet l'expansion d'une macro. Ex : scanf("%"xstr(DMAX)"s",buffer);
#define xstr(s) str(s)
#define str(s) #s

// permet de transformer un seul paramètre de macro en plusieurs
#define va_args(args) flatten_va_args args
#define flatten_va_args(...) __VA_ARGS__


#define ARRAY_SIZE(...) (sizeof(__VA_ARGS__) / sizeof(*(__VA_ARGS__)))

/*
  Alloue à la variable T un tableau de n>=0 valeurs du type de
  T[]. Sort une erreur en cas de dépassement mémoire. Si n=0, alors T
  est modifié et alloué à une zone de sorte que free(T) ne fera pas
  d'erreur.
*/
#define ALLOC(T, n) do { T=malloc((n)*sizeof(*T)); if(T==NULL) FatalError(3); } while(false)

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

/* Un realloc() qui évite de faire un free() non souhaité à un
   pointeur si n=0, et donc qui évite les erreurs "double free". */
#define REALLOC(P, n) ((void)(P=realloc(P,max(n,1)*sizeof(*P))))

/*
  Alloue à la variable T la place pour une matrice de n × s valeurs,
  c'est-à-dire un tableau de n tableaux de s valeurs du type de
  T[][]. On utilise un seul malloc(), ce qui est souvent beaucoup plus
  rapide. Pour le libérer, un seul et simple free(T) suffit. Les
  éléments sont stockés à la suite, si bien qu'on peut accéder à tous
  les éléments soit par T[0..n[[0..s[ soit par (*T)[0..n*s[.
*/
#define ALLOC2(T, n, s)                                         \
  do {                                                          \
    size_t _n=(n),_s=(s),_i=0; typeof(*T) _p;                   \
    T=malloc(_n*sizeof(*T)+(_n*_s)*sizeof(**T));                \
    if(T==NULL) FatalError(3);                                  \
    for(_p=(typeof(*T))(T+_n);_i<_n;_i++,_p+=_s) T[_i]=_p;      \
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

   Ex: int *T;      ->   NALLOC(int,T,n);
       ALLOC(T,n);

   Attention de ne pas mettre ces macros dans un bloc { ... }, car
   sinon la portée de T se limitera à ce block. Les variantes NALLOC
   ne peuvent pas remplacer des ALLOC qui sont dans les configurations
   suivantes:

   - la déclaration et le malloc() ne sont pas dans le même bloc, comme :
     int *T;
     if(...)
       ALLOC(T,...);

   - la déclaration est après l'étiquette d'un goto ou d'un case, comme :
     label:
       int *T;
       ALLOC(T,...);
*/
#define NALLOC(t, T, n)         t*  T; ALLOC(T,n);
#define NALLOCZ(t, T, n, z)     t*  T; ALLOCZ(T,n,z);
#define NALLOC2(t, T, n, s)     t** T; ALLOC2(T,n,s);
#define NALLOC2Z(t, T, n, s, z) t** T; ALLOC2Z(T,n,s,z);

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


typedef char* string; // chaînes de caractères terminées par 0
typedef char const* cstring;

typedef struct _list list;
struct _list { int item, type; list *next; }; // liste chaînée


/* Quelques fonctions de cli.c utilisées un peu partout */

void FatalError(int errorCode, ...);
#define CheckError(check, errorCode, ...) \
  do { if(check) FatalError(errorCode, ## __VA_ARGS__); } while(false)
#define CustomError(format, ...) \
  fprintf(stderr, "\33[31;1mErreur :\33[0m " format "\n", ## __VA_ARGS__)

inline void ruling(cstring s, int n)
{
  for (int i = 0; i < n; ++i) {
    printf("%s", s);
  }
}


#endif
