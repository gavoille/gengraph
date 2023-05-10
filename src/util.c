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


extern inline double angle(double const x, double const y);
extern inline double det(double a1, double a2, double b1, double b2);


/*****************************************************

      Fonctions de comparaisons pour les tris

  Attention ! return x-y; ne marche pas toujours, même pour comparer
  des entiers. Par exemple, x=INT_MAX et y=INT_MIN provoque un
  dépassement avec x-y. Il est préférable d'utiliser return (x>y) -
  (x<y); qui marche toujours. Pour les double/float, (int)(x-y) ne
  marche pas si x,y ∈ [-1,+1].

*****************************************************/

int fcmp_int(void const *P, void const *Q)
/* Compare deux entiers, pour qsort(). */
{
  int const p=*(int*)P;
  int const q=*(int*)Q;
  return (p>q) - (p<q);
}

int fcmp_int_inv(void const *P, void const *Q)
/* Comme fcmp_int(), mais dans l'ordre inverse. */
{
  return fcmp_int(Q,P);
}

int fcmp_double(void const *P, void const *Q)
/* Compare deux doubles, pour qsort(). */
{
  double const p=*(double*)P;
  double const q=*(double*)Q;
  return (p>q) - (p<q);
}

int fcmp_point(point const *P, point const *Q)
/* Compare deux points, pour qsort(). */
{
  if(P->x < Q->x) return -1;
  if(P->x > Q->x) return 1;
  if(P->y < Q->y) return -1;
  if(P->y > Q->y) return 1;
  return 0;
}

int fcmp_profile(void const *P, void const *Q)
/*
  Compare deux profils, pour qsort(). Les profils de plus grande
  longueur sont classés avant les plus courts, ceux-ci étant plus
  discriminants.
*/
{
  int* const A=*(int**)P;
  int* const B=*(int**)Q;

  if(*A>*B) return -1; // si longueur(A)>longueur(B), alors A<B
  if(*A<*B) return 1; // si longueur(A)<longueur(B), alors A>B
  /* ici, profils de même longueur n=A[0] */

  int const n=*A; // surtout ne pas utiliser A[1]

  for(int u=2;u<n;u++){
    if(A[u]<B[u]) return -1;
    if(A[u]>B[u]) return 1;
  }

  return 0;
}

int fcmp_graphid(void const *P, void const *Q)
/*
  Compare les identifiants de deux graphes. Sert pour qsort() et
  bsearch(). Ici, P et Q sont des pointeurs de (graph*).
*/
{
  int const p=(*(graph**)P)->id;
  int const q=(*(graph**)Q)->id;
  return (p>q) - (p<q);
}

int fcmp_stretch(void const *P, void const *Q)
/*
  Compare les ratios P.x/P.y et Q.x/Q.y, dans le cas de ratios
  irréductibles. Sert pour routing_test().
*/
{
  int const p=((triplet*)P)->x*((triplet*)Q)->y;
  int const q=((triplet*)P)->y*((triplet*)Q)->x;
  return (p>q) - (p<q);
}

int fcmp_tabint(void const *P, void const *Q)
/*
  Compare T[*P] avec T[*Q] où T est un tableau d'entiers qui doit être
  initialisé lors d'un premier appel avec fcmp_tabint(NULL,T).
  Attention ! les valeurs du tableau initial à trier (*P et *Q) doivent
  être des indices dans T, donc dans [0,|T|[.
*/
{
  static int *T; // tableau global mais local à la fcmp_tabint()
  if(P==NULL){ T=(int*)Q; return 0; } // fixe le tableau T

  int const p=T[*(int*)P];
  int const q=T[*(int*)Q];
  return (p>q) - (p<q);
}

int fcmp_tabinteq(void const *P, void const *Q)
/*
  Comme fcmp_tabint(P,Q) qu'en cas d'égalité (soit si *P==*Q) on
  renvoie la comparaison entre *P et *Q et non 0. Donc le tri
  s'effectue d'abord selon T[], puis selon les indices de T en cas
  d'égalité.
*/
{
  static int *T; // tableau global mais local à la fcmp_tabint()
  if(P==NULL){ T=(int*)Q; return 0; } // fixe le tableau T

  int const p=*(int*)P;
  int const q=*(int*)Q;
  if(T[p]==T[q]) return p-q;
  return T[p]<T[q] ? -1 : 1;
}

int fcmp_edge(void const *e1, void const *e2)
/* Comparaison du poids de deux arêtes pour qsort(). */
{
  double const x = ((edge*)e1)->w;
  double const y = ((edge*)e2)->w;
  return (x>y) - (x<y);
}

int fcmp_angle(void const *P, void const *Q)
/* Compare deux angles <XP,YP> et <XQ,YQ> pour qsort2(). */
{
  double const p=angle(*(double*)P,*(((double*)P)+1));
  double const q=angle(*(double*)Q,*(((double*)Q)+1));
  return (p>q) - (p<q);
}


void qsort2(void* const T1,int const w1,
            void* const T2,int const w2,
            int const n,int (*fcmp)(void const*,void const*))
/*
  Trie simultanément deux tableaux T1 et T2 non NULL chacun de n
  éléments selon la fonction de comparaison fcmp(). Ici w1 (resp. w2)
  représentent la taille d'un élément de T1 (resp. T2). Pour cela on
  construit un nouveau tableau T où chaque élément T[i] est composée
  de la paire d'éléments <T1[i],T2[i]> où T1[i] est stocké juste avant
  T2[i]. Puis on applique qsort(T,n,w1+w2,fcmp), et enfin on remet
  dans T1 et T2 les éléments ainsi triés. La fonction de comparaison
  fcmp() doit pouvoir s'appliquer à une paire <T1[i],T2[i]>, même si
  elle peut très bien s'appliquer seulement sur T1.

  Mais le plus souvent fcmp() peut s'appliquer seulement à T1, comme
  dans l'exemple suivant:

  int A[]={ 5, 8, 2, 9, 1, 6, 3, 7, 4};
  int B[]={-5,-8,-2,-9,-1,-6,-3,-7,-4};

  QSORT2(A,B,9,fcmp_int);
  -> A[]={ 1, 2, 3, 4, 5, 6, 7, 8, 9}
  -> B[]={-1,-2,-3,-4,-5,-6,-7,-8,-9}

  QSORT2(B,A,9,fcmp_int);
  -> A[]={ 9, 8, 7, 6, 5, 4, 3, 2, 1}
  -> B[]={-9,-8,-7,-6,-5,-4,-3,-2,-1}

*/
{
  if(n<2) return; /* ne rien faire si pas au moins 2 éléments */

  int const w=w1+w2; /* taille en octets d'une paire <T1[i],T2[i]> */
  void *T=malloc(n*w); /* taille en octets de T */
  if(T==NULL) Erreur(3); /* si problème mémoire */
  void *t,*t1,*t2;
  int i;

  /* fusionne T1 et T2 dans T */
  t=T; t1=T1; t2=T2;
  for(i=0;i<n;i++,t+=w){
    memcpy(t,   t1,w1); t1 += w1;
    memcpy(t+w1,t2,w2); t2 += w2;
  }

  /* trie T */
  qsort(T,n,w,fcmp);

  /* sépare T en T1 et T2 */
  t=T; t1=T1; t2=T2;
  for(i=0;i<n;i++,t+=w){
    memcpy(t1,t,   w1); t1 += w1;
    memcpy(t2,t+w1,w2); t2 += w2;
  }

  free(T);
  return;
}
