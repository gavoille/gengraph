#include "sort.h"
#include "../xy.h"
#include "math.h"


// Quelques autres fonctions de comparaison sont dans routing_schemes.c

extern inline int _intcmp(int p, int q, int dfl);
extern inline int _dblcmp(double p, double q, int dfl);


int fcmp_int(void const *P, void const *Q)
{ return intcmp(*(int const *)P, *(int const *)Q); }

int fcmp_int_inv(void const *P, void const *Q)
{ return intcmp(*(int const *)Q, *(int const *)P); }

int fcmp_double(void const *P, void const *Q)
{ return dblcmp(*(double const *)P, *(double const *)Q); }

int fcmp_angle(void const *P, void const *Q)
/* Compare deux angles <XP,YP> et <XQ,YQ> pour qsort2(). */
{
  double const *p = P, *q = Q;
  return dblcmp(angle(p[0], p[1]), angle(q[0], q[1]));
}


static union {
  int const * i;
  double const * d;
} fcmp_T; // tableau global pour les comparaisons

static int fcmp_tabint_internal(void const *P, void const *Q)
/*
  Compare T[*P] avec T[*Q] (avec T = fcmp_T.i).
  Les valeurs du tableau initial à trier (*P et *Q) doivent
  être des indices dans T, donc dans [0,|T|[.
*/
{
  int const *p = P, *q = Q;
  return intcmp(fcmp_T.i[*p], fcmp_T.i[*q]);
}

static int fcmp_tabinteq_internal(void const *P, void const *Q)
/*
  Comme fcmp_tabint(P,Q) mais rajoute un tri selon les indices
  *P et *Q en cas d'égalité.
*/
{
  int const *p = P, *q = Q;
  return intcmp(fcmp_T.i[*p], fcmp_T.i[*q], intcmp(*p, *q));
}

static int fcmp_tabdbl_internal(void const *P, void const *Q)
/* Comme fcmp_tabint_internal mais sur un tableau de doubles. */
{
  int const *p = P, *q = Q;
  return dblcmp(fcmp_T.d[*p], fcmp_T.d[*q]);
}

fcmp_t fcmp_tabint(int const *T)
/*
  Fournit la fonction pour trier un tableau d'indices sur un tableau
  d'entiers. Le tableau est enregistré dans une simple variable
  statique, par conséquent on ne peut pas espérer trier plusieurs
  tableaux d'indices simultanément.
*/
{
  fcmp_T.i = T;
  return fcmp_tabint_internal;
}

fcmp_t fcmp_tabinteq(int const *T)
{
  fcmp_T.i = T;
  return fcmp_tabinteq_internal;
}

fcmp_t fcmp_tabdbl(double const *T)
{
  fcmp_T.d = T;
  return fcmp_tabdbl_internal;
}


int fcmp_couple(void const *P, void const *Q)
/* Compare deux couples d'entiers. */
{
  couple const *p = P, *q = Q;
  return p->i != q->i ? intcmp(p->i, q->i) : intcmp(p->j, q->j);
}

int fcmp_point(void const *P, void const *Q)
/*
  Compare deux points (paire de deux flottants) selon x, puis selon y en
  cas d'égalité.
*/
{
  point const *p = P, *q = Q;
  return dblcmp(p->x, q->x, dblcmp(p->y, q->y));
}

int fcmp_profile(void const *P, void const *Q)
/*
  Compare deux profils. Les profils de plus grande longueur sont classés
  avant les plus courts, ceux-ci étant plus discriminants.
*/
{
  int *const *p=P, *const *q=Q;
  int *A=*p, *B=*q;

  if(*A>*B) return -1; // si longueur(A)>longueur(B), alors A<B
  if(*A<*B) return 1; // si longueur(A)<longueur(B), alors A>B
  // ici, profils de même longueur n=A[0]

  int n=*A; // surtout ne pas utiliser A[1]

  for(int u=2;u<n;u++){
    if(A[u]<B[u]) return -1;
    if(A[u]>B[u]) return 1;
  }

  return 0;
}

int fcmp_stretch(void const *P, void const *Q)
/*
  Compare les ratios P.x/P.y et Q.x/Q.y, dans le cas de ratios
  irréductibles. Sert pour routing_test().
*/
{
  triplet const *p = P, *q = Q;
  return intcmp(p->x * q->y, p->y * q->x);
}

int fcmp_edge(void const *P, void const *Q)
/* Compare les poids de deux arêtes. */
{
  edge const *e1 = P, *e2 = Q;
  return dblcmp(e1->w, e2->w);
}


void qsort2(void* T1, size_t w1, void* T2, size_t w2, size_t n, fcmp_t fcmp)
/*
  Trie simultanément deux tableaux T1 et T2 non NULL chacun de n
  éléments selon la fonction de comparaison fcmp(). Ici w1 (resp. w2)
  représentent la taille d'un élément de T1 (resp. T2). Pour cela on
  construit un nouveau tableau T où chaque élément T[i] est composé
  du couple d'éléments <T1[i],T2[i]> où T1[i] est stocké juste avant
  T2[i]. Puis on applique qsort(T,n,w1+w2,fcmp), et enfin on remet
  dans T1 et T2 les éléments ainsi triés. La fonction de comparaison
  fcmp() doit pouvoir s'appliquer à un couple <T1[i],T2[i]>.

  fcmp() peut ne considérer que l'élément de T1, comme dans l'exemple
  suivant :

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

  size_t const w=w1+w2; // taille en octets d'un couple <T1[i],T2[i]>
  void *T=ReallocChecked(NULL, n, w);
  char *t,*t1,*t2; // l'incrémentation de void* n'est pas standard, mais sizeof(char)=1 est garanti
  size_t i;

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
}


bool SortIfNeeded(void * T, size_t n, size_t w, fcmp_t fcmp)
/*
  Trie T de longueur n et dont chaque élément fait w octets (comme
  qsort()), mais vérifie préalablement si le tableau était déjà trié.
  Renvoie vrai si le tri a été fait, c'est-à-dire si le tableau n'était
  pas encore trié.
*/
{
  for (size_t i = 0; i + 1 < n; ++i) {
    if (fcmp((char *)T + (i * w), (char *)T + ((i + 1) * w)) > 0) {
      qsort(T, n, w, fcmp);
      return true;
    }
  }
  return false;
}


int GetIndexLinear(int u, int const* T, int n)
/* Renvoie l'indice de n dans T de taille n, ou -1 si non trouvé. */
{
  for(int i=0;i<n;++i) if(u==T[i]) return i;
  return -1;
}

int GetIndexDicho(int u, int const* T, int n)
/*
  Comme GetIndexLinear(), mais suppose que T est trié et utilise
  bsearch().
*/
{
  int const *t=BSEARCH(&u,T,n,fcmp_int);
  return t!=NULL? (int)(t-T) : -1;
}


int *SortInt(int const T[], int* R, int n, int a, int* m, int* F, int code)
/*
  Trie par ordre croissant un tableau T non NULL de taille n>0 dont
  les valeurs sont des entiers de [a,a+*m[ si m<>NULL. Sinon, les
  valeurs de T sont supposées être dans [a,a+n[. Pour simplifier le
  texte qui suit, je note m pour dire *m.

  La complexité en temps est O(n+m), ce qui est mieux que qsort(). Le
  tableau T n'est pas modifié. Le résultat est rangé dans le tableau R
  qui doit être de taille au moins n, et est aussi renvoyé par la
  fonction. Si R=NULL, alors R est alloué et retourné par la
  fonction. Pour être compétitif avec qsort() pour m=n il faut,
  théoriquement, n>32.

  F peut être NULL, auquel cas il est alloué et désalloué par la
  fonction. Pour éviter cette surcharge lorsqu'on effectue de nombreux
  appels, il est possible de passer un tableau qui doit être de taille m
  et initialisé avec des zéros. Il sera également remis à zéro avant la
  fin, sauf s'il est renvoyé.

  L'opération de tri dépend de "code" qui est interprétée comme suit
  (la complexité est le nombre d'étapes dans les boucles "for") :

    v = valeur d'un élément de T, v dans [a,a+m[
    d = nombre de valeurs v distinctes de T, d dans [1,min(n,m)]
    e = indice du tableau T, e dans [0..n[
    i = indice du tableau R, i dans [0..n[
    r = rang dans un tableau, r dans [0..d[

  - code=SORT_FREQv : renvoie le tableau F[0..m[ de fréquence des
    valeurs de T, c'est-à-dire que F[i] est le nombre de fois où la
    valeur i+a apparaît dans T. Le tableau R n'est pas utilisé et la
    variable m n'est pas modifiée. Complexité : m+n.

    Ex : T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
         F = [0 1 3 2 0 1 1] de taille m

  - code=SORT_FREQe : renvoie dans R[0..n[ un tableau de fréquence des
    éléments de T, c'est-à-dire où R[e] est le nombre de fois où T[e]
    apparaît dans T. La variable m n'est pas modifiée. Complexité :
    m+2n.

    Ex : T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
         R = [ 3  1  3  2  3  1  1  2] de taille n

  - code=SORT_INC ou SORT_DEC : renvoie dans R[0..n[ le tableau T trié
    par ordre croissant (ou décroissant). Dans ce cas, on peut avoir
    R=T. La variable m n'est pas modifiée. Complexité : 2m+2n.

    Ex : T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
         R = [11 12 12 12 13 13 15 16] de taille n

  - code=SORT_INC_RANK ou SORT_DEC_RANK : renvoie dans R[0..n[ un
    tableau de rangs où R[e] est le rang r dans [0..d[ de l'élément
    T[e] dans la version triée dans l'ordre croissant (ou décroissant)
    de T. Le tableau R est modifié et on renvoie d dans m. Complexité :
    3m+2n.

    Ex : T = [12 11 12 13 12 15 16 13]  avec n=8, a=10, m=7
         R = [ 1  0  1  2  1  3  4  2] et m=5

  - code=SORT_INDEXi : renvoie dans R[0..n[ un tableau d'indices où
    R[i]=e est l'élément de T en position i dans la version triée par
    ordre croissant de T. Pour obtenir un tri de T il suffit de lister
    T[R[i]] pour i=0..n-1. La variable m n'est pas modifiée.
    Complexité : 2m+2n.

    Ex : T = [12 11 12 13 12 18 15 11]  avec n=8, a=10, m=9
         R = [ 1  7  0  2  4  3  6  5]

  - code=SORT_INDEXe : renvoie dans R[0..n[ un tableau d'indices où
    R[e] est la position de T[e] dans la version triée par ordre
    croissant de T. La variable m n'est pas modifiée. Complexité :
    2m+2n.

    Ex : T = [12 11 12 13 12 18 15 11]  avec n=8, a=10, m=9
         R = [ 2  0  3  5  4  7  6  1]
*/
{
  int i,r,t;
  int k=(m==NULL)? n:*m;

  // initialise F[0..m[
  int* F2=F;
  if(F2==NULL) ALLOC0(F2,k); // coût : m

  // calcule F[i]=fréquence de la valeur v=i+a dans T
  for(i=0;i<n;++i) ++F2[T[i]-a]; // coût : n

  if(code==SORT_FREQv) return F2;

  // alloue R, si nécessaire
  if(R==NULL) ALLOC(R,n);

  if(code==SORT_FREQe){
    for(i=0;i<n;++i) R[i]=F2[T[i]-a]; // coût : n
    goto done;
  }

  if(code==SORT_INC){ // R=tableau T trié, ordre croissant
    for(i=r=0;i<k;++i) for(;F2[i]>0;--F2[i]) R[r++]=i+a; // coût : m+n
    if(F==NULL) free(F2);
    return R;
  }

  if(code==SORT_DEC){ // R=tableau T trié, ordre décroissant
    for(i=0,r=n;i<k;++i) for(;F2[i]>0;--F2[i]) R[--r]=i+a; // coût : m+n
    if(F==NULL) free(F2);
    return R;
  }

  /* calcule F2[i]=nombre de valeurs de T qui sont < i+a.
     Ex : T = [2 1 2 3 2 8 5]  avec n=7, m=9, a=0
         F2 = [0 0 1 4 5 5 6 6 6]
  */
  for(i=r=0;i<k;++i){ t=F2[i]; F2[i]=r; r += t; } // coût : m

  if(code==SORT_INDEXi){
    for(i=0;i<n;++i) R[F2[T[i]-a]++]=i; // coût : n
    goto done;
  }

  if(code==SORT_INDEXe){
    for(i=0;i<n;++i) R[i]=F2[T[i]-a]++; // coût : n
    goto done;
  }

  // pour SORT_INC_RANK ou SORT_DEC_RANK
  // calcule dans F2[i] le rang dans [0,d[ du nb de valeurs < i+a

  for(t=r=-1,i=0;i<k;++i){ // coût : m
    if(F2[i]!=t) { t=F2[i]; ++r; }
    F2[i]=r;
  }
  if(m!=NULL) *m=r+1; // m=nb de valeurs différentes de T

  if(code==SORT_INC_RANK){
    for(i=0;i<n;++i) R[i]=F2[T[i]-a]; // coût : n
    goto done;
  }

  if(code==SORT_DEC_RANK){
    for(i=0;i<n;++i) R[i]=r-F2[T[i]-a]; // coût : n
    goto done;
  }

  FatalError(GGERR_INVALID_FUNCTION_CODE, "SortInt()");

done:
  if(F==NULL) free(F2);
  else hm_memset(F2, 0, k); // coût : m
  return R;
}
