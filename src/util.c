#include "util.h"


static int const * T_for_fcmp; // tableau global pour les comparaisons


extern inline int iceil(int x, int y);


int gsub(string s, cstring t, cstring r)
/*
  Remplace, dans la chaîne s, toutes les occurences de t par r et
  renvoie le nombre de remplacements. La chaîne s est modifiée
  directement. Il est nécessaire que s ait suffisamment de place.
*/
{
  int const lr=strlen(r), lt=strlen(t), d=lt-lr;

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


extern inline int lg(unsigned long n);


int pgcd(int a, int b)
/*
  Renvoie le plus grand commun diviseur de a et b. NB: a et b premier
  entre eux ssi |pgcd(a,b)|=1.
*/
{
  while(a!=0){ int c=a; a=b%a; b=c; }
  return b;
}


/*****************************************************

      Fonctions de comparaisons pour les tris

  Attention ! return x-y; ne marche pas toujours, même pour comparer
  des entiers. Par exemple, x=INT_MAX et y=INT_MIN provoque un
  dépassement avec x-y. Il est préférable d'utiliser return (x>y) -
  (x<y); qui marche toujours. Pour les double/float, (int)(x-y) ne
  marche pas si x,y ∈ [-1,+1].

*****************************************************/

int fcmp_int(int const *P, int const *Q)
/* Compare deux entiers, pour qsort(). */
{
  int p=*P, q=*Q;
  return (p>q) - (p<q);
}

int fcmp_int_inv(int const *P, int const *Q)
/* Comme fcmp_int(), mais dans l'ordre inverse. */
{
  return fcmp_int(Q,P);
}

int fcmp_double(double const *P, double const *Q)
/* Compare deux doubles, pour qsort(). */
{
  double p=*P, q=*Q;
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

int fcmp_profile(int *const *P, int *const *Q)
/*
  Compare deux profils, pour qsort(). Les profils de plus grande
  longueur sont classés avant les plus courts, ceux-ci étant plus
  discriminants.
*/
{
  int *A=*P, *B=*Q;

  if(*A>*B) return -1; // si longueur(A)>longueur(B), alors A<B
  if(*A<*B) return 1; // si longueur(A)<longueur(B), alors A>B
  /* ici, profils de même longueur n=A[0] */

  int n=*A; // surtout ne pas utiliser A[1]

  for(int u=2;u<n;u++){
    if(A[u]<B[u]) return -1;
    if(A[u]>B[u]) return 1;
  }

  return 0;
}

int fcmp_graphid(graph *const *P, graph *const *Q)
/*
  Compare les identifiants de deux graphes. Sert pour qsort() et
  bsearch(). Ici, P et Q sont des pointeurs de (graph*).
*/
{
  int const p=(*P)->id, q=(*Q)->id;
  return (p>q) - (p<q);
}

int fcmp_stretch(triplet const *P, triplet const *Q)
/*
  Compare les ratios P.x/P.y et Q.x/Q.y, dans le cas de ratios
  irréductibles. Sert pour routing_test().
*/
{
  int const p=P->x*Q->y;
  int const q=P->y*Q->x;
  return (p>q) - (p<q);
}

int fcmp_tabint(int const *P, int const *Q)
/*
  Compare T[*P] avec T[*Q] où T est un tableau d'entiers qui doit être
  initialisé lors d'un premier appel avec fcmp_tabint(NULL,T).
  Attention ! les valeurs du tableau initial à trier (*P et *Q) doivent
  être des indices dans T, donc dans [0,|T|[.
*/
{
  if(P==NULL){ T_for_fcmp=Q; return 0; } // fixe le tableau T
  int const p=T_for_fcmp[*P];
  int const q=T_for_fcmp[*Q];
  return (p>q) - (p<q);
}

int fcmp_tabinteq(int const *P, int const *Q)
/*
  Comme fcmp_tabint(P,Q) sauf qu'en cas d'égalité (soit si *P==*Q) on
  renvoie la comparaison entre *P et *Q et non 0. Donc le tri
  s'effectue d'abord selon T[], puis selon les indices de T en cas
  d'égalité.
*/
{
  if(P==NULL){ T_for_fcmp=Q; return 0; } // fixe le tableau T
  int p=*P, q=*Q;
  if(T_for_fcmp[p]==T_for_fcmp[q]) return p-q;
  return T_for_fcmp[p]<T_for_fcmp[q] ? -1 : 1;
}

int fcmp_edge(edge const *e1, edge const *e2)
/* Comparaison du poids de deux arêtes pour qsort(). */
{
  double const x = e1->w;
  double const y = e2->w;
  return (x>y) - (x<y);
}

int fcmp_angle(double const *P, double const *Q)
/* Compare deux angles <XP,YP> et <XQ,YQ> pour qsort2(). */
{
  double const p=angle(P[0],P[1]);
  double const q=angle(Q[0],Q[1]);
  return (p>q) - (p<q);
}


void qsort2(void* T1, int w1, void* T2, int w2, int n, int (*fcmp)(void const*, void const*))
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
  if(T==NULL) FatalError(3); /* si problème mémoire */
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

/*****************************************************

      Fin fonctions de comparaison et tri

*****************************************************/


int graphical(int const* S, int k)
/*
  Vérifie si la suite S = (n_0,d_0, n_1,d_1, ..., n_{k-1},d_{k-1})
  constituée de k couples est graphique ou pas, c'est-à-dire s'il
  existe au moins un graphe simple ayant exactement n_i sommets de
  degré d_i. On renvoie une valeur <0 si la séquence n'est pas
  graphique, et sinon on renvoie n = ∑_i n_i, c'est-à-dire le nombre
  de sommets du graphe. Les n_i et d_i de S sont quelconques. En
  particuliers les d_i ne sont pas forcément triés et différents.
  L'algorithme utilisé est en O(SORT(n,k))=O(k*log(k)).

  L'algorithme est basé sur le test d'Erdős and Gallai (1960) (voir
  aussi [Skiena08, p. 464]) qui ont prouvé qu'une suite d'entiers
  positifs (t_1,...,t_n) triée dans l'ordre décroissant est graphique
  ssi la somme est paire et la suite vérifie la propriété suivante
  pour chaque r=1..n-1:

  (1) ∑_{i=1}^r t_i <= r*(r-1) + ∑_{i=r+1}^n min{r,t_i}

  Attention! ici t_i est le degré du sommet i-1. Cette propriété se
  généralise aux graphes orientés. Tripathi et Vijay (2003) on montré
  qu'il suffit de vérifier (1) pour les valeurs de r=1..n-1 telles que
  t_r > t_{r+1}, c'est-à-dire lorsque les t_i changent (voir
  [DF05]). On pourrait aussi se contenter de vérifier (1) pour les
  valeurs de r=1..R avec R = max{ r<n : t_r >= r }, mais on ne va pas
  vraiment utiliser R. (NB: R pourrait ne pas être défini si
  t_1=0. Mais dans ce cas la suite est graphique, puisque t_i=0 pour
  tous les i. On ne se servira pas de R.)

  Par exemple,

  i | 0 1   |t1|t2 t3 t4|      i | 0 1 2    |t1 t2|t3 t4 t5 t6|t7 t8|
  --+----   -------------   ou --+-------   -------------------------
  n | 1 3   |3 |1  1  1 |      n | 2 4 2    |4  4 |2  2  2  2 |1  1 |
  d | 3 1   r=1, car t1>t2     d | 4 2 1    r=2 et 6, car t2>t3 et t6>t7

  Dans un premier temps on calcule à partir de S les tableaux n[i] et
  d[i] de sorte que les d[i] soient strictement décroissant. Donc
  d[i]>d[i+1] et n[i] est le nombre total de sommets de degré d[i]. Il
  faut faire un tri puis regrouper les termes égaux. On met à jour k
  de sorte qu'il corresponde au nombre de degrés différents. Il suffit
  alors de tester (1) pour r = n[0], n[0]+n[1], ..., n[0]+...+n_[k-2],
  car t_{n[0]+...+n[j]} > t_{n[0]+...+n_[j+1]} pour tout j=0..k-2.

  Si on note r_j = n[0] +...+ n[j], il faut donc vérifier (1)
  seulement pour les valeurs de r suivantes: r_0, r_1,..., r_{k-2},
  soit les valeurs r_j pour j=0..k-2. On remarque que les n[j] degrés
  t_{r_j},...,t_{r_{j+1}-1} sont tous égaux à d[j]. Donc, en découpant
  les deux sommes de l'équation (1) en blocks de n[j] sommets
  consécutifs de même degré, on obtient:

  S1 = ∑_{i=1}^r_j t_i = ∑_{i=0}^j n[j]*d[j]   et
  S2 = ∑_{i=r_j+1}^n min{r_j,t_i} = ∑_{i=j+1}^k n[i]*min{r_j,d[i]}.

  L'équation (1) se réécrit donc, pour chaque j=0..k-2: S1 <= P + S2
  où P = r_j*(r_j-1), ou encore:

  (2) ∑_{i=0}^j n[j]*d[j] <= r_j*(r_j-1) + ∑_{i=j+1}^k n[i]*min{r_j,d[i]}

  Soit m = ∑_i n_i*d_i. On remarque aussi que l'équation (1) ou (2)
  est trivialement vraie dès que r*(r-1)>=m (ou r_j*(r_j-1)>=m) car le
  terme de gauche est toujours <= m. On s'arrête donc lorsque
  r>=(1+√(4m+1))/2. C'est important pour éviter de faire un produit
  r*(r-1) qui peut être très grand par rapport à m et dépasser la
  capacité des entiers (et produire un faux négatif). Par exemple pour
  k=1, n[0]=10^6 et d[0]=3 (un graphe cubic d'1 million de sommets),
  on a m = 3,000,000 et r*(r-1) ≃ 10^12 ...

*/
{
  if((S==NULL)||(k<=0)) return -1;

  int i,j,m,v;
  for(i=0;i<2*k;i++)
    if(S[i]<0) return -1; /* une valeur <0 => pas graphique */

  /* range les valeurs de S dans n[i] et d[i] */
  NALLOCZ(int,n,k,S[2*_i]);   /* n[0] ... n[k-1]: les n_i */
  NALLOCZ(int,d,k,S[2*_i+1]); /* d[0] ... d[k-1]: les d_i */
  QSORT2(d,n,k,fcmp_int_inv); /* trie les valeurs par ordre décroissant */

  DEBUG(
        PRINT(k);
        PRINTT(n,k);
        PRINTT(d,k);
        );

  /* fusionne les valeurs de d_i identiques pour avoir une séquence
     strictement décroissante */
  for(j=0,i=1;i<k;i++) // i=indice de lecture, j=indice d'écriture
    if(d[i]==d[j]) n[j]+=n[i];
    else j++,n[j]=n[i],d[j]=d[i];
  // ici on a écrit j+1 valeurs dans n[] et d[]
  k=j+1; // réajuste k, il n'a pas pu augmenter (même si k=1)

  DEBUG(
        PRINT(k);
        PRINTT(n,k);
        PRINTT(d,k);
        );

  m=0; // m = somme des degrés des sommets = ∑_i n_i*d_i
  v=0; // v = valeur retournée = nombre total de sommets = ∑_i n_i

  for(i=0;i<k;i++){
    m += n[i]*d[i];
    v += n[i];
  }

  if(m&1) v=-1; /* somme de degré impaire => pas graphique */
  else{ /* somme des degrés paire */
    /* on doit vérifier, pour chaque j=0..k-2, que: S1 <= P + S2 */
    int rj=0; // rj = ∑_{i=0}^j n[i]
    int S1=0; // S1 = ∑_{i=0}^j n[i]*d[i]
    int S2,P; // S2 = ∑_{i=j+1}^k n[i]*min{r_j,d[i]}, P = r_j*(r_j-1)
    int const rmax=ceil( (1+sqrt(4*((double)m)+1))/2 ); // r>=rmax => r(r-1)>=m
    int const k1=k-1;

    for(j=0;j<k1;j++){ // étape j=0..k-2
      rj += n[j]; if(rj>=rmax) break; // => r_j*(r_j-1)>=m => équation vraie
      S1 += n[j]*d[j]; P=rj*(rj-1); if(S1<=P) continue; // S1<=P => équation vraie
      for(S2=0,i=j+1;i<k;i++) S2 += n[i]*min(rj,d[i]); // calcule S2
      if(S1>P+S2){ v=-1; break; } // équation fausse
    }
  }

  free(n);
  free(d);
  return v;
}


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

  /* ici on a calculé b, le meilleur a */

  e=exp(b);
  p=(int)exp(b/t); // nombre de paires
  if(T==NULL) ALLOC(T,2*p+1);
  T[0]=2*p; // taille du tableau

  /* écrit la distribution dans T */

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
