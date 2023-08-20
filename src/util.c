#include "util.h"


/*** Déclaré dans common.h ***/

extern inline int imin(int x, int y);
extern inline int imax(int x, int y);
extern inline long lmin(long x, long y);
extern inline long lmax(long x, long y);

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
  si r=UF_Find(x,parent), alors on a forcément parent[x]=r.

  Le temps total de m requêtes à UF_Find(), pour un tableau parent[]
  de taille n, est O(m*𝛼(n)) lorsqu'on utilise les heuristiques du
  rang (réalisée par UNION) et de la compression de chemin (réalisée
  par FIND). Ici 𝛼(n) est la fonction inverse d'Ackerman, et 𝛼(n)<=4
  en pratique.

  Ex: On utilise typiquement UF_Find() pour savoir si, lorsqu'on
  ajoute une arête à un graphe, on crée un cycle ou pas. Si on ne crée
  pas de cycle, il faut appeler UF_Union(x,y,parent,height).

  NALLOCZ(int,parent,n,_i);
  NALLOC0(int,height,n);

  for(u=...){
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


int _StrPosIn(cstring str, int nbStrs, cstring const strs[nbStrs])
/* Donne l'indice de str dans strs. */
{
  for (int strNum = 0; strNum < nbStrs; ++strNum) {
    if (strs[strNum] != NULL && streq(strs[strNum], str)) {
      return strNum;
    }
  }
  return -1;
}


int* Dyck(int* R, int n, int k, int code)
/*
  Construit de manière aléatoirement uniforme un mot de k-Dyck composé
  de n segments montant (codé par la lettre k), chacun de longueur k,
  et de kn pas descendant (codé par 0). On doit avoir n>0 et k>0.
  Suivant la valeur de code on peut obtenir des variantes, comme un
  mot binaire de longueur n ayant k valeurs à 1 (tirage uniforme).

                                 /\
                              /\/  \
  Exemple de mot de 2-Dyck   /      \
                             2 02 000

  Le résultat copié dans R est donc, en général, un mot de n+kn
  lettres composés de n valeurs k et de kn valeurs 0. La propriété
  d'un mot de k-Dyck est que tout préfixe possède au moins autant de
  pas montant que descendant. Le mot classique de Dyck (en bijection
  avec les arbres binaires) sont obtenus pour k=1, une suite de 0 et
  de 1.

  Le résultat est renvoyé et mis dans R, qui est alloué si R=NULL.
  Suivant la valeur de code on renvoit des variantes du mot de
  k-Dyck. Attention ! la taille de R, fonction de n et k, varie avec
  code (voir ci-dessous).

    code    taille  résultat
  --------------------------------------------------------------------
  DYCK_BINOM n      mot binaire ayant k valeurs à 1
  DYCK_WALK  n+nk   mot ayant n valeurs k et kn valeurs 0
  DYCK_WORD  n+nk   même mot mais décalé sur un minimum (mot de k-Dyck)
  DYCK_TREE  nk+1   arbre DFS à nk+1 noeuds
  DYCK_KTREE n+nk+1 arbre (k+1)-ary à n+nk+1 noeuds dont n de deg. k+1
  --------------------------------------------------------------------

  Exemple pour n=10 et k=3:
  code=DYCK_BINOM -> 0001010010

  Mot binaire de longueur n avec k valeurs 1. On peut obtenir dans R
  un sous-ensemble alétaoire de {0,...,n-1} à k éléments avec:

    int *R=Dyck(NULL,n,k,DYCK_BINOM); // R[] = 0001010010
    for(i=j=0;i<n;i++) if(R[i]) R[j++]=i;
    REALLOC(R,j); // R[] = {3,5,8}

  Exemple pour n=5 et k=1:
  code=DYCK_WALK -> 0101001011
                                            3   4           3   4
                       /\/\                / \ / \           \ /
                    /\/    \/\        1   2   2   2   5     1 2 5
  code=DYCK_WORD -> 1011010010       / \ /         \ / \     \|/
  code=DYCK_TREE -> [-1,0,0,2,2,0]  0   0           0   0     0

  L'algorithme principal, en O(kn), consiste à tirer aléatoirement n
  valeurs k et k*n valeurs 0. On tire k avec une probabilité
  proportionelle au nombre de valeurs k restant à tirer sur le nombre
  total de valeurs restant à tirer. C'est un tirage aléatoire
  uniforme.

  L'arbre DYCK_TREE est construit de sorte que le mot de Dyck forme le
  parcours DFS de l'arbre: 1 on descend le long d'une arête, et 0 on
  en revient. NB: Si k>1, on fait comme si on avait k pas de 1. Les
  propriétés de cet arbre sont nombreuses. Par exemple:
   - R[0] = -1, car 0 est la racine.
   - nk = dernière feuille de l'arbre, R[nk] est donc sont père
   - si u-R[u]>1 alors u démarre une nouvelle branche

  L'arbre (k+1)-ary DYCK_KTREE est obtenu similairement par un DFS
  mais modifé comme suit: on pose d'abord tous les fils avant la
  récursion. Voici quelques exemples.

  Exemple pour n=2 et k=2: arbre ternaire à 2 sommets internes

                         /\           4 5 6
                      /\/  \           \|/
                     /      \         1 2 3
  code=DYCK_WORD  -> 2 02 000          \|/
  code=DYCK_KTREE -> [-1,0,0,0,2,2,2]   0

  Exemple pour n=3 et k=1: arbre binaire à 3 sommets internes
  code=DYCK_WORD  -> 110100
  code=DYCK_KTREE -> [-1,0,0,1,1,4,4]

        5   6
         \ /
      3   4
       \ /
        1   2
         \ /
          0

  Exemple pour n=3 et k=2: arbre ternaire à 3 sommets internes
  code=DYCK_WORD  -> 202200000
  code=DYCK_KTREE -> [-1,0,0,0,2,2,2,4,4,4]

      7 8 9
       \|/
        4 5 6
         \|/
        1 2 3
         \|/
          0

  Pour construire l'arbre (k+1)-ary (DYCK_KTREE) on procède selon un
  DFS modifié (on pose les fils avant la récursion), en lisant
  succéssivement les n+kn valeurs du mot de k-Dyck. Plus précisément,
  depuis le sommet courant u: si on lit k, on ajoute k+1 fils à u, le
  nouveau sommet courant devenant le 1er fils de u. Si on lit 0, on
  remonte les ancêtres de u jusqu'à trouver un ancêtre v dont le fils
  f menant à u ne soit pas le dernier fils (le (k+1)-ième). Le nouveau
  sommet courant est alors f+1. Pour déterminer si f est le dernier
  fils (ou pas) il suffit de tester si f%(k+1)=0 ou pas.
*/
{
  int const m=n+k*n; // longueur du mot de Dyck
  int *B; // mot de Dyck
  int i,r,s,t;

  if(R==NULL){
    int size = (int[]){
        [DYCK_BINOM] = n,
        [DYCK_WALK] = m,
        [DYCK_WORD] = m,
        [DYCK_TREE] = m-n+1,
        [DYCK_KTREE] = m+1,
      }[code];
    ALLOC(R,size);
  }
  if((code==DYCK_BINOM)||(code==DYCK_WALK)) B=R;
  else ALLOC(B,m);

  /* DYCK_BINOM: on construit B contenant n-k valeurs 0 et k valeurs
   * 1. DYCK_WALK: on construit B contenant m-n valeurs 0 et n valeurs
   * k, commun à DYCK_WORD, DYCK_TREE et DYCK_KTREE.
   */

  // r = valeurs à écrire (1 ou k)
  // s = nombre total de valeurs à écrire dans B
  // t = nombre de valeurs r à tirer parmi les s

  if(code==DYCK_BINOM) r=1, s=n, t=k;
  else                 r=k, s=m, t=n;

  for(i=0;s>0;s--,i++){ // pour chaque case de B
    if(randomu(s)<t) B[i]=r,t--; // B[i] = r avec proba t/s
    else B[i]=0;
  }
  if((code==DYCK_BINOM)||(code==DYCK_WALK)) return R; // NB: ici R=B

  // cherche la position r dans B de la hauteur minimum
  // commun à DYCK_WORD, DYCK_TREE et DYCK_KTREE

  r=-1;
  int h=0;

  for(i=s=0;i<m;i++){
    s += B[i]? k : -1; // s=hauteur courante = +k ou -1
    if(s<h) h=s,r=i;   // h=hauteur minimum
  }
  r=(r+1)%m; // r = position recherchée

  // DYCK_WORD: décale le mot de B et le met dans R
  if(code==DYCK_WORD){
    for(i=0;i<m;i++) R[i]=B[(i+r)%m];
    goto fin_dyck;
  }

  // DYCK_TREE: décale et construit un arbre DFS, R[v]=parent du sommet v
  // Si k>1, on fait comme si on avait k pas de 1
  if(code==DYCK_TREE){
    int u=0; // u=dernier sommet visité (=racine)
    int v=1; // v=prochain sommet à visiter (=sommet 1)
    R[0]=-1; // père de la racine

    for(i=0;i<m;i++) // parcourt toutes les valeurs de B
      if(B[t=(i+r)%m])
        while(B[t]){ // tantque c'est > 0, on monte
          R[v]=u; // père de v=dernier sommet visité
          u=v++; // met à jour le dernier sommet visité
          B[t]--;
        }
      else u=R[u]; // si c'est un 0, on descend
    goto fin_dyck;
  }

  // DYCK_KTREE: on a n nœuds internes de degré k+1
  if(code==DYCK_KTREE){
    int u=0,s=1; // u=sommet courant, indexe dans R
    R[0]=-1;     // père de la racine
    for(i=0;i<m;i++) // parcourt toutes les valeurs de B
      if(B[(i+r)%m]){
        for(t=0;t<=k;t++) R[s++]=u; // si on lit k, on pose k+1 fils
        u=s-t; // le nouveau sommet courant est le 1er fils = s-k-1=s-t
      }
      else{
        while(u%(k+1)==0) u=R[u]; // si on lit 0, on remonte tous les derniers fils
        u++; // le nouveau sommet courant est u+1
      }
    goto fin_dyck;
  }

 fin_dyck:
  free(B);
  return R;
}
