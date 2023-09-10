#ifndef GENGRAPH_DEBUG_H
#define GENGRAPH_DEBUG_H


#include <stdio.h>
#include <inttypes.h>
#include <assert.h>


/*
  Pour un fichier source.c :
    gcc source.c -S -O2 --> génère le code assembleur source.s
    gcc source.c -E -P --> génère l'expansion des macros (sur la sortie standard par défaut)
*/


#ifdef NDEBUG // Macro utilisée par assert (man 3 assert)
  #define DEBUG(...)
#else
  #define DEBUG(...) do { __VA_ARGS__ } while (false)
#endif


// Affiche une variable ou valeur en fonction de son type
#define _PRINT(t, f) t: "%s = " f " (" #t ")\n"
#define PRINT(x)                      \
  do {                                \
    char const * _f =                 \
      _Generic(x,                     \
        _PRINT(char, "%c"),           \
        _PRINT(char *, "%s"),         \
        _PRINT(int, "%d"),            \
        _PRINT(long, "%ld"),          \
        _PRINT(unsigned, "%X"),       \
        _PRINT(unsigned long, "%lX"), \
        _PRINT(float, "%g"),          \
        _PRINT(double, "%lg"),        \
        _PRINT(long double, "%Lg"),   \
        default: "%s = %p (any *)\n"  \
      );                              \
    printf(_f, #x, x);                \
  } while (false)

// Affiche le contenu d'un tableau
#define PRINT_TAB(T, n, f)             \
  do {                                 \
    printf(#T " =");                   \
    if ((T) == NULL) printf(" NULL");  \
    else                               \
      for (int _i = 0; _i < (n); ++_i) \
        printf(" " f, (T)[_i]);       \
    printf("\n");                      \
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
