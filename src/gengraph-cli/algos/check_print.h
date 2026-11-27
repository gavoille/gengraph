#ifndef GENGRAPH_CLI_ALGOS_CHECK_PRINT_H
#define GENGRAPH_CLI_ALGOS_CHECK_PRINT_H


#include "../util.h"


extern HM_OStream * CHECK_OUT; // flux d'écriture


#define PLURAL(n) ((n) >= 2 ? "s" : "")

/*
  Affiche un format utilisant _i dans [0, n[. On affiche les K1
  premières valeurs et les K2 dernières valeurs. La complexité est
  O(min(n, K1+K2)).

  Ex : SHOW_SEQ(10, 3, 2, "%d", _i * _i) affichera "[ 0 1 2 ... 64 81 ]".
*/
#define SHOW_SEQ(out, n, K1, K2, ...)        \
  do {                                       \
    int _n = n, _K1 = K1, _K2 = K2;          \
    hm_printf(out, "[");                     \
    for (int _i = 0; _i < _n; ++_i) {        \
      if (_i == _K1 && _n > _K1 + _K2 + 1) { \
        hm_printf(out, " ...");              \
        _i = _n - _K2;                       \
      }                                      \
      hm_printf(out, " " __VA_ARGS__);       \
    }                                        \
    hm_printf(out, " ]\n");                  \
  } while (false)


inline void Ruling(char const * s, int n)
{
  for (int i = 0; i < n; ++i) {
    hm_printf(CHECK_OUT, "%s", s);
  }
}

inline void Bar(void) // barre de séparation
{ Ruling("―", 80); hm_printf(CHECK_OUT, "\n"); }


void PrintMorphism(char const * s, int const *P, int n);


// Données pour le premier argument de PrintArrayCallback
typedef struct {
  char const * initialFmt, * finalFmt; // préfixe et suffixe de chaque affichage
  int n; // incrémenté de 1 à chaque appel de PrintArrayCallback
} print_array_data;

void PrintArrayCallback(void * arg, int z, int const T[z]);
void PrintArray(char const * msg, int z, int const T[z]);


void MinMaxMoy(int n, void const *data,
  int (*get)(int i, void const *data), bool (*test)(int i, void const *data), char const *str);

int MMM_UniqueInt(int i, void const *data);
int MMM_Int(int i, void const *data);
bool MMM_IntNotZero(int i, void const *data);


int *FreqMinMax(int *k2, int const T[], int n, char const * str);


#define LEN_DISTRIB 60 // longueur max pour l'affichage des distributions
#define DISTRIB_RULING(x) Ruling("▪",min((int)(LEN_DISTRIB*x),LEN_DISTRIB-5))

void PrintDistribution(int const Z[], int n, int r, char const * message);


typedef struct conflict conflict;

void PrintConflict(conflict const* c);


#endif
