#include "common.h"
#include "../util/misc.h"
#include "../util/math.h"
#include "../util/query.h"
#include "../util/sets.h"
#include "../xy.h"


int prime(query* Q)
{
  int const n = Q->param.i[0];
  switch (Q->code) {
  case QUERY_INIT:
    RET_n(n);
  case QUERY_ADJ:
    RET_a(Q->i != Q->j && Q->i > 1 && Q->j > 0 && Q->j % Q->i == 0 ? 1 : 0);
  case QUERY_LIST: {
    if (Q->i <= 1) {
      Q->d = 0;
      Q->L = NULL;
      return 0;
    }
    Q->d = (n - 1) / Q->i - 1;
    ALLOC(Q->L, Q->d);
    for (int a = 0; a < Q->d; ++a) {
      Q->L[a] = Q->i * (a + 2);
    }
    if (!Q->directed) {
      int rt = sqrt(Q->i), d2 = 0;
      NALLOC(int, L2, rt * 2);
      for (int j = 2; j <= rt; ++j) {
        if (Q->i % j == 0 && Q->i != j * j) {
          L2[d2] = j;
          L2[d2 + 1] = Q->i / j;
          d2 += 2;
        }
      }
      if (Q->i == rt * rt) {
        L2[d2] = rt;
        ++d2;
      }
      REALLOC(Q->L, Q->d + d2);
      memcpy(Q->L + Q->d, L2, d2 * sizeof(*L2));
      Q->d += d2;
      free(L2);
    }
    return 0;
  }
  }
  return 1;
}


int paley(query* Q)
/*
  Le résidu est r=|i-j|. Pour savoir si r est un carré, on teste s'il
  existe un entier k<=(n-1)/2 tel que (k*k)%n=r. Le nombre de carrés
  si dans Z/nZ, si n est premier vaut (n+1)/2.
*/
{
  int const n=Q->param.i[0];
  switch(Q->code){
  case QUERY_INIT: RET_n(n);
  case QUERY_ADJ:{
    int const q=n/2, r=abs(Q->i-Q->j);
    for(int k=1;k<=q;k++) if(r==((k*k)%n)) RET_a(1);
    RET_a(0);
  }
  }
  return 1;
}


int mycielski(query* Q)
/*
  Utilise i<j.
  Modifie Q->i et Q->j.
*/
{
  int ki,kj,b,k,t;
  switch(Q->code){

  case QUERY_INIT:
    k=Q->param.i[0];
    RET_n((k<2)? 0 : 3*(1<<(k-2))-1);

  case QUERY_ADJ:
    ki=ceil(log2((Q->i+2)/3.));
    kj=ceil(log2((Q->j+2)/3.));
    k=3*(1<<kj)-2; // rem: k est pair
    b=(Q->j==k);
    if(ki==kj) RET_a(b);
    if(b) RET_a(0);
    t=Q->j-(k/2);
    if(t==Q->i) RET_a(0);
    if(Q->i<t){ Q->j=t; return mycielski(Q); }
    Q->j=Q->i;Q->i=t;
    return mycielski(Q);

  }
  return 1;
}


int ring(query* Q)
/*
  Marche en orienté.
  Q->param.i[0]=n
  Q->param.i[1]=k
  Q->param.i[2..k+2]=cordes c_i
*/
{
  int const n=Q->param.i[0], t=Q->param.i[1];
  int *chords=Q->param.i+2;

  switch(Q->code){

  case QUERY_INIT:
    for(int u=0;u<t;u++) chords[u]=(chords[u]%n+n)%n; // première valeur positive
    RET_n(n);

  case QUERY_ADJ:{
    bool const b=!Q->directed;
    Q->a=0;
    for(int u=0;u<t;u++){
      if(Q->j==(Q->i+chords[u])%n) ++Q->a;
      if(b && Q->i==(Q->j+chords[u])%n) ++Q->a;
    }
    return 0;
  }

  case QUERY_LIST:{
    Q->d=Q->directed? t:t*2;
    ALLOC(Q->L, Q->d);
    for(int u=0;u<t;u++){
      Q->L[u]=(Q->i+chords[u])%n;
      if(!Q->directed){
        Q->L[t+u]=(Q->i-chords[u]+n)%n;
      }
    }
    return 0;
  }
  }

  return 1;
}


int cage(query * Q)
/*
  Marche en orienté.
  Q->param.i[0]=n
  Q->param.i[1]=k
  Q->param.i[2..k+2]=cordes c_i
*/
{
  DeclareSlice(int);
  DeclareDynArr(int);
  struct optim {
    Slice(int) * c_j; // c_i inversé
  };

  int const n = Q->param.i[0], k = Q->param.i[1],
    * c_i = Q->param.i + 2;

  switch (Q->code) {

  case QUERY_INIT:
    if (k < 1) FatalError(GGERR_INT_NEGATIVE_OR_ZERO, "k", Q->gType, Q->gName, k);
    if (!Q->directed) {
      NALLOC0(DynArr(int), c_j, n);
      for (int i = 0; i < n; ++i) {
        dynarr_push(&c_j[((i + c_i[i % k]) % n + n) % n], c_i[i % k]);
      }
      NALLOC(Slice(int), c_j_2, n);
      for (int i = 0; i < n; ++i) {
        c_j_2[i] = slice_on(int, c_j[i]);
      }
      free(c_j);
      INIT_OPTIM(.c_j = c_j_2);
    }
    RET_n(n);

  case QUERY_ADJ:
    if (Q->j == (Q->i + 1) % n) RET_a(1); // cycle
    if (Q->j == (Q->i + c_i[Q->i % k] % n + n) % n) RET_a(1); // corde
    if (Q->directed) RET_a(0);
    if (Q->i == (Q->j + 1) % n) RET_a(1);
    if (Q->i == (Q->j + c_i[Q->j % k] % n + n) % n) RET_a(1);
    RET_a(0);

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    Q->d = Q->directed ? 2 : 3 + optim->c_j[Q->i].len;
    ALLOC(Q->L, Q->d);
    Q->L[0] = (Q->i + 1) % n;
    Q->L[1] = (Q->i + c_i[Q->i % k] % n + n) % n;
    if (!Q->directed) {
      Q->L[2] = (Q->i + n - 1) % n;
      int a = 3;
      for_slice (int, c, optim->c_j[Q->i]) {
        Q->L[a] = ((Q->i - c) % n + n) % n;
        ++a;
      }
    }
    return 0;
  }

  case QUERY_END:
    if (!Q->directed) {
      struct optim * optim = Q->data;
      for (int i = 0; i < n; ++i) {
        free(optim->c_j[i].data);
      }
      free(optim->c_j);
    }
  }

  return 1;
}


int gear(query * Q)
/*
  Utilise i<j.
  Utilise cage().
  Attention! modifie Q->param.i[0].
*/
{
  switch (Q->code) {

  case QUERY_INIT:
    Q->param.i[0] <<= 1; // 2n
    RET_n(Q->param.i[0] + 1); // 2n+1 sommets

  case QUERY_ADJ:
    if (Q->j < Q->param.i[0]) return cage(Q);
    RET_a((Q->i & 1) == 0 ? 1 : 0);
  }

  return 1;
}


int crown(query* Q)
/*
  Utilise i<j.
*/
{
  int n = Q->param.i[0];
  switch (Q->code) {
  case QUERY_INIT:
    RET_n(2 * n);
  case QUERY_ADJ:
    RET_a(Q->i < n && Q->j >= n && Q->i != Q->j - n ? 1 : 0);
  case QUERY_LIST: {
    int const jump = Q->i % n,
      first_j = Q->i < n ? n : 0;
    Q->d = n - 1;
    ALLOC(Q->L, Q->d);
    for (int a = 0; a < jump; ++a) {
      Q->L[a] = first_j + a;
    }
    for (int a = jump + 1; a < n; ++a) {
      Q->L[a - 1] = first_j + a;
    }
    return 0;
  }
  }
  return 1;
}


int halfgraph(query* Q)
/*
  Utilise i<j.

  i->j <=> i<=j-n.
*/
{
  int const n = Q->param.i[0];
  switch (Q->code) {
  case QUERY_INIT:
    RET_n(2*n);
  case QUERY_ADJ:
    RET_a(Q->i <= Q->j - n ? 1 : 0);
  case QUERY_LIST: {
    int const
      first_j = Q->i < n ? n + Q->i : 0,
      last_j =  Q->i < n ? 2*n      : Q->i + 1 - n;
    Q->d = last_j - first_j;
    ALLOC(Q->L, Q->d);
    for (int j = first_j; j < last_j; ++j) {
      Q->L[j - first_j] = j;
    }
    return 0;
  }
  }
  return 1;
}


int sumgraph(query* Q)
/*
  i-j <=> i+j < n.
*/
{
  switch(Q->code){
  case QUERY_INIT: RET_n(Q->param.i[0]);
  case QUERY_ADJ: RET_a(Q->i+Q->j<Q->param.i[0]? 1:0);
  case QUERY_LIST: {
    int const n = Q->param.i[0] - Q->i;
    ALLOC(Q->L, n);
    Q->d = 0;
    for (int j = 0; j < n; ++j) {
      if (Q->loop || j != Q->i) {
        Q->L[Q->d++] = j;
      }
    }
    REALLOC(Q->L, Q->d);
    return 0;
  }
  }

  return 1;
}


int parachute(query* Q)
/*
  Utilise i<j.
*/
{
  switch(Q->code){

  case QUERY_INIT:
    RET_n(Q->param.i[0]+3);

  case QUERY_ADJ:{
    if(Q->j==Q->n-1) RET_a(Q->i==Q->n-2? 1:0);
    int const p=Q->param.i[0];
    RET_a(((Q->j==Q->i+1)&&(Q->j<p))||((Q->i<p)&&(Q->j>=p))? 1:0); // ici i<j<n-1
  }
  }

  return 1;
}


int chess(query* Q)
{
  int const p=Q->param.i[0], q=Q->param.i[1];

  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,Q->param.i[0],2,",","()",1);
    return 0;

  case QUERY_INIT: RET_n(p*q);

  case QUERY_ADJ:;
    int const x=Q->param.i[2], y=Q->param.i[3],
      xi=Q->i%p, yi=Q->i/p,
      xj=Q->j%p, yj=Q->j/p;
    RET_a(((abs(xi-xj)==x)&&(abs(yi-yj)==y))||((abs(xi-xj)==y)&&(abs(yi-yj)==x))? 1:0);
  }

  return 1;
}


int klein(query* Q)
/*
  Positionne les points selon une grille p x q.
*/
{
  int const p=abs(Q->param.i[0]), q=abs(Q->param.i[1]);

  switch(Q->code){

  case QUERY_INIT:
    if(p==0 || q==0) FatalError(GGERR_INT_IS_ZERO, p == 0 ? "p" : "q", Q->gType, Q->gName);
    SET_n(p*q);
    free(Q->xy->pos);
    ALLOCZ(Q->xy->pos,Q->n,((point){_i%q,_i/q})); // fixe les coordonnées X et Y
    Q->xy->type=XY_USER; // coordonnées fixées par l'utilisateur
    InitXY(Q); // pour les options -xy noise/scale ...
    return 0;

  case QUERY_NAME:;
    int R[]={ Q->i%q, Q->i/q };
    name_vector(Q->name,R,2,",","()",0,"%d");
    return 0;

  case QUERY_ADJ:{
    int const xi=Q->i%q, yi=Q->i/q,
      xj=Q->j%q, yj=Q->j/q;
    // adjacence grille
    if((xi==xj)&&(abs(yi-yj)==1)) RET_a(1);
    if((yi==yj)&&(abs(xi-xj)==1)) RET_a(1);
    // wrap ou twist
    int const p1=p-1, q1=q-1,
      t0=Q->param.i[0]<0, // Q->param.i[0] twist ?
      t1=Q->param.i[1]<0; // Q->param.i[1] twist ?
    if( (((xi==0)&&(xj==q1))||((xi==q1)&&(xj==0)))&&
        ((t0&&(yi+yj==p1))||((!t0)&&(yi==yj))) ) RET_a(1);
    if( (((yi==0)&&(yj==p1))||((yi==p1)&&(yj==0)))&&
        ((t1&&(xi+xj==q1))||((!t1)&&(xi==xj))) ) RET_a(1);
    RET_a(0);
  }
  }

  return 1;
}


int rplg(query* Q)
/*
  Q->param.i[0]=n
  Q->param.d[0]=t
*/
{
  struct optim {
    double * drep; // drep[i]=degré moyen du sommet i = (n/(i+1))^(1/(t-1))
    double sum;    // ∑_i w_i
    long lastEdge; // numéro de la dernière arête calculée
  };

  switch (Q->code) {
  case QUERY_INIT: {
    SET_n(Q->param.i[0]);
    int const t = Q->param.d[0];
    if (t <= 1) FatalError(GGERR_INVALID_PARAMETER);
    double const n = Q->n, c = 1. / (t - 1.);
    double s = 0;

    NALLOC(double, drep, Q->n);
    for (int k = 0; k < Q->n; ++k) {
      drep[k] = pow(n / ((double)k + 1.), c);
      s += drep[k];
    }

    INIT_OPTIM(.drep = drep, .sum = s, .lastEdge = -1);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    QueryRandomChangePos(Q, Q->i, Q->j, &optim->lastEdge, 1);
    RET_a(RAND01_r(&Q->rng) < optim->drep[Q->i] * optim->drep[Q->j] / optim->sum ? 1 : 0);
  }
  }

  return 1;
}


int butterfly(query* Q)
/*
  Modifie Q->i et Q->j.
*/
{
  int d=Q->param.i[0]+1; // d=dim+1
  switch(Q->code){

  case QUERY_INIT:
    d--;         // d=dim
    Q->n=(1<<d); // n=2^dim
    Q->n *= d+1; // n=(dim+1)*2^dim
    return 0;

  case QUERY_ADJ:;
    int x=Q->i/d; Q->i%=d; // i -> (x,i) = (mot binaire,niveau)
    int y=Q->j/d; Q->j%=d; // j -> (y,j) = (mot binaire,niveau)

    if(Q->j==Q->i+1) RET_a((x==y)||((x^y)==(1<<Q->i))? 1:0);
    if(Q->i==Q->j+1) RET_a((x==y)||((x^y)==(1<<Q->j))? 1:0);
    RET_a(0);
  }

  return 1;
}


int barbell(query* Q)
/*
  Utilise i<j.
*/
{
  int const n1=abs(Q->param.i[0]), n2=abs(Q->param.i[1]), p=Q->param.i[2];
  switch(Q->code){

  case QUERY_INIT:
    RET_n(n1+n2+p-1);

  case QUERY_ADJ:
    if(Q->directed && Q->i>=Q->j) RET_a(0);
    if(Q->j<n1){
      if(Q->param.i[0]<0) RET_a((Q->j==Q->i+1)||((Q->i==0)&&(Q->j==n1-1))? 1:0); // cycle 1
      RET_a(1); // clique 1
    }
    if(Q->i>=n1-1+p){
      if(Q->param.i[1]<0) RET_a((Q->j==Q->i+1)||((Q->i==n1-1+p)&&(Q->j==n1+n2+p-2))? 1:0); // cycle 2
      RET_a(1); // clique 2
    }
    if((n1-1<=Q->i)&&(Q->j<n1+p)) RET_a(Q->j-Q->i==1? 1:0); // chemin
    RET_a(0);
  }

  return 1;
}


int shuffle(query* Q)
{
  int n=Q->param.i[0];
  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,2,n,"","",0);
    return 0;

  case QUERY_INIT:
    RET_n(1<<n);

  case QUERY_ADJ:
    if((Q->i>>1)==(Q->j>>1)) RET_a(1);
    n=Q->n/2;
    if(Q->j==((Q->i<<1)%Q->n+(Q->i>=n))) RET_a(1);
    if(Q->j==((Q->i>>1)+((Q->i&1)?n:0))) RET_a(1);
    RET_a(0);
  }

  return 1;
}


int thetagone(query* Q)
/*
  L'adjacence est en O(k*N).
  Modifie Q->i et Q->j.
*/
{
  int const p=Q->param.i[1], k=Q->param.i[2];

  switch(Q->code){

  case QUERY_INIT:
    if(p<3) Q->param.i[1]=-1; // p infini
    if(k<1) RET_n(0);
    return graphxyaux(Q);

  case QUERY_ADJ:;
    /*
      Adjacence: pour tous les axes t, on cacule P_t(i,j)=distgone(),
      puis on détermine s'il existe un autre sommet z avec P_t(i,z)
      plus petit. Si c'est non (et que P_t(i,j) est finie), alors i
      est adjacent à j, sinon ils ne le sont pas (mais j peut être
      adjacent à i !).
    */
    int t,j;
    double d;

    int const n=Q->param.i[0];
    double const w=Q->param.d[0];

    for(t=0;t<k;t++){ // pour tous les axes t
      d=distgone(Q,t,p,k,w); // calcule P_t(i,j)
      if(d<DBL_MAX){ // si la distance d est finie
        j=Q->j; // sauvegarde Q->j
        for(Q->j=0;Q->j<n;Q->j++) // pour tous les autres sommets z (=Q->j), même supprimés !
          if((Q->j!=Q->i)&&(distgone(Q,t,p,k,w)<d)) Q->j=n; // z plus proche ?
        // si oui, on arrête: P_t(i,j) contient z
        if(Q->j==n) RET_a(1); // on a pas trouvé de sommet z plus proche que j
        Q->j=j; // restaure Q->j
      }
    }

    /*
      A priori ici il n'y a pas d'arête entre i et j. Il faut
      cependant tester aussi entre j et i car la distance P_t(i,j)
      n'est pas symétrique.
    */
    if(Q->i>Q->j) RET_a(0); // pas d'arêtes i-j ni j-i
    swap(&Q->i,&Q->j);
    return thetagone(Q);
  }

  return 1;
}


int udg(query* Q)
/*
  NB: deux points peuvent avoir les mêmes coordonnées et la norme n'est
  pas forcément symétrique en i,j.
*/
{
  switch (Q->code) {
  case QUERY_INIT:
    if (Q->param.d[0] < 0.) {
      Q->param.d[0] = sqrt(log(Q->param.i[0]) / Q->param.i[0]);
      /* Seuil théorique rc (cf. [EMY07], Theorem 6 avec d=p=2) :
          pour n=10,    rc=0.4798
          pour n=100,   rc=0.2145
          pour n=1000,  rc=0.08311
          pour n=10000, rc=0.03034 */
    }
    return graphxyaux(Q);

  case QUERY_ADJ:
    if (dist_ij(Q) <= Q->param.d[0]) RET_a(1);
    if (Q->i >= Q->j) RET_a(0);
    swap(&Q->i, &Q->j);
    RET_a(dist_ij(Q) <= Q->param.d[0] ? 1 : 0);
  }

  return 1;
}


int hanoi(query* Q)
/*
  TODO : Ce graphe est à revoir, ce n'est plus le graphe Hanoï au-delà de b>3.
  Voir p. 257 du livre [HKP18] où il y a la description du graphe de Hanoï pour n et b quelconque.

  Modifie Q->i et Q-j.

  Adjacence: on écrit i (et j) en base b, mot de n lettres. i et j
  sont adjacents ssi i=Puv...v et j=Pvu...u où P est un préfixe
  commun, et u,v des lettres qui se suivent (modulo b).
*/
{
  int ri,rj,u,v,k;
  int const n=Q->param.i[0], b=Q->param.i[1];
  switch(Q->code){

  case QUERY_NAME:
    if(b<10) name_base(Q->name,Q->i,b,n,"","",1);
    else name_base(Q->name,Q->i,b,n,",","",1);
    return 0;

  case QUERY_INIT:
    if(b<2) RET_n(0);
    for(Q->n=k=1;k<=n;k++) Q->n *= b; // #nombre de sommets = b^n
    return 0;

  case QUERY_ADJ: // on égraine les chiffres en base b

    for(ri=rj=k=0;k<n;k++){
      if(ri!=rj) break; // on s'arrête dès qu'on diffère, on garde k
      ri=Q->i%b; Q->i/=b; // ri=dernier chiffre, i=i sans dernier chiffre
      rj=Q->j%b; Q->j/=b; // rj=dernier chiffre, j=j sans dernier chiffre
    }
    if((((ri+1)%b)!=rj)&&(((rj+1)%b)!=ri)) RET_a(0); // alors pas voisin

    u=ri; v=rj; // ici u et v sont consécutifs (mod b)
    for(;k<n;k++){
      ri=Q->i%b; Q->i/=b;
      rj=Q->j%b; Q->j/=b;
      if(ri!=v) RET_a(0); // pas bon
      if(rj!=u) RET_a(0); // pas bon
    }
    RET_a(1);
  }

  return 1;
}


int banana(query* Q)
/*
  Utilise i<j.

  Chaque branche à son centre numéroté 0 et est connecté au sommet n-1
  par sa branche numéro 1. Cela donne pour n=k=3:


                  23 23 23
                  \| \| \|
                   0  0  0
                   |  |  |
                   1  1  1
                    \ | /
                     n-1
*/
{
  int const n=Q->param.i[0], k=Q->param.i[1]+1; // Atention! c'est +1
  switch(Q->code){

  case QUERY_INIT:
    if((n<=0)||(k<1)) RET_n(0);
    RET_n(n*k+1);

  case QUERY_ADJ:
    if(Q->j==Q->n-1) RET_a(Q->i%k==1? 1:0);
    RET_a((Q->i/k==Q->j/k)&&(Q->i%k==0)? 1:0);

  case QUERY_LIST: {
    int const hub = Q->n - 1;
    int const i = Q->i;
    int const pos = i % k;
    int const base = i - pos;

    if (Q->directed) {
      if (i == hub) {
        Q->d = 0;
        Q->L = NULL;
        return 0;
      }
      if (pos == 0) {
        int d = (k - 1) + (Q->loop ? 1 : 0);
        Q->d = d;
        if (d == 0) {
          Q->L = NULL;
          return 0;
        }
        ALLOC(Q->L, d);
        int a = 0;
        if (Q->loop) {
          Q->L[a++] = i;
        }
        for (int t = 1; t < k; ++t) {
          Q->L[a++] = base + t;
        }
        return 0;
      }
      if (pos == 1 && k > 1) {
        Q->d = 1;
        ALLOC(Q->L, 1);
        Q->L[0] = hub;
        return 0;
      }
      Q->d = 0;
      Q->L = NULL;
      return 0;
    }

    if (i == hub) {
      int d = (k > 1) ? n : 0;
      Q->d = d;
      if (d == 0) {
        Q->L = NULL;
        return 0;
      }
      ALLOC(Q->L, d);
      int a = 0;
      if (k > 1) {
        for (int b = 0; b < n; ++b) {
          Q->L[a++] = b * k + 1;
        }
      }
      return 0;
    }

    if (pos == 0) {
      int d = (k - 1) + (Q->loop ? 1 : 0);
      Q->d = d;
      if (d == 0) {
        Q->L = NULL;
        return 0;
      }
      ALLOC(Q->L, d);
      int a = 0;
      if (Q->loop) {
        Q->L[a++] = i;
      }
      for (int t = 1; t < k; ++t) {
        Q->L[a++] = base + t;
      }
      return 0;
    }

    if (pos == 1) {
      Q->d = 2;
      ALLOC(Q->L, Q->d);
      Q->L[0] = base;
      Q->L[1] = hub;
      return 0;
    }

    Q->d = 1;
    ALLOC(Q->L, Q->d);
    Q->L[0] = base;
    return 0;
  }
  }
  return 1;
}


int flower_snark(query* Q)
{
  int i=Q->i, j=Q->j; // pour ne pas modifier Q->i et Q->j
  int const u=(j>>2)-(i>>2), // i<j, donc u>=0
    k=Q->param.i[0];
  switch(Q->code){

  case QUERY_NAME:
    sprintf(Q->name,"%c%d",((i&3)==0)? 'c' : 't'+(i&3),i>>2);
    return 0;

  case QUERY_INIT:
    RET_n(k<<2);

  case QUERY_ADJ:
    i &= 3;
    j &= 3;
    if(u==0) RET_a((i==0)? 1:0);
    if((u==1)&&(i==j)) RET_a((i>0)? 1:0);
    if(u!=k-1) RET_a(0);
    i*=j;
    RET_a(((i==1)||(i==6))? 1:0);
  }

  return 1;
}


int biggs(query* Q)
/*
  Utilise i<j.

  Les sommets sont partitionnés en six blocs de n sommets de numéro
  consécutifs. Les blocs sont connectés selon le H graphe selon un
  produit cartésien: les sommets homologues dans chaque blocs (de même
  modulo n) sont adjacents. Chaque bloc correspond à un anneau de
  cordes de longueur c=0,1,2,4,8 répartis comme ceci:

                c=2^2     c=2^0
    2   0     [2n,3n[    [0,n[
    |   |        |         |
    5---4       c=0 ----- c=0
    |   |     [5n,6n[   [4n,5n[
    1   3        |         |
                c=2^1     c=2^3
               [n,2n[   [3n,4n[

  Donc deux sommets de deux blocs différents sont adjacents si leur
  bloc sont adjacent dans H et s'ils ont mêmes modulo n (sommets
  homologues). Et deux sommets dans un même bloc sont adjacents si
  leurs différences modulo n vaut c. Sinon, ils ne sont pas adjacents.
*/
{
  int const n=Q->param.i[0];
  switch(Q->code){

  case QUERY_INIT:
    RET_n(6*n);

  case QUERY_ADJ:{
    int const
      x=Q->i/n, // numéro d'intervalle pour i
      y=Q->j/n; // numéro d'intervalle pour j
    // intervalle différent
    if(x<y){
      if(Q->i%n!=Q->j%n) RET_a(0); // sommets homologues ?
      if(x==4) RET_a(1); // arête 4-5 de H
      if((y==5)&&(x==1||x==2)) RET_a(1); // arêtes 2-5 ou 1-5
      if((y==4)&&(x==0||x==3)) RET_a(1); // arêtes 0-4 ou 3-4
      RET_a(0);
    }
    // même intervalle
    int const c=(x<4)? 1<<x : 0; // c=0,1,2,4,8
    RET_a( (((Q->i+c)%n)==Q->j%n) || (((Q->j+c)%n)==Q->i%n)? 1:0 );
  }
  }

  return 1;
}


int permutation(query* Q)
/*
  wrap[i] = permutation du sommet i.
*/
{
  int const *wrap=Q->data;

  switch(Q->code){

  case QUERY_NAME:
    sprintf(Q->name,"(%d,%d)",Q->i,wrap[Q->i]);
    return 0;

  case QUERY_INIT:{ // permutation aléatoire de [0,n[ dans wrap
    SET_n(Q->param.i[0]);
    NALLOCZ(int,wrap,Q->n,_i);
    PermuteR(&Q->rng,wrap,Q->n);
    Q->data=wrap;
    return 0;
  }

  case QUERY_ADJ:
    RET_a(((Q->i-wrap[Q->i])*(Q->j-wrap[Q->j])<0)? 1:0);
  }

  return 1;
}


int sat(query* Q)
/*
  Utilise: i<j.

  [0,2n[: les variables positives et négatives
  [2n+t*k,2n+(t+1)*k[: t-ème clique de taille k

  Chaque sommet-clause t est connecté à une variable (positive ou
  négative) aléatoire, stockée dans rvar.
*/
{
  int const n=Q->param.i[0],
    m=Q->param.i[1],
    k=Q->param.i[2],
    n2=(n<<1);
  int t;

  switch(Q->code){

  case QUERY_INIT:{
    if((n<1)||(m<1)||(k<1)) RET_n(0);
    SET_n(n2+m*k);
    NALLOC(int,rvar,Q->n);
    for(t=n2;t<Q->n;t++) rvar[t]=randomu_r(&Q->rng,n2);
    Q->data=rvar;
    return 0;
  }

  case QUERY_ADJ:{
    if(Q->j<n2) RET_a(((Q->j==Q->i+1)&&(Q->j&1))? 1:0); // i-j et j impaire
    if(Q->i>=n2) RET_a((Q->j-Q->i<=k)? 1:0); // i et j dans la même clique ?
    int *rvar=Q->data;
    RET_a((rvar[Q->j]==Q->i)? 1:0); // i dans le matching et j dans une clique
  }
  }

  return 1;
}


int gpetersen(query* Q)
/*
  Utilise i<j.
  u_i dans [0,n[ et v_i dans [n,2n[, Q->n=2n.
*/
{
  int const n=Q->param.i[0];
  int const r=Q->param.i[1];
  switch(Q->code){

    case QUERY_NAME:
      sprintf(Q->name,"%c%d",(Q->i<n)?'u':'v',Q->i%n);
      return 0;

    case QUERY_INIT:
      RET_n(2*n);

    case QUERY_ADJ:
      // u_i-v_i
      if(Q->j==Q->i+n) RET_a(1);

      // sinon, cas fréquent, pas d'arête entre u_i et v_j
      if((Q->i<n)&&(n<=Q->j)) RET_a(0);

      // u_i-u_{i+1 mod n}, ici i<j<n
      if(Q->i<n) RET_a((Q->j==(Q->i+1)%n)||(Q->i==(Q->j+1)%n)? 1:0);

      // v_i-v_{i+r mod n}
      // ici i,j<n mais j<i possible
      RET_a((Q->j-n==(Q->i+r)%n)||(Q->i-n==(Q->j+r)%n)? 1:0);
  }

  return 1;
}


int antiprism(query* Q)
{
  if(Q->code==QUERY_ADJ)
    if(Q->j==Q->param.i[0]+(Q->i+1)%Q->param.i[0]) RET_a(1);
  return gpetersen(Q);
}


int deltohedron(query* Q)
/*
  Utilise i<j.
  Les sommets de [0,n[ forme le cycle avec n=Q->param.i[0].
*/
{
  int const n=Q->param.i[0];
  switch(Q->code){

  case QUERY_INIT:
    if(n<=0) RET_n(0);
    RET_n(n+2);

  case QUERY_ADJ:
    RET_a(( (Q->j==(Q->i+1)%n) ||
              ((Q->j==n-1)&&(Q->i==0)) ||
              ((Q->j==n)&&((Q->i&1)==0)) ||
              ((Q->j==n+1)&&((Q->i&1)==1)) )? 1:0
            );
  }

  return 1;
}


int helm(query* Q)
/*
  Utilise i<j.
*/
{
  int n=Q->param.i[0];
  switch(Q->code){

  case QUERY_INIT:
    if(n<3) RET_n(0);
    RET_n(2*n+1);

  case QUERY_ADJ:
    if(Q->j-Q->i==n) RET_a(1); // branche
    if(Q->j>n) RET_a(0);
    if(Q->i==0) RET_a(1); // roue à n rayons
    RET_a((Q->j-Q->i==1)||((Q->j==n)&&(Q->i==1))? 1:0);

  case QUERY_LIST: {
    int const i = Q->i;

    if (Q->directed) {
      if (i == 0) {
        int d = n + (Q->loop ? 1 : 0);
        Q->d = d;
        if (d == 0) {
          Q->L = NULL;
          return 0;
        }
        ALLOC(Q->L, d);
        int a = 0;
        if (Q->loop) {
          Q->L[a++] = 0;
        }
        for (int j = 1; j <= n; ++j) {
          Q->L[a++] = j;
        }
        return 0;
      }

      if (i <= n) {
        int d = 1; // branche vers le pendant
        if (i < n) {
          ++d; // arête vers i+1
        }
        if (i == 1) {
          ++d; // fermeture du cycle
        }
        Q->d = d;
        ALLOC(Q->L, d);
        int a = 0;
        if (i < n) {
          Q->L[a++] = i + 1;
        }
        if (i == 1) {
          Q->L[a++] = n;
        }
        Q->L[a++] = i + n;
        return 0;
      }

      Q->d = 0;
      Q->L = NULL;
      return 0;
    }

    if (i == 0) {
      int d = n + (Q->loop ? 1 : 0);
      Q->d = d;
      if (d == 0) {
        Q->L = NULL;
        return 0;
      }
      ALLOC(Q->L, d);
      int a = 0;
      if (Q->loop) {
        Q->L[a++] = 0;
      }
      for (int j = 1; j <= n; ++j) {
        Q->L[a++] = j;
      }
      return 0;
    }

    if (i <= n) {
      Q->d = 4;
      ALLOC(Q->L, Q->d);
      Q->L[0] = 0;
      Q->L[1] = (i == 1) ? n : i - 1;
      Q->L[2] = (i == n) ? 1 : i + 1;
      Q->L[3] = i + n;
      return 0;
    }

    Q->d = 1;
    ALLOC(Q->L, Q->d);
    Q->L[0] = i - n;
    return 0;
  }
  }

  return 1;
}


int haar(query* Q)
/*
  Utilise i<j.
  Utilise un paramètre auxiliaire Q->param.i[1].
*/
{
  unsigned const n=Q->param.i[0];
  int const k=Q->param.i[1];
  switch(Q->code){

  case QUERY_INIT:
    Q->param.i[1]=lg(n); // paramètre auxiliaire
    RET_n(2*Q->param.i[1]); // n=0 si k=0

  case QUERY_ADJ:
    if((Q->i>=k)||(Q->j<k)) RET_a(0); // 0 si i,j dans la même part
    int const j=(Q->i-(Q->j-k)+k)%k; // u_i adjacent à v_{i+j mod k} ?
    RET_a(((n>>j)&1)!=0? 1:0); // vrai ssi bit-j de n est à 1 ?
  }

  return 1;
}


int turan(query* Q)
/*
  Utilise i<j.
*/
{
  int const n=Q->param.i[0];
  int const r=Q->param.i[1];
  switch(Q->code){

  case QUERY_INIT:
    if((n<0)||(r<=0)||(n<r)) RET_error(GGERR_INVALID_PARAMETER); // il faut n>=r>0
    RET_n(n);

  case QUERY_ADJ:
    RET_a((Q->j-Q->i)%r!=0? 1:0);

  case QUERY_LIST: {
    int const cls = Q->i % r;
    int d = 0;
    for (int j = 0; j < n; ++j) {
      if (j != Q->i && (j % r) != cls) {
        ++d;
      }
    }
    Q->d = d;
    if (d == 0) {
      Q->L = NULL;
      return 0;
    }
    ALLOC(Q->L, d);
    int a = 0;
    for (int j = 0; j < n; ++j) {
      if (j != Q->i && (j % r) != cls) {
        Q->L[a++] = j;
      }
    }
    return 0;
  }
  }

  return 1;
}


int kneser(query* Q)
/*
  sets[i][0..k[ sont les ensembles représentant les sommets.
  NB: on doit avoir k>=1.
*/
{
  int v,x,y;
  int const n=Q->param.i[0], k=Q->param.i[1], r=Q->param.i[2];

  switch(Q->code){

  case QUERY_NAME:{
    int (*sets)[k]=Q->data;
    name_vector(Q->name,sets[Q->i],k,",","{}",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    if(!((n>=k)&&(k>=1)&&(k>=r)&&(r>=0))) RET_n(0); // non défini
    SET_n(Binom(n,k)); // on a besoin de Q->n pour allouer sets[]
    NALLOC2B(int,sets,Q->n,k); // on connaît Q->n
    if(Q->n==1) return 0; // si Q->n=1, fin: graphe à 1 sommet
    NALLOC(int,S,k);
    NextSet(S,-1,k); // premier sous-ensemble
    for(x=0;x<Q->n;x++){ // pour tous les sommets x du graphe
      for(y=0;y<k;y++) sets[x][y]=S[y]; // copie dans sets[x]
      NextSet(S,n,k); // sous-ensemble suivant
    }
    free(S);
    Q->data=sets;
    return 0;
  }

  case QUERY_ADJ:{
    int (*sets)[k]=Q->data;
    /*
      Calcule si l'intersection possède au plus r éléments.
      L'algorithme ici est en O(k) en utilisant le fait que les
      éléments de sets sont rangés dans l'ordre croissant.
    */
    v=x=y=0; // indices pour i et j, v=nb d'élements commun

    while((x<k)&&(y<k)&&(v<=r))
      if(sets[Q->i][x]==sets[Q->j][y]) v++,x++,y++;
      else if(sets[Q->i][x]<sets[Q->j][y]) x++; else y++;

    RET_a((v<=r)? 1:0);
  }
  }

  return 1;
}


int rig(query* Q)
/*
  sets[i][0] = taille t_i de l'ensemble associé au sommet i
  sets[i][1...t_i] = ensemble associé au sommet i
*/
{
  int k=Q->param.i[1];

  switch(Q->code){

  case QUERY_NAME:{
    bits_t (*sets)[bitnslots(k)]=Q->data;
    NALLOC(int,S,k);
    int t=0; // longueur de S
    for(int y=0;y<k;++y){
      if(bit(sets[Q->i],y)){
        S[t]=y;
        ++t;
      }
    }
    name_vector(Q->name,S,t,",","{}",1,"%d");
    free(S);
    return 0;
  }

  case QUERY_INIT:{
    SET_n(Q->param.i[0]);
    double const p=Q->param.d[0];
    NALLOC2B0(bits_t,sets,Q->n,bitnslots(k));
    for(int i=0;i<Q->n;++i){ // pour chaque sommet i
      for(int y=0;y<k;++y){
        if(RAND01_r(&Q->rng)<p) bit_on(sets[i],y);
      }
    }
    Q->data=sets;
    return 0;
  }

  case QUERY_ADJ:{
    bits_t (*sets)[bitnslots(k)]=Q->data;
    // détermine si l'intersection de sets[i] et sets[j] est vide ou pas
    for(size_t y=0;y<bitnslots(k);++y){
      if((sets[Q->i][y] & sets[Q->j][y]) != 0) RET_a(1);
    }
    RET_a(0);
  }
  }

  return 1;
}


int kout(query* Q)
/*
  Modifie Q->i et Q->j.
  Marche aussi en orienté.

  rep[i]=tableau des voisins de i. Si rep[i][j]<0, alors c'est
  la fin prématurée de la liste, par défaut on ne lit qu'au plus les k
  premières cases. Attention ! Si i<j, alors rep[i] ne peut pas
  contenir le sommet j (qui a été crée après i).
*/
{
  if(Q->code == QUERY_INIT){
    int const n=Q->param.i[0], k=Q->param.i[1];
    if((k<1)||(k>=n)) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    SET_n(n);
    NEW_REP(Q,-k,rep);
    NALLOC(int,T,n);
    int r,d,z,x,y;

    rep[0][0]=-1;  // le sommet 0 est seul !
    for(x=1;x<n;x++){ // x=prochain sommet à rajouter
      r=min(x,k);     // le degré de x sera au plus r=min{x,k}>0
      d=1+randomu_r(&Q->rng,r); // choisir un degré d pour x: d∈[1,...,r]
      for(y=0;y<x;y++) T[y]=y; // tableau des voisins possibles
      r=x;              // r-1=index du dernier élément de T
      for(y=0;y<d;y++){ // choisir d voisins dans T
        z=randomu_r(&Q->rng,r);   // on choisit un voisin parmi ceux qui restent
        rep[x][y]=T[z]; // le y-ème voisin de x est T[z]
        T[z]=T[--r];       // supprime T[z] et met le dernier élément de T à sa place
      }
      if(d<k) rep[x][d]=-1; // arrête la liste des voisins de x
    }

    free(T);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int expander(query* Q)
/*
  rep[i]=tableau des k>0 successeurs de i. Il est possible que le même
  voisin apparaisse plusieurs fois dans rep[i].

  Algorithme:
   1. on part du tableau T[i]=i, pour i=0..n-1
   2. on forme le cycle T[0]-T[1]-...-T[n-1]-T[0]
   3. on permute seulement les n-1 premières valeurs de T
   4. on recommence en 2.

  Il faut répéter k fois la ligne 2, cependant on n'a pas besoin
  d'effectuer la dernière permutation de la ligne 3. Rem: il est
  inutile de permuter les n cases de T, seules les n-1 premières cases
  suffisent car il s'agit de permutations circulaires.
*/
{
  if(Q->code == QUERY_INIT){
    SET_n(Q->param.i[0]);
    int k=Q->param.i[1]; if(k<1) RET_n(0); // k>0
    NEW_REP(Q,k,rep);
    NALLOCZ(int,T,Q->n,_i); // tableau pour une permutation aléatoire

    int c,t;
    for(c=0;c<k;){ // répète k fois, pour chaque cycle
      for(t=0;t<Q->n;t++) rep[T[t]][c]=T[(t+1)%Q->n]; // suit et copie le cycle c
      if(++c<k) PermuteR(&Q->rng,T,Q->n-1); // permutation aléatoire (inutile le dernier coup)
      // seul Q->n-1 éléments ont besoin d'être permutés (permutation circulaire)
    }

    free(T);
    return 0;
  }

  return graphaux_rep(Q, Q->data);
}


int margulis(query* Q)
{
  int const n=Q->param.i[0];
  switch(Q->code){

  case QUERY_NAME:
    name_base(Q->name,Q->i,Q->param.i[0],2,",","()",1);
    return 0;

  case QUERY_INIT:;
    if(n<1) RET_n(0); // n>0
    SET_n(n*n);
    return 0;

  case QUERY_ADJ:;
    int const x=Q->i%n, y=Q->i/n,
      u=Q->j%n, v=Q->j/n;
    if((u==(x+y)%n)  &&(v==y)) RET_a(1);
    if((u==(x-y+n)%n)&&(v==y)) RET_a(1);
    if((u==x)&&(v==(y+x)%n))   RET_a(1);
    if((u==x)&&(v==(y-x+n)%n)) RET_a(1);
    if((u==(x+y+1)%n)  &&(v==y)) RET_a(1);
    if((u==(x-y+1+n)%n)&&(v==y)) RET_a(1);
    if((u==x)&&(v==(y+x+1)%n))   RET_a(1);
    if((u==x)&&(v==(y-x+1+n)%n)) RET_a(1);
    RET_a(0);
  }

  return 1;
}


int random_permutation(query * Q)
{
  struct optim {
    int * vAssoc, * vAssocInv;
  };

  switch (Q->code) {
  case QUERY_INIT: {
    Q->n = Q->param.i[0];
    NALLOCZ(int, vAssoc, Q->n, _i);
    PermuteR(&Q->rng, vAssoc, Q->n);
    int * vAssocInv = NULL;
    if (!Q->directed) {
      ALLOC(vAssocInv, Q->n);
      for (int i = 0; i < Q->n; ++i) {
        vAssocInv[vAssoc[i]] = i;
      }
    }
    INIT_OPTIM(.vAssoc = vAssoc, .vAssocInv = vAssocInv);
    return 0;
  }

  case QUERY_ADJ: {
    struct optim * optim = Q->data;
    RET_a(optim->vAssoc[Q->i] == Q->j || (!Q->directed && optim->vAssoc[Q->j] == Q->i) ? 1 : 0);
  }

  case QUERY_LIST: {
    struct optim * optim = Q->data;
    if (Q->directed || optim->vAssoc[Q->i] == Q->i || optim->vAssoc[Q->i] == optim->vAssocInv[Q->i]) {
      Q->d = 1;
      ALLOC(Q->L, 1);
      Q->L[0] = optim->vAssoc[Q->i];
    } else {
      Q->d = 2;
      ALLOC(Q->L, 2);
      Q->L[0] = optim->vAssoc[Q->i];
      Q->L[1] = optim->vAssocInv[Q->i];
    }
    return 0;
  }

  case QUERY_END: {
    struct optim * optim = Q->data;
    free(optim->vAssoc);
    free(optim->vAssocInv);
    return 0;
  }
  }

  return 1;
}
