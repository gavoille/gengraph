#include "util.h"


extern inline int iceil(int x, int y);


string my_asprintf(string format, ...)
{
  va_list ap;
  va_start(ap, format);
  int len = snprintf(NULL, 0, format, ap) + 1;
  va_end(ap);
  NALLOC(char, result, len);
  va_start(ap, format);
  snprintf(result, len, format, ap);
  va_end(ap);
  return result;
}


int gsub(string s, cstring t, cstring r)
/*
  Remplace, dans la chaîne s, toutes les occurences de t par r et
  renvoie le nombre de remplacements. La chaîne s est modifiée
  directement. Il est nécessaire que s ait suffisamment de place.
*/
{
  int const lr=strlen(r); // longueur de t
  int const lt=strlen(t); // longueur de r
  int const d=lt-lr;

  string p=s+strlen(s)+1; // pointeur sur la fin de s avec son '\0'
  int n=0; // nombre de remplacements effectués

  while((s=strstr(s,t))){
    n++; // une occurrence de plus
    p -= d; // met à jour le pointeur de fin de s
    memmove(s+lr,s+lt,p-s); // déplace la fin
    memcpy(s,r,lr); // copie le remplacement
  }

  return n;
}


long randomu(long const k)
/*
  Renvoie un entier aléatoire uniforme dans [0,k[ où k peut être sur
  62 bits. La solution "random()%k" possède un biais (sauf si k est
  une puissance de deux) et n'est que sur 31 bits. La fonction
  arc4random_uniform() évite le biais et est sur 32 bits mais ne
  permet pas d'initialiser le générateur comme srandom(). Le code est
  inspiré de l'implémentation open-source de arc4random_uniform().

  L'idée est de choisir un nombre aléatoire uniforme r dans un
  intervalle de longueur multiple de k puis de renvoyer r%k, ce qui
  est uniforme. On choisit donc un intervalle de la bonne longueur
  avec [m,2^62[ où m=(2^62)%k. Pour choisir r uniformément dans
  [m,2^62[ on tire r dans [0,2^62[ grâce à un double random(), RAND62,
  jusqu'à obtenir r>=m. On remarque que si n>=k, alors n%k<n/2, et
  bien sûr n%k<k. Donc m<2^61 et il y a un peu moins d'une chance sur
  2 d'avoir r<m. Donc en moyenne il y a un rejet.

  Bien sûr, si k est une puissance de deux constante assez petite,
  alors random()&(k-1) est la solution la plus efficace. Par exemple
  random()&3 sera est plus efficace que randomu(4).
*/
{
#define DEUX62 (1L << 62) // 2^62 = 18446744071562067968 ou 0x4000000000000000L
  ASSERT(ULONG_MAX>=DEUX62-1); // un long doit contenir 62 bits au moins

  if(k<2) return 0;
  long r; long const m=DEUX62%k; // ici k>0 et m<min(k,n/2)<2^62
  do r=RAND62; while(r<m); // r = random() uniforme sur 62 bits
  return r%k;
#undef DEUX62
}


extern inline list *new_list(void);
extern inline list *Insert(list *p, int v, int t);
