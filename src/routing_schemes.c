/***********************************

       ROUTINES POUR LES
        ROUTING SCHEMES

***********************************/

#include "routing_schemes.h"
#include "settings.h"
#include "cli.h"
#include "graph_adjacency.h"


routing_scenario SCENARIO;


void RS_Start(cstring nom, cstring type, graph* G)
/*
  Partie commune à tous les schémas de routage.
  - nom: est le nom du schéma
  - type: sa catégorie (name-independent ...)
  - G: le graphe sur lequel le schéma doit être appliqué
*/
{
  printf("\nROUTING SCHEME\n");
  BARRE();
  printf("- name: %s\n",nom);
  printf("- type: %s\n",type);
  printf("- command: %s\n",MakeCMD(NULL,0,CLI.argc)); // ne pas libérer ce pointeur
  printf("- date: %s\n",DateHeure());
  printf("- seed: %u\n",SETT.seed);
  printf("- time for loading/generating the graph: %s\n",TopChrono(1));
  if(nb_edges(G)<1) FatalError(36); // il faut au moins 1 arête
  param_dfs *X=dfs(G,0,NULL);
  int c=X->nc;
  free_param_dfs(X);
  if(c!=1) FatalError(11); // il doit être connexe
  printf("- checking connectivity: Ok (%s)\n",TopChrono(1));
  int *R=SortGraph(SETT.GF,1);
  printf("- checking graph type: simple and undirected (%s)\n",TopChrono(1));
  printf("- #nodes: %i\n",G->n);
  printf("- #edges: %i\n",G->m); // G->m est a jour
  printf("- average degree: %.2lf\n",(double)(G->m<<1)/(double)G->n);
  if(!R[6]) FatalError(31); /* le graphe doit être simple */
  cstring s;
  char t[128];
  s="?";
  if(SETT.hash==H_MIX)     s="mix";
  if(SETT.hash==H_PRIME)   s="prime";
  if(SETT.hash==H_SHUFFLE) s="shuffle";
  if(SETT.hash==H_MOD)     s="mod";
  printf("- hash: %s\n",s);
  s="?";
  if(SCENARIO.mode==SC_NONE)   s="none";
  if(SCENARIO.mode==SC_ALL)    s="all";
  if(SCENARIO.mode==SC_NPAIRS) s="n pairs";
  if(SCENARIO.mode==SC_PAIR)   s="pair";
  if(SCENARIO.mode==SC_EDGES)  s="edges";
  if(SCENARIO.mode==SC_ONE)    s="one-to-all";
  if(SCENARIO.mode==SC_UV)     s="u->v";
  if(SCENARIO.mode==SC_UNTIL){ sprintf(t,"until stretch ≥ %g",SCENARIO.stretch);s=t;}
  printf("- scenario: %s\n",s);
}


int nca_bfs(int u, int v, param_bfs const *X)
/*
  Calcule le plus petit ancêtre commun entre u et v dans l'arbre donné
  par le bfs X. Si la forêt n'est pas connexe, alors on renvoie -1.

  Algorithme (de complexité dist(u,v)): on remonte d'abord le sommet
  le plus profond. Lorsque les deux sommets sont à la même profondeur
  on teste si c'est les mêmes et si oui on a trouver le nca, ou alors
  on les remontes tous les deux.
*/
{
  if(X->D[u]<X->D[v]) SWAP(u,v);

  /* ici u est plus profond que v (ou à même profondeur) */
  while(X->D[u]!=X->D[v]) u=X->P[u];

  /* ici u et v sont à la même profondeur */
  while(u!=v) u=X->P[u],v=X->P[v];

  return u;
}

static inline int dist_nca(int u, int v, int w, int const* D)
/*
  Calcule la distance de u à v dans un arbre via leur ancêtre commun
  w, en entré on doit avoir que D[u] est la distance de u à la racine
  de l'arbre. Par rapport à dist_bfs() il est nécessaire ici que w
  soit déterminé, en particulier que u et v soit dans le même arbre.
*/
{ return D[u] + D[v] - (D[w]<<1); }

static inline int dist_bfs(int u, int v, param_bfs const *X)
/*
  Calcule la distance de u à v dans l'arbre (en fait la forêt) donné
  par le bfs X. Si les sommets sont dans des composantes connexes
  différentes, alors on renvoie -1. C'est basé sur le calcule du plus
  petit ancêtre commun.
*/
{
  int w=nca_bfs(u,v,X);
  if(w<0) return -1;
  return dist_nca(u,v,w,X->D);
}


table *new_table(int n){
/*
  Crée un objet de type table où les champs sont initialisés à leur
  valeurs par défaut, les pointeurs étant initialisés à NULL. Si n>0,
  alors les pointeurs (->node et ->dist) de taille n sont alloués, et
  le champ ->n est initialisé à n.
*/
  NALLOC(table,X,1);
  X->n=0;
  X->node=NULL;
  X->dist=NULL;
  X->radius=-1;
  X->vpd=-1;

  if(n>0){
    X->n=n;
    ALLOC(X->node,n);
    ALLOC(X->dist,n);
  }

  return X;
}

void free_table(table *X){
  if(X==NULL) return;
  free(X->node);
  free(X->dist);
  free(X);
  return;
}


void free_rs_cluster_tables(rs_cluster_tables *X)
/*
  Libère les tables créées par rs_cluster().
*/
{
  if(X==NULL) return;
  int u;
  for(u=0;u<X->n;u++){
    free_table(X->B[u]);
    free_table(X->S[u]);
    free_table(X->R[u]);
    free_table(X->W[u]);
  }
  free(X->B);
  free(X->S);
  free(X->R);
  free(X->W);
  free(X->H);
  free(X->C);
  free(X);
  return;
}


int fcmp_contigue(void const *P, void const *Q)
/*
  Compare les champs .v d'une structure "contigue" (pour AGMNT).
*/
{
  int const p=(*(contigue*)P).v;
  int const q=(*(contigue*)Q).v;
  return (p>q) - (p<q);
}


void free_rs_dcr_tables(rs_dcr_tables *X)
/*
  Libère les tables créées par rs_dcr().  On a pas besoin de libérer
  les pointeurs de X->dist, car ce sont ceux de X->S->D.
*/
{
  if(X==NULL) return;
  int u;
  for(u=0;u<X->n;u++){
    free_table(X->B[u]);
    free_table(X->W[u]);
    free_param_bfs(X->S[u]); // libère aussi X->dist[u]
  }
  free(X->B);
  free(X->W);
  free(X->S);
  free(X->H);
  free(X->C);
  free(X->dist);
  FREE2(X->CONT,X->n); // pour AGMNT
  free(X->F); // pour AGMNT
  free(X);
  return;
}


void free_rs_tzrplg_tables(rs_tzrplg_tables *X)
/*
  Libère les tables créees par rs_cluster().
*/
{
  if(X==NULL) return;
  int u;
  for(u=0;u<X->n;u++){
    free_table(X->B[u]);
    free_table(X->L[u]);
  }
  free(X->B);
  free(X->L);
  free(X);
  return;
}


void free_rs_bc_tables(rs_bc_tables *X)
/*
  Libère les tables créees par rs_bc().
*/
{
  if(X==NULL) return;
  int u;
  for(u=0;u<X->nbfs;u++)
    free_param_bfs(X->L[u]); // libère X->Lu et aussi X->dist

  free(X->L);
  free(X->Lu);
  free(X->dist);

  free(X);
  return;
}


void free_rs_hdlbr_tables(rs_hdlbr_tables *X)
/*
  Libère les tables créees par rs_hdlbr().
*/
{
  if(X==NULL) return;
  int u;
  for(u=0;u<X->n;u++){
    free_table(X->B[u]);
    free_table(X->L[u]);
  }
  free(X->B);
  free(X->L);
  free(X->Core);
  free(X->H);

  free(X);
  return;
}


/* Donne l'écart type calculé à partir de la somme s1 et de la somme
   s2 du carré de n valeurs. Si n<=0, alors on retourne NaN. On
   utilise la formule écart_type(X) := sqrt(E(X^2)-E(X)^2). Attention
   d'utiliser (s1/n)*(s1/n) plutôt que (s1*s1)/(n*n) à cause du
   dépassement arithmétique du type int de n*n. NB: nan(NULL) provoque
   un warning sur certains systèmes.
*/
#define ECARTYPE(s1,s2,n) ((n>0)?sqrt(s2/(double)n-(s1/(double)n)*(s1/(double)n)):nan("NaN"))

/* Affiche le min/max, la moyenne et l'écart type d'un tableau
   d'entiers vérifiant une certaine condition. Si la condition n'est
   jamais vérifiée (moyenne sur aucun terme), alors les min/max et la
   moyenne sont évalués à 0, et on ajoute le texte "(undefined)". Le
   term et la condition peuvent dépendre d'un indice _i. Si str
   commence par "- ", alors les tirets "- " ne sont pas affichés (pour
   être cohérent avec PrintDistribution()).

   Ex:  MINMAXMOY(T[_i],n,T[_i]>0,"size of T");

   Calcule la moyenne des termes T[_i] tq T[_i]>0 pour i=0..n-1, le
   texte sert pour l'affichage.
*/
#define MINMAXMOY(term,n,condition,str)                                 \
  do{                                                                   \
    int _i,_m0,_m1,_cpt,_t,_b;long _sum=0L,_sum2=0L;cstring _r="- ";    \
    for(_i=_cpt=0;_i<(n);_i++)                                          \
      if(condition){                                                    \
        _t=term; _sum += _t; _sum2 += _t*_t;                            \
        if(_cpt) _m0=min(_m0,_t), _m1=max(_m1,_t);                      \
        else _m0=_m1=_t;                                                \
        _cpt++;                                                         \
      }                                                                 \
    if(_cpt==0) _m0=_m1=0;                                              \
    double _avg=_cpt?(double)_sum/(double)_cpt:0;                       \
    if(strncmp(str,_r,2)) _b=0; else _b=2,_r="";                        \
    printf("%sminimum %s: %i%s\n",_r,(string)str+_b,_m0,_cpt?"":" (undefined)"); \
    printf("%smaximum %s: %i%s\n",_r,(string)str+_b,_m1,_cpt?"":" (undefined)"); \
    printf("%saverage %s: %.2lf",_r,(string)str+_b,_avg);               \
    if(_cpt) printf(" ± %.2lf (%li/%i)\n",ECARTYPE(_sum,_sum2,_cpt),_sum,_cpt); \
    else printf(" (undefined)\n");                                      \
  }while(0)


/* Calcule puis affiche la fréquence, le min et le max d'un tableau
   d'entiers.

   Ex: FREQMINMAX(F,k,T,n,"size of T");

   Calcule dans F la fréquence des éléments du tableau T à n éléments,
   les valeurs de T étant des entiers de [0,k[. Attention ! le tableau
   F est alloué et initialisé par la macro, et c'est la macro qui
   détermine k qui doit être une variable. Le texte sert pour
   l'affichage. S'il commence par "- ", alors le tiret "- " n'est pas
   affiché (pour être cohérent avec MINMAXMOY() et
   PrintDistribution()).
*/
#define FREQMINMAX(F,k,T,n,str)                                         \
  do{                                                                   \
    int _u,_v,_i,_b;cstring _r="- ";                                    \
    F=SortInt(T,NULL,(n),0,&k,SORT_FREQv);                              \
    for(_u=_v=F[_i=0];_i<k;_i++) _u=min(_u,F[_i]), _v=max(_v,F[_i]);    \
    if(strncmp(str,_r,2)) _b=0; else _b=2,_r="";                        \
    printf("%sbalance ratio of the frequency %s: %.0lf%% (ceil{n/k}=%i max=%i min=%i)\n", \
           _r,(string)str+_b,100.0*_u/(double)_v,iceil((n),k),_v,_u);   \
  }while(0)


#define STR_DISTRIB "▪" /* caractère pour affichage des distributions */
#define LEN_DISTRIB (60.0) /* longueur max pour l'affichage des distributions */
#define RULING(x) ruling(STR_DISTRIB,min((int)(LEN_DISTRIB*x),(int)LEN_DISTRIB-5))


void PrintDistribution(int const* Z, int n, int r, cstring message)
/*
  Affiche la distribution des valeurs entières contenues dans le
  tableau Z (de taille n>0) selon r>0 intervalles et avec le message
  m. Les intervalles consécutifs nuls sont regroupés. Donc le nombre
  d'intervalles affichés peut être < r. Si r<0, alors on affiche
  toutes les valeurs (de fréquence non nulle) plutôt que des
  intervalles. En plus de la distribution, on affiche la valeur min,
  max et la moyenne avec l'écart type, sauf si r=-2. Si message
  commence par "- " alors le tiret n'est pas affiché.

  Exemple avec r=10 et m="routing table size":

  - routing table size distribution: 10 ranges
    [339,381[   01% ▪ [× 168]
    [381,423[   08% ▪▪▪▪ [× 698]
    [423,465[   15% ▪▪▪▪▪▪▪▪▪ [× 1282]
    [465,507[   57% ▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪ [× 4848]
    [507,549[   11% ▪▪▪▪▪▪ [× 975]
    [549,591[   02% ▪ [× 230]
    [591,633[   02% ▪ [× 182]
    [633,675[   00%  [× 18]
    [675,717[   00%  [× 4]
    [717,752[   00%  [× 1]
  - minimum routing table size: 339
  - maximum routing table size: 751
  - average routing table size: 481.48 ± 13.84 (4047360/8406)
*/
{
  if((n<=0)||(Z==NULL)){ printf("- empty distribution\n"); return; }
  int i,j,k,m0,m1; /* calcule m0=min_i{Z[i]} et m1=max_i{Z[i]} */
  int const b0=(r==-2);
  int const b1=(r<0);
  if(b1) r=n;

  m0=m1=Z[0];
  for(i=1;i<n;i++) m0=min(m0,Z[i]),m1=max(m1,Z[i]);
  int d=(++m1)-m0; /* d=|[m0,m1[| = plage des valeurs de Z, d>=1 */
  r=min(r,d); /* r=nombre d'intervalles maximum, ne peut dépasser d */
  d=iceil(d,r); /* d=ceil(d/r)=taille des intervalles sauf le dernier
                   qui est plus court. NB: d>=1 car d>=r>=1 */

  /* calcule la distribution F de Z */

  NALLOCZ(int,F,r,0); /* initialise F */
  for(i=0;i<n;i++) F[(Z[i]-m0)/d]++; /* compte les valeurs de chaque intervalle */
  for(i=k=0;i<r;k++,i=j){ /* k=nombre d'intervalles (ou valeurs) qui vont être affichés */
    j=i+1;
    if(F[i]==0){
      while((j<r)&&(F[j]==0)) j++; /* j=prochain intervalle */
      if(j==r) break;
    }
  }
  int b3=2;
  cstring tiret="- ";
  if(strncmp(message,tiret,2)) b3=0; else tiret=""; // *tiret=0 -> Bus error: 10
  printf("%s%s distribution: %i %s%s\n",
         tiret,message+b3,k,b1?"value":"range",PLURIEL(k));

  /* affichage des intervalles (ou valeurs) de F, éventuellement en
     fusionnant les intervalles vides consécutifs */

  double x;
  for(i=0;i<r;){
    j=i+1;
    if(F[i]==0){
      while((j<r)&&(F[j]==0)) j++; /* j=prochain intervalle */
      if(j==r) break;
    }
    x=(double)F[i]/(double)n;
    if(b1){ if(F[i]) printf("  %i: \t",m0+i*d); }
    else printf("  [%i,%i[ \t",m0+i*d,min(m0+j*d,m1));
    printf("%02i%% ",(int)(100*x));
    RULING(x);
    printf(" [× %i]\n",F[i]);
    i=j; /* ici j>=i+1 */
  }
  free(F); /* ne sert plus à rien */
  if(b0) return;

  /* affichage min/max/moy écart type pour Z */
  MINMAXMOY(Z[_i],n,1,message);
  return;
}


/*
  Calcul rapide d'un hash sur 32-bits, d'après Bob Jenkins (2006),
  disponible ici: http://burtleburtle.net/bob/c/lookup3.c
*/
#define rot(x,k) (((x)<<(k)) | ((x)>>(32-(k))))
#define mix(a,b,c)              \
  do{                           \
    c ^= b; c -= rot(b,14);     \
    a ^= c; a -= rot(c,11);     \
    b ^= a; b -= rot(a,25);     \
    c ^= b; c -= rot(b,16);     \
    a ^= c; a -= rot(c,4);      \
    b ^= a; b -= rot(a,14);     \
    c ^= b; c -= rot(b,24);     \
  }while(0)


int hash_mix(int u)
/*
  Renvoie un entier h(u) positif (sur 31 bits donc) basé sur le
  mélange de deux constantes entières aléatoires A et B de 32 bits. Si
  u<0, alors les constantes A,B sont initialisées et on renvoie -1.
*/
{
  static unsigned A,B;

  if(u<0){
    A=random();
    B=random();
    return -1;
  }

  unsigned a=A,b=B,c=u; // NB: a et b sont modifiées
  mix(a,b,c);

  return c>>1; // valeurs sur 31 bits, toujours positive
}


int hash_prime(int u)
/*
  Renvoie un entier h(u) de [0,p[ où p=2^31-1=0x7FFFFFFF est un nombre
  premier (on pourrait aussi utiliser 2^61-1 qui est premier). Il faut
  0<=u<=p. Si u<0, alors les constantes A,B (qui accélèrent les
  calculs) sont initialisées et on renvoie -1.  On prend la fonction
  de hashage de Carter & Wegman (1978) avec h(u)=(A*u+B) mod p (puis
  h(u)%k) où A,B sont dans [0,p[ et A impair. Il est important de
  faire les calculs en "unsigned long" car la valeur A*x+B dépasse 32
  bits en général. Sinon, le calcul de (A*x+B)%p est erroné (s'il est
  réalisé en 32 bits).
*/
{
  static long unsigned const p=0x7FFFFFFF;
  static long unsigned A,B;
  long unsigned const x=u;

  if(u<0){
    A=1L+randomu(p);
    A|=1L; // force A à être impair
    B=randomu(p);
    return -1;
  }

  return (A*x+B)%p; // en principe, le modulo ne sert à rien
}


int hash_shuffle(int u, int n)
/*
  Calcule un entier p(u) de [0,n[ qui est une permutation
  p:[0,n[->[0,n[ basée sur deux constantes aléatoires R1,R2 de
  [0,n[. Le temps de calcul est d'environ (logn)/2. Si u<0, alors les
  constantes R1,R2,K,N0,N1 (qui accélèrent les calculs) sont
  initialisées et on renvoie -1. Cette permutation est basée sur deux
  "shuffles" qui sont les permutations P0 et P1 suivantes:

    P0(u)=(u>>1)+((u&1)==0)*N0; // avec N0=floor(n/2)
    P1(u)=(u>>1)+((u&1)==1)*N1; // avec N1=ceil(n/2)

  Pour n=10, la permutation P0(u) donne: 0-5-1-6-2-7-3-8-4-9. Donc on
  écrit 0,1,2,... aux positions paires 0,2,4,6,...

  Pour n=10, la permutation P1(u) donne: 5-0-6-1-7-2-8-3-9-4. Donc on
  écrit 0,1,2,... aux positions impaires 1,3,5,6,...

  On applique la permutation P0 ou P1 suivant les bits de poids faible
  de R1, en répétant cette opération K fois, où K=(logn)/2 est environ
  la moitié des bits nécessaires pour écrire n en binaire. En effet,
  on retrouve la valeur de départ après avoir effectué logn fois la
  permutation P0 ou logn fois la permutation P1.

  Enfin, on inverse le résultat (u->n-u) et on le décale de R2
  position modulo n (u->(u+R2)%n). Ainsi la permutation finale de u,
  p(u), peut valoir n'importe quelle valeur entre [0,n[.
*/
{
  /* variables globales / locales */
  static int R1=0;
  static int R2=0;
  static int N0=0;
  static int N1=0;
  static int K=0;

  if(u<0){
    R1=randomu(n); // R1 contient au moins k bits aléatoires
    R2=randomu(n); // pour le décalage final
    N0=N1=(n>>1);  // N0=floor(n/2)
    N1 += (n&1);   // N1=ceil(n/2)
    K=lg(n)/2;     // K=la moitié de floor(logn)
    return -1;
  }

  /* calcule u=p(u) */
  int i,b,r=R1;
  for(i=0;i<K;i++){
    b=(r&1); // lit un bit b de R1 et applique P0 ou P1
    u=(u>>1)+((u&1)==b)*(b?N1:N0); // u/2, u/2+N0 ou u/2+N1
    r>>=1; // supprime le bit lu
  }

  /* inverse et décalage aléatoire */
  return (n+R2-u)%n;
}


int *MakeHash(int *H, int n, int k, int M)
/*
  Calcule un hash h:[0,n[->[0,k[ avec k<=n selon la méthode M (voir la
  variable SETT.hash). Remplit et renvoie le tableau H de taille n (ou bien
  un nouveau tableau alloué si H=NULL). Si M n'est pas une valeur
  reconnue, on fait comme si M=H_MOD. On renvoie NULL si n<=0. En
  général, il faut éviter de faire un modulo (%) qui est jusqu'à 200
  fois plus lent qu'une addition entière.

  Il y a d'autres fonctions de hash très intéressantes à voir (comme
  http://burtleburtle.net/bob/hash/doobs.html). On y trouve en
  particulier, lookup3.c avec mix(a,b,c) de Bob Jenkins 2006
  http://burtleburtle.net/bob/c/lookup3.c. Il y a aussi MurmurHash2
  (2010).
*/
{
  if(n<=0) return NULL;
  if(H==NULL) ALLOC(H,n);

  int u,a;

  switch(M){

  case H_PRIME:
    hash_prime(-1); /* initialisation */
    for(u=0;u<n;u++) H[u]=hash_prime(u)%k;
    break;

  case H_SHUFFLE:
    hash_shuffle(-1,n); /* initialisation */
    for(u=0;u<n;u++) H[u]=hash_shuffle(u,n)%k;
    break;

  case H_MIX:
    hash_mix(-1); /* initialisation */
    for(u=0;u<n;u++) H[u]=hash_mix(u)%k;
    break;

  case H_MOD:
  default:
    a=randomu(k); // attention que u+a reste >=0
    for(u=0;u<n;u++) H[u]=(u+a)%k;
    break;
  }

  return H;
}


rs_cluster_tables *rs_cluster(graph* G, int k)
/*
  Calcule pour le graphe G le routing scheme cluster de paramètre
  k>0. On renvoie les tables calculées. Le stretch est toujours <=
  5. Cependant lorsque k=1 le stretch devient <= 3.

  Si bit-0 de SETT.variant=1, alors les tables B sont vides.
  Si bit-1 de SETT.variant=1, alors les tables W sont vides.
  Si bit-2 de SETT.variant=1, alors les tables B des voisins du cluster sont vides.
  Si bit-3 de SETT.variant=1, alors les tables B des voisins du cluster n'ont pas de sommets du cluster.
*/
{
  int const n=G->n;
  param_bfs *X0,*X;
  int u,v,i,j,r,t,center;
  table **S,**B,**W,**R;
  int *Z,*F;

  printf("\nCLUSTER\n");
  BARRE();

  TopChrono(1); /* reset du chrono tmp */
  TopChrono(2); /* reset du chrono total */

  /* trouve un sommet center de degré max, v=deg(center) */
  for(u=v=center=0;u<n;u++)
    if(G->d[u]>v) v=G->d[center=u];

  if((SETT.variant&2)&&(k<v+1)) FatalError(6); // paramètres incohérents
  k=min(k,v+1); /* k=taille effective du cluster=#colors */
  printf("- cluster size: %i",k);
  printf(" (ceil{√n}=%i)\n",(int)ceil(sqrt(n)));
  printf("- degree of the center: %i (id:%i)\n",v,center);

  /* construit le cluster C de taille k à partir des k-1 sommets de
     plus haut degré voisins du center */

  /* construit une table H des degrés des voisins de center */
  /* on en profite pour calculer le degré min pour optimiser SortInt() */
  u=v; /* u=futur degré min, v=deg(center) */
  NALLOCZ(int,H,v,G->d[G->L[center][_i]]); /* H[i]=degré du i-ème voisin du center */
  for(i=0;i<v;i++) u=min(u,H[i]); /* u=voisin de center de deg min */

  /* trie selon les listes des degrés H: Z[i]=indice dans H du degré de rank i */
  r=v-u+1; /* H[i] valeur dans [u,v]=[u,u+r[ */
  Z=SortInt(H,NULL,v,u,&r,SORT_INDEXi); /* H[Z[v-1]]=+grand degré parmi les v voisins du center */
  free(H); /* H ne sert plus à rien, seul Z sert encore */

  /* remplit C selon les degrés décroissant */
  NALLOC(int,C,k);
  C[0]=center; /* met le center dans C, forcément de plus haut degré */
  for(i=1;i<k;i++) C[i]=G->L[center][Z[--v]]; /* les k-1 voisins de + haut degré */
  free(Z); /* Z ne sert plus à rien */

  /* affiche un aperçu des degrés du cluster */
  printf("- cluster degree: ");
  APERCU(G->d[C[_i]],k,10,2);

  /* on trie C pour déterminer la couleur de u dans C rapidement. La
     couleur de u dans C est alors i=SetSort(C,k,1). Attention ! la
     couleur du center n'est pas forcément 0. */
  QSORT(C,k,fcmp_int);

  X0=bfs(G,center,NULL); /* calcule un BFS depuis center */
  printf("- eccentricity of the center: %i\n",X0->radius);
  printf("- time to construct the cluster with its BFS: %s\n",TopChrono(1));

  /*
    Calcule, pour chaque sommet u de C, le nombre de sommets qui ne
    sont pas dans C et qui ont u comme plus proche ancêtre. On calcule
    ensuite le maximum de ces nombres.

    On utilise un simple tableau H indiquant si un sommet a déjà été
    visité ou pas. De plus, si c'est un sommet de C, H[u] indique
    combien de sommets lui sont directement descendant. Au départ
    H[u]=1 si u est dans C, et H[u]=-1 sinon. Puis, pour chaque sommet
    u qui n'est pas déjà visité ou dans C, on marque u et on remonte
    dans l'arbre u=parent(u) jusqu'à trouver soit un sommet de l'arbre
    déjà visité ou bien un sommet de C. Pour marqué un sommet u que
    l'on visite, on pose H[u]=0. Si on tombe sur un sommet du cluster,
    on incrémente H[u]. Donc H[u]>0 si u est dans C, H[u]<0 si u n'a
    pas été visité, et H[u]==0 sinon (pas dans C mais déjà
    visité). Cet algo prend un temps O(n) car chaque arête de l'arbre
    n'est visitée qu'une seule fois.
   */
  ALLOCZ(H,n,-1);
  for(i=0;i<k;H[C[i++]]=1);
  for(u=0;u<n;u++){
    v=u;
    while(H[v]<0){ /* v n'est pas marqué */
      H[v]=0; /* on marque v */
      v=X0->P[v]; /* v=parent(v) */
    }
    if(H[v]>0) H[v]++;
    }
  j=0; /* cherche u de C avec H[u] maximum */
  for(i=1;i<k;i++) if(H[C[i]]>H[C[j]]) j=i;
  printf("- maximum number of cluster direct descendants: %i (id: %i)\n",H[C[j]],C[j]);
  free(H);

  /* efface les pères des sommets de C pour test d'appartenance rapide */
  for(i=0;i<k;i++) X0->P[C[i]]=-2; /* si -2 alors dans C */

  DEBUG(PRINTT(C,k););

  /****************************/
  /* calcule des stats / hash */
  /****************************/

  /* calcule le nombre d'arêtes intra et extra C, de voisins de C */
  TopChrono(1);
  ALLOCZ(H,n,0);
  t=r=0;
  for(i=0;i<k;i++){
    u=C[i]; // u=i-ème sommet de C
    for(j=0;j<G->d[u];j++){ /* pour chaque voisin de u */
      v=G->L[u][j]; /* v=j-ème voisin de u */
      if(X0->P[v]==-2) t++; // arête dans C
      else{ r++; H[v]=1; } // arête hors C; marque les sommets
    }
  }
  printf("- #edges inside the cluster: %i\n",t/2);
  printf("- #edges outgoing the cluster: %i\n",r);
  for(u=t=0;u<n;u++) t+=H[u];
  printf("- #neighbors of the cluster: %i\n",t);
  printf("- their average #neighbors in the cluster: %.2lf (%i/%i)\n",(double)r/(double)t,r,t);

  /* construit le hash H[u]=0..k-1 de chaque sommet u=0..n-1 */
  /* le sommet C[i] est en charge des sommets de hash i=0..k-1 */

  MakeHash(H,n,k,SETT.hash);
  FREQMINMAX(F,k,H,n,"the hash");
  DEBUG(PRINTT(H,n);PRINTT(F,k););
  printf("- time to compute stats and hash: %s\n",TopChrono(1));
  BARRE();

  /************************/
  /* calcule les tables B */
  /************************/

  /*
    Tables seulement définies pour les sommets u qui ne sont pas dans
    C. Il s'agit dans un premier temps des sommets à distance < r de u
    où r est la distance du plus proche sommet de C. Cependant, si le
    plus proche sommet est center (cela ne peut pas se produire si C
    contient le centre et tous ces voisins, en particulier si k=n), il
    convient alors de vérifier si à distance r-1 de u il n'y a pas un
    sommet de C. Si oui, il faut alors prendre r-1 et non
    r. Eventuellement tree(center) peut-être modifié. Le sommet u est
    supprimé de B[u]. Dans un second temps on ajoute tous les voisins
    de u à B[u] si |B[u]| était vide, c'est-à-dire si u était voisin
    de C. Le choix par défaut (->vpd) est le voisin de u allant vers
    le sommet de B[u] le plus proche du center (dans tree(center)).
  */

  TopChrono(1);
  ALLOCZ(B,n,NULL); /* tableau de n tables B (vides au départ) */
  X=new_param_bfs(); /* pour ne pas le faire à chaque sommet u */
  X->clean=1; /* initialisation complète de X->D, puis partielle */

  int bmax,bsum; /* stat pour les "vraie" boules */
  bmax=bsum=0;

  for(u=0;u<n;u++){ /* pour chaque sommet u du graphe */

    /* Cherche d'abord le rayon r de B[u] pour calculer ensuite plus
       rapidement B[u] avec un BFS de profondeur r. Pour cela on
       remonte dans tree(center) jusqu'à trouvé un sommet de C.
       Cependant, ce n'est pas forcément le plus proche de u. Après le
       BFS depuis u, il faut vérifier si dans la dernière couche du
       BFS on a pas un sommet de C. Si oui, on décrémente le rayon et
       on modifie tree(center) de sorte à trouver un sommet de C
       plutôt et éviter de futurs problèmes. Dans la variante "boules
       vides" on ne touche pas à l'arbre. */

    if(SETT.variant&1){ // variante "boules vides"
      if(X0->P[u]==-2) continue; // on ne fait rien si u est dans C
      B[u]=new_table(0); /* on crée une table B[u] vide, NB: B[u]->n=0 */
      B[u]->vpd=X0->P[u]; // voisin par défaut est le père de u
      continue;
    }

    t=v=u; r=-1;
    while(X0->P[v]!=-2){ /* si v pas dans C */
      v=X0->P[t=v]; /* t=v et v=parent(t) dans l'arbre X0->P */
      r++;
    }
    /* Ici:
       v=1er sommet ancêtre dans tree(center) de u qui est dans C
       t=dernier sommet de B[u] avant C (=fils de v dans tree(center))
       r=dist(u,t)=dist(u,v)-1
    */
    if(r<0) continue; /* rien à faire, on était parti d'un sommet de C */

    B[u]=new_table(0); /* on crée la table B[u] vide, NB: B[u]->n=0 */

    if(r>0){ /* ne rien faire ici si r=0 (=si u voisin de C) */
      X->hmax=r; bfs(G,u,X); /* calcule un BFS depuis u de profondeur r */
      i=B[u]->n=(X->n)-1; /* taille de B[u] sans u, si r est correct */
      if(v==center){ /* il faut vérifier si u n'a pas de sommet v dans C à distance r */
        /* on part des sommets i les plus éloignés de u, donc à distance r */
        /* NB: il y a toujours dans X->D au moins un sommet à distance < r, c'est u */
        while((X->D[X->file[i]]==r)&&(X0->P[X->file[i]]!=-2)) i--;
        if(X0->P[X->file[i]]==-2){ /* on a trouvé un sommet dans C à distance r */
          v=X->file[i]; /* v=sommet dans C le plus proche de u */
          t=X->P[v]; /* t=dernier sommet de B[u] avant C (=père de v dans le BFS de u) */
          X0->P[t]=v; /* modifie le père de t dans tree(center) pour accélérér les tests suivants */
          while(X->D[X->file[i]]==r) i--; /* on peut effacer les sommets de i+1 à X->n-1 */
          B[u]->n=i; /* la taille de B[u] est i+1 avec u, donc i sans u */
          r--; /* r=dist(u,v)-1=dist(u,t) */
        }
      }
    }

    /* Ici:
       v=le plus proche sommet de u qui est dans C
       t=dernier sommet de B[u] avant C (=fils de v dans tree(center))
       r=dist(u,t)=dist(u,v)-1>=0
       B[u]->n=(taille de boule de rayon r sans u)-1
     */

    /* pour les stats avant ajoût des voisins et optimisation */
    bmax=max(bmax,1+B[u]->n);
    bsum += (1+B[u]->n);

    if(r==0){ /* si u voisin de C, alors B[u] contient certains voisins de u mais pas u */
      B[u]->vpd=v; /* v=voisin de u dans C */
      if(SETT.variant&4){ /* alors B[u] = boule vide (sans u) */
        B[u]->n=B[u]->radius=0; // NB: B[u]->node et B[u]->dist sont à NULL par new_table(0)
        continue;
      }
      if(SETT.variant&8){ /* alors B[u] = voisins de u pas dans C */
        ALLOC(B[u]->node,G->d[u]); /* taille deg(u) pour avoir suffisamment de place */
        B[u]->n=0; // sert d'indice pour B[u]->node
        for(i=0;i<G->d[u];i++){
          v=G->L[u][i]; // v=voisin de u
          if(X0->P[v]!=-2) B[u]->node[B[u]->n++]=v; // si v pas dans C, on l'ajoute à B[u]
        }
        B[u]->radius=(B[u]->n>0); // =1 ssi au moins un sommet dans B[u]
        REALLOC(B[u]->node,B[u]->n); // redimensionne B[u]
      }
      else{
        B[u]->n=G->d[u]; /* |B[u]|=deg(u) */
        B[u]->radius=1; /* rayon de B[u], car deg(u)>0 */
        ALLOCZ(B[u]->node,B[u]->n,G->L[u][_i]); /* copie tous les voisins de u dans B[u]->node */
      }
      ALLOCZ(B[u]->dist,B[u]->n,1); /* les sommets de B[u] sont tous à distance 1 */
      continue; /* on passe au sommet u suivant */
    }

    /* ici r>0, et donc B[u]->n>0, et t<>u */
    /* on cherche le voisin par défaut de u, cad le fils de u dans
       BFS(u) qui mène à t. Là, on pourrait tester le père dans X0
       pour éventuellement le corriger et éviter les problèmes de
       correction de r en r-1 comme plus haut. */
    while(X->P[t]!=u) t=X->P[t];
    B[u]->vpd=t; /* voisin de u par défaut, ne peut pas être dans C */
    B[u]->radius=r; /* rayon de la boule */

    /* copie les sommets (et leur distance) du BFS couvrant B[u] en supprimant u */
    ALLOCZ(B[u]->node,B[u]->n,X->file[_i+1]); /* B[u]->node[i]=i-ème sommet de B[u] */
    ALLOCZ(B[u]->dist,B[u]->n,X->D[B[u]->node[_i]]); /* B[u]->dist[i]=distance du i-ème à u */
  }
  printf("- time to construct tables B: %s\n",TopChrono(1));
  printf("- maximum non-cluster ball size: %i\n",bmax);
  printf("- average non-cluster ball size: %.2lf (%i/%i)\n",
         (double)bsum/(double)n,bsum,n);
  MINMAXMOY(B[_i]->n,n,B[_i],"table B size");

  /*************************/
  /* optimise les tables B */
  /*************************/

  /*
    Dans un premier temps on met des -1 aux sommets à supprimer.
    Ensuite on réorganise les tables B en gardant l'ordre des sommets
    restant. NB: on peut avoir B[u]<>NULL et B[u]->n=0. B[u]->radius
    n'est pas mis à jour et représente toujours la distance entre u et
    le sommet de B[u] le plus loin avant "clean". Il est important
    qu'avant l'appel, les sommets de B[u] soient rangés dans l'ordre
    du bfs(), donc non triées.
  */

  X->clean=1; /* initialisation complète de X->D, puis partielle */
  for(u=0;u<n;u++){
    if(B[u]){ /* il faut que la table B[u] existe */
      /* si deg[u]<=1 */
      if(G->d[u]<2) t=0;
      else{
        /* si deg(u)>1 */
        v=B[u]->vpd; /* v=voisin par défaut */
        X->hmax=(B[u]->radius)-1;
        bfs(G,v,X); /* calcule un BFS depuis v de profondeur rayon de B[u] -1 */
        for(i=0;i<X->n;i++){ /* passe en revue les sommets du bfs(v...) */
          t=X->file[i]; /* t=sommet du bfs(v,...) */
          r=SetSearch(t,B[u]->node,B[u]->n,0); /* r=indice tq B[u]->node[r]=t */
          if((r>=0)&&(B[u]->dist[r]==1+X->D[t])) B[u]->node[r]=-1; /* supprime t */
        }
        /* supprime les -1 de B[u] en décalant B[u]->node et B[u]->dist */
        for(i=t=0;i<B[u]->n;i++)
          if(B[u]->node[i]>=0){
            B[u]->node[t]=B[u]->node[i];
            B[u]->dist[t]=B[u]->dist[i];
            t++;
          }
      }
      /* redimensionne les tables à t = nouvelle taille de B[u] */
      B[u]->n=t;
      REALLOC(B[u]->node,t);
      REALLOC(B[u]->dist,t);
    }
  }
  printf("- time to clean tables B: %s\n",TopChrono(1));
  MINMAXMOY(B[_i]->n,n,B[_i],"table B size");

  DEBUG(for(u=0;u<n;u++)
          if(B[u]){
            printf("u=%i B[u]->vpd=%i B[u]->radius=%i ",u,B[u]->vpd,B[u]->radius);
            if(B[u]) PRINTT(B[u]->node,B[u]->n);
          });

  /************************/
  /* calcule les tables S */
  /************************/

  /*
    Tables seulement définies pour les sommets u de C sauf center (car
    le centre est la racine de l'arbre et donc déjà sur le plus court
    chemin).  S[u] est la liste des sommets de hash i où u=C[i] et qui
    sont à distance au plus r=min(2,logn/loglogn) de u. On ne met ni u
    ni center dans S[u]. NB: Il est possible d'avoir dans S[u] des
    sommets de C (et même tous sauf u et center).
  */

  r=max(2,lg(n));
  r=ceil((double)r/(double)lg(r));
  int const depthS=max(2,r); /* peut-être > hauteur(tree(center)) */

  ALLOCZ(S,n,NULL); /* tableau de n tables S (vides au départ) */
  X->hmax=depthS; /* profondeur max du BFS */
  X->clean=1; /* initialisation complète de X->D, puis partielle */

  for(i=0;i<k;i++){ /* pour chaque sommet u du cluster sauf center */
    u=C[i]; if(u==center) continue;
    bfs(G,u,X); /* calcule un BFS depuis u<>center de profondeur depthS */
    t=min(X->n-1,F[i]-(H[u]==i)-(H[center]==i)); /* t=nombre max de sommets dans S[u] */
    S[u]=new_table(t); /* table S pour u */
    S[u]->n=0; /* on se sert de S[u]->n comme indice */
    /* on va parcourir les sommets du bfs() de profondeur <= depthS et
       ne garder que ceux de hash = i (ici i = hash(u) = hash(C[i]) */
    S[u]->vpd=-1;
    /* S[u]->vpd est l'indice (dans S[u]->node) du 1er sommet v de
       S[u] qui est à une distance >= depthS-1 de u.  Dans S[u], les
       sommets sont rangés selon le bfs(), donc en fonction de leur
       distance à u. On s'en sert plus tard pour accélérer la
       suppression dans R[u] des sommets v déjà dans S[u] (lire
       commentaires sur le remplissage de R[u]). NB: si aucun sommet
       n'est de hash = i (mauvaise fonction de hashage !), alors
       S[u]->vpd<0. */
    for(j=1;(j<X->n)&&(S[u]->n<t);j++){ /* pour chaque v du bfs(), v<>u */
      /* lorsque S[u] contient t sommets, on peut s'arrêter. */
      v=X->file[j]; /* v=j-ème sommet de la file, v<>u */
      if((H[v]==i)&&(v!=center)){ /* v a le bon hash et v<>center */
        S[u]->node[S[u]->n]=v;
        S[u]->dist[S[u]->n]=X->D[v];
        if((X->D[v]>=depthS-1)&&(S[u]->vpd<0))
          S[u]->vpd=S[u]->n; /* 1er sommet de hash i à distance >= depthS-1 */
        S[u]->n++; /* un sommet de plus dans S[u] */
      }
    }
    if(S[u]->n){ /* redimensionne les tables de S[u] pour pas gaspiller */
      REALLOC(S[u]->node,S[u]->n);
      REALLOC(S[u]->dist,S[u]->n);
    }else{ /* si aucun sommet dans S[u], on efface S[u] */
      free_table(S[u]);
      S[u]=NULL;
    }
  }
  free_param_bfs(X); /* plus de BFS à faire, X ne sert plus à rien */
  printf("- time to construct tables S: %s (radius %i)\n",TopChrono(1),r);

  DEBUG(
        for(i=0;i<k;i++){
          u=C[i];
          printf("u=%i hash=%i |S[u]|=%i depth=%i\n",u,i,S[u]?S[u]->n:0,depthS);
          if(S[u]){
            PRINTT(S[u]->node,S[u]->n);
            PRINTT(S[u]->dist,S[u]->n);
          }
        }
        );

  /************************/
  /* calcule les tables R */
  /************************/

  /*
    Tables seulement définies pour les sommets u de C avec u=C[i].
    R[u] est la liste des sommets dont le hash est i et qui ne sont
    pas déjà dans S.  On ne met ni u ni center dans R[u]. C'est donc
    comme S[u] mais sans la restriction de distance. Pour les sommets
    de R[u], on appliquera le routage dans tree(center).

    Les sommets de hash=couleur(center) sont tous dans R[center] (sauf
    center lui-même si hash(center)=couleur(center)). Si u<>center,
    alors pour qu'un sommet v (de hash i) soit dans R[u] il faut qu'il
    soit à une distance >= depthS de center. S'il est à distance =
    depthS-1 (ou inférieure), alors en passant par center on obtient
    une route de u à v de longueur <= (depthS-1)+1=depthS ce qui n'est
    pas mieux que d'utiliser S[u]. Le sommet v sera donc déjà dans
    S[u]. Maintenant, les sommets candidats v à distance >= depthS de
    center ne peuvent être qu'à distance au moins depthS-1 de u. S'ils
    étaient à distance < depthS-1, alors ils seraient à distance <
    depthS de center. Or, ils sont déjà à distance >= depthS. Donc
    pour chercher si v est déjà dans S[u], on peut se contenter de
    vérifier les sommets de S[u] à distance >= depthS-1 de u. Ces
    sommets candidats sont stockés à partir de l'indice S[u]->vpd dans
    S[u]->node (car S n'est pas encore retriée). Dans R[u]->dist on
    stocke la distance réalisée dans l'arbre pour faire u->v.
  */

  ALLOCZ(R,n,NULL); /* tableau de tables R (vides au départ) */
  for(i=0;i<k;i++){ /* seulement pour les k sommets u de C */
    u=C[i]; /* u=sommet de C */
    t=F[i]-(H[u]==i); /* t=#sommets à mettre dans R[u] (moins éventuellement u) */
    if((u!=center)&&(H[center]==i)) t--; /* enlève u et aussi center si H[center]=i */
    if(S[u]) t-=S[u]->n; /* on enlève ceux déjà dans S[u] */
    if(t>0){ /* si table pas vide */
      R[u]=new_table(t); /* table R pour u */
      R[u]->n=0; /* on se sert de R[u]->n comme indice */
    }
  }
  free(F); /* ne sert plus à rien */
  /* on remplit les tables R[u]->node et R[u]->dist */
  /* R[u]->dist[i]=dist. dans tree(center) entre u et le i-ème sommet de R[u] */
  for(v=0;v<n;v++){ /* écrit chaque sommet v dans la bonne table R[u] */
    u=C[H[v]]; /* u=sommet de C en charge du hash de v (donc de couleur H[v]) */
    if((u==v)||(v==center)) continue; /* on ne met ni u ni center dans R[u] */
    if((X0->D[v]<depthS)&&(u!=center)) continue; /* seulement pour v à dist > depthS-1 de center */
    /* On cherche si v n'est pas déjà dans S[u]. Il suffit de chercher
       des sommets v à distance >= depthS-1 de u */
    if(S[u]){ /* cherche v dans S[u], si elle n'est pas vide bien sûr */
      j=S[u]->vpd; /* 1er sommet à distance >= depthS-1 de u */
      if(j<0) j=S[u]->n; /* ne rien faire si pas de 1er sommet (est-ce nécessaire ?) */
      for(;j<S[u]->n;j++) if(S[u]->node[j]==v) break; /* v est dans S[u] */
    }
    if((S[u]==NULL)||(j==S[u]->n)){ /* v n'a pas été trouvé dans S[u] */
      R[u]->node[R[u]->n]=v; /* ajoute v à R[u] */
      // Calcule R[u]->dist: on remonte de v jusqu'au cluster et on
      // voit si l'on passe par u ou pas. La distance d de v à u dans
      // tree(center) est la suivante:
      //   si u=center, alors          d=X0->D[v]
      //   si u<>center et t=u, alors  d=X0->D[v]-1
      //   si u<>center et t<>u, alors d=X0->D[v]+1
      if(u==center) /* remontée inutile si u est le center */
        R[u]->dist[R[u]->n]=X0->D[v];
      else{ /* on remonte à partir de v jusqu'à t=sommet dans C */
        t=v; while(X0->P[t]!=-2) t=X0->P[t]; /* si t pas dans C, t=parent(t) */
        R[u]->dist[R[u]->n]=X0->D[v]+((t==u)?-1:1);
      }
      R[u]->n++; /* un sommet de plus dans R[u] */
    }
  }
  printf("- time to construct tables R: %s\n",TopChrono(1));
  free_param_bfs(X0); /* ne sert plus à rien */

  DEBUG(
        for(i=0;i<k;i++){
          u=C[i];
          printf("u=%i hash=%i |R[u]|=%i\n",u,i,R[u]?R[u]->n:0);
          if(R[u]) PRINTT(R[u]->node,R[u]->n);
          if(R[u]) PRINTT(R[u]->dist,R[u]->n);
        }
        );

  /************************/
  /* calcule les tables W */
  /************************/

  /*
    Tables seulement définies pour tous les sommets u de C, W[u] donne
    la liste des couleurs (=indice dans C) des voisins de u dans C. La
    couleur du center n'est jamais ajouté à W[u], car c'est le port
    par défaut. NB: Le nom du sommet de couleur i est C[i]. On ne se
    sert pas de W[u]->dist. Si W[u] est vide, alors on ne la supprime
    pas de façon à avoir le port par défaut. Dans le cas bit-1 de
    SETT.variant=1, toutes les tables sont vides (routage dans l'étoile
    sans table pour le center et les feuilles).
  */

  ALLOCZ(W,n,NULL); /* tableau des tables W (vides au départ) */
  for(i=0;i<k;i++){ /* seulement pour les sommets u de C, y compris center */
    u=C[i]; /* u=sommet de C de couleur i */
    W[u]=new_table(0); /* table W pour u, NB: W[u]->n=0 */
    ALLOC(W[u]->node,k-1); /* au plus k-1 voisins */
    W[u]->vpd=center; /* voisin par défaut = center */
    if(SETT.variant&2) continue; /* toutes les tables W seront vides */
    for(j=0;j<G->d[u];j++){ /* pour chaque voisin de u */
      v=G->L[u][j]; /* v=j-ème voisin de u */
      if(B[v]||(v==center)) continue; /* on veut v dans C et v<>center */
      W[u]->node[W[u]->n++]=SetSearch(v,C,k,1); /* ajoute la couleur de v à W[u]->node */
    }
    if(W[u]->n) /* réajuste la taille */
      REALLOC(W[u]->node,W[u]->n);
  }
  printf("- time to construct tables W: %s\n",TopChrono(1));

  DEBUG(
        for(i=0;i<k;i++){
          u=C[i];
          printf("u=%i hash=%i |W[u]|=%i\n",u,i,W[u]?W[u]->n:0);
          if(W[u]) PRINTT(W[u]->node,W[u]->n);
        }
        );

  /*******************/
  /* trie les tables */
  /*******************/
  for(u=0;u<n;u++){
    if(B[u]) QSORT2(B[u]->node,B[u]->dist,B[u]->n,fcmp_int);
    if(R[u]) QSORT2(R[u]->node,R[u]->dist,R[u]->n,fcmp_int);
    if(S[u]) QSORT2(S[u]->node,S[u]->dist,S[u]->n,fcmp_int);
    if(W[u]) QSORT(W[u]->node,W[u]->n,fcmp_int);
  }
  printf("- time to sort tables B,R,S,W: %s\n",TopChrono(1));
  BARRE();

  /* calcule de la taille Z[u] des tables de chaque sommet u */
  ALLOCZ(Z,n,1); /* taille=1 au moins pour chaque sommet u */
  for(u=0;u<n;u++){ /* pour chaque sommet u */
    if(B[u]) Z[u] += B[u]->n;
    if(S[u]) Z[u] += S[u]->n;
    if(R[u]) Z[u] += R[u]->n;
    if(W[u]) Z[u] += W[u]->n;
  }

  /* affiche taille min/max et moyenne/écart type des différentes tables */
  MINMAXMOY(B[_i]->n,n,B[_i],"table B size");
  MINMAXMOY(S[C[_i]]->n,k,S[C[_i]],"table S size");
  MINMAXMOY(R[C[_i]]->n,k,R[C[_i]],"table R size");
  MINMAXMOY(W[C[_i]]->n,k,W[C[_i]],"table W size");

  /* affiche la distribution des tailles de table */
  PrintDistribution(Z,n,10,"routing table size");
  free(Z); /* ne sert plus à rien */
  BARRE();

  /* assemble les tables en une seule pour le retour */
  NALLOC(rs_cluster_tables,RT,1);
  RT->B=B;
  RT->S=S;
  RT->R=R;
  RT->W=W;
  RT->C=C; // besoin pour le routage avec W
  RT->H=H; // besoin du hash des sommets
  RT->n=n; // besoin pour libérer les n tables
  RT->center=center; // besoin pour le routage en étoile (tables W vides)

  printf("total time: %s\n",TopChrono(2));
  return RT;
}


int rs_cluster_length(int u, int v, rs_cluster_tables *X)
/*
  Renvoie le nombre de sauts du routage selon les tables générées par
  rs_cluster() pour router un message de u à v, ou bien -1 si la route
  n'a pu être déterminée. Dans X on a toutes les tables nécessaire au
  schéma, notamment les tables B,S,R,W. Si u<0 alors on teste la
  validité des tables (et on renvoie une valeur non-nulle en cas
  d'erreur). L'algorithme dépend du bit-1 de SETT.variant.

  Amélioration possible: Lorsque u a des voisins dans C, alors, plutôt
  que d'aller vers ->vdp, choisir un landmark de C parmi un ensemble
  prédéterminé de p = ceil(2m/n) = O(1) sommets (le degré moyen)
  d'éventuellement la bonne couleur h(v). Aller vers ->vdp seulement
  si cette recherche à échoué. Pour le schéma théorique, on peut
  découper la table B en deux, B1 et B2, où B2 serait les sommets
  voisins de u dans C, et doubler B2 (double accès par sommet et par
  couleur) de façon à garantir un temps constant dans tous les cas, et
  pas seulement un temps égale au degré moyen (garanti seulement avec
  grande proba dans les RPLG.
*/
{
  if(u<0){
    if(X==NULL) return 1;
    if(X->B==NULL) return 1;
    if(X->S==NULL) return 1;
    if(X->R==NULL) return 1;
    if(X->W==NULL) return 1;
    if(X->H==NULL) return 1;
    if(X->C==NULL) return 1;
    return 0;
  }

  DEBUG(printf("  \nu=%i v=%i: ",u,v););

  // on est arrivé
  if(u==v){ DEBUG(printf("u=v\n");); return 0; }
  int i;

  // si u n'est pas dans C

  if(X->B[u]){
    // v dans B[u] ?
    i=SetSearch(v,X->B[u]->node,X->B[u]->n,1);
    // si v dans B[u]:u -> v
    if(i>=0){ DEBUG(printf("in B[u]\n");); return X->B[u]->dist[i];}
    // si v pas dans B[u]: u -> B[u]->vpd -> v
    DEBUG(printf("via B[u]->vpd=%i\n",X->B[u]->vpd););
    return 1 + rs_cluster_length(X->B[u]->vpd,v,X);
  }

  // si u est dans C

  if(X->S[u]){ // il faut S non vide, donc u<>center
    // v dans S[u] ?
    i=SetSearch(v,X->S[u]->node,X->S[u]->n,1);
    // si v est dans S
    if(i>=0){ DEBUG(printf("in S[u]\n");); return X->S[u]->dist[i];}
  }

  // si v n'est pas dans S
  // v dans R[u] ?

  if(X->R[u]){ // il faut R non vide
    i=SetSearch(v,X->R[u]->node,X->R[u]->n,1);
    // si v est dans R, on cherche si v descendant de u dans tree(center)
    if(i>=0){ DEBUG(printf("in R[u]\n");); return X->R[u]->dist[i]; }
  }

  // si v n'est pas ni dans R ni dans S
  // H[v] dans W[u] ?

  if(X->W[u]){ /* ne peut pas être vide */
    i=SetSearch(X->H[v],X->W[u]->node,X->W[u]->n,1);
    // si H[v] est dans W[u]: u -> C[H[v]] -> v
    // si H[v] pas dans W[u]: u -> center -> v
    if((i>=0)||((SETT.variant&2)&&(u==X->center))) u=X->C[X->H[v]];
    else u=X->W[u]->vpd;
    DEBUG(
          if(u==X->C[X->H[v]])
            printf("%s: u -> C[H[v]]=%i\n",(SETT.variant&2)?"sans tables W":"H[v] in W[u]",u);
          else
            printf("%s: u -> W[u]->vpd=%i\n",(SETT.variant&2)?"sans tables W":"H[v] not in W[u]",u);
          );
    return 1 + rs_cluster_length(u,v,X);
  }

  // y'a un problème
  DEBUG(printf("fail: W[u] does not exist\n"););
  return FAIL_ROUTING;
}


rs_dcr_tables *rs_dcr(graph* G, int k)
/*
  Calcule pour le graphe G le routing scheme DCR ou AGMNT de paramètre
  k>0 correspondant au nombre de couleurs. On renvoie les tables ainsi
  calculées. Le stretch est toujours <= 5 (DCR) ou <=3 pour AGMNT. La
  distinction entre DCR et AGMNT se fait par le bit-2 de SETT.variant. Les
  champs ->CONT et ->F qui sont également NULL pour DCR. Le bit-0 de
  SETT.variant est réservé au choix des landmarks de plus haut degré,
  variante valable aussi bien pour DCR que pour AGMNT.

  Si une couleur n'existe pas, alors cela marche quand même: les
  boules couvrent tout le graphe et le stretch est alors 1.

  Spécificitées pour AGMNT: Pour le routage de u -> v, où
  hash(v)=C(u), il faut prendre la meilleure des options parmi:

  1) routage via un landmark s et w=nca(u,v) dans T(s). Dans ce cas,
     on a besoin de stocker s, éventuellement w pour éviter de le
     recalculer.

  2) routage via les boules contiguës via une arête x-y. Plus
     précisément, on prend la plus courte des routes, si elles
     existent, de la forme u->s->x-y->v tel que B(s) contient u et x,
     B(v) contient y, et x,y sont voisins. NB: u=s et y=v sont
     possibles.

  La route u->s->x-y->v, si elle existe, a la propriété que s->x-y->v
  est un plus court chemin. De plus le plus petit ancêtre commun dans
  T(s) entre u et x doit être s. Si c'était un sommet w<>s, alors w
  serait un meilleur candidat vérifiant toutes les propriétés. Donc le
  sommet x à chercher ne peut pas être un descendant de u' dans T(s)
  où u' est le voisin de s menant à u. Donc la longueur du routage est
  alors d(u,s)+d(s,x)+1+d(y,v).

  La recherche des routes selon les boules contiguës peut se faire
  ainsi (le calcul réellement réalisé est cependant un peu différent):

  pour tout sommet u:
    pour tout sommet s de B⁻¹(u):
      pour tout x de B(s) qui n'est pas descendant de u':
        pour tout voisin y de x:
          pour tout v de B⁻¹(y) tq hash(v)=C(u):
            calculer d(u,s)+d(s,x)+1+d(y,v).

  Il faut calculer B⁻¹(u) de chaque sommet, puis trier leurs sommets
  selon leur hash de sorte qu'on puisse trouver très rapidement tous
  les sommets de B⁻¹(y) ayant un hash donné (=C(u)). La complexité
  est grosso-modo O(m*n*ln(n)). Les distances entres les centres des
  boules n'ont pas à être calculées.

  Pour savoir si x est descendant ou pas de u', il faut deux choses:
  1) pour chaque sommet x de B(s), avoir un numéro dfs(x) dans l'arbre
  T(s) couvrant B(s).  2) pour chaque sommet s de B⁻¹(u), avoir
  l'intervalle [a,b] des dfs(x) pour les sommets x de B(s) descendant
  de u'. Il faut donc stocker 1 entier (dfs) pour chaque sommet des
  boules, et deux entiers (a,b) pour chaque sommet d'une boule
  inverse. En pratique cela nécessite des calculs et de la mémoire
  supplémentaires, et il n'est pas clair que cela soit plus efficace.
*/
{
  int const n=G->n;
  int const agmnt=SETT.variant&4; // agmnt vrai ssi c'est le schéma AGMNT, sinon c'est DCR
  int u,v,w,i,j,t,c,nc,nl;

  printf("\n%s\n",agmnt? "AGMNT" : "DCR");
  BARRE();

  TopChrono(1); /* reset du chrono tmp */
  TopChrono(2); /* reset du chrono total */

  printf("- wanted number of colors: %i\n",k);

  /**********************************/
  /* calcule H & C, hash et couleur */
  /**********************************/

  // H[u]=0..k-1, hash du sommet u
  // C[u]=0..k-1, couleur du sommet u
  // u est landmark ssi C[u]=0

  DEBUG(PRINT(SETT.hash););
  int *H=MakeHash(NULL,n,k,SETT.hash);
  NALLOC(int,C,n);

  if((SETT.variant&1)&&(k>1)){
    // variante où les landmarks sont les sommets de plus haut
    // degré. On va les colorier 0 puis colorier les autres sommets
    // avec une couleur de 1 à k-1. NB: il faut au moins 2 couleurs, k>1.
    for(u=0;u<n;u++) C[u]=1; // au départ les sommets n'ont pas de couleur
    t=iceil(n,k); // t=nombre de landmarks, estimé à la moyenne
    int *D=SortInt(G->d,NULL,n,1,NULL,SORT_INDEXi); // trie le degré des sommets
    for(i=0;i<t;i++) C[D[n-i-1]]=0; // le i-ème sommet de plus haut degré est un landmark
    for(u=0;u<n;u++) if(C[u]) C[u]=1+randomu(k-1); // colorie dans [1,k[ les sommets non landmark
  }else
    // variante par défaut: les sommets ont une couleur aléatoire dans [0,k[
    for(u=0;u<n;u++) C[u]=randomu(k); // il faut k>0

  DEBUG(PRINTT(C,n);PRINTT(H,n););

  /* affichage de stats sur H & C */
  /* calcule:
     nl=nombre de landmarks
     nc=nombre de couleurs
     F[c]=nombre de sommets de hash c
  */
  int *F;
  FREQMINMAX(F,k,C,n,"the colors"); /* fréquence des couleurs (ne sert qu'à l'affichage) */
  nl=F[0]; /* nl=nombre de landmarks, ceux de couleurs 0 */
  for(i=nc=0;i<k;i++) nc += (F[i]>0); /* nc=nombre de couleurs différentes, nc<=k */
  free(F); /* nécessaire car réalloué par le prochain FREQMINMAX */
  FREQMINMAX(F,k,H,n,"the hash"); /* fréquence des hashs (sert pour taille des tables) */
  for(i=u=0;i<k;i++) u += (F[i]>0); /* u=nombre de hashs différents, u<=k */

  printf("- real number of colors: %i\n",nc);
  printf("- real number of hashs: %i\n",u);
  printf("- number of landmarks: %i\n",nl);
  printf("- time to compute hash, color & stats: %s\n",TopChrono(1));
  BARRE();

  /*********************************************/
  /* calcule S, la liste des bfs des landmarks */
  /*********************************************/

  // S[u]=bfs(u,G) pour u landmark, NULL si u non landmark

  NALLOC(param_bfs*,S,n);
  for(u=0;u<n;u++)
    if(C[u]) S[u]=NULL; // C[u]=0 ssi u landmark
    else{
      S[u]=bfs(G,u,NULL);
      free(S[u]->file); /* libère les pointeurs inutilisés */
      S[u]->file=NULL;  /* important pour le free_param_bfs() plus tard */
    }
  printf("- time to construct landmark bfs (array S): %s\n",TopChrono(1));

  DEBUG(
        for(u=0;u<n;u++)
          if(C[u]==0){
            PRINT(u);
            PRINTT(S[u]->P,n);
            PRINTT(S[u]->D,n);
            printf("\n");
          }
        );

  /*****************************/
  /* calcule les tables B et W */
  /*****************************/

  /*
    B[u]=boule de voisinage de u, la plus "petite" contenant toutes
         les couleurs (composé de la liste des sommets et leur
         distance à u), la dernière couronne étant ordonnée selon les
         identifiants des sommets.

         Il est important que les boules contiennent k couleurs, de
         façon à toujours pouvoir être capable de router vers un hash
         donné. Si une couleur n'apparaît pas dans le graphe, alors
         chaque boule devra contenir tous les sommets.

         B[u] contient toujours au moins u, bien qu'on ne se sert
         jamais de cette entrée pour le routage. Par contre, pour la
         construction, c'est plus simple d'avoir u dans B[u]. On
         enlèvera donc cette entrée pour le routage (pour les stats et
         établir la taille des tables), après avoir construit toutes
         les tables.

    B[u]->node[i]=i-ème sommet de la boule de u
    B[u]->dist[i]=distance entre u et B[u]->node[i]
    B[u]->vpd=+proche landmark de u (+proche sommet de couleur 0 dans B[u])
    W[u]->node[c]=next-hop vers le 1er sommet de couleur c de B[u]->node
    (la table W, indexée par les couleurs, sert pour avoir le temps constant)

    Pour AGMNT:

    K[u]=taille de la boule inverse de B[u], ie K[u]=|{v : u in B[v]}|
    B[u]->radius=rayon de B[u]

    Algorithme:

      On fait un bfs(G,u) par couche (avec cont=1). On trie chaque
      couche par identifiant (si on a visité au moins assez de
      sommets), et on regarde à chaque fois le premier moment où l'on
      voit une couleur donnée (remplissage de W). Au passage on
      détermine, lorsque la couleur est 0, le +proche landmark t de
      u. On s'arrête quand on a visité toutes les couleurs ou bien que
      tous les sommets du graphe ont été visités (cela peut arriver si
      une couleur n'est portée par aucun sommet).
   */

  NALLOCZ(table*,B,n,NULL);  // B=tableau de n tables B (vides au départ)
  NALLOCZ(table*,W,n,NULL);  // W=tableau de n tables W (vides au départ)
  param_bfs *X=new_param_bfs(); // X=le résultat du bfs() depuis u
  NALLOC(int,T,n); /* T=tableau pour la dernière couche de sommets */
  int *K; if(agmnt) ALLOCZ(K,n,0); /* K=taille des boules inverses */
  X->clean=1; /* initialisation complète des distances, puis partielle */

  for(u=0;u<n;u++){ /* calcule B[u] & W[u] pour chaque u */
    c=0; /* c=nombre de couleurs (différentes) déjà rencontrées */
    X->cont=1; /* évite de recalculer le début de l'arbre */
    X->hmax=-1; /* au départ on visite seulement u */
    W[u]=new_table(0); /* W[u]->node[c]=-1 si la couleur c n'a pas été visitée */
    ALLOCZ(W[u]->node,k,-1); /* NB: on n'utilise pas ->dist */
    W[u]->n=k; /* taille de W[u] */
    do{

      X->hmax++; /* couche suivante (au départ hmax=0) */
      bfs(G,u,X); /* on parcourt tous les sommets jusqu'à distance (incluse) hmax de u */
      for(j=0,i=X->tf;i<X->n;i++) T[j++]=X->file[i]; /* copie la dernière couche dans T */
      if((c+j>=k)||(X->n>=n)) QSORT(T,j,fcmp_int); /* trie la dernière couche (=T), obligé à cause de W[u] */
      /* on ne trie T que si on a le potentiel pour avoir terminé:
         avoir toutes les couleurs ou avoir visité tout le graphe.  Si
         le nombre de sommets de la dernière couche (=j) + le nombre
         de couleurs déjà rencontrées (=c) est au moins k alors on a
         potentiellement atteint la dernière couche. */

      DEBUG(
            //PRINT(u);PRINT(X->n);PRINT(X->tf);
            //PRINTT(T,j);PRINT(c);PRINT(j);
            //printf("\n");
            );

      /* remplit W en parcourant les sommets de la dernière couche */
      /* le +proche landmark de u, lorsque rencontré, est stocké dans t */
      for(i=0;(i<j)&&(c<k);i++){
        v=T[i]; /* v=i-ème sommet de la dernière couche */
        if(W[u]->node[C[v]]>=0) continue; /* couleur déjà rencontrée */
        /* ici la couleur C[v] n'a jamais été rencontrée */
        w=v; /* NB: si v=u, alors il faut effacer le -1 dans W[u] */
        if(v!=u) while(X->P[w]!=u) w=X->P[w]; /* cherche le next-hop w depuis u vers v */
        W[u]->node[C[v]]=w; /* met le next-hop dans W[u], ou bien v si u=v */
        if(C[v]==0) t=v; /* si v est un landmark, alors c'est le +proche de u */
        c++; /* une couleur de plus */
      }

      /* On sort de la boucle si: soit on a toutes les couleurs (=k)
         dans W[u]->node, ou bien on a visité tout le graphe, ce qui
         est possible si toutes les couleurs n'étaient pas
         représentées.  NB: ici, dans tous les cas, i est nombre de
         sommets de la dernière couche à recopier partiellement. */

    }while((c<k)&&(X->n<n));

    /* on construit B[u] à partir de X->file et de T */
    B[u]=new_table(X->tf+i); // table de B[u]
    B[u]->vpd=t; // t=+proche landmark de u=W[u]->node[0]
    B[u]->radius=X->hmax; // rayon de B[u], ne sert à rien pour DCR

    /* construit B[u] */
    /* j=indice pour B[u]->node[] */
    /* t=indice pour X->file[] */
    for(j=t=0;t<X->tf;j++){ /* copie X->file sauf la dernière couche */
      v=X->file[t++];
      B[u]->node[j]=v; if(agmnt) K[v]++; // car v dans B[u]
      B[u]->dist[j]=X->D[v];
    }
    for(t=0;t<i;j++){ /* copie la partie traitée de la dernière couche */
      v=T[t++];
      B[u]->node[j]=v; if(agmnt) K[v]++; // car v dans B[u]
      B[u]->dist[j]=X->D[v];
    }
  }
  printf("- time to construct tables B & W: %s\n",TopChrono(1));
  free_param_bfs(X);
  free(T); /* ne sert plus à rien */

  /* tri des tables B */
  /* c'est important pour le routage et pour optimiser AGMNT */
  /* NB: B[u]->n>0, car u est toujours dans B[u] */
  for(u=0;u<n;u++) QSORT2(B[u]->node,B[u]->dist,B[u]->n,fcmp_int);
  printf("- time to sort tables B: %s\n",TopChrono(1));
  BARRE();


  /*****************************/
  /* Partie spécifique à AGMNT */
  /*****************************/

  contigue **CONT=NULL;

  if(agmnt){
    /*********************************/
    /* calcule les boules inverses I */
    /*********************************/

    // I[u][i]=i-ème sommets de B⁻¹[u] trié selon la distance à u
    // K[u]=nombre de sommets dans I[u] (déjà calculé)
    //
    // Les boules inverses ainsi triées servent à accélérer le calcul
    // des routes via les boules contiguës.

    // alloue les boules inverses (I) et les distances au centre (D)
    NALLOC(int*,I,n);
    NALLOC(int*,D,n); // D ne sert que pour le tri des boules inverses
    for(u=0;u<n;u++){
      ALLOC(I[u],K[u]); // allocation des boules inverses
      ALLOC(D[u],K[u]); // allocation des distances au centre
    }

    // remplit les boules inverses et les distances au centre
    for(u=0;u<n;u++) K[u]=0; // K[u]=nombre de sommets déjà mis dans I[v]
    for(u=0;u<n;u++) // pour toutes les boules
      for(i=0;i<B[u]->n;i++){ // pour tous les sommets v de B[u]
        v=B[u]->node[i];
        I[v][K[v]]=u; // ajoute u à I[v]
        D[v][K[v]]=B[u]->dist[i]; // dist(u,v)
        K[v]++;
      }
    // ici K[u]=taille de I[u] pour tout u
    printf("- time to construct inverse balls (array I): %s\n",TopChrono(1));
    DEBUG(
          PRINTT(K,n);
          for(u=0;u<n;u++){
            PRINT(u);
            PRINTT(I[u],K[u]);
            PRINTT(D[u],K[u]);
            printf("\n");
          }
          );
    /* trie les boules inverses selon la distance à u */
    /* NB: B[u] contient u, alors I[u] est de taille K[u]>0 */
    for(u=0;u<n;u++) QSORT2(D[u],I[u],K[u],fcmp_int); // trie I[u] selon D[u]
    FREE2(D,n); // ne sert plus à rien
    printf("- time to sort inverse balls: %s\n",TopChrono(1));

    /****************************************************/
    /* calcule le meilleur chemin de u à v de hash C[u] */
    /****************************************************/

    // CONT[u][i] = meilleur chemin pour aller de u à v, le i-ème
    // sommet dont le hash vaut C[u] ordonné selon i
    //
    // UC[i]=i-ème sommet trié u selon sa couleur C[u]
    // UH[i]=i-ème sommet trié v selon son hash H[v] puis selon v
    //
    // Ces deux tableaux servent à lister en temps n*k*H(k) ~ n^1.5
    // les paires (u,v) avec hash de v = C[u], les sommets de même
    // hash se retrouvant consécutifs dans UH. On pourrait construire
    // UC et UH en temps O(n) (au lieu de O(nlogn) comme on le fait)
    // en réutilisant les tableaux de fréquence des hashs et des
    // couleurs. Mais c'est plus complexe, et le gain en temps sera au
    // final négligeable.

    // construit la liste UC
    NALLOCZ(int,UC,n,_i); // UC[i]=i au départ
    fcmp_tabint(NULL,C); // tri selon C
    QSORT(UC,n,fcmp_tabint); // tri UC selon C

    // construit la liste UH
    NALLOCZ(int,UH,n,_i); // UH[i]=i au départ
    fcmp_tabinteq(NULL,H); // tri selon H
    QSORT(UH,n,fcmp_tabinteq); // tri UH selon H et v

    printf("- time to sort nodes according to hash and colors: %s\n",TopChrono(1));

    DEBUG(
          PRINTT(UC,n);
          PRINTT(UH,n);
          );

    int l,d,d1,d2,s,h,p,q,r,x,y;
    ALLOC(CONT,n); // CONT[u] va être alloué pour tous les sommets u

    // Calcule la distance via les landmarks ou les boules contiguës.
    // On balaye les sommets u dans l'ordre croissant des couleurs.
    // Les sommets v, de hash C[u], sont consécutifs dans UH.

    // Pour les landmarks u, le routage vers v (de hash 0 donc)
    // s'effectue comme un routage via le landmark u (c'est ici un
    // meileur choix que le landmark de v), ce qui va produire une
    // route de plus court chemin dans T_u.

    for(j=t=0;j<n;j++){ // pour tous les sommets
      u=UC[j];   // u=sommet courant
      h=F[C[u]]; // h=nombre de sommets de hash C[u], h=0 est possible
      ALLOC(CONT[u],h); // alloue pour h sommets (ne fait rien si h=0)

      // calcule l'indice t de UH[t..t+h[ où sont rangés les v de hash C[u]
      q=j? UC[j-1] : u; // q=sommet juste avant u dans UC, q=u au départ (si j=0)
      if(C[u]>C[q]) t+=F[C[q]]; // changement de couleur ?

      // balaye tous les sommets v de hash C[u], de plus par ordre
      // croissant (important pour faire une recherche binaire au
      // moment du routage vers v)

      for(i=0;i<h;i++){
        v=UH[t+i]; // v=sommet de hash C[u]
        CONT[u][i].v=v; // stocke v dans tous les cas, important pour
                        // la recherche binaire lors du routage
        if((C[v]==0)||(u==v)) continue; // ne rien à faire si v est landmark ou si u=v
        if(C[u]==0){ // NB: on peut avoir t=0 et C[u]<>0 si F[0]=0 par exemple
          // si u est landmark, on provoque un routage de plus court
          // en codant une solution via boule-contiguë de distance
          // optimale dist(u,v) dans T_u. NB: CONT[u][i].w n'est pas défini
          CONT[u][i].s=-1; // pour dire via boule-contiguë et forcer un +cc
          CONT[u][i].d=S[u]->D[v]; // dist(u,v)
          continue; // v suivant
        }
        if(SetSearch(v,B[u]->node,B[u]->n,1)>=0) continue; // si v est dans B[u], on a rien à faire
        // ici v n'est pas un landmark et pas dans B[u] => dist(u,v)>=B[u]->radius

        q=SetSearch(u,B[v]->node,B[v]->n,1); // est-ce que v est dans B⁻¹[u] ?
        if(q>=0){ // alors routage +cc
          CONT[u][i].s=-1; // pour dire via boule-contiguë et forcer un +cc
          CONT[u][i].d=B[v]->dist[q]; // dist(u,v)
          continue; // v suivant
        }

        // route via landmark ? On vise une route du type u->w->v,
        // avec w=nca(u,v,T_s) pour un certain landmark s. On commence
        // par le +proche landmark s de v (ce qui suffit pour garantir
        // un stretch <= 3), si bien qu'on ne change de landmark que si
        // on fait strictement mieux.

        CONT[u][i].d=INT_MAX; // important car le champ d pourrait ne pas être initialisé (si nl=0)
        for(l=-1;l<nl;l++){ // balaye tous les landmarks et aussi B[v]->vpd
          s=(l<0)? B[v]->vpd : UC[l]; // s=landmark=un sommet de couleur 0 ou bien B[v]->vpd
          w=nca_bfs(u,v,S[s]); // w=nca(u,v,T_z)
          d=dist_nca(u,v,w,S[s]->D); // dist(u,v) dans T_s
          if(d<CONT[u][i].d){ // on a trouvé une meilleure route via w dans T_s
            CONT[u][i].s=s;
            CONT[u][i].w=w;
            CONT[u][i].d=d;
          }
        }
        DEBUG(
              if(u==28 && v==36){
                printf("via best landmark:\n");
                PRINT(CONT[u][i].s);
                PRINT(CONT[u][i].w);
                PRINT(CONT[u][i].d);
              }
              );

        // route via boule-contiguë ? On vise une route du type
        // u->s->x-y->v.  La plus courte de ces routes fait que
        // nécessairement s=nca(u,x,T_s) et que s->x-y->v est un +cc.
        // NB: grâce au tri des B⁻¹[u], les sommets s sont parcourus
        // par distance croissante à u. Cela permet ainsi de stoper
        // plus rapidement la recherche d'un bon s.

        for(l=0;l<K[u];l++){ // balaye tous les sommets s de B⁻¹[u] = I[u]
          s=I[u][l]; // s=sommet contenant u dans B[s], NB: s<>v car v pas dans B⁻¹[u] qui contient s
          d=B[s]->dist[SetSearch(u,B[s]->node,B[s]->n,1)]; // d=|u->s|
          q=SetSearch(v,B[s]->node,B[s]->n,1);
          DEBUG(
                if(u==28 && v==36){
                  PRINT(s);
                  PRINT(CONT[u][i].d);
                  PRINT(B[s]->radius);
                  PRINT(d);
                  PRINT(q);
                  printf("\n");
                }
                );
          if(q>=0){ // si v est dans B[s]
            d += B[s]->dist[q]; // d=|u->s->v|
            if(d<CONT[u][i].d){ // on a trouvé une route meilleure pour u->v
              CONT[u][i].d=d;   // d=distance trouvée
              CONT[u][i].s=-1;  // pour dire via boule-contiguë
            }
            continue; // on peut passer au s suivant
          }
          // ici v n'est pas dans B[s], donc dist(s,v) >= B[s]->radius >= 1 (s<>v)
          if(d+1>=CONT[u][i].d) break; // aucun s ne pourra faire mieux -> v suivant
          if(d+B[s]->radius>=CONT[u][i].d) continue; // ce s n'est pas assez bon -> s suivant
          for(r=0;r<B[s]->n;r++){ // balaye tous les sommets x de B[s], x=s compris
            // on suppose que x (=B[s]->node[r]) est le plus loin
            // possible de s (ou le +proche de v). Il doit alors être
            // à distance rayon de B[s] ou rayon de B[s] - 1 de
            // s. C'est sans perte de généralité car v n'est pas dans
            // B[s] et x sur un +cc entre s et v.
            if(B[s]->dist[r]<B[s]->radius-1) continue; // x n'est pas le plus loin possible
            d1 = d+B[s]->dist[r]+1; // d1=|u->s->x-y|
            if(d1>=CONT[u][i].d) continue; // la route ne fera pas mieux
            x=B[s]->node[r]; // x=le sommet de B[s]
            for(p=0;p<G->d[x];p++){ // balaye les y voisins de x
              y=G->L[x][p]; // y=voisin de x
              q=SetSearch(y,B[v]->node,B[v]->n,1); // on cherche y dans B[v]
              DEBUG(
                    if(u==28 && v==36){
                      PRINT(d1);
                      PRINT(x);
                      PRINT(y);
                      PRINT(q);
                    }
                    );
              if(q<0) continue; // il faut y dans B[v]
              // ici on a trouvé une route du bon type
              d2 = d1+B[v]->dist[q]; // d2=d1+|y->v|=|u->s->x-y->v|
              if(d2<CONT[u][i].d){   // on a trouvé une route meilleure pour u->v
                CONT[u][i].d=d2;     // d2=distance trouvée
                CONT[u][i].s=-1;     // pour dire via boule-contiguë
              }
            }
          }
        }
      }
    }

    free(UH);
    free(UC);
    FREE2(I,n);
    printf("- time to compute best routes via landmark or contigue-ball: %s\n",TopChrono(1));
    BARRE();
  }// fin du "if(agmnt){ ..."

  DEBUG(
        for(u=0;u<n;u++){
          PRINT(u);
          PRINT(B[u]->vpd);
          PRINT(B[u]->radius);
          PRINTT(B[u]->node,B[u]->n);
          PRINTT(W[u]->node,W[u]->n);
          printf("\n");
        }
        if(agmnt){
          for(u=0;u<n;u++){
            printf("\nCONT[%i].v = ",u);for(i=0;i<F[C[u]];i++) printf("%i ",CONT[u][i].v);
            printf("\nCONT[%i].s = ",u);for(i=0;i<F[C[u]];i++) printf("%i ",CONT[u][i].s);
            printf("\nCONT[%i].d = ",u);for(i=0;i<F[C[u]];i++) printf("%i ",CONT[u][i].d);
            printf("\nCONT[%i].w = ",u);for(i=0;i<F[C[u]];i++)
                                          if(CONT[u][i].s<0) printf("- ");
                                          else printf("%i ",CONT[u][i].w);
            printf("\n");
          }
        }
        );

  /****************************/
  /* taille totale des tables */
  /****************************/

  /* pour chaque sommet, il faut en moyenne:

     T1: une boule -> k*H(k)
     T2: une table de landmark -> n/k
     T3: une table des hashs -> k-1 (à cause du temps constant, sinon -> 0)
     T4: une table des sommets de même hash que C[u] -> n/k

     A cause de l'algorithme de routage, on peut optimiser les tables
     ainsi. Si v est dans B[u] et est un landmark, on peut l'enlever
     de T2, ce qui en moyenne revient à enlever H(k) entrées à
     T2. Donc |T2| = n/k - H(k) en moyenne. De même, on peut enlever
     de T4 les entrées des sommets qui sont dans T1 ou T2, mais le
     gain est très léger.

     La fonction donnant le nombre d'entrées est alors

              f(k,n) = 2n/k + (k-1)*(H(k)+1)

     voir la fonction func1(). Une façon de le voir l'optimisation de
     T2 est que les entrées de B[u] pourraient être découpées en deux
     tables: B1[u] et B2[u] où B1[u] seraient les entrées pour les
     sommets non-landmarks et B2[u] pour les landmarks. Pour B2[u] la
     structure seraient un peu différente, elle aurait à la fois celle
     de B1[u] et celle des landmarks.
  */

  NALLOCZ(int,Z,n,1); /* taille de la table de u, au moins 1 pour chaque u */
  NALLOCZ(int,Z1,n,nl); /* taille de la table des landmarks qui ne sont pas dans B[u] */
  NALLOCZ(int,Z2,n,F[C[_i]]); /* taille de la table des hash = C[u] hors de B[u] */

  for(u=0;u<n;u++){ /* pour chaque sommet u */
    for(i=0;i<B[u]->n;i++){ // calcule Z1[u] et Z2[u]
      v=B[u]->node[i]; // v dans B[u]
      Z1[u] -= (C[v]==0); /* enlève les landmarks v qui sont dans B[u] */
      Z2[u] -= (H[v]==C[u]); /* enlève les hashs C[u] qui sont dans B[u] */
    }
    Z[u] += B[u]->n-1; /* taille de B[u] moins le sommet u */
    Z[u] += Z1[u];     /* table des landmarks hors B[u] */
    Z[u] += k-1;       /* taille de W (rien pour la couleur 0) */
    Z[u] += Z2[u];     /* table des sommets dont le hash est la couleur de u hors de B[u] */
  }

  /* affiche taille min/max et moyenne/écart type des différentes tables */
  MINMAXMOY(B[_i]->n-1,n,1,"table B size"); /* on retire u de B[u] pour le routage */
  if(agmnt) MINMAXMOY(K[_i],n,1,"inverse table B size");
  MINMAXMOY(Z1[_i],n,1,"landmark table size");
  MINMAXMOY(k-1,n,1,"table W size");
  MINMAXMOY(Z2[_i],n,1,"own color/hash table size");

  /* pointeurs qui ne servent plus à rien */
  free(Z1);
  free(Z2);
  if(agmnt) free(K);
  else{ // ne sert plus pour DCR
    free(F);
    F=NULL;
  }

  /* affiche la distribution des tailles de table */
  PrintDistribution(Z,n,10,"routing table size");
  free(Z); /* ne sert plus à rien */
  printf("- theoretical average: 2√(n*ln(n*ln(n))) = %i\n",(int)(2*sqrt(n*log(n*log(n)))));
  BARRE();

  /* assemble les tables en une seule pour le retour */
  NALLOC(rs_dcr_tables,RT,1);
  RT->B=B;
  RT->W=W;
  RT->S=S;
  RT->H=H;
  RT->C=C;
  RT->n=n;
  RT->CONT=CONT; // pour AGMNT seulement, NULL sinon
  RT->F=F; // pour AGMNT seulement, NULL sinon
  ALLOCZ(RT->dist,n,S[_i]?S[_i]->D:NULL); /* distances partielles */

  printf("total time: %s\n",TopChrono(2));
  return RT;
}


static int rs_dcr_length_rec(int u, int v, int w, int a, rs_dcr_tables *X)
/*
  Fonction récursive donnant la longueur de la route de u à v avec les
  tables X initialisées par dcr, et l'en-tête (w,a):
  - w=landmark intermédiaire (s ou t, w=s par défaut)
  - a=nca(u,v) dans l'arbre du landmark w (a<0 par défaut)
*/
{
  DEBUG(printf("  \nu=%i v=%i: ",u,v););

  // on est arrivé
  if(u==v){ DEBUG(printf("u=v\n");); return 0; }
  int i;

  // v dans B[u] ? (NB: B[u] existe toujours)

  i=SetSearch(v,X->B[u]->node,X->B[u]->n,1);
  // si v dans B[u]:u -> v
  if(i>=0){ DEBUG(printf("in B[u]\n");); return X->B[u]->dist[i];}

  // v n'est pas dans B[u]
  // est-ce que v est dans la table des landmarks ?

  if(X->C[v]==0){ // 0=couleur des landmarks
    DEBUG(printf("%i is a landmark\n",v););
    return X->S[v]->D[u]; // dist(u,v), v=landmark
  }

  // v n'est pas landmark
  // est-on arrivé au responsable de v ?

  if((a<0)&&(X->C[u]!=X->H[v])){ // si pas encore au responsable
    u=X->W[u]->node[X->H[v]]; // next-hop de u vers le responsable de v
    DEBUG(printf("go to %i the closest node of color %i, the hash of %i (a=%i and w=%i)",u,X->H[v],v,a,w););
    return 1 + rs_dcr_length_rec(u,v,w,a,X);
  }

  // on est passé par (ou on est sur) le responsable de v ?

  if(a<0){ // on est arrivé au responsable de v
    int w1=X->B[w]->vpd; // landmark le +proche de la source (=w si a<0)
    int w2=X->B[v]->vpd; // landmark le +proche de cible (=v)
    param_bfs *Y1=X->S[w1]; // l'arbre de w1
    param_bfs *Y2=X->S[w2]; // l'arbre de w2
    int a1=nca_bfs(u,v,Y1); // ancêtre commun entre u et v dans Y1
    int a2=nca_bfs(u,v,Y2); // ancêtre commun entre u et v dans Y2
    int d1=dist_nca(u,v,a1,Y1->D); // d1=dist(u,v) dans Y1
    int d2=dist_nca(u,v,a2,Y2->D); // d2=dist(u,v) dans Y2
    if(d1<d2) w=w1,a=a1; else w=w2,a=a2;

    /* la ligne suivante est une optimisation: si d1=d2, alors on a
       intérêt de choisir l'ancêtre a1 ou a2 le plus loin de u cela
       laisse plus de chances à l'algo de court-circuiter le routage
       dans l'arbre. */
    if((d1==d2)&&(Y1->D[u]-Y1->D[a1]>=Y2->D[u]-Y2->D[a2])) w=w1,a=a1;

    DEBUG(
          printf("node in charge of %i reached\n",v);
          printf("go to a=%i, the nca of %i and %i in the tree of landmark w=%i\n",a,u,v,w);
          );
  }

  // ici on a:
  //  w=landmark intermédiaire (landmark de s ou de t)
  //  a=ancêtre commun entre u et v dans l'arbre de w
  if(u==a){ // si u est arrivé au bon ancêtre
    DEBUG(printf("ancestor a=%i reached\n",a););
    return X->S[w]->D[v] - X->S[w]->D[a];
  }

  // ici il faudrait ajouter les racourcis, si un des ancêtres de v
  // dans l'arbre de w (stockés dans l'étiquette de v) est dans B[u]

  u=X->S[w]->P[u]; // on remonte dans l'arbre de w
  DEBUG(printf("go up to a=%i in the tree of landmark w=%i",a,w););
  return 1 + rs_dcr_length_rec(u,v,w,a,X);
}

int rs_dcr_length(int u, int v, rs_dcr_tables *X)
/*
  Renvoie le nombre de sauts du routage selon les tables générées par
  rs_dcr() pour router un message de u à v, ou bien -1 si la route n'a
  pu être déterminée. Dans X on a toutes les tables nécessaires au
  schéma. Si u<0, on réalise quelques tests de bases sur les tables
  X. La fonction fait essentiellement appel à une fonction recursive
  où la gestion d'un en-tête est nécessaire.
*/
{
  if(u<0){
    if(X==NULL) return 1;
    if(X->B==NULL) return 1;
    if(X->W==NULL) return 1;
    if(X->S==NULL) return 1;
    if(X->H==NULL) return 1;
    if(X->C==NULL) return 1;
    return 0;
  }

  return rs_dcr_length_rec(u,v,u,-1,X);
}


static int rs_agmnt_length_rec(int u, int v, int s, int w, rs_dcr_tables *X)
/*
  Fonction récursive donnant la longueur de la route de u à v avec les
  tables X initialisées par agmnt, et l'en-tête (s,w):
  - s=landmark pour un routage via landmark (<0 par défaut)
  - w=nca(u,v,T_s) si s>=0

  L'algorithme est le suivant:
  1. si v est dans la boule de u, alors on route directement vers v
  2. si v est un landmark, alors on route directement vers v
  3. sinon, on route vers le plus proche sommet de la boule u dont
     la couleur = hash(v). Une fois en ce sommet on route via la
     meilleure des deux options:
     - via un des landmarks (via le nca w)
     - via une boule contiguë
  Le point 3 nécessite la gestion d'un en-tête.
*/
{
  DEBUG(printf("  \nu=%i v=%i: ",u,v););

  // on est arrivé
  if(u==v){ DEBUG(printf("u=v\n");); return 0; }
  int i;

  // v dans B[u] ? (NB: B[u] existe toujours)

  i=SetSearch(v,X->B[u]->node,X->B[u]->n,1);
  // si v dans B[u]: u -> v
  if(i>=0){ DEBUG(printf("v is in B[u]\n");); return X->B[u]->dist[i]; }

  // v n'est pas dans B[u]
  // est-ce que v est un landmark ? (dans la table des landmarks)

  if(X->C[v]==0){ // 0=couleur des landmarks
    DEBUG(printf("%i is a landmark\n",v););
    return X->S[v]->D[u]; // dist(u,v), v=landmark
  }

  // v n'est pas landmark
  // est-on arrivé au responsable de v ?

  if((s<0)&&(X->C[u]!=X->H[v])){ // si pas encore au responsable
    u=X->W[u]->node[X->H[v]]; // next-hop de u vers le responsable de v
    DEBUG(
          printf("go to %i the next-hop to the closest node of color %i, the hash of %i",
                 u,X->H[v],v);
          );
    return 1 + rs_agmnt_length_rec(u,v,s,w,X);
  }

  // on est passé par (ou on est sur) le responsable de v
  // est-ce qu'on vient d'arrivé sur le responsable ?

  if(s<0){ // on arrive au responsable de v
    // ici v n'est pas landmark ni dans la boule de u
    // cherche i tq v=CONT[u][i].v (cherche binaire, il doit y être)
    contigue cont; cont.v=v;
    contigue *p=BSEARCH(&cont,X->CONT[u],X->F[X->C[u]],fcmp_contigue);
    DEBUG(
          if(p==NULL) return FAIL_ROUTING; // ne devrait pas arriver car v est dans CONT[u]
          );
    cont=*p; // ici cont.v=v
    if(cont.s<0){
      DEBUG(printf("routage via contigue-ball, d=%i\n",cont.d););
      return cont.d; // routage via boule contiguë
    }
    // routage via landmark s et nca w
    DEBUG(printf("routage via landmark %i and nca %i",cont.s,cont.w););
    return rs_agmnt_length_rec(u,v,cont.s,cont.w,X);
  }

  // on est passé par le responsable de v
  // on monte vers le père du landmark, sauf si on arrive au nca w
  if(u==w){ // w=s est possible
    DEBUG(printf("arrive at nca %i of landmark tree %i\n",w,s););
    return X->S[s]->D[v] - X->S[s]->D[w]; // distance entre w et v dans T_s
  }
  u=X->S[s]->P[u]; // u=père(u), NB: u<>root car u<>w=nca
  DEBUG(printf("routing to the parent of u in the landmark tree %i",s););
  return 1 + rs_agmnt_length_rec(u,v,s,w,X);
}


int rs_agmnt_length(int u, int v, rs_dcr_tables *X)
/*
  Renvoie le nombre de sauts du routage selon les tables générées par
  rs_dcr() pour AGMNT pour router un message de u à v, ou bien -1 si
  la route n'a pu être déterminée. Dans X on a toutes les tables
  nécessaires au schéma. Si u<0, on réalise quelques tests de bases
  sur les tables X. La fonction fait essentiellement appel à une
  fonction recursive où la gestion d'un en-tête est nécessaire.
*/
{
  if(u<0){
    if(rs_dcr_length(-1,0,X)==1) return 1;
    if(X->CONT==NULL) return 1;
    if(X->F==NULL) return 1;
    return 0;
  }

  return rs_agmnt_length_rec(u,v,-1,-1,X);
}


rs_tzrplg_tables *rs_tzrplg(graph* G, double t)
/*
  Calcule les tables de routage selon le schéma tz_rplg pour le graphe
  G, une adaptation du schéma de Thorup et Zwick avec les landmarks
  sur les sommets de plus haut degré.

  Cet algorithme est spécialisé pour les graphes de type RPLG(n,t). Le
  paramètre t attendu (power-law exponent) est celui du graphe G
  fournit. Les performances de ce schéma sont meilleures si le
  paramètre t est le bon, mais marche quel que soit t>1.5. Les valeurs
  de t et de SETT.variant permettent de calculer le nombre de landmarks.
  L'ensemble des landmarks est aussi nommé "core" du graphe par Chung
  & Lu.

  On calcule deux tables: B et L. La table B[u], pour chaque sommet u,
  contient tous les sommets strictement plus proche que son plus
  proche landmark. La table L[u], pour chaque sommet u, contient le
  next-hop vers de u vers le landmark le plus proche de u selon
  l'arbre de +cc enraciné dans le landmark.

  Rem: dans [CSTW12], pour les BC graphs, pour les moyennes ils
  prennent probablement n=10K et non n=+grande composante connexe
  (7K), ce qui change les choses.
*/
{
  printf("\nTZ RPLG\n");
  BARRE();

  TopChrono(1); /* reset du chrono tmp */
  TopChrono(2); /* reset du chrono total */

  int const n=G->n;
  double gamma; /* gamma = paramètre fonction de t */
  int core_size; /* core_size = nombre de landmarks */
  int i,u;

  /*** Calcul des landmarks ***/
  /* C[i]=liste des landmarks, i=0..core_size-1 */

  // calcule D = liste triée (ordre croissant) des degrés des sommets
  // ou permutation aléatoire des sommets (si SETT.variant=2)
  int *D;
  if(SETT.variant<2) D=SortInt(G->d,NULL,n,1,NULL,SORT_INDEXi);
  if(SETT.variant==2){ // permutation aléatoire
    ALLOCZ(D,n,_i);
    Permute(D,n);
  }

  // calcule core_size, dépend de SETT.variant et de t
  if((SETT.variant==0)&&(t>1.5)){
    gamma=(double)(t-2.0)/(double)(2.0*t-3.0);
    core_size=ceil(pow(n,gamma));
  }
  if((SETT.variant==1)&&(t>1.5)){
    // C = { u : deg(u)>(n^gamma')/4 }, gamma'=(1-gamma)/(t-1)=1/(2t-3)
    gamma=1.0/(double)(2.0*t-3.0);
    u=ceil(pow(n,gamma));
    // cherche le 1er sommet de degré <= u
    i=n-1; // part de la fin (haut degré)
    while((i>=0)&&(G->d[D[i--]]>u));
    core_size=i/4;
  }
  if((SETT.variant==2)&&(t>0)) core_size=(int)t;
  if(t<0) core_size=(int)(-t);
  if(t==0) core_size=ceil(sqrt(n));

  core_size=max(core_size,0);    // core_size >= 0
  core_size=min(core_size,n); // core_size <= n

  // C=liste des landmarks
  NALLOCZ(int,C,core_size,D[n-_i-1]); // de +haut degré (ou sommets aléatoires)

  // affiche C et sa densité
  for(i=u=0;i<core_size;i++) u += G->d[C[i]];
  printf("- core degree: ");
  APERCU(G->d[D[n-_i-1]],core_size,10,2);
  free(D); /* ne sert plus à rien */
  printf("- core size: %i",core_size);
  if((SETT.variant==0)&&(t>1.5)) printf(" (n^%g)",gamma);
  if((SETT.variant==1)&&(t>1.5)) printf(" (deg>n^%g)",gamma);
  if(t==0) printf(" (sqrt(n))");
  printf("\n");
  printf("- sum of cluster's degrees: %i",u);
  if(u*100>n) printf(" (%.2lfn)",(double)u/(double)n);
  printf("\n- time to construct core: %s\n",TopChrono(1));

  /*** Construction des tables L ***/

  // L[u]->node[i] = identifiant du i-ème landmark
  // L[u]->dist[i] = distance entre u et L[u]->node[i]
  // lmin[u] = distance entre u et son plus proche landmark
  // label[u] = indice i du landmark le plus proche de u

  NALLOCZ(table*,L,n,new_table(core_size)); // n tables L de taille core_size
  NALLOCZ(int,lmin,n,n); // par défaut lmin[u]=n
  NALLOC(int,label,n);

  int l;
  param_bfs *X;

  for(i=0;i<core_size;i++){ // on fait un bfs() pour chaque landmark
    l=C[i]; // l=i-ème landmark
    X=bfs(G,l,NULL); // bfs() depuis l
    for(u=0;u<n;u++){
      L[u]->node[i]=l;
      L[u]->dist[i]=X->D[u];  // dist(u,l)
      if(X->D[u]<lmin[u]){ // landmark plus proche ?
        lmin[u]=X->D[u]; // NB: le rayon de B[u] sera lmin[u]-1
        label[u]=i; /* NB: L[u]->node[label[u]]=landmark le plus proche de u */
      }
    }
    free_param_bfs(X);
  }
  free(C);
  printf("- time to construct tables L: %s\n",TopChrono(1));

  /*** Construction des tables B ***/

  NALLOCZ(table*,B,n,NULL); // tableau de n tables B (vides au départ)
  X=new_param_bfs(); // pour bfs() depuis u
  X->clean=1; // initialisation complète des distances, puis partielle

  /* construit la boule B[u] de rayon lmin[u]-1 avec bfs(u,.) */

  for(u=0;u<n;u++){
    X->hmax=max(0,lmin[u]-1); // la boule contient les sommets
                              // strictement plus proche que le coeur
    B[u]=new_table(0);
    // si B n'est pas vide, alors on fait un BFS pour calculer B
    if(X->hmax){
      bfs(G,u,X);
      B[u]->n=(X->n)-1; // taille de B[u] (sans u)
      /* copie les sommets (et leur distance) du bfs() en supprimant u */
      ALLOCZ(B[u]->node,B[u]->n,X->file[_i+1]); /* =i-ème sommet de B[u] */
      ALLOCZ(B[u]->dist,B[u]->n,X->D[B[u]->node[_i]]); /* =distance du i-ème à u */
    }
    // si B est vide alors:
    else B[u]->n=0;
  }
  free_param_bfs(X);
  free(lmin); /* ne sert plus à rien */

  printf("- time to construct tables B: %s\n",TopChrono(1));

  /* tri des tables B */
  for(u=0;u<n;u++) if(B[u]) QSORT2(B[u]->node,B[u]->dist,B[u]->n,fcmp_int);
  printf("- time to sort tables B: %s\n",TopChrono(1));
  BARRE();

  /* taille totale des tables */
  NALLOCZ(int,Z,n,1); /* taille=1 au moins pour chaque sommet u */
  for(u=0;u<n;u++){ /* pour chaque sommet u */
    if(B[u]) Z[u] += B[u]->n;
    if(L[u]) Z[u] += L[u]->n;
  }

  /* affiche taille min/max et moyenne/écart type des différentes tables */
  MINMAXMOY(B[_i]->n,n,B[_i],"table B size");
  MINMAXMOY(L[_i]->n,n,L[_i],"table L size");

  /* affiche la distribution des tailles de table */
  PrintDistribution(Z,n,10,"routing table size");
  free(Z); /* ne sert plus à rien */
  BARRE();

  /* assemble les tables en une seule pour le retour */
  NALLOC(rs_tzrplg_tables,RT,1);
  RT->B=B;
  RT->L=L;
  RT->label=label;
  RT->n=n; // besoin pour libérér les n tables

  printf("total time: %s\n",TopChrono(2));
  return RT;
}


int rs_tzrplg_length(int u, int v, rs_tzrplg_tables *X)
/*
  Renvoie le nombre de sauts du routage selon les tables générées par
  rs_tzrplg() pour router un message de u à v, ou bien -1 si la route
  n'a pu être déterminée. Dans X on a toutes les tables nécessaire au
  schéma, notamment les tables B et L. Si u<0 alors on teste la
  validité des tables (et on renvoie une valeur non-nulle en cas
  d'erreur).
*/
{
  if(u<0){
    if(X==NULL) return 1;
    if(X->B==NULL) return 1;
    if(X->L==NULL) return 1;
    return 0;
  }

  DEBUG(printf("  \nu=%i v=%i: ",u,v););

  // on est arrivé
  if(u==v){ DEBUG(printf("u=v\n");); return 0; }

  // routage dans la boule de u
  // v dans B[u] ?

  if(X->B[u]){
    int i=SetSearch(v,X->B[u]->node,X->B[u]->n,1);
    // si v dans B[u]: u -> v
    if(i>=0){
      DEBUG(
            printf("in B[u], distance %i: (", X->B[u]->dist[i]);
            int _v;
            for(_v=0;_v<X->B[u]->n;_v++)
              printf("%i,", X->B[u]->node[_v]);
            printf(")\n");
            );
      return X->B[u]->dist[i];
    }
  }

  // routage via le plus proche landmark de v
  // route: u -> lv -> v (aucun raccourci, voir Algo. 1 dans CSTW12)

  if(X->L[u]){
    // On doit récupérer 2 entrées: L[u][lv] et L[v][lv]. Pour cela on
    // doit d'abord trouver l'identité de lv qui se trouve dans
    // l'étiquette de v:
    int lv = X->label[v];
    if(X->L[v])
        return X->L[u]->dist[lv] + X->L[v]->dist[lv];
  }

  // y'a un problème, pas d'entrée pour v
  DEBUG(printf("fail: no route found when routing from %i to %i \n",u,v););
  return FAIL_ROUTING;
}


rs_bc_tables *rs_bc(graph* G, int k)
/*
  Schéma de routage selon Brady-Cowen 2006.  Le stretch est additif
  est <= 2k. En particulier, si k=0, il s'agit d'un routage de plus
  court chemin.

  Principe: On construit un arbre BFS (=T) enraciné dans le sommet de
  plus haut degré (=center). Le coeur (=C) est la boule de rayon k
  depuis la racine de T. Dans l'article d'origine, k=d/2 avec d pair.

  On construit une liste (=L) de BFS couvrant G ainsi qu'une forêt
  (=H) de BFS de G comme suit. Au départ, L={T}, et H est la forêt
  T\C. Puis, pour chaque arête {u,v} de G\C\T, on vérifie si l'ajoût
  de {u,v} à H crée un cycle ou pas. Si on ne crée pas de cycle, on
  met à jour la forêt H en lui ajoutant {u,v}. Si on crée un cycle, on
  calcule un BFS de G de racine u (ou v) qu'on ajoute à L (on favorise
  le sommet de plus grand degré sans les arêtes de T).

  Une fois toutes les arêtes {u,v} ainsi balayées, on cacule pour
  chaque composantes connexes de H un BFS. On obtient une forêt
  couvrante qu'on ajoute à L.

  L'algorithme de routage de u à v consiste simplement à router dans
  l'arbre A de L contenant u et v et qui minimise dist_A(u,v).
*/
{
  int const n=G->n;
  int u,v,center,x,y,d,i;

  printf("\nBRADY-COWEN\n");
  BARRE();

  TopChrono(1); /* reset du chrono tmp */
  TopChrono(2); /* reset du chrono total */

  /* trouve un sommet center de degré max, v=deg(center) */
  for(u=v=center=0;u<n;u++) if(G->d[u]>v) v=G->d[center=u];
  printf("- degree of the center: %i (id:%i)\n",v,center);

  /* calcule l'arbre T (bfs) */

  // on construit l'arbre en deux temps, d'abord on récupère le coeur
  // de rayon k, puis on poursuit en couvrant tout le graphe

  param_bfs* T_bfs=new_param_bfs(); // arbre de racine center
  T_bfs->clean=1;
  T_bfs->hmax=k;
  bfs(G,center,T_bfs);
  int core_size=T_bfs->n; // taille du coeur
  NALLOCZ(int,C,core_size,T_bfs->file[_i]); // C=liste des sommets du coeur
  printf("- core: "); APERCU(C[_i],T_bfs->n,10,2);
  printf("- core size: %i\n",core_size);

  // on finit la construction de T
  T_bfs->cont=1;
  T_bfs->hmax=-1; // le bfs() va jusqu'au bout
  bfs(G,center,T_bfs); // T_bfs=bfs() de tout G
  printf("- excentricity of the center: %i\n",T_bfs->radius);
  printf("- time to construct the core and T: %s\n",TopChrono(1));

  // S[u]=-2 ssi u est dans le coeur, -1 sinon
  NALLOCZ(int,S,n,-1);
  for(i=0;i<core_size;i++) S[C[i]]=-2;
  free(C);

  /* calcule le graphe H */

  // au début H=T\C, ajoute à H les arête de T
  graph* H=new_subgraph(G); // on créer un graphe vide H de la taille de G
  for(u=0;u<n;u++){
    x=T_bfs->P[u]; // x=père de u dans T
    // ajoute {u,x} à H si u et son père x ne sont pas dans le coeur
    if((x>=0)&&(S[x]!=-2)&&(S[u]!=-2)) ADD_EDGE(H,u,x);
  }

  /* calcule les composantes connexes de H, via un DFS */
  param_dfs* H_dfs=new_param_dfs(n);
  ALLOCZ(H_dfs->C,n,S[_i]); // copie S dans ->C pour les sommets interdits
  H_dfs=dfs(H,0,H_dfs); // DFS depuis un sommet arbitraire
  int const nc=H_dfs->nc; // sauvegarde le nombre de composantes de H
  printf("- time to construct and to traverse (dfs) T\\C: %s\n",TopChrono(1));

  /* convertit les composantes en "représentant" pour FindSet() */
  // au départ couleur[u] est un indice
  // à la fin couleur[u] est un sommet source de dfs sur H

  int *couleur=H_dfs->C; // couleur[u]=componsante du sommet u de H
  for(u=0;u<n;u++){
    if(S[u]==-2) continue;
    couleur[u]=H_dfs->R[couleur[u]];
  }

  /*** calcule la liste L des BFS ***/

  // pour toutes arêtes uv de G, ajouter uv à H si cela ne crée pas de
  // cycle, sinon on calcule un BFS enraciné en u ou v (deg max dans
  // G\H) qu'on ajoute à L

  NALLOCZ(int,rang,n,0); // pour l'heuristic de FindSet()
  NALLOC(param_bfs*,L,n); // L=liste des BFS, L[i]=i-ème BFS
  NALLOCZ(param_bfs*,L_bfs,n,NULL); // L_bfs[u]=BFS pour le sommet u
  L[0]=L_bfs[center]=T_bfs; // on met T_bfs dans L et L_bfs
  int nbfs=1; // nombre de BFS dans la liste L
  int no_cycle=0; // nombre d'arêtes ne créeant pas de cycle

  for(u=0;u<n;u++){ // pour tous les sommets u de G
    if(S[u]==-2) continue; // ne rien faire si u est dans le coeur
    d=G->d[u]; // d=degré(u) dans G
    for(i=0;i<d;i++){
      v=G->L[u][i]; // v=i-ème voisin de u
      if(S[v]==-2) continue; // // ne rien faire si v est dans le coeur
      if((T_bfs->P[u]==v)||(T_bfs->P[v]==u)) continue; // ne rien faire si {u,v} dans E(T)
      if(u>=v) continue;
      // ici u<v
      x=UF_Find(u,couleur); // x=représentant de u
      y=UF_Find(v,couleur); // y=représentant de v
      if(x==y){ // si même représentant alors on fait un BFS depuis u ou v
        if((L_bfs[u])||(L_bfs[v])) continue; // BFS déjà calculé
        // ici, on a jamais fait de BFS ni depuis u ni depuis v
        // on enracine le BFS en u ou v selon le degré de G-H
        x=(G->d[u]-H->d[u] > G->d[v]-H->d[v])? u : v;
        L[nbfs++]=L_bfs[x]=bfs(G,x,NULL); // met à jour L et L_bfs
      }
      else{ // si pas même couleur alors pas de cycle
        ADD_EDGE(H,u,v);
        no_cycle++;
        UF_Union(x,y,couleur,rang); // fusion pour UF_Find()
      }
    }
  }

  free(rang);
  x=no_cycle+nbfs-1; // x=nb d'arêtes dans G\C\T
  printf("- #edges in C: %i\n",nb_edges(G)-x-n+core_size);
  printf("- #edges in G\\C\\T: %i\n",x);
  printf("- #edges added to T\\C to make H: %i\n",no_cycle);
  printf("- #bfs trees computed from edges not in H: %i\n",nbfs-1);
  printf("- time to construct H and these bfs trees: %s\n",TopChrono(1));

  /*** calcule un BFS pour chaque composante de H ***/

  param_bfs* H_bfs=new_param_bfs();
  H_bfs->clean=0; // très important pour faire l'union de BFS (ne pas initialiser H_bfs->D)
  H_bfs->D=S; // pour sélectionner les sommets de G\S (surtout ne pas faire free(S) ...)

  // lance un BFS depuis chaque composante de H, à partir des racines
  // R[i] (du dfs de H) qui sont leur propre représentant
  for(i=x=0;i<nc;i++){ // x=nombre de BFS calculés dans H
    u=H_dfs->R[i];
    if(u==UF_Find(u,couleur)){
      bfs(H,u,H_bfs); // superpose les BFS de H
      x++;
    }
  }
  printf("- #components of T\\C: %i\n",nc);
  printf("- #components of H: %i\n",x);
  printf("- time to construct the bfs forest for H: %s\n",TopChrono(1));
  free_param_dfs(H_dfs);
  free_graph(H);
  BARRE();

  /* taille totale des tables */
  NALLOC(int,Z,n); /* Z[u]=taille de la table de u, doit être au moins 1 */
  for(u=0;u<n;u++){ /* pour chaque sommet u */
    Z[u]=nbfs+1; // doit être au moins 1
    if(S[u]!=-2) Z[u]++; // si pas dans le coeur (à cause de H)
  }

  /* affiche la distribution des tailles de table */
  PrintDistribution(Z,n,10,"routing table size");
  free(Z); /* ne sert plus à rien */
  BARRE();

  /* transforme H en véritable forêt couvrante (les champs ->P et ->D
     des sommets du coeur n'étant pas forcément cohérent), puis
     l'ajoute à la liste L. Il faut bien sûr que la forêt ne soit pas
     vide. */

  if(nc){ // si H possède au moins un sommet, alors nc>0
    // corrige H_bfs pour qu'il soit une forêt couvrante, sinon
    // dist_bfs() dans _length() peuvent ne pas marcher
    // puis ajoute H_bfs à L
    for(u=0;u<n;u++)
      if(S[u]==-2){
        H_bfs->P[u]=-1;
        H_bfs->D[u]=0;
      }
    L[nbfs++]=H_bfs;
  }
  REALLOC(L,nbfs); // réduit L

  /* assemble les tables en une seule pour le retour */
  NALLOC(rs_bc_tables,RT,1);
  RT->L=L;
  RT->Lu=L_bfs;
  RT->nbfs=nbfs;
  ALLOCZ(RT->dist,n,L_bfs[_i]?L_bfs[_i]->D:NULL); // distances partielles

  printf("total time: %s\n",TopChrono(2));
  return RT;
}


int rs_bc_length(int u, int v, rs_bc_tables *X)
/*
  Renvoie le nombre de sauts du routage selon les tables générées par
  rs_bc() pour router un message de u à v, ou bien -1 si la route n'a
  pu être déterminée. Dans X on a toutes les tables nécessaire au
  schéma, notamment les tables ... Si u<0 alors on teste la validité
  des tables (et on renvoie une valeur non-nulle en cas d'erreur).

  Rem: on pourrait obtenir des routes plus courtes en faisant du
  pas-à-pas plutôt que de router dans l'arbre.
*/
{
  if(u<0){
    if(X==NULL) return 1;
    if(X->L==NULL) return 1;
    if(X->Lu==NULL) return 1;
    return 0;
  }

  DEBUG(printf("Routing from %i to %i\n",u,v););

  // 1) on est arrivé
  if(u==v) return 0;

  // 2) est-ce que u ou v est la racine d'un des BFS de L ?
  if(X->Lu[u]) return X->Lu[u]->D[v];
  if(X->Lu[v]) return X->Lu[v]->D[u];
  DEBUG(
        printf("ni u ni v ne sont racines d'un BFS\n");
        PRINT(X->nbfs);
        );

  // 3) calcule la distance dans entre u et v dans le meilleur arbre de L
  int d,i,d0=INT_MAX; // d0=distance min recherchée
  for(i=0;i<X->nbfs;i++){ // parcourt les arbres de L
    d=dist_bfs(u,v,X->L[i]); // d=dist(u,v) dans le i-ème arbre de L
    if(d>=0) d0=min(d0,d); // met à jour la distance min
  }

  if(d0<INT_MAX) return d0;
  return FAIL_ROUTING;
}


rs_hdlbr_tables *rs_hdlbr(graph* G, int k)
/*
  Calcule les tables de routage selon le schéma HDLBR pour le graphe
  G, une adaptation du schéma tz_rplg en name-independant.

  Cet algorithme est spécialisé pour les graphes de type RPLG(n,t).
  L'algorithme HDLBR, à l'instar de TZ_RPLG, est paramétré par défaut
  à un nombre de landmarks fixé à k=n^x=n^1/2:

    " We set x=1/2 because this setting minimizes the storage overhead,
    making routing table size of landmarks and average routing table
    size of non-landmark nodes both bounded by Õ(n^1/2) bits. "
*/
{
  printf("\nHDLBR\n");
  BARRE();

  TopChrono(1); /* reset du chrono tmp */
  TopChrono(2); /* reset du chrono total */

  int const n=G->n;
  int i,u,v;

  /*** Calcul des landmarks ***/
  // Core=liste des landmarks, les k sommets de plus haut degré

  // récupère la liste des identifiants des noeuds triée par degré
  int *D=SortInt(G->d,NULL,n,1,NULL,SORT_INDEXi); /* D=liste triée par degrés croissant des noeuds */

  // Core=liste des landmarks=liste des sommets de plus haut degré
  NALLOCZ(int,Core,k,D[n-_i-1]);

  // Trie le coeur par identifiants (utile pour setSearch lors du routage)
  QSORT(Core,k,fcmp_int);
  printf("- time to construct the Core: %s\n",TopChrono(1));
  BARRE();

  free(D);

  printf("- #landmarks: %i",k);
  printf(" (ceil{√n}=%i)\n",(int)ceil(sqrt(n)));
  printf("- landmark list: ");
  APERCU(Core[_i],k,10,2);
  printf("- landmark degrees: ");
  APERCU(G->d[Core[_i]],k,10,2);
  for(i=u=0;i<k;i++) u += G->d[Core[i]]; // somme des degrés des landmarks
  printf("- average landmark's degree: %.2lf\n",(double)u/(double)n);
  printf("- time to construct landmarks: %s\n",TopChrono(1));

  /*** Construction des tables L ***/
  // L[u] est définie pour tout les sommets u
  // L[u]->node[i]=parent du sommet u dans l'arbre BFS du i-ème landmark
  // L[u]->vpd[i]=indice de l(u), le plus proche landmark de u

  NALLOCZ(table*,L,n,new_table(k)); // n tables de taille k>0
  // par défaut L[u]->vpd=-1, il faut l'initialiser à 0
  for(u=0;u<n;u++) {
    L[u]->vpd=0; // L[u]->vpd=indice du landmark le plus proche de u
    L[u]->n=k;
    ALLOCZ(L[u]->node,k,-1);
    ALLOCZ(L[u]->dist,k,-1);
  }
  param_bfs *X=new_param_bfs(); // structure utilisée pour le résultat du BFS depuis u
  X->clean=1; // initialisation complète des distances, puis partielle

  for(i=0;i<k;i++){
    v=Core[i]; // v=landmark numéro i
    bfs(G,v,X);
    for(u=0;u<n;u++){
      L[u]->node[i]=X->P[u]; // père de u dans l'arbre de racine v
      L[u]->dist[i]=X->D[u]; // dist(u,v)
      if(X->D[u]<L[u]->dist[L[u]->vpd]) L[u]->vpd=i; // met à jour L[u]->vpd
    }
  }
  free_param_bfs(X);
  printf("- time to construct tables L: %s\n",TopChrono(1));

  // calcule la distance inter-landmark
  for(i=u=0;u<k;u++) // i=distance inter-landmark
    for(v=u+1;v<k;v++)
      i=max(i,L[Core[u]]->dist[v]);
  printf("- inter-landmark distance: %i\n",i);
  printf("- time to compute this distance: %s\n",TopChrono(1));


  /*** Construction des tables B ***/
  // B[u] est définie pour tout sommet u
  // B[u]->node=liste des sommets à distance < dist(u,l(u))
  // B[u]->dist=distance de ces sommets à u
  // B[u] contient en plus l(u) qui est toujours B[u]->node[0]
  // Si u est un landmark, alors B[u]={u}, sinon u n'est pas
  // stocké dans B[u].

  NALLOCZ(table*,B,n,new_table(0)); // n tables vides au départ
  X=new_param_bfs(); // structure utilisée pour le résultat du bfs depuis u
  X->clean=1; // initialisation complète des distances, puis partielle

  for(u=0;u<n;u++){
    X->hmax=max(0,L[u]->dist[L[u]->vpd]-1); // hmax=dist(u,l(u))-1
    bfs(G,u,X);
    B[u]->n=X->n; // NB: ici X->node[0]={u}
    // si u est landmark alors B[u]={u}, sinon on remplace dans B[u]
    // le sommet u par l(u). Dans tous les cas, |B[u]| = X->n.
    ALLOCZ(B[u]->node,B[u]->n,X->file[_i]); // B[u]->node[i]=i-ème sommet de B[u]
    ALLOCZ(B[u]->dist,B[u]->n,X->D[B[u]->node[_i]]); // B[u]->dist[i]=distance du i-ème à u
    i=L[u]->vpd; // i=indice de l(u)
    if(Core[i]!=u){ // si u n'est pas un landmark
      B[u]->node[0]=Core[i];
      B[u]->dist[0]=L[u]->dist[i];
    }
    //free(L[u]->dist); // ne sert plus à rien
    //L[u]->dist=NULL;
  }
  free(X);
  printf("- time to construct tables B: %s\n",TopChrono(1));

  /*** Calcul de la taille des boules inverse ***/
  // D[u]=taille de la boule inverse de u, c'est-à-dire de B[u] mais
  // sans l(u).

  ALLOCZ(D,n,0); // compteurs à 0
  for(u=0;u<n;u++)
    for(i=1;i<B[u]->n;++i) // i>0, ne compte pas B[u]->node[0]=l(u)
      D[B[u]->node[i]]++;

  printf("- time to compute inverse ball sizes: %s\n",TopChrono(1));

  /* H[u]=0..k-1, hash du sommet u */
  int *H=MakeHash(NULL,n,k,SETT.hash);

  /*
    On ne construit pas la table couleur car elle n'est pas nécessaire
    pour le routage, en distribué elle sert à faire la "traduction" du
    schéma étiquetté vers le schéma name-independant. Ici cette table
    est un entier qui compte le nombre d'entrées qu'elle aurait dû
    avoir.
  */

  int *F;
  FREQMINMAX(F,k,H,n,"the hash"); /* fréquence des hashs (sert pour taille des tables) */
  printf("- time to compute hash values: %s\n",TopChrono(1));

  /* tri des tables B */
  for(u=0;u<n;u++)
    if(B[u]) QSORT2(B[u]->node,B[u]->dist,B[u]->n,fcmp_int);
  printf("- time to sort tables B: %s\n",TopChrono(1));
  BARRE();

  /* taille totale des tables */
  NALLOCZ(int,Z,n,1); /* taille=1 au moins pour chaque sommet u */
  for(u=0;u<n;u++){ /* pour chaque sommet u */
    if(B[u]) Z[u] += B[u]->n-1; /* -1 car le landmark l(u) est toujours dans B[u] */
    if(L[u]) Z[u] += L[u]->n;
    Z[u] += D[u]; /* vraie taille des boules inverses */
    i=L[u]->vpd;
    if(Core[i]==u) Z[u] += F[i]; // si u est un landmark
  }

  /* affiche taille min/max et moyenne/écart type des différentes tables */
  MINMAXMOY(B[_i]->n,n,B[_i],"table B size");
  MINMAXMOY(D[_i],n,1,"inverse ball size");
  MINMAXMOY(L[_i]->n,n,L[_i],"table L size");
  MINMAXMOY(F[_i],k,F[_i],"table Color size");
  free(D);
  free(F);

  /* affiche la distribution des tailles de table */
  PrintDistribution(Z,n,10,"routing table size");
  free(Z); /* ne sert plus à rien */
  BARRE();

  /* assemble les tables en une seule pour le retour */
  NALLOC(rs_hdlbr_tables,RT,1);
  RT->B=B;
  RT->L=L;
  RT->Core=Core;
  RT->core_size = k;
  RT->H=H;
  RT->n=n; // besoin pour libérér les n tables

  printf("total time: %s\n",TopChrono(2));
  return RT;
}


static int rs_hdlbr_length_rec(int u, int v, rs_hdlbr_tables *X, int lv)
/*
  Renvoie le nombre de sauts du routage selon les tables générées par
  rs_hdlbr() pour router un message de u à v, ou bien -1 si la route
  n'a pu être déterminée. Dans X on a toutes les tables nécessaire au
  schéma, notamment les tables B, C et L. Si u<0 alors on teste la
  validité des tables (et on renvoie une valeur non-nulle en cas
  d'erreur).

  Le paramètre lv est l'indice du plus proche landmark de, ou -1 s'il
  n'a pas pu être déterminé.

  L'algorithme de routage HDLBR de u à v est le suivant: (comme on est
  en name-independant on doit parfois trouver l'étiquette de v qui se
  trouve sur le landmark de couleur h(v)).
    1) si u=v alors on est arrivé
    2) si v appartient à B[u], u appartient à B[v] ou v est un landmark, router vers v en plus court chemin
    3) si lv<0, alors router vers le landmark de couleur h(v)
    4) si u=lv router vers v avec la boule inverse étendue de u
    5) sinon, router vers le landmark de v (lv)
*/
{
  DEBUG(printf("Routing from %i to %i \n", u,v););

  // 1) on est arrivé
  if(u==v) return 0;

  /** Routage dans la boule/boule inverse de u **/
  // 2) v dans B[u] ?
  if(X->B[u]){
    int i=SetSearch(v,X->B[u]->node,X->B[u]->n,1);
    // si v dans B[u]: u -> v
    if(i>=0) {
      DEBUG(printf("\t - Direct routing %i in B[%i] (distance %i) \n", v, u,X->B[u]->dist[i]););
      return X->B[u]->dist[i];
    }
  }
  // 2) u dans B[v] (ie., v dans B⁻¹[u]) ?
  if(X->B[v]){
    int i=SetSearch(u,X->B[v]->node,X->B[v]->n,1);
    // si u dans B[v]: u -> v
    if(i>=0) {
      DEBUG(printf("\t - Direct routing %i in C[%i] (distance %i) \n", v, u,X->B[v]->dist[i]););
      return X->B[v]->dist[i];
    }
  }
  // 2) v est un landmark ?
  if(X->L[u]){
    int i=SetSearch(v,X->Core,X->core_size,1);
    if (i>=0) {
      DEBUG(printf("\t - Direct routing %i is a landmark (distance %i)  \n", v, X->L[u]->dist[i]););
      return X->L[u]->dist[i];
    }
  }

  // 3) Si le header est vide (lv<0), alors on est pas encore passé
  // par h(v) et on veut router un pas vers h(v)
  if(lv<0){
    int hash = X->H[v]; // indice du landmark dans le tableau Core
    int hv = X->Core[hash]; // landmark responsable de v
    // si on est arrivé en h(v), routage vers le plus proche landmark de v
    if(u==hv) {
      DEBUG(printf("\t - Manager hv=%i reached, now going toward lv=%i \n", hv, X->Core[X->L[v]->vpd]););
      return rs_hdlbr_length_rec(u, v, X, X->L[v]->vpd);
    }

    DEBUG(printf("\t - Routing toward v's manager (hv=%i) \n", hv););
    // sinon on monte vers le père de u dans l'arbre de racine h(v)
    return 1 + rs_hdlbr_length_rec(X->L[u]->node[hash],v,X,-1);
  }

  // 4) routage via le plus proche landmark de v
  if(lv>=0){
    DEBUG(printf("\t - Routing toward lv=%i \n", X->Core[lv]););
    return 1 + rs_hdlbr_length_rec(X->L[u]->node[lv],v,X,lv);
  }
  // y'a un problème, pas d'entrée pour v
  DEBUG(printf("fail: no route found when routing from %i to %i \n",u,v););
  return FAIL_ROUTING;
}

int rs_hdlbr_length(int u, int v, rs_hdlbr_tables *X)
{
  if(u<0){
    if(X==NULL) return 1;
    if(X->B==NULL) return 1;
    if(X->L==NULL) return 1;
    if(X->Core==NULL) return 1;
    if(X->H==NULL) return 1;
    return 0;
  }

  return rs_hdlbr_length_rec(u,v,X,-1); // header vide au départ
}


static long route_uv(graph const* G, int u, int v, int h, int hmax,
                     int **dist, long **stat, int* L, int* M, param_bfs *X)
/*
  Remplit la table de statistiques stat[][] et aussi de distance
  dist[][] des sommets testés avec h=longueur du routage de u à v
  (dépend aussi de SCENARIO.dist). Dans le scenario SC_EDGES les
  distances ne sont pas mise à jour (la distance étant toujours
  1). Renvoie une valeur <0 si une erreur est survenue ou bien la
  distance entre u et v sinon. Le tableau n'est pas remplit si une
  erreur est survenue, en particulier si h>hmax.

  On pourrait calculer ici h=length(u,v,X), plutôt que de le passer
  comme paramètre. On pourrait ainsi calculer avant dist(u,v), et
  ensuite la passer comme paramètre à length(u,v,X,d) qui pourrait
  éventuellement l'exploiter.
*/
{
  if((h<0)||(h>hmax)){
    DEBUG(printf("FAIL !!!  %i->%i: #hop=%i\n",u,v,h););
    return -1; /* y'a un problème, sommet suivant */
  }

  int j,k,l,t;

  /* calcule k=dist(u,v) */
  if(SCENARIO.mode==SC_EDGES) k=1; /* pas de bfs() dans ce cas */
  else{ /* est-ce que dist(u,v) est déjà connue ? */
    if((dist[u]==NULL)&&(dist[v]==NULL)){
      if(SCENARIO.dist){ /* on calcule et stocke dist[u] */
        bfs(G,u,X);
        ALLOCZ(dist[u],G->n,X->D[_i]); /* alloue dist[u] et y copie X->D[] */
      }else{ /* ici on ne stocke pas dist[u] */
        X->hmax=h; /* borne sup sur la distance de u à v */
        bfs(G,u,X);
      }
      k=X->D[v]; /* k=dist(u,v) */
    }
    else k=dist[u]? dist[u][v] : dist[v][u]; /* k=dist(u,v) */
  }

  if(h<k){
    DEBUG(printf("FAIL !!!  %i->%i: #hop=%i dist(u,v)=%i\n",u,v,h,k););
    return -1; /* il y'a un problème, trop court */
  }

  /* ici il faut faire +1 dans stat[k][j] où j=h-k */
  j=h-k;
  if(j>=L[k]){ /* tableau stat[k] n'est pas assez grand */
    l=L[k]; /* sauvegarde L[k] */
    L[k]=max(j+1,l)<<1; /* on double la taille courante ou de h-k+1 */
    if(stat[k]==NULL) ALLOCZ(stat[k],L[k],0L); /* première fois */
    else{
      REALLOC(stat[k],L[k]); /* aggrandit stat[k] */
      for(t=l;t<L[k];t++) stat[k][t]=0L; /* initialise la fin du tableau */
    }
  }
  stat[k][j]++; /* une route de longueur h=k+j de plus */
  M[k]=max(M[k],j); /* détour max pour la distance k */

  return k; /* tout c'est bien passé */
}


int routing_test(graph* G, void* T, rt_length length, int hmax, int** distp)
/*
  Teste un scenario de routage pour le graphe G avec les tables de
  routage T et la fonction de longueur length(), puis affiche les
  distributions des longueurs de route, de distance et de stretch. Le
  scenario est décrit par la variable globale SCENARIO. La matrice
  distp[][] est une matrice partielle de distances du graphe
  (éventuellement calculées lors de la construction de T), permettant
  d'accélérer les tests. En effet, pour calculer le stretch on doit
  calculer la distance.

  Plus précisément, pour tout sommet u de G, distp[u], si non NULL,
  doit être la distance de u vers tous les sommets de G. Attention !
  un vecteur partiel de distance n'est pas autorisé. Il ne faut pas
  que distp[u] soit construit à l'aide de bfs() partiel par
  exemple. Il est cependant possible d'avoir distp[u]=NULL (car
  matrice partielle <> vecteur partiel). Si distp=NULL, alors aucune
  distance n'est pré-calculées. Le tableau distp n'est pas modifié.
  Seules les vecteurs de distance calculés par routing_test() sont
  libérés à la fin, charge à l'appelant de libérer les vecteurs de
  distp.

  La fonction renvoie une valeur non-nulle si une erreur s'est
  produite, et 0 sinon. La valeur de hmax indique la longueur maximum
  de routage autorisée. Cela permet de détecter des routes trop
  longues pour être correctes (et éviter une boucle infinie). Si
  hmax<0, alors on prend hmax=2n comme valeur par défaut.

  Pour trouver un petit graphe dont le stretch est > 3.00, on peut
  faire le script suivant:

  n=10; a=0; i=0; while [[ $(echo "$a <= 3.00" | bc) -eq 1 ]]; do a=$(./gengraph gabriel $n -seed $i -check routing scenario all agmnt -1 | grep -e "- maximum stretch:" | awk '{print $4}'); echo "n=$n, stretch=$a, seed=$i"; i=$((i+1)); done
*/
{
  if(SCENARIO.mode==SC_NONE) return 0;

  TopChrono(1);
  printf("\nROUTING TEST\n");
  BARRE();

  /* vérification de la table T */
  if(length(-1,0,T)) return 1;

  int const n=G->n;
  int u,v,i,j,k,t,h;
  int dmax; /* plus longue distance */
  int lmax; /* plus longue route */
  double x; /* pour les affichage de distributions */

  /* type "long" pour le comptage */
  long p,s,s2;
  long err=0L; /* nb de routage erronés */

  param_bfs *X=new_param_bfs(); /* pour le calcul de la distance */
  X->clean=1; /* pour appels multiples */

  /* dist[u][v]=distance entre u et v=0..n-1, n valeurs différentes au plus */
  /* on a dist[u]=NULL si on a pas encore calculé de bfs(u,...) */
  NALLOCZ(int*,dist,n,distp?distp[_i]:NULL); /* dist[u]=distp[u] ou NULL */

  /* stat[k][j]=#routage entre sommets à distance k et de longueur de k+j (j=détour) */
  NALLOCZ(long*,stat,n,NULL); /* stat[k]=NULL si pas encore eut de stat pour dist k */
  /* L[k]=taille du tableau stat[k] */
  NALLOCZ(int,L,n,0); /* taille nulle par défaut */
  /* M[k]=détour maximum (=longueur-k) rencontrée pour la distance k, M[k]<= L[k] */
  NALLOCZ(int,M,n,-1); /* par défaut M[k]<0 */
  if(hmax<0) hmax=n<<1;

  switch(SCENARIO.mode){

  case SC_ALL:
    p=(long)n*(long)(n-1); /* cast "(long)" important */
    if(2*lg(n)>(int)(8*sizeof(p)-1)) FatalError(33); /* dépassement arithmétique, p est trop grand */
    printf("- all-to-all pairs: %s pairs ...",millier(p));
    fflush(stdout);
    for(u=0;u<n;u++)
      for(v=0;v<n;v++)
        if(u!=v) err += (route_uv(G,u,v,length(u,v,T),hmax,dist,stat,L,M,X)<0);
    break;

  case SC_UNTIL:
    p=s=(long)n*(long)(n-1); /* cast "(long)" important */
    if(2*lg(n)>(int)(8*sizeof(p)-1)) FatalError(33); /* dépassement arithmétique, p est trop grand */
    printf("- all pairs until stretch ≥ %g ...",SCENARIO.stretch);
    fflush(stdout);
    t=randomu(n);
    for(i=0;i<n;i++)
      for(j=0;j<n;j++){
        if(i==j) continue;
        u=(i+t)%n,v=(j+t)%n;
        h=length(u,v,T);
        k=route_uv(G,u,v,h,hmax,dist,stat,L,M,X); /* k=dist(u,v) */
        if(k<0){ err++; continue; }
        if(h>=(k*SCENARIO.stretch)){ /* stop: stretch max atteint */
          s=(long)i*(long)(n-1)+(long)(j+(j<i)); /* s=#paires testées */
          i=j=n; /* pour arrêter les deux boucles. NB: après i>n */
        }
      }
    break;

  case SC_PAIR:
  case SC_NPAIRS:
    x=(SCENARIO.mode==SC_NPAIRS);
    p=x?n:SCENARIO.u;
    printf("- %srandom pairs: %s pair%s ...",x?"n ":"",millier(p),PLURIEL(p));
    fflush(stdout);
    for(i=0;i<p;i++){
      u=randomu(n);
      v=randomu(n-1); // NB: n>=2 car au moins une arête
      if(v>=u) v++; // u,v aléatoires dans [0,n[ avec u<>v
      err += (route_uv(G,u,v,length(u,v,T),hmax,dist,stat,L,M,X)<0);
    }
    break;

  case SC_EDGES:
    p=nb_edges(G)<<1;
    printf("- all neighbor pairs: %s pair%s ...",millier(p),PLURIEL(p));
    fflush(stdout);
    for(u=0;u<n;u++){
      p=G->d[u];
      for(i=0;i<p;i++){
        v=G->L[u][i];
        err += (route_uv(G,u,v,length(u,v,T),hmax,dist,stat,L,M,X)<0);
      }
    }
    break;

  case SC_ONE:
    u=SCENARIO.u;
    if(u>=n) FatalError(17);
    p=n-1;
    if(u<0) u=randomu(n);
    printf("- one-to-all pairs from %i: %s pair%s ...",u,millier(p),PLURIEL(p));
    fflush(stdout);
    for(v=0;v<n;v++)
      if(u!=v) err += (route_uv(G,u,v,length(u,v,T),hmax,dist,stat,L,M,X)<0);
    break;

  case SC_UV:
    u=SCENARIO.u;
    v=SCENARIO.v;
    if((u>=n)||(v>=n)) FatalError(17);
    if(u<0) u=randomu(n);
    if(v<0) v=randomu(n);
    printf("- routing from %i to %i: 1 pair ...",u,v);
    fflush(stdout);
    err += (route_uv(G,u,v,length(u,v,T),hmax,dist,stat,L,M,X)<0);
    break;

  default:
    FatalError(23);
  }

  printf(" %s (%s)\n",((SCENARIO.mode==SC_UNTIL)&&(i==n))?"not found":"Ok",TopChrono(1));
  if(SCENARIO.mode==SC_UNTIL){
    printf("- #tested routings: %s",millier(s));
    if(s==p) printf(" (all the pairs)");
    printf("\n");
    p=s; /* maintenant p=nombre de paires testées */
  }

  /* libère les tableaux devenus inutiles: X et L */
  free_param_bfs(X);
  free(L);

  /* on ne libère que les distances calculées par routing_test() */
  for(u=0;u<n;u++) if((distp==NULL)||(distp[u]==NULL)) free(dist[u]);
  free(dist);

  /*
    Affiche la distribution:
    - des longueurs de route,
    - des distances,
    - des stretch.
  */

  /* détermine dmax (=distance max) et lmax (=longueur routage max) */
  dmax=lmax=0;
  for(k=0;k<n;k++)
    if(stat[k]){
      dmax=max(dmax,k);
      lmax=max(lmax,k+M[k]);
  }

  /* pour un petit gain mémoire: réajuste les tableaux dépendant de la distance k */
  /* NB: le tableau L n'existe plus */
  REALLOC(stat,dmax+1); /* stat[0..dmax] */
  REALLOC(M,dmax+1);    /*    M[0..dmax] */

  /* calcule le nombre p de routages corrects (non erronés) */
  for(k=0,p=0L;k<=dmax;k++)
    if(stat[k])
      for(j=0;j<=M[k];j++)
        p += stat[k][j];

  printf("- #failed routings: %s",millier(err));
  if(err) printf(" (%i%%)",p?(int)ceil((100.0*err)/(double)(p+err)):100);
  printf("\n");
  if(p==0L){
    printf("  all routings failed!\n");
    goto fin_routing_test;
  }
  /* NB: ici p>0 */

  BARRE();
  printf("- route length distribution:\n");

  /* calcule F[i]=nombre de routages de longueur i */
  NALLOCZ(long,F,lmax+1,0L);
  for(k=0;k<=dmax;k++)
    if(stat[k])
      for(j=0;j<=M[k];j++)
        F[k+j] += stat[k][j];

  /* s=somme totale des longueurs, s2=somme du carré des longueurs */
  for(i=0,s=s2=0L;i<=lmax;i++) s+=((long)i)*F[i],s2+=((long)i)*((long)i)*F[i];

  for(i=0;i<=lmax;i++){
    if(F[i]==0L) continue;
    x=(double)F[i]/(double)p;
    printf("    %i \t%02i%% ",i,(int)(100.0*x));
    RULING(x);
    printf(" [× %li] \n",F[i]);
  }
  printf("- average route length: %.02lf ± %.02lf (%li/%li)\n",s/(double)p,ECARTYPE(s,s2,p),s,p);
  printf("- maximum route length: %i\n",lmax);
  free(F);

  BARRE();
  printf("- distance distribution:\n");
  ALLOCZ(F,dmax+1,0L); /* F[k]=nombre de distances de longueur k */
  for(k=0;k<=dmax;k++)
    if(stat[k])
      for(j=0;j<=M[k];j++)
        F[k] += stat[k][j];

  /* s=somme totale des distances, s2=somme du carré des distances */
  for(i=0,s=s2=0L;i<=dmax;i++) s+=((long)i)*F[i],s2+=((long)i)*((long)i)*F[i];

  for(i=0;i<=dmax;i++){
    if(F[i]==0) continue;
    x=F[i]/(double)p;
    printf("    %i \t%02i%% ",i,(int)(100.0*x));
    RULING(x);
    printf(" [× %li] \n",F[i]);
  }
  printf("- average distance: %.02lf ± %.02lf (%li/%li)\n",s/(double)p,ECARTYPE(s,s2,p),s,p);
  printf("- maximum distance: %i\n",dmax);
  free(F);

  BARRE();
  printf("- stretch distribution:\n");

  /* t=borne sup sur le nombre de stretch différents */
  for(k=t=0;k<=dmax;k++)
    if(stat[k]) t += M[k]+1;

  triplet *ptr;
  triplet e={0,0,0L}; /* triplet nul */
  NALLOCZ(triplet,P,t,e); /* P=tableau de triplets (j,k,stat[k][j]) */

  /* on construit P */
  /* t=nombre de triplets ajoutés à P */

  /* TODO: t pourrait être très grand ≃ n^2 et donc il faudrait qu'il
     soit de type long. Ensuite, si t est très grand, il ne faut pas
     tous les afficher, mais plutôt une distribution (10 ranges par
     exemples). La même remarque s'applique à la distribution des
     distances (cependant, il ne peut avoir que n-1 distances
     différentes). */

  for(k=t=0;k<=dmax;k++)
    if(stat[k])
      for(j=0;j<=M[k];j++)
        if(stat[k][j]){
          if(k){ u=pgcd(k,j); e.x=j/u; e.y=k/u; }
          else{ e.x=0; e.y=1; } /* pour dist=0, le stretch est 1+0 */
          e.z=stat[k][j];
          ptr=BSEARCH(&e,P,t,fcmp_stretch);
          if(ptr) P[(int)(ptr-P)].z += e.z;  /* e est déjà dans P, ajoute e.z */
          else{
            P[t++]=e; /* on ajoute une nouvelle entrée e à P */
            QSORT(P,t,fcmp_stretch); /* trie le nouveau tableau */
          }
        }

  /* affiche les stretchs contenus dans P */
  for(i=0;i<t;i++){
    x=(double)(P[i].z)/(double)p;
    printf("  %0.3lf (%i/%i)",1.0+(double)P[i].x/(double)P[i].y,P[i].x+P[i].y,P[i].y);
    printf("\t%02i%% ",(int)(100.0*x));
    RULING(x);
    printf(" [× %li] \n",P[i].z);
  }
  free(P);

  /* stretch moyen, écart type et stretch max */
  /* on pourrait l'avoir directement avec P[], mais l'avantage avec
     stat[][] est qu'on peut aussi avoir la distance max qui atteint
     le stretch max. On perd l'info dans P[] à cause du pgcd). */

  double r=0,r2=0; /* r=somme total des stretch, r2=somme du carré des stretch */
  double smax=1; /* smax=stretch max */

  u=v=1; /* v=distance et u=déviation pour le stretch max */
  for(k=0;k<=dmax;k++)
    if(stat[k])
      for(j=0;j<=M[k];j++){
        x=1; if(k) x += (double)j/(double)k; /* x=stretch, x=1.0 si k=0 */
        r += (double)stat[k][j]*x; r2 += (double)stat[k][j]*x*x;
        if(x>=smax) smax=x,u=j,v=k;
      }
  printf("- average stretch: %.03lf ± %.03lf (%.02lf/%li)\n",(double)r/(double)p,ECARTYPE(r,r2,p),r,p);
  printf("- maximum stretch: %.02lf (%i/%i)\n",1.0+(double)u/(double)v,u+v,v);

  if(err){
    BARRE();
    printf("- Warning! there were %s failed routings\n",millier(err));
  }

 fin_routing_test:
  BARRE();
  free(M);
  FREE2(stat,dmax+1);
  return 0;
}
