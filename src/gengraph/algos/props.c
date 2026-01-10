#include "algos.h"
#include "../util/sort.h"
#include "../util/sets.h"
#include "../query.h"
#include "../xy.h"
#include "../graph.h"
#include "exploration.h"


graph_info GraphMainInfo(graph* G)
/*
  Analyse le graphe trié G afin de renvoyer la structure graph_info complétée.
  L'analyse est toujours faite comme si le graphe était orienté.
  Le temps de l'analyse est semblable à celui du tri fait par SortGraph().
  À l'issue de la vérification, G->sym est mise à jour.
*/
{
  if(!G->sort) SortGraph(G);

  int const n=G->n;
  graph_info info={};

  info.degMax=info.degMin=G->n<=0 ? 0 : G->d[0];

  for(int u=0;u<n;u++){ // parcourt le graphe
    int d=G->d[u];
    info.degMax=max(info.degMax,d);
    info.degMin=min(info.degMin,d);
    if(d==0) info.nbIsol++;
    info.nbArcs+=d;
    int w=-1; // w=voisin précédant le voisin courant v
    for(int i=0;i<d;++i){ // pour chaque voisin
      int v=G->L[u][i];
      if(u==v) info.nbLoops++;
      if(v==w) info.nbMulti++;
      w=v; // mémorise le dernier voisin rencontré
      if(v<0) info.nbNegIds++;
      else if(v>=n) info.nbOverIds++;
      else if(BSEARCH(&u,G->L[v],G->d[v],fcmp_int)==NULL) info.nbAsym++;
    }
  }

  info.simpleUndir=((long)info.nbLoops+info.nbMulti+info.nbAsym+info.nbNegIds+info.nbOverIds==0);
  G->sym=(info.nbAsym==0);
  return info;
}


int * CountDegs(query * Q)
/*
  Compte les degrés non orientés des sommets du graphe de Q et les
  renvoie dans un tableau de taille Q->n alloué sur le tas. Les boucles
  sont comptées deux fois.
*/
{
  QueryInit(Q);
  NALLOC0(int, d, Q->n);
  if (Q->genMode == GENMODE_FAST) { // mode -fast
    query_edge_data qe_data = {};
    while (QueryEdge(Q, &qe_data)) {
      ++d[Q->i];
      ++d[Q->j];
    }
    QueryReinit(Q, &qe_data);

  } else { // mode normal
    for (int i = 0; i < Q->n; ++i) {
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        QueryAdj(Q, i, j);
        d[i] += Q->a;
        d[j] += Q->a;
      }
    }
  }
  return d;
}

int * CountOutDegs(query * Q)
/*
  Compte les degrés sortants des sommets du graphe de Q et les renvoie
  dans un tableau de taille Q->n alloué sur le tas. Les boucles sont
  comptées deux fois.
*/
{
  if (!Q->directed) {
    return CountDegs(Q);
  }
  QueryInit(Q);
  NALLOC0(int, d, Q->n);
  if (Q->genMode == GENMODE_FAST) { // mode -fast
    query_edge_data qe_data = {};
    while (QueryEdge(Q, &qe_data)) {
      ++d[Q->i];
    }
    QueryReinit(Q, &qe_data);

  } else { // mode normal
    for (int i = 0; i < Q->n; ++i) {
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        QueryAdj(Q, i, j);
        d[i] += Q->a;
      }
    }
  }
  return d;
}


long CountEdges(graph* G)
/*
  Retourne le nombre d'arêtes d'un graphe G, en divisant par deux si le graphe
  est symétrique, ou bien le champ G->m s'il est positif. Si G->m<0, alors
  G->m est mis à jour à partir de la somme des G->d[i].
*/
{
  long m=G->m;
  if(m<0){
    int const n=G->n;
    m=0;
    for(int i=0;i<n;++i) m += G->d[i];
    if(G->sym) m>>=1;
    G->m=m;
  }
  return m;
}

long CountQueryEdges(query * Q)
/* Compte le nombre d'arêtes d'une requête Q. */
{
  QueryInit(Q);
  long m = 0;
  if (Q->genMode == GENMODE_FAST) {
    query_edge_data qe_data = {};
    while (QueryEdge(Q, &qe_data)) {
      ++m;
    }
    QueryReinit(Q, &qe_data);
  } else {
    for (int i = 0; i < Q->n; ++i) {
      for (int j = Q->directed ? 0 : i; j < Q->n; ++j) {
        m += QueryAdj(Q, i, j);
      }
    }
  }
  return m;
}

int ExtremeDegree(graph const* G, bool wantsMax)
/*
  Renvoie le degré maximum (si wantsMax vrai) ou minimum (sinon) d'un
  graphe G. On renvoie -1 si G est NULL ou n'a pas de sommet.
*/
{
  if((G==NULL)||(G->n<=0)) return -1;
  int const n=G->n;
  int i=1,d=G->d[0];
  if(wantsMax) for(;i<n;++i) d=max(d,G->d[i]);
  else for(;i<n;++i) d=min(d,G->d[i]);
  return d;
}


int Treewidth(graph* H, bool exact)
/*
  Calcul approché ou exact de la treewidth de H. Si exact=false, on
  calcule une borne supérieure (heuristique degmin). Si exact=true on
  calcule la valeur exacte. H n'est pas modifié. Dans H->int1 on
  renvoie le nb de tests effectués.
*/
{
  if(H==NULL) return 0;
  if(!GraphIsSimple(H)) FatalError(GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH);
  int n,j,t,tw,l,v,n1;
  int d,i,u,k;
  int d0,r0,i0,u0;
  long r;
  graph* G;

  H->int1=0;
  n=H->n;
  n1=n-1;
  tw=exact? Treewidth(H,false) : min(n1,CountEdges(H));

  /* tw=upper bound sur tw. On a intérêt d'avoir la valeur la plus
     faible possible, car on va alors éliminer les mauvais ordres
     d'éliminations plus rapidement.

    tw max en fonction du nb m d'arêtes:
    m=0 => tw=0
    m=1 => tw=1
    m=2 => tw=1
    m=3 => tw<=2
    m=4 => tw<=2
    m=5 => tw<=2?
    m=6 => tw<=3
    ...
   */

  NALLOCZ(int,P,n,_i); // permutation initiale des sommets
  NALLOCZ(int,D,n,n1);

  do{
    G=clone_graph(H); // on copie H
    GraphRealloc(G,D); // plonge G dans le graphe complet
    k=0; // tw par défaut si G sans d'arêtes

    for(j=0;j<n1;j++){ // n-1 fois
      H->int1++;
      u0=P[i0=j];
      d0=r0=G->d[u0];
      if(!exact){
        for(i=j;i<n1;++i){
          u=P[i]; d=G->d[u];
          if(d<=d0){
            // calcule r=nb d'arêtes dans N(u)
            for(r=l=0;l<d;l++)
              for(t=l+1;t<d;t++)
                r += GraphArcsFromTo(G,G->L[u][l],G->L[u][t]);
            if((d<d0)||(r<r0)){ d0=d;r0=r;i0=i;u0=u; }
          }
        } // fin for(i=...)
        P[i0]=P[j]; // décale P[i], que si code=0
      }
      k=max(k,d0); // met à jour tw
      if(k>=tw) goto nextP; // on ne fera pas moins
      RemoveVertex(G,u0); // supprime u
      // remplace N(u) par une clique
      for(i=0;i<d0;++i){
        u=G->L[u0][i];
        for(t=i+1;t<d0;t++){
          v=G->L[u0][t];
          if(GraphArcsFromTo(G,u,v) == 0) AddEdge(G,u,v);
        }
      }

    } // fin for(j=...)

    tw=min(tw,k);
  nextP:
    free_graph(G);
    if((!exact)||(tw<2)) break; /* si tw(G)=0 ou 1, alors on ne
                                    trouvera pas plus petit */
  }while(NextPermutation(P,n,NULL));

  free(D);
  free(P);
  return tw;
}


int *Prune(graph const* G, int *z, bool threshold)
/*
  Renvoie un ordre d'élimination des sommets par degré minimum. Le
  résultat est un tableau T de taille G->n de sorte que u=T[i] est un
  sommet de degré minimum du graphe G_i défini par :

           G_i := G \ { T[0], ..., T[i-1] }

  Le graphe G n'est pas modifié. La complexité est linéaire, i.e.
  O(n+m). Si z<>NULL, on retourne dans z une valeur dépendante de
  threshold, comme ceci :

  - Si threshold=false, alors en retour, *z vaut le degré maximum
    rencontré, soit la dégénérescence du graphe, ou encore la valeur
    max_i deg_{G_i}(T[i]).

  - Si threshold=true, alors en entrée *z vaut un seuil si bien que
    seuls les sommets u de degré <= *z sont placés dans T, et le
    processus s'arrête. Au retour, *z vaut le nombre de sommets placés
    correctement dans T. Si z=NULL, alors on ne fait rien et on renvoie
    NULL. On peut ainsi facilement supprimer tous les sommets isolés
    d'un graphe, voir -op prune.
*/
{
  int i,j,u,v,d,k,p,r,t,c;
  int const n=G->n;
  int const n1=n-1;

  /*
    1. On construit les tableaux suivants :

    T[0..n[ = tableau de sommets supprimés par degré minimum (le résultat)
    R[0..n[ = tableau de positions dans T des sommets (T[i]=u <=> R[u]=i)
    D[0..n[ = tableau des degrés des sommets (D[u]=deg dans G_i)
    P[0..n[ = tableau des positions dans T du premier sommet de degré donné

    2. On traite les sommets dans l'ordre T[0], T[1], ... Supposons
    que u = T[i]. Alors, pour chaque voisin v dans G, encore existant
    (donc situé après i dans le tableau T), on met à jour les tables
    T,R,D,P mais sans modifier G.
  */

  if(n<1) return NULL; // rien à faire dans ce cas
  if(threshold && z==NULL) return NULL; // rien à faire

  /* initialise T,R,D,P en temps O(n) */
  NALLOCZ(int,D,n,G->d[_i]);
  int *R=SortInt(D,NULL,n,0,NULL,NULL,SORT_INDEXe);
  NALLOC(int,T,n); for(u=0;u<n;u++) T[R[u]]=u;
  NALLOCZ(int,P,n,-1);
  for(i=n1;i>=0;--i) P[D[T[i]]]=i; // i=n-1,...,0
  c=0; if(threshold) c=*z; // c=0 par défaut sauf si code=1

  /* parcourt G en temps O(n+m) */
  for(i=0;i<n1;++i){ // pour chaque sommet, pas besoin de faire le dernier
    u=T[i]; // u = sommet de degré (D[u]) minimum
    if(D[u]>c){
      if(threshold) break; // deg min trop grand, on sort
      else c=D[u]; // mémorise le plus grand degré rencontré
    }
    d=G->d[u]; // d = deg(u)
    for(j=0;j<d;j++){ // pour chaque voisin
      v=G->L[u][j]; // v=voisin de u
      r=R[v]; // v=T[r]
      if(r>i){ // mettre à jour que si v existe encore
        k=D[v]--; // le degré de v diminue, k=D[v] juste avant
        p=P[k--]++; // on va échanger v et T[p]. Les sommets de degré k commencent juste après
        if(P[k]<0) P[k]=p; // y'a un sommet de degré k en plus
        if(p>i){  // si p est avant i, ne rien faire. Cela arrive que si k=0
          t=T[p]; // t = 1er sommet de de degré k
          T[p]=v; // dans T, on avance v en position p (à la place de t donc)
          T[r]=t; // on met t à la place de v
          R[v]=p; // on met à jour la nouvelle position de v dans T
          R[t]=r; // on met à jour la nouvelle position de t dans T
        }
      }
    }
  }

  if(z!=NULL){
    if(threshold){
      if(i==n1 && c>=0) i++; // gère le dernier sommet
      *z=i; // renvoie le nombre de valeurs dans T
    }else *z=c; // renvoie la dégénérescence
  }

  free(R);
  free(D);
  free(P);
  return T;
}


int *PruneQuery(query *Q, int *z, bool threshold)
/* Comme Prune mais sur une requête. */
{
  QueryInit(Q);

  int i,j,u,v,d,k,p,r,t,c;
  int const n=Q->n;
  int const n1=n-1;

  /*
    1. On construit les tableaux suivants :

    T[0..n[ = tableau de sommets supprimés par degré minimum (le résultat)
    R[0..n[ = tableau de positions dans T des sommets (T[i]=u <=> R[u]=i)
    D[0..n[ = tableau des degrés des sommets (D[u]=deg dans G_i)
    P[0..n[ = tableau des positions dans T du premier sommet de degré donné

    2. On traite les sommets dans l'ordre T[0], T[1], ... Supposons
    que u = T[i]. Alors, pour chaque voisin v dans G, encore existant
    (donc situé après i dans le tableau T), on met à jour les tables
    T,R,D,P mais sans modifier G.
  */

  if(n<1) return NULL; // rien à faire dans ce cas
  if(threshold && z==NULL) return NULL; // rien à faire

  /* initialise T,R,D,P en temps O(n) */
  int *D=CountOutDegs(Q);
  int *R=SortInt(D,NULL,n,0,NULL,NULL,SORT_INDEXe);
  NALLOC(int,T,n); for(u=0;u<n;u++) T[R[u]]=u;
  NALLOCZ(int,P,n,-1);
  for(i=n1;i>=0;--i) P[D[T[i]]]=i; // i=n-1,...,0
  c=0; if(threshold) c=*z; // c=0 par défaut sauf si code=1

  /* parcourt G en temps O(n+m) */
  for(i=0;i<n1;++i){ // pour chaque sommet, pas besoin de faire le dernier
    u=T[i]; // u = sommet de degré (D[u]) minimum
    if(D[u]>c){
      if(threshold) break; // deg min trop grand, on sort
      else c=D[u]; // mémorise le plus grand degré rencontré
    }
    QueryList(Q,u);
    d=Q->d; // d = deg(u)
    for(j=0;j<d;j++){ // pour chaque voisin
      v=Q->L[j]; // v=voisin de u
      r=R[v]; // v=T[r]
      if(r>i){ // mettre à jour que si v existe encore
        k=D[v]--; // le degré de v diminue, k=D[v] juste avant
        p=P[k--]++; // on va échanger v et T[p]. Les sommets de degré k commencent juste après
        if(P[k]<0) P[k]=p; // y'a un sommet de degré k en plus
        if(p>i){  // si p est avant i, ne rien faire. Cela arrive que si k=0
          t=T[p]; // t = 1er sommet de de degré k
          T[p]=v; // dans T, on avance v en position p (à la place de t donc)
          T[r]=t; // on met t à la place de v
          R[v]=p; // on met à jour la nouvelle position de v dans T
          R[t]=r; // on met à jour la nouvelle position de t dans T
        }
      }
    }
  }

  if(z!=NULL){
    if(threshold){
      if(i==n1 && c>=0) i++; // gère le dernier sommet
      *z=i; // renvoie le nombre de valeurs dans T
    }else *z=c; // renvoie la dégénérescence
  }

  free(R);
  free(D);
  free(P);
  return T;
}


void kColorSat(graph* G, int k)
/*
  Affiche les contraintes SAT pour la k-coloration de G au format
  Dimacs. Attention ! G est modifié (manque la moitié de ses arcs).

  Le nombre de variables est n*k.
  Le nombre de clause est n+m*k.
*/
{
  if(G==NULL) return;
  int const n=G->n;
  int const m=CountEdges(G);
  int c,u,i,d;

  printf("p cnf %d %d\n",n*k,n+m*k);

  /*
    Variables: chaque sommet i a k variables numérotés x(i,c) avec
    i=0..n-1 et c=0..k-1. Il faut x(i,c)>0. On pose x(i,c)=1+k*i+c.

    Contraintes sommets: il faut x(i,0) v ... v x(i,k-1), et la
    conjonction pour tous les sommets.

    Containtes arêtes: pour chaque arête {i,j} et couleur c il ne faut
    pas que x(i,c)=x(j,c). Autrement dit il faut -x(i,c) v -x(j,c). Il
    faut la conjonction de toutes les couleurs c et toutes les arêtes
    {i,j}.
  */

  // liste chaque sommet
  for(u=0;u<n;u++){
    for(c=0;c<k;c++) printf("%d ",1+u*k+c);
    printf("0\n");
  }

  HalfGraph(G,0); // enlève la moitié des arcs

  // liste chaque arc
  for(u=0;u<n;u++){
    d=G->d[u];
    for(i=0;i<d;++i)
      for(c=0;c<k;c++)
        printf("-%d -%d 0\n",1+u*k+c,1+G->L[u][i]*k+c);
  }
}


void kIndepSat(graph* G, int k)
/*
  Affiche les contraintes SAT au format Dimacs pour ensemble
  indépendant de taille k pour le graphe G. Attention ! G est modifié
  (manque la moitié de ses arcs).

  Variables:

    Pour chaque i=0..n-1:
    X(i)=1 ssi le sommet i est dans l'ensemble indépendant.
    Si i-j est une arête alors -X(i) v -X(j).
    NB: pour Vertex Cover, il faudrait suffit d'ajouter X(i) v X(j).

    Pour chaque t=0..n et b=0..k:
    Y(t,b)=1 ssi la somme des t variables X_0+...+X(t-1) est au
    moins b. On a:

       Y(n,k) = 1
       Y(t,0)=1 pour tout t>=0
       Y(t,b)=0 pour tout 0<=t<b et b>0
       Y(t,b) => Y(t-1,b) v (Y(t-1,b-1) ^ X(t-1))

       <=> -Y(t,b) v Y(t-1,b) v Y(t-1,b-1) ET
           -Y(t,b) v Y(t-1,b) v X(t-1)

    #variables X(i): n
    #variables Y(t,b): (n+1)*(k+1)
    #variables totales: n+(n+1)*(k+1)
*/
{
  if(G==NULL) return;

  int const n=G->n;
  int const m=CountEdges(G);
  int i,j,t,d,b;

  // il faut entrer le nombre exact de variables et de clauses
  printf("p cnf %d %d\n",n+(n+1)*(k+1),m+n+2+k*(k+1)/2+k*(2*n+1-k));

  /* numéros des variables: attention de ne surtout pas utiliser la
     variable numéro 0 qui signifie "fin de ligne" */

#define X(i)   ((i)+1)             // numéro de la variable X(i)
#define Y(t,b) (n+1+(t)*(k+1)+(b)) // numéro de la variable Y(t,b)

  HalfGraph(G,0); // rend le graphe simple et asymétrique

  // pour chaque arêtes i-j: -X(i) v -X(j)
  // #clauses: m
  for(i=0;i<n;++i){
    d=G->d[i];
    for(j=0;j<d;j++)
      printf("-%d -%d 0\n",X(i),X(G->L[i][j]));
  }

  // Y(n,k)=1
  // #clause: 1
  printf("%d 0\n",Y(n,k));

  // cas b=0 et t>=0: Y(t,0)=1
  // #clauses: n+1
  for(t=0;t<=n;t++) printf("%d 0\n",Y(t,0));

  // cas b>=1 et 0<=t<b: Y(t,b)=0
  // #clauses: 1+2+3+...+k = k*(k+1)/2
  for(b=1;b<=k;b++)
    for(t=0;t<b;t++)
      printf("-%d 0\n",Y(t,b));

  // cas b>=1 et t>=b: récurrence
  // #clauses: 2*∑_{b=1}^k (n-b+1) = 2*(n+1)*k - k(k+1) = k*(2*n+1-k)
  for(b=1;b<=k;b++)
    for(t=b;t<=n;t++){
      printf("-%d %d %d 0\n",Y(t,b),Y(t-1,b),Y(t-1,b-1));
      printf("-%d %d %d 0\n",Y(t,b),Y(t-1,b),X(t-1));
    }

#undef X
#undef Y
}


int* kColor(graph* G, int k)
/*
  Algorithme permettant de colorier en au plus k couleurs un graphe G,
  si c'est possible. La complexité est (n+m)*k^{n-1} dans le pire des
  cas. On renvoie un tableau C[0..n[ où C[u] est la couleur du sommet
  u, un entier entre 0 et k-1. On renvoie NULL s'il n'est pas possible
  de colorier G en k couleurs, si G=NULL ou k<1. On renvoie dans
  G->int1 la couleur maximum utilisée (qui peut être < k-1). On
  utilise toutes les couleurs de [0,G->int1]. On symétrise le graphe,
  qui est donc modifié, afin d'enlever la moitié des arêtes à
  vérifier.

  La stratégie est la suivante. On part d'une coloration initiale des
  sommets C=[0,...,0,k-1] où la couleur du dernier sommet u=n-1 est
  fixée par C[n-1]=k-1. Puis on vérifie si C est propre ou non. Si
  c'est non, on incrémente C comme un compteur, et on recommence avec
  la coloration suivante. Ainsi toutes les colorations possibles de G
  sont passées en revue. On teste toujours en priorité la dernière
  arête qui a posé problème avant de vérifier tout le graphe.

  Optimisations possibles à faire:

  1. Réduction de données. On peut supprimer récursivement les sommets
     de degré < k. On pourra toujours les ajouter à la fin si la
     coloration a réussie.

  2. On peut décomposer le graphe en composantes connexes, il y a
     ainsi moins de colorations possibles à tester.

  3. On peut renuméroter les sommets selon un parcours BFS. De cette
     façon la vérification pourrait être accélérée lorsqu'on change
     une seule couleur.
*/
{
  int c,i,d,u,v,b,*T;
  if((G==NULL)||(k<1)) return NULL;
  HalfGraph(G,0); // enlève la moitié des arêtes
  int const n=G->n;

  NALLOC0(int,C,n); // C[u]=couleur du sommet u
  C[n-1]=k-1; // on peut supposer que le sommet n-1 a une couleur fixée
  if(n<2) goto fin_kcolor; // s'il y a un seul sommet
  b=1; // b=vrai ssi la dernière arête coloriée est propre

  do{
    // vérifie si C est une coloration propre
    if(b){ // on le fait que si b est vrai
      for(u=0;u<n;u++){ // pour chaque sommet
        c=C[u]; d=G->d[u]; // degré et couleur de u
        for(i=0;i<d;++i) // pour chaque voisin de i
          if(c==C[G->L[u][i]]) break; // coloration pas propre
        if(i<d) break; // coloration pas propre
      }
      if(u==n) goto fin_kcolor; // la coloration est propre
    }
    // ici l'arête (u,i) n'est pas correctement coloriée

    // on change C en incrémentant le compteur
    v=0;
  loop_kcolor:
    C[v]++;
    if(C[v]==k){
      C[v++]=0;
      if(v==n) break;
      goto loop_kcolor;
    }

    /* est-ce que l'arête (u,i) est toujours mal coloriée ?
       si oui, pas la peine de vérifier tout le graphe */
    b=(C[u]!=C[G->L[u][i]]); // b=vrai ssi (u,i) est propre

  }while(v<n);

  // aucune coloration trouvée
  free(C);
  return NULL;

fin_kcolor:
  // on a trouvé une coloration propre
  /* on réduit l'espace des couleurs utilisées.  NB: ici on a encore
     C[n-1]=k-1 */

  ALLOCZ(T,k,-1);
  /* si T[c]=i, alors la couleur c se renumérote en i. Si c n'a jamais
     été rencontrée, alors i=-1 */

  for(i=u=0;u<n;u++){
    if(T[C[u]]<0) T[C[u]]=i++; // la couleur C[u] n'a pas jamais été vue
    C[u]=T[C[u]]; // ici la couleur C[u] a déjà été vue
  }

  free(T); // plus besoin de T
  G->int1=i-1; // couleur max utilisée
  return C;
}


int * GetGraphVolm(graph* G)
/*
  Calcule la distribution du volume monotone des sommets.
  Modifie G, voir ci-dessous.
*/
{
  // on supprime tous les arcs décroissants
  // on aurait pu ensuite faire un simple DFS
  param_bellman *p=new_param_bellman(G->n);
  HalfGraph(G,1); // u->v avec u<v, attention! G est modifié
  NALLOC(int,M,G->n); // M[u]=volume monotone de u
  for(int u=0;u<G->n;u++){
    BellmanFord(G,u,p);
    // calcule la densité (nombre d'arcs) de la boule couverte par l'arbre de racine u
    M[u]=G->d[u];
    for(int v=0;v<G->n;v++) if(p->parent[v]>=0) M[u] += G->d[v];
  }
  free_param_bellman(p);
  return M;
}


stretch_info_pair GetGraphStretch(graph const* G)
/*
  Les appels multiples à Bellman-Ford sont optimisés et
  nécessitent que les distances soient symétriques ce qui est
  le cas des graphes géométriques. Notamment, on calcule un DFS
  de façon à minimiser les distances entre le sommet visité au
  temps t et t+1. Le gain est d'environ 20% pour un graphe
  géométrique à n=2000. TODO : Il faudrait plutôt faire un
  premier BFS puis transformer parent[] en un tableau
  order[] de visite grâce à MakeTree().

  Pour trouver un exemple de graphe (géométrique aléatoire) à n
  sommets dont le stretch maximum dépasse sm, on peut faire :

  n=20; sm=1.97; s=0; i=0;
  while [[ $(echo "$s <= $sm" | bc) -eq 1 ]]; do
    s=$(./gengraph dtheta $n 6 -seed $i -check stretch | grep -e "maximum stretch:" | awk '{print $3}');
    echo "n=$n, stretch=$s, seed=$i"; i=$((i+1))
  done
*/
{
  stretch_info_pair info;
  info.max.s=0, info.min.s=-1;
  ALLOC(info.max.T,G->n+1);
  ALLOC(info.min.T,G->n+1);
  param_bellman *p=new_param_bellman(G->n); p->multiple=1; // pour appels multiples

  // pour le DFS
  param_dfs *q=dfs(G,0,NULL,NULL); // DFS dans G
  NALLOC(int,order,G->n);
  for(int u=0;u<G->n;u++) order[q->d[u]]=u; // order[t]=u ssi dfs[u]=t
  free_param_dfs(q);

  for(int z=0;z<G->n;z++){ // pour tous les sommets dans l'ordre DFS
    int u,v=order[z]; // pour toutes les sources v
    BellmanFord(G,v,p);
    double sv=0,dv; // sv=stretch max pour la source v
    for(int w=0;w<G->n;w++){
      double dw=hypot(G->pos[v].x-G->pos[w].x,G->pos[v].y-G->pos[w].y);
      if(p->dist[w]==DBL_MAX) p->dist[w]=INFINITY; // p->dist[w]=inf
      double sw=(dw==0)? 1 : p->dist[w]/dw; // sw=stretch(w,v)
      if(sw>sv) sv=sw,u=w,dv=dw; // vrai une fois car sv=0 au départ
    }
    double tv=p->dist[u]; // ici stretch_max pour v: sv = sv(v->u) = dv/tv
    int x,w;
    if(sv>info.max.s){ // on a trouvé un stretch supérieur -> recopie dans T
      int *T=info.max.T;
      info.max=(stretch_info){u,v,tv,dv,sv,T};
      T[w=0]=x=u; while(x>=0) T[++w]=x=p->parent[x]; // termine par -1
    }
    if((info.min.s<0)||(sv<info.min.s)){ // stretch_max minimum
      int *T=info.min.T;
      info.min=(stretch_info){u,v,tv,dv,sv,T};
      T[w=0]=x=u; while(x>=0) T[++w]=x=p->parent[x]; // termine par -1
    }
  }
  free(order);
  free_param_bellman(p);
  return info;
}


int Hyperbolicity(graph const* G)
/* Calcule l'hyperbolicité du graphe G. */
{
  int const n=G->n;
  NALLOC(int*,D,n);

  // calcule la matrice de distance D[][]
  for(int u=0;u<n;u++){
    param_bfs *p=bfs(G,u,NULL); // Dijkstra
    if(p->n<n){ // remplace -1 par +∞
      for(int v=0;v<n;v++) if(p->D[v]<0) p->D[v]=INT_MAX;
    }
    D[u]=p->D;
    p->D=NULL; // évite la désallocation
    free_param_bfs(p);
  }

  int h=0;
  // pour tous les quadruplets {u,v,x,y}
  for(int u=0;u<n;u++)
    for(int v=u+1;v<n;v++)
      for(int x=v+1;x<n;x++)
        for(int y=x+1;y<n;y++){
          int d1=D[u][v]+D[x][y],
            d2=D[u][x]+D[v][y],
            d3=D[u][y]+D[v][x];
          if(d1<d2) swap(&d1,&d2);
          if(d1<d3) swap(&d1,&d3);
          if(d2<d3) d2=d3; // on se fiche de d3
          if(d1-d2>h) h=d1-d2;
        }

  FREE2(D,n); // efface la matrice de distances
  assert(h!=INT_MAX);
  return h;
}
