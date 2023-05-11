#ifndef GENGRAPH_COMMON_H
#define GENGRAPH_COMMON_H


/*
  gcc gengraph.c -Wall -DDEBUG -o gengraph  --> débugage avec DEBUG(I)
  gcc gengraph.c -Wall -S -g -->  génère le code assembleur gengraph.s
  gcc gengraph.c -Wall -E -P --> génère l'expansion des macros
*/
#ifndef NDEBUG        // si défini : assert() ne fait rien
#define DEBUG(I) do{ I }while(0)
#else
#define DEBUG(I)
#endif


#include <stdio.h>    // pour printf(), sprintf() ...
#include <stdlib.h>   // pour system(), atof(), RAND_MAX ...
#include <stdarg.h>   // pour va_list
#include <string.h>   // pour strcmp() ...
#include <unistd.h>   // pour getpid() ...
#include <math.h>     // pour sqrt(), cos(), acos() ...
#include <float.h>    // pour DBL_MAX, DBL_DIG ...
#include <limits.h>   // pour INT_MAX, LONG_MAX ...
#include <time.h>     // pour time(), clock(), ...
#include <sys/time.h> // pour gettimeofday()
#include <assert.h>   // pour assert() dynamique


/*
  Permet de tester une condition C à la compilation sans rien ajouter
  au code (static_assert). Si C est fausse, la compilation indique une
  erreur contenant le numéro de ligne, du type:

  gengraph.c:18162:3: error: array size is negative
*/
#define ASSERT(C) ((void)sizeof(int[-!(C)]))


/*
  Permet de pouvoir compiler un code avec des fonctions non encore
  implémentées. Un message d'erreur (avec le nom de la fonction) est
  alors affiché et le programme avorté si la fonction est exécutée.

  Ex:

  int truc(int n){
  UNIMPLEMENTED;
  return 0;
  }
*/
#define UNIMPLEMENTED                                   \
  do{                                                   \
    fprintf(stderr,                                     \
            "%s:%d: la fonction %s() n'est pas "        \
            "encore implémentée.\n",                    \
            __FILE__,__LINE__,__func__);                \
    abort();                                            \
  }while(0)


typedef char* string; /* chaînes de caractères terminées par 0 */
typedef char const* cstring;


/* constantes diverses */

#define CHRONOMAX 5 /* nombre maximum de chronomètres */
#define RS_NI_FP "name-independent, fixed-port model"
#define RS_L_FP  "labeled, fixed-port model"
#define M_2PI 6.28318530717958647692528676655900576839 /* constante 2𝜋, souvent utilisée */
#define EULER_MASCHERONI 0.5772156649015328606 /* sert pour func1() */


/************************************/
/* macros & pseudo-fonctions utiles */
/************************************/

/*
  Macro permettant d'utiliser __auto_type si la version de GCC le
  permet. Sinon, on utilise typeof(x). Il est en principe préférable
  d'utiliser "__auto_type var = (x);" plutôt que "typeof(x) var =
  (x);", surtout dans une macro justement, car cela évite la double
  évaluation de x. Pour utiliser __auto_type il faut la version de GCC
  >= 4.9, ce qu'on peut aussi tester avec #if GCC_VERSION >= 4.9 ...
  #endif (constante non disponible sous MacOS).
*/

#ifdef __auto_type
#define auto_typeof(x) __auto_type
#else
#define auto_typeof(x) typeof(x)
#endif

/*
  Macros min/max qui provoquent un warning à la compilation si les
  valeurs ne sont pas du même type, ce qui évite les erreurs comme
  "(2.3<=2.1)" évalué à vrai si jamais les arguments sont convertis en
  int comme le ferait une fonction inline. Les paramètres sont évalués
  une seule fois (si __auto_type existe) comme une fonction inline. Le
  résultat est du même type que les arguments.
*/

#define min(x, y) ({            \
      auto_typeof(x) _x = (x);  \
      auto_typeof(x) _y = (y);  \
      (void) (&_x == &_y);      \
      _x < _y ? _x : _y; })

#define max(x, y) ({            \
      auto_typeof(x) _x = (x);  \
      auto_typeof(y) _y = (y);  \
      (void) (&_x == &_y);      \
      _x > _y ? _x : _y; })


#define EQUAL(s)   (strcmp(CLI.argv[i],s)==0)
#define PREFIX(s)  (strncmp(CLI.argv[i],s,strlen(s))==0)
#define SUFFIX(s)  (strncmp(CLI.argv[i]+max((int)(strlen(CLI.argv[i])-strlen(s)),0),s,strlen(s))==0)
#define PLURIEL(n) (((n)>1)?"s":"")
#define VIDE(s)    *s='\0'    /* vide le tableau de caractères s */
#define ESTVIDE(s) (*s=='\0') /* vrai ssi s est vide */
#define MEM(mem,pos,type) (*(type*)(mem+pos)) /* écrit/lit la mémoire mem[pos] */
#define RAND01     ((double)random()/RAND_MAX) /* réel aléatoire dans [0,1] */
#define RAND62     (random()*(RAND_MAX+1L)+random()) /* entier aléatoire sur 62 bits */
#define RANDbit    (random()&1) /* bit aléatoire */
#define BARRE do{ruling("―",80);printf("\n");}while(0) /* barre de séparation */

/*
  Échange de deux variables d'au plus 16 octets. Une erreur à la
  compilation survient si la variable globale _SWAP n'est pas assez
  grande ou si les valeurs ne sont pas de même type.
*/
#define SWAP(x,y)             \
  do{                         \
    typeof(x) _SWAP=(x);      \
    (x)=(y),(y)=_SWAP;        \
  }while(0)

/* Appelle qsort(T,...) avec la bonne taille d'élément (taille du type de T[]) */
#define QSORT(T,n,f) qsort(T,n,sizeof(*(T)),(int(*)(void const *, void const *))f)

/* permet l'expansion d'une macro. Ex: scanf("%"xstr(DMAX)"s",buffer); */
#define xstr(s) str(s)
#define str(s) #s

#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof(*(arr)))

/*
  Alloue à la variable T un tableau de n>=0 valeurs du type de
  T[]. Sort une erreur en cas de dépassement mémoire. Si n=0, alors T
  est modifié et alloué à une zone de sorte que free(T) ne fera pas
  d'erreur.
*/
#define ALLOC(T,n) do{ T=malloc((n)*sizeof(*T)); if(T==NULL) Erreur(3); }while(0)

/*
  Comme ALLOC(T,n) mais initialise en plus le tableau T avec le terme
  z qui peut comporter l'indice _i, en posant T[_i]=(z).
*/
#define ALLOCZ(T,n,z)                           \
  do{                                           \
    size_t const _n=(n);                        \
    ALLOC(T,_n);                                \
    for(size_t _i=0;_i<_n;_i++) T[_i]=(z);      \
  }while(0)

/* Un realloc() qui évite de faire un free() non souhaité à un
   pointeur si n=0, et donc qui évite les erreurs "double free". */
#define REALLOC(P,n) P=realloc(P,max(n,1)*sizeof(*P))

/*
  Alloue à la variable T la place pour une matrice de n x s valeurs,
  c'est-à-dire un tableau de n tableaux de s valeurs du type de
  T[][]. On utilise un seul malloc(), ce qui est souvent beaucoup plus
  rapide. Pour le libérer, un seul et simple free(T) suffit. Les
  éléments sont stockés à la suite, si bien qu'on peut accéder à tous
  les éléments soit par T[0..n[[0..s[ soit par (*T)[0..n*s[.
*/
#define ALLOC2(T,n,s)                                           \
  do{                                                           \
    size_t _n=(n),_s=(s),_i=0; auto_typeof(*T) _p;              \
    T=malloc(_n*sizeof(*T)+(_n*_s)*sizeof(**T));                \
    if(T==NULL) Erreur(3);                                      \
    for(_p=(typeof(*T))(T+_n);_i<_n;_i++,_p+=_s) T[_i]=_p;      \
  }while(0)

/*
  Comme ALLOC2(T,n,s) mais initialise en plus le tableau avec le terme
  z qui peut ne comporter qu'un seul indice _i, en posant (*T)[_i]=z.
*/
#define ALLOC2Z(T,n,s,z)                        \
  do{                                           \
    ALLOC2(T,n,s);                              \
    size_t const _n=(n)*(s);                    \
    for(size_t _i=0;_i<_n;_i++) (*T)[_i]=(z);   \
  }while(0)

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
#define NALLOC(t,T,n)       t*  T; ALLOC(T,n);
#define NALLOCZ(t,T,n,z)    t*  T; ALLOCZ(T,n,z);
#define NALLOC2(t,T,n,s)    t** T; ALLOC2(T,n,s);
#define NALLOC2Z(t,T,n,s,z) t** T; ALLOC2Z(T,n,s,z);

/*
  Libère un tableau T de n pointeurs. On ne peut pas faire de
  fonction, car le type de T n'étant pas pré-déterminé on ne peut
  écrire le prototype de la fonction. Attention! Il ne faut surtout
  pas faire FREE2(T,n) après avoir alloué T avec ALLOC2(T,n,s).
*/
#define FREE2(T,n)                              \
  do{                                           \
    if(T){                                      \
      for(int _i=0;_i<(n);_i++) free(T[_i]);    \
      free(T);                                  \
    }                                           \
  }while(0)


/***********************/
/* macros de débuggage */
/***********************/

/* Sert pour PRINT() */
#define _PRINT(x,t,f)                                   \
  else if(__builtin_types_compatible_p(typeof(x),t))    \
    _f = #x" = "f" ("#t")\n"

/* Affichage une variable ou valeur en fonction de son type. */
#define PRINT(x)                                                        \
  do{                                                                   \
    char* _f; if(0);                                                    \
    _PRINT(x,char,"%c");                                                \
    _PRINT(x,char*,"\"%s\"");                                           \
    _PRINT(x,char[],"\"%s\"");                                          \
    _PRINT(x,unsigned char,"%u");                                       \
    _PRINT(x,unsigned char*,"%p");                                      \
    _PRINT(x,unsigned char[],"%p");                                     \
    _PRINT(x,short,"%d");                                               \
    _PRINT(x,short*,"%p");                                              \
    _PRINT(x,short[],"%p");                                             \
    _PRINT(x,unsigned short,"%u");                                      \
    _PRINT(x,unsigned short*,"%p");                                     \
    _PRINT(x,unsigned short[],"%p");                                    \
    _PRINT(x,int,"%d");                                                 \
    _PRINT(x,int*,"%p");                                                \
    _PRINT(x,int[],"%p");                                               \
    _PRINT(x,unsigned int,"%u");                                        \
    _PRINT(x,unsigned int*,"%p");                                       \
    _PRINT(x,unsigned int[],"%p");                                      \
    _PRINT(x,long,"%li");                                               \
    _PRINT(x,long*,"%p");                                               \
    _PRINT(x,long[],"%p");                                              \
    _PRINT(x,unsigned long,"%lu");                                      \
    _PRINT(x,unsigned long*,"%p");                                      \
    _PRINT(x,unsigned long[],"%p");                                     \
    _PRINT(x,long long,"%li");                                          \
    _PRINT(x,long long*,"%p");                                          \
    _PRINT(x,long long[],"%p");                                         \
    _PRINT(x,unsigned long long,"%lu");                                 \
    _PRINT(x,unsigned long long*,"%p");                                 \
    _PRINT(x,unsigned long long[],"%p");                                \
    _PRINT(x,float,"%g");                                               \
    _PRINT(x,float*,"%p");                                              \
    _PRINT(x,float[],"%p");                                             \
    _PRINT(x,double,"%g");                                              \
    _PRINT(x,double*,"%p");                                             \
    _PRINT(x,double[],"%p");                                            \
    _PRINT(x,long double,"%Lg");                                        \
    _PRINT(x,long double*,"%p");                                        \
    _PRINT(x,long double[],"%p");                                       \
    _PRINT(x,void*,"%p");                                               \
    else{ printf(#x " = ? (unknown type)\n"); break; }                  \
    printf(_f,(x));                                                     \
  }while(0)

/* affiche une ligne vide */
#define PRINTN printf("\n")

/* affiche un tableau avec un certain format */
#define PRINT_TAB(T,n,f)                                \
  do{                                                   \
    printf(#T " =");                                    \
    if((T)==NULL) printf(" NULL"); else                 \
      for(int _i=0;_i<(n);_i++) printf(f,(T)[_i]);      \
    printf("\n");                                       \
  }while(0)

/* affiche un tableau d'entiers */
#define PRINTT(T,n) PRINT_TAB(T,n," %i")

/* affiche un tableau de doubles */
#define PRINTD(T,n) PRINT_TAB(T,n," %g")

/* affiche une liste chaînée */
#define PRINTLIST(L)                            \
  do{                                           \
    list *_L=L;                                 \
    printf(#L " = {");                          \
    while(_L!=NULL){                            \
      printf(" (%i,%i)",_L->item,_L->type);     \
      _L=_L->next;                              \
    } printf(" }\n");                           \
  }while(0)


/* Affiche un aperçu d'une liste de n valeurs entières V=V(_i), les
   indices variant de _i=0..n. On affiche les K1 premières valeurs et
   les K2 dernières valeurs. La complexité est en O(K1+K2).

   Ex: APERCU(_i*_i,10,3,2) affichera "[ 0 1 2 ... 64 81 ]".
*/
#define APERCU(V,n,K1,K2)                                               \
  do{                                                                   \
    printf("[ ");                                                       \
    for(int _i=0;_i<n;_i++)                                             \
      if((_i<K1)||(_i>n-K2-1)||(K1==n-K2-1))                            \
        printf("%i ",V);                                                \
      else{ if((_i>=K1)&&(_i<n-K2)){ printf("... "); _i=n-K2-1; }}      \
    printf("]\n");                                                      \
  }while(0)

#define PAUSE scanf("%*[^\n]%*c") /* appuyer sur [RETURN] pour continuer */
#define FAIL_ROUTING -1000000 // constante suffisamment <0 pour provoquer un échec de routage


typedef struct _list list;
struct _list { int item, type; list *next; }; // liste chaînée


void Erreur(int erreur);


#endif
