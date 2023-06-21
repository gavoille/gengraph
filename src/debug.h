#ifndef GENGRAPH_DEBUG_H
#define GENGRAPH_DEBUG_H


#include <stdio.h>
#include <inttypes.h>
#include <assert.h>


/*
  gcc gengraph.c -Wall -S -O2 --> génère le code assembleur gengraph.s
  gcc gengraph.c -Wall -E -P --> génère l'expansion des macros
*/

#ifdef NDEBUG // Macro utilisée par assert (man 3 assert)
  #define DEBUG(...)
  #define AT_n(T, i, n) (T)[i]
#else
  #define DEBUG(...) do { __VA_ARGS__ } while (false)
  #define AT_n(T, i, n) /* permet d'accéder à un élément d'un tableau en vérifiant si l'indice est trop grand */ \
    (*((i) >= (n) || (i) < 0 ? \
      (void)fprintf(stderr, "Bad access: " #T "[%ld] when size is %ld\n", (long)(i), (long)(n)) : (void)0, \
    &(T)[i]))
#endif
#define AT(T, i) AT_n(T, i, sizeof(T) / sizeof(*T))


// Affiche une variable ou valeur en fonction de son type
#define _PRINT(t, f) t: "%s = " f " (" #t ")\n"
#define PRINT(x)                      \
  do {                                \
    char const * _f =                 \
      _Generic(x,                     \
        _PRINT(char, "%c"),           \
        _PRINT(int8_t, "%" PRId8),    \
        _PRINT(uint8_t, "%" PRIu8),   \
        _PRINT(int16_t, "%" PRId16),  \
        _PRINT(uint16_t, "%" PRIu16), \
        _PRINT(int32_t, "%" PRId32),  \
        _PRINT(uint32_t, "%" PRIu32), \
        _PRINT(int64_t, "%" PRId64),  \
        _PRINT(uint64_t, "%" PRIu64), \
        _PRINT(float, "%f"),          \
        _PRINT(double, "%lf"),        \
        _PRINT(long double, "%lf"),   \
        default: "%s = %p (any *)\n"  \
      );                              \
    printf(_f, #x, x);                \
  } while (false)

// Affiche le contenu d'un tableau
#define PRINT_TAB(T, n, f)            \
  do {                                \
    printf(#T " =");                  \
    if ((T) == NULL) printf(" NULL"); \
    else                              \
      for (int _i = 0; _i< (n); ++_i) \
        printf(" " f, (T)[_i]);       \
    printf("\n");                     \
  } while (false)
#define PRINTT(T, n) PRINT_TAB(T, n, "%d")
#define PRINTD(T, n) PRINT_TAB(T, n, "%lg")

// Affiche le contenu d'une liste chaînée
#define PRINTLIST(L)                          \
  do {                                        \
    list * _L = L;                            \
    printf(#L " = {");                        \
    while (_L != NULL) {                      \
      printf(" (%d,%d)", _L->item, _L->type); \
      _L = _L->next;                          \
    } printf(" }\n");                         \
  } while (false)


#define PAUSE() scanf("%*[^\n]%*c") // appuyer sur Entrée pour continuer


#endif
