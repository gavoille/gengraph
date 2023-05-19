#ifndef GENGRAPH_DEBUG_H
#define GENGRAPH_DEBUG_H


#include <stdio.h>
#include <assert.h>


/*
  gcc gengraph.c -Wall -S -g --> génère le code assembleur gengraph.s
  gcc gengraph.c -Wall -E -P --> génère l'expansion des macros
*/

#ifndef NDEBUG // Macro utilisée par assert (man 3 assert)
  #define DEBUG(...) do { __VA_ARGS__ } while(false)
#else
  #define DEBUG(I)
#endif

/*
  Permet de tester une condition C à la compilation sans rien ajouter
  au code (static_assert). Si C est fausse, la compilation indique une
  erreur contenant le numéro de ligne, du type :

  gengraph.c:18162:3: error: array size is negative

  Utiliser static_assert de C11 ?
*/
#define ASSERT(C) ((void)sizeof(int[-!(C)]))


// À mettre au début des fonctions non encore implémentées
#define UNIMPLEMENTED                                   \
  do {                                                  \
    fprintf(stderr,                                     \
            "%s:%d: la fonction %s() n'est pas "        \
            "encore implémentée.\n",                    \
            __FILE__,__LINE__,__func__);                \
    abort();                                            \
  } while(false)


// Affiche une variable ou valeur en fonction de son type
#define _PRINT(x, t, f)                                 \
  else if(__builtin_types_compatible_p(typeof(x),t))    \
    _f = #x" = "f" ("#t")\n"
#define PRINT(x)                                        \
  do {                                                  \
    char* _f; if(false);                                \
    _PRINT(x,char,"%c");                                \
    _PRINT(x,char*,"\"%s\"");                           \
    _PRINT(x,char[],"\"%s\"");                          \
    _PRINT(x,unsigned char,"%u");                       \
    _PRINT(x,unsigned char*,"%p");                      \
    _PRINT(x,unsigned char[],"%p");                     \
    _PRINT(x,short,"%d");                               \
    _PRINT(x,short*,"%p");                              \
    _PRINT(x,short[],"%p");                             \
    _PRINT(x,unsigned short,"%u");                      \
    _PRINT(x,unsigned short*,"%p");                     \
    _PRINT(x,unsigned short[],"%p");                    \
    _PRINT(x,int,"%d");                                 \
    _PRINT(x,int*,"%p");                                \
    _PRINT(x,int[],"%p");                               \
    _PRINT(x,unsigned int,"%u");                        \
    _PRINT(x,unsigned int*,"%p");                       \
    _PRINT(x,unsigned int[],"%p");                      \
    _PRINT(x,long,"%li");                               \
    _PRINT(x,long*,"%p");                               \
    _PRINT(x,long[],"%p");                              \
    _PRINT(x,unsigned long,"%lu");                      \
    _PRINT(x,unsigned long*,"%p");                      \
    _PRINT(x,unsigned long[],"%p");                     \
    _PRINT(x,long long,"%li");                          \
    _PRINT(x,long long*,"%p");                          \
    _PRINT(x,long long[],"%p");                         \
    _PRINT(x,unsigned long long,"%lu");                 \
    _PRINT(x,unsigned long long*,"%p");                 \
    _PRINT(x,unsigned long long[],"%p");                \
    _PRINT(x,float,"%g");                               \
    _PRINT(x,float*,"%p");                              \
    _PRINT(x,float[],"%p");                             \
    _PRINT(x,double,"%g");                              \
    _PRINT(x,double*,"%p");                             \
    _PRINT(x,double[],"%p");                            \
    _PRINT(x,long double,"%Lg");                        \
    _PRINT(x,long double*,"%p");                        \
    _PRINT(x,long double[],"%p");                       \
    _PRINT(x,void*,"%p");                               \
    else { printf(#x " = ? (unknown type)\n"); break; } \
    printf(_f,(x));                                     \
  } while(false)

// affiche le contenu d'un tableau
#define PRINT_TAB(T, n, f)                               \
  do {                                                   \
    printf(#T " =");                                     \
    if((T)==NULL) printf(" NULL");                       \
    else for(int _i=0;_i<(n);_i++) printf(" "f,(T)[_i]); \
    printf("\n");                                        \
  } while(false)
#define PRINTT(T, n) PRINT_TAB(T,n,"%i")
#define PRINTD(T, n) PRINT_TAB(T,n,"%g")

// affiche le contenu d'une liste chaînée
#define PRINTLIST(L)                            \
  do {                                          \
    list *_L=L;                                 \
    printf(#L " = {");                          \
    while(_L!=NULL) {                           \
      printf(" (%i,%i)",_L->item,_L->type);     \
      _L=_L->next;                              \
    } printf(" }\n");                           \
  } while(false)


/* Affiche un aperçu d'une liste de n valeurs entières V=V(_i), les
   indices variant de _i=0..n. On affiche les K1 premières valeurs et
   les K2 dernières valeurs. La complexité est en O(K1+K2).

   Ex: APERCU(_i*_i,10,3,2) affichera "[ 0 1 2 ... 64 81 ]".
*/
#define APERCU(V, n, K1, K2)                                     \
  do {                                                           \
    printf("[ ");                                                \
    for(int _i=0;_i<n;_i++)                                      \
      if((_i<K1)||(_i>n-K2-1)||(K1==n-K2-1)) printf("%i ",V);    \
      else if((_i>=K1)&&(_i<n-K2)){ printf("... "); _i=n-K2-1; } \
    printf("]\n");                                               \
  } while(false)

#define PAUSE() scanf("%*[^\n]%*c") // appuyer sur Entrée pour continuer
#define FAIL_ROUTING -1000000 // constante suffisamment <0 pour provoquer un échec de routage


#endif
