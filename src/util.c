#include "util.h"


/*** Déclaré dans common.h ***/

extern inline int min(int x, int y);
extern inline int max(int x, int y);

extern inline void * ReallocChecked(void * buf, size_t nMemb, size_t membSz);
extern inline void * CallocChecked(size_t nMemb, size_t membSz);

void * Malloc2Checked(void * * buf, size_t dim1, size_t dim2, size_t membSz, size_t align)
/*
  Utilisé par ALLOC2().

  Si dim1*sizeof(*buf) n'est pas un multiple d'align (qui doit valoir
  alignof(typeof(**buf))), on décale la première adresse *buf pour
  qu'elle soit correctement alignée (sur un système 64 bits, ce n'est
  normalement utile que pour le type long double ; sur 32 bits, c'est
  utile pour double et int64_t).

  On vérifie aussi si les calculs ne causent pas de dépassement sur
  les entiers (ce que calloc() fait tout seul, mais pas realloc()).
*/
{
  size_t const over = (dim1 * sizeof(*buf)) % align,
    pad = over != 0 ? align - over : 0;
  if ((dim1 > 0 && (INTPTR_MAX - pad) / dim1 < sizeof(*buf)) ||
      (dim2 > 0 && INTPTR_MAX / dim2 < membSz)) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  size_t const beg = dim1 * sizeof(*buf) + pad,
    rowSz = dim2 * membSz;
  if (dim1 > 0 && (INTPTR_MAX - beg) / dim1 < rowSz) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  buf = malloc(beg + dim1 * rowSz);
  if (buf == NULL && dim1 != 0 && dim2 != 0) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  char * ptr = (char *)buf + beg;
  for (int i = 0; i < dim1; ++i) {
    buf[i] = ptr;
    ptr += rowSz;
  }
  return buf;
}

void Free2(void * * buf, size_t dim1)
/* Utilisé par FREE2(). */
{
  if (buf != NULL) {
    for (int i = 0; i < dim1; ++i) free(buf[i]);
    free(buf);
  }
}


extern inline int64_t randomu(int64_t k);


extern inline int lg(unsigned long n);


extern inline void _Permute(void * T, int n, int sz);


extern inline int iceil(int x, int y);


extern inline double angle(double x, double y);

extern inline double det(double a1, double a2, double b1, double b2);


int UF_Find(int x, int* parent)
/*
  Routine FIND pour le problème d'UNION-FIND. Donne le représentant de
  x dans le tableau parent[] ou encore la racine de x dans la forêt
  couvrante donnée par la relation parent. Après un appel à UF_Find(),
  si r=UF_Find(x,parent), alors on a forcément que parent[x]=r.

  Le temps total de m requêtes à UF_Find(), pour un tableau parent[]
  de taille n, est O(m*𝛼(n)) lorsque qu'on utilise les heuristiques du
  rang (réalisée par UNION) et de la compression de chemin (réalisée
  par FIND). Ici 𝛼(n) est la fonction inverse d'Ackerman, et 𝛼(n)<=4
  en pratique.

  Ex: On utilise typiquement UF_Find() pour savoir si, lorsqu'on
  ajoute une arête à un graphe, on crée un cycle ou pas. Si on ne crée
  par de cycle, il faut appeler UF_Union(x,y,parent,height).

  NALLOCZ(int,parent,n,_i);
  NALLOCZ(int,height,n,0);

  for(u=...)
    for(v=...){ // pour chaque arête {u,v}
      x=UF_Find(u,parent); // x=représentant de u
      y=UF_Find(v,parent); // y=représentant de v
      if(x==y){ // il y a un cycle
      ...;
      }else{    // il n'y a pas de cycle
      ...;
      UF_Union(x,y,parent,height); // fusionne la composante de u et de v
      }
   }
*/
{
  if(x!=parent[x]) parent[x]=UF_Find(parent[x],parent);
  return parent[x];
}

extern inline void UF_Union(int x, int y, int* parent, int* height);


int pgcd(int a, int b)
/*
  Renvoie le plus grand commun diviseur de a et b. NB: a et b premier
  entre eux ssi |pgcd(a,b)|=1.
*/
{
  while(a!=0){ int c=a; a=b%a; b=c; }
  return b;
}


/*
  Outils pour les tris

  Quelques autres fonctions de comparaison sont dans util_graph.c
  et routing_schemes.c.
*/

extern inline int _intcmp(int p, int q, int dfl);
extern inline int _dblcmp(double p, double q, int dfl);


int fcmp_int(int const *P, int const *Q)
{ return intcmp(*P, *Q); }

int fcmp_int_inv(int const *P, int const *Q)
{ return intcmp(*Q, *P); }

int fcmp_double(double const *P, double const *Q)
{ return dblcmp(*P, *Q); }

int fcmp_angle(double const *P, double const *Q)
/* Compare deux angles <XP,YP> et <XQ,YQ> pour qsort2(). */
{ return dblcmp(angle(P[0], P[1]), angle(Q[0], Q[1])); }


static union {
  int const * i;
} fcmp_T; // tableau global pour les comparaisons

static int fcmp_tabint_internal(int const *P, int const *Q)
/*
  Compare T[*P] avec T[*Q] (avec T = fcmp_T.i).
  Les valeurs du tableau initial à trier (*P et *Q) doivent
  être des indices dans T, donc dans [0,|T|[.
*/
{ return intcmp(fcmp_T.i[*P], fcmp_T.i[*Q]); }

static int fcmp_tabinteq_internal(int const *P, int const *Q)
/*
  Comme fcmp_tabint(P,Q) mais rajoute un tri selon les indices
  *P et *Q en cas d'égalité.
*/
{ return intcmp(fcmp_T.i[*P], fcmp_T.i[*Q], intcmp(*P, *Q)); }

fcmp_int_t fcmp_tabint(int const *T)
/*
  Fournit la fonction pour trier un tableau d'indices sur un tableau d'entiers.
  Le tableau est enregistré dans une simple variable statique, par conséquent
  on ne peut pas espérer trier plusieurs tableaux d'indices simultanément.
*/
{
  fcmp_T.i = T;
  return fcmp_tabint_internal;
}

fcmp_int_t fcmp_tabinteq(int const *T)
{
  fcmp_T.i = T;
  return fcmp_tabinteq_internal;
}


void qsort2(void* T1, int w1, void* T2, int w2, int n, fcmp_t fcmp)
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
  if(n<2) return; // ne rien faire si pas au moins 2 éléments

  int const w=w1+w2; // taille en octets d'une paire <T1[i],T2[i]>
  void *T=malloc(n*w); // taille en octets de T
  if(T==NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY); // si problème mémoire
  void *t,*t1,*t2;
  int i;

  // fusionne T1 et T2 dans T
  t=T; t1=T1; t2=T2;
  for(i=0;i<n;i++,t+=w){
    memcpy(t,   t1,w1); t1 += w1;
    memcpy(t+w1,t2,w2); t2 += w2;
  }

  // trie T
  qsort(T,n,w,fcmp);

  // sépare T en T1 et T2
  t=T; t1=T1; t2=T2;
  for(i=0;i<n;i++,t+=w){
    memcpy(t1,t,   w1); t1 += w1;
    memcpy(t2,t+w1,w2); t2 += w2;
  }

  free(T);
  return;
}

/* Fin outils pour les tris */


int* power_law_seq(int n, double t, int *T)
/*
  Écrit dans le tableau T une distribution de degré pour un graphe à
  n>0 sommets selon une loi en puissance d'exposant t>0. On renvoie
  NULL si les paramètres n et t ne sont pas corrects. La distribution
  renvoyée dans T est codée par une suite (2k,n_1,d_1,...,n_k,d_k)
  contenant k paires (n_i,d_i) signifiant n_i sommets de degré d_i. La
  taille de T est donc T[0]+1 = 2k+1. Si T=NULL, alors T est alloué et
  renvoyé, sinon il doit être assez grand pour recevoir la
  distribution. La taille de T, sans jamais dépasser 2n+1, vaut en
  théorie |T| = O(n^{1/t}). En pratique on a:

    t    n     |T|        t    n     |T|        t    n     |T|
   ----------------      ----------------      ----------------
    2.0  10^3  50         2.5  10^3  28         3.0  10^3  18
    2.0  10^4  156        2.5  10^4  70         3.0  10^4  40
    2.0  10^5  494        2.5  10^5  176        3.0  10^5  86
    2.0  10^6  1560       2.5  10^6  446        3.0  10^6  188
    2.0  10^7  4932       2.5  10^7  1122       3.0  10^7  404
   ----------------      ----------------      ----------------

  La distribution est la suivante:
  - d_1=1, n_1 = ⌊exp(a)⌋ + n-s(a)
  - d_i=i, n_i = ⌊exp(a)/i^t⌋ pour i dans [2,p(a)]
  - a est un réel minimisant |n-s(a)| avec
    s(a) := ∑_{i=1}^{p(a)} ⌊exp(a)/i^t⌋
    p(a) := ⌊exp(a/t)⌋

  Attention ! Dans l'article original de [Lu01], il y a une erreur
  dans le signe du terme correctif r=n-s(a) pour les sommets de degré
  1. Il faut faire +r et non -r comme c'est écrit.

  Le nombre de paires (n_i,d_i) dans T est exactement p(a). Si n>0,
  alors T contient au moins 1 paire (et au plus n), car les d_i sont
  différents. On a s(0)=1 car p(0)=1. Aussi si a>=ln(n)+1, alors s(a)
  ≥ floor{exp(a)} ≥ n.

  En choisissant a0=0 et a1=ln(n)+1, on a alors s(a0) <= n <=
  s(a1). La fonction s(a) étant croissante, pour minimiser n-s(a) on
  réalise une recherche binaire pour a dans [a0,a1]. Le nombre
  d'itérations est au plus 64 (car sizeof(double)*8=64).
*/
{
  if((t<=0)||(n<=0)) return NULL;

  /* calcule la valeur de 'a' optimale */

  double a0=0,a1=log(n)+1.0; // intervalle pour a
  double a,b,e; // a=milieu de [a0,a1], b=meilleur a
  int p,i,j,s,cont=1; // cont=1 ssi on continue le calcul
  int r=0; // r=valeur minimum (=0 au départ)

  do{
    a=(a0<a1)? (a0+a1)/2 : a0; // si a0>=a1, on calcule s puis on s'arrête
    if((a==a0)||(a==a1)) cont=0; // intervalle trop faible, on calcule s puis on s'arrête
    e=exp(a); p=(int)exp(a/t); // p=nombre de paires, NB: p>=1
    for(s=0,i=1;i<=p;i++) s += (int)(e/pow(i,t)); // calcule s=s(a)
    if(s==n) cont=0; // valeur optimale, on va avoir b=a
    if((r==0)||(abs(n-s)<abs(r))) b=a,r=n-s; // NB: si s=n, alors b=a
    if(s<n) a0=a; // on est avant n
    if(s>n) a1=a; // on est après n
  }while(cont);

  // ici on a calculé b, le meilleur a

  e=exp(b);
  p=(int)exp(b/t); // nombre de paires
  if(T==NULL) ALLOC(T,2*p+1);
  T[0]=2*p; // taille du tableau

  // écrit la distribution dans T
  for(j=i=1;i<=p;i++){
    T[j++]=(int)(e/pow(i,t)); // NB: si i=1, T[1]=floor(exp(b))
    T[j++]=i;
  }
  DEBUG(PRINT(j););

  T[1]+=r; // correction pour les sommets de degré 1

  return T;
}


cstring DateHeure(void)
/*
  Renvoie la date et l'heure actuelles sous forme de chaîne de
  caractères. Il ne faut pas faire de free() sur le pointeur retourné.
*/
{
  static char date[22];
  struct tm *tm=localtime((time_t[]){ time(NULL) });
  strftime(date,ARRAY_SIZE(date),"%d/%m/%Y - %Hh%M'%S",tm);
  date[ARRAY_SIZE(date)-1]='\0';
  return date;
}


extern inline int _str_pos_in(cstring str, int nbStrs, cstring const strs[nbStrs]);
