#include "exploration.h"
#include "../comput/misc.h"
#include "../comput/priority_queue.h"
#include "../graph.h"
#include "../xy.h"


param_bfs *new_param_bfs(void)
/*
  Crée et initialise une structure pour la fontion bfs(). C'est la
  fonction bfs() qui doit se charger, éventuellement, d'allouer les
  tableaux P et D (qui sont ici initialisé à NULL). Le tableau D peut
  être utilisé pour effacer des sommets.
*/
{
  NALLOCO(param_bfs,X,{.root=-1,.cycle=-1,.vmax=-1,.hmax=-1});
  return X;
}

void free_param_bfs(param_bfs* X)
{
  if(X==NULL) return;
  free(X->D);
  free(X->P);
  free(X->B);
  free(X->queue);
  free(X);
}

param_bfs *bfs2(graph const* G, int nsources, int const sources[nsources], param_bfs* X)
/*
  Effectue un parcours en largeur (BFS) d'un graphe G (orienté ou non)
  depuis les sommets sources. Les résultats du parcours (comme les
  distances à la source, le père, le nombre de sommets parcourus,
  etc.) sont stockés dans la variable X qui est renvoyée. Si X=NULL,
  X est d'abord alloué.

  On peut également réaliser un BFS seulement sur un sous-ensemble de
  sommets (sous-graphe), limiter le parcours à une profondeur donnée
  (en fixant X->hmax), ou à un nombre de sommets parcourus (en fixant
  X->vmax). Il est important que la table X->D soit correctement
  initialisée pour les sommets à parcourir. Les tables X->P et X->queue
  ne sont jamais initialisés. Si elles sont NULL, elles sont
  simplement allouées. Seules les valeurs des X->n sommets parcourus
  (ceux dans X->queue) sont garanties d'être correctes. À noter que le
  parcours est lancé depuis la source, même si source est dans T.

  On l'utilise comme ceci :

    param_bfs *X=bfs(G,s,NULL); // BFS depuis le sommet s dans G
    ... // X->D[u]=distance entre s et u
    ... // X->P[u]=père de u, ou -1 s'il n'existe pas
    ... // X->cycle=longueur du plus petit cycle passant par s
    ... // X->n=nombre de sommets parcourus
    ... //
    free_param_bfs(X); // libère la variable crée X

  Pour réaliser un BFS d'un sous-graphe G\T de G (évitant les k
  sommets du tableau T) :

    param_bfs *X=new_param_bfs();   // par défaut X->clean=0
    ALLOCZ(X->D,G->n,-1);           // alloue X->D et met tout à -1
    for(i=0;i<k;++i) X->D[T[i]]=-2; // les sommets à enlever doivent être à -2
    bfs(G,s,X);
    ... // X->D[u]=distance entre s et u dans G\T
    ... // X->P[u]=père de u, ou -1 s'il n'existe pas
    ... // X->cycle=longueur du plus petit cycle dans G\T passant par s
    ... // X->n=nombre de sommets parcourus dans G
    ... //
    free_param_bfs(p);

  Pour faire des appels multiples à bfs() et optimiser le temps total :

    param_bfs *X=new_param_bfs();
    X->clean=1;  // initialisation complète puis partielle de X->D
    ...
    X->vmax=100; // pour parcourir au plus 100 sommets
    bfs(G,u,X);  // initialise complètement X->D à -1 avant le bfs
    ...
    X->hmax=3;   // pour faire un bfs à distance au plus 3 de v
    bfs(G,v,X);  // X->D sera initialisé en initialisant seulement les sommets
    ...          // parcourus au bfs() précédent (donc au plus 100 sommets)
    ...
    bfs(G,w,X);  // initialisation partielle de X->D
    ...
    free_param_bfs(X);

  La complexité est proportionnelle au nombre d'arêtes dans la boule des
  sommets parcourus à condition que X->D ne soit pas NULL, puisque
  sinon une initialisation de X->D en O(n) sera effectuée. C'est un
  point important si on lance plusieurs BFS partiels à partir de
  sommets d'un même graphe. Pour être efficace il faut, à partir du 2e
  BFS, rétablir X->D[u]=-1 pour tous les sommets u de la X->queue. On
  peut le réaliser en mettant X->clean=1. La complexité pour chaque
  appel (à part le premier qui initialise complètement X->D à -1)
  reste en le nombre d'arêtes de la boule des sommets parcourus.

  ALGORITHME :
  - prendre le sommet u en tête de file
  - pour tout ses voisins v non marqués :
    - enfiler v
    - marquer v

  Si D<>NULL, alors D n'est pas initialisé (sauf si clean>0). Dans ce
  cas, il faut que D[u]=-1 pour tout sommet u, sauf pour les sommets
  que l'on souhaite ne pas visiter où il faut D[u]<>-1 (typiquement,
  D[u]=-2). On peut initialiser partiellement ou complètement D avec
  clean=1 ou clean=2.

  Pour déterminer X->cycle, on calcule la longueur L du tout premier
  cycle crée. On remarque que X->cycle peut être L ou L-1. Il est L-1
  si plus tard on rencontre deux sommets voisins sur ce même niveau.
*/
{
  int const n=G->n;
  if(X==NULL) X=new_param_bfs(); // NB: X->n=X->clean=0, X->P=X->queue=NULL
  for(int i=0;i<nsources;++i){
    if((sources[i]<0)||(sources[i]>=n)) FatalError(GGERR_NONEXISTING_VERTEX_DFS_BFS);
  }
  int i,u,v,d,ff,tf;

  if(X->P==NULL) ALLOC(X->P,n); // alloue tableau si P=NULL
  if(X->B==NULL) ALLOC(X->B,n);
  if(X->queue==NULL) ALLOC(X->queue,n); // alloue la file

  if(X->D==NULL) ALLOCZ(X->D,n,-1); // alloue et initialise D en O(n)
  else{ // initialisation partielle ou pas de D
    if(X->cont<2){
      if(X->clean==1) for(u=0;u<n;u++) X->D[u]=-1; // initialisation complète, et les -2 ???
      else if(X->clean==2) for(i=0;i<X->n;++i) X->D[X->queue[i]]=-1; // initialisation partielle
    }
  }
  if(X->clean==1) X->clean=2; // la prochaine fois, initialisation partielle de X->D

  if(X->cont==2){
    tf=X->tf;
    ff=X->n;
  }else{
    tf=0; // tf=tête de file, pointe sur la tête
    if(X->cont==1) X->cont=2; // la prochaine fois on continue
    X->nroots=nsources;
    X->roots=sources;
    if(nsources==1){ X->root=sources[0]; X->roots=&X->root; }
    for(i=0;i<nsources;++i){
      if(X->D[sources[i]]==0) X->D[sources[i]]=-1; // la source sera forcément ajoutée mais sans doublon
    }
    ff=0; // ff=fin de file, pointe sur prochain élément libre
    for(i=0;i<nsources;++i){
      int source=sources[i];
      if(X->D[source]!=0){
        X->P[source]=-1; // pas de père pour la source
        X->D[source]=0; // distance=0 pour la source
        X->B[source]=source;
        X->queue[ff++]=source; // enfile le sommet (=source), même s'il est supprimé
      }
    }
    X->cycle=n+1;
  }

  int const hmax=(X->hmax<0)? n : X->hmax; // si X->hmax non défini
  int const vmax=(X->vmax<0)? n + 1 : X->vmax; // si X->vmax non défini

  while(tf<ff){
    u=X->queue[tf]; // défile la tête de file
    if(X->D[u]>=hmax) break;
    // fin si on a atteint une hauteur >= hmax.
    // Dans ce cas, tous ceux de hauteur <= hmax ont été enfilés.
    ++tf;
    for(i=0,d=G->d[u];i<d;++i){ // pour tout voisin v de u
      v=G->L[u][i];
      if(X->D[v]==-2){ // si =-2 on saute le sommet
      }else if(X->D[v]==-1){ // si v voisin non marqué
        X->P[v]=u; // le père de v est u
        X->D[v]=X->D[u]+1; // hauteur(v)=1+hauteur(père(v))
        X->B[v]=(X->D[u]==0)? v:X->B[u];
        X->queue[ff++]=v; // enfile v
        if(ff>=vmax){ tf=ff; i=d; } // fin si vmax sommets atteints
      }else if(X->nroots==1){
        if(G->sym){
          if(v!=X->root && X->B[v]!=X->B[u]){ // cycle passant par root
            X->cycle=min(X->cycle,X->D[u]+X->D[v]+1);
          }
        }else if(v==X->root){
          X->cycle=min(X->cycle,X->D[u]+1);
        }
      }
    }
  }

  X->n=ff;  // nb de sommets parcourus
  X->tf=tf; // nb de sommets parcourus dont les voisins ont été enfilés
  X->radius=(ff>0)? X->D[X->queue[ff-1]]:-1; // hauteur du dernier sommet enfilé (le plus éloigné)
  if(X->cycle>n) X->cycle=-1; // cycle non trouvé

  /* c'est une mauvaise idée de faire ici un REALLOC(X->queue,ff)
     car lors d'appels suivants avec la même structure, X->queue n'aura
     plus la bonne taille ! */

  return X;
}

extern inline param_bfs *bfs(graph const* G, int source, param_bfs* X);


param_dfs *new_param_dfs(int n)
/*
  Attention ! le tableau X->C n'est pas alloué par cette fonction,
  même si n>0. Cela doit être fait par l'utilisateur.
*/
{
  NALLOCO(param_dfs,X,{});
  if(n>0){
    // X->C est alloué par l'utilisateur ou par dfs()
    ALLOC(X->P,n);
    ALLOC(X->d,n);
    ALLOC(X->db,n);
    ALLOC(X->de,n);
    ALLOC(X->H,n);
    ALLOC(X->A, bitnslots(n));
  }
  return X;
}

void free_param_dfs(param_dfs* X)
{
  if(X==NULL) return;
  free(X->C);
  free(X->CFC);
  free(X->P);
  free(X->d);
  free(X->db);
  free(X->de);
  free(X->H);
  free(X->A);
  free(X);
}

typedef struct {
  int *stack; // pile du parcours
  int *next; // indice du prochain voisin à visiter
  int *level; // pour déterminer les points d'articulation
  int t, t2; // dates de parcours
  // suite pour graphe orienté
  int *sameCC, *roots; // pour calculer les composantes connexes
  int *waiting, *waitingBegin, *cfcLevel; // pour calculer les composantes fortement connexes
  int waitingEnd;
} dfs_data;

void dfs_aux(graph const* G, param_dfs *X, dfs_data *Y, int source)
/*
  Continue le DFS dans G à partir de source, en explorant (avec un
  algorithme itératif) tous les sommets accessibles depuis la source.
*/
{
  if(X->C[source]!=-1) return; // si ==-2 ou >=0 alors on saute le sommet

  int tete=-1;
  Y->stack[++tete]=source;
  Y->next[source]=0; // premier voisin à visiter
  X->P[source]=-1;
  X->H[source]=0;
  if(!G->sym){
    Y->roots[X->nc]=source; // racine
    Y->sameCC[X->nc]=X->nc;
  }

  while(tete>=0){ // tant que la pile n'est pas vide
    int u=Y->stack[tete], // u=sommet courant
      i=Y->next[u]; // indice du prochain voisin de u à visiter
    if(i==0){
      X->C[u]=X->nc; // couleur de la composante courante
      if(!G->sym){
        Y->waiting[Y->waitingEnd]=u; // pour obtenir la CFC
        Y->waitingBegin[u]=Y->waitingEnd;
        ++Y->waitingEnd;
        Y->cfcLevel[u]=Y->t;
      }
      X->d[u]=Y->t; // position du sommet dans le parcours
      Y->level[u]=Y->t;
      ++Y->t;
      X->db[u]=Y->t2; // date de début de visite
      ++Y->t2;
    }
    int d=G->d[u]; // degré de u
    bool b=true; // sentinelle pour savoir si on a trouvé un v
    while(i<d){ // on cherche le prochain voisin v de u non visité
      int v=G->L[u][i]; // pour tous les voisins v de u
      ++i;
      if(X->C[v]==-1){ // si v est à visiter
        if((u==source)&&(Y->t>X->d[u]+1)&&(!bit(X->A, u))){
          ++X->na;
          bit_on(X->A, u); // u=cut-vertex
        }
        X->P[v]=u; // père(v)=u
        X->H[v]=X->H[u]+1; // mise à jour de la profondeur
        Y->stack[++tete]=v; // on empile v
        Y->next[v]=0; // le prochain voisin de v à visiter
        b=false;
        Y->next[u]=i; // le prochain voisin de u à visiter
        break;
      }else if(X->C[v]!=-2){ // v a été parcouru
        if(X->C[v]!=X->nc){ // autre composante (dans un graphe orienté)
          Y->sameCC[X->C[v]]=X->nc; // il va falloir fusionner les deux composantes
        }
        if((X->C[v]>=0)&&(v!=X->P[u])){ // (u,v) est un arc de retour
          Y->level[u]=min(Y->level[u],X->d[v]);
          if(!G->sym && X->CFC[v]<0){
            Y->cfcLevel[u]=min(Y->cfcLevel[u],X->d[v]);
          }
        }
      }
    }
    if(b){
      --tete; // il n'y a plus de voisin v : on dépile u pour toujours
      X->de[u]=Y->t2; // date de fin de visite
      ++Y->t2;
      if(!G->sym && Y->cfcLevel[u]==X->d[u]){
        int j=Y->waitingBegin[u];
        for(int k=j;k<Y->waitingEnd;++k) X->CFC[Y->waiting[k]]=X->ncfc;
        Y->waitingEnd=j;
        ++X->ncfc;
      }
      int v=X->P[u];
      if(v>=0){ // si u n'est pas une racine, il a un père v
        Y->level[v]=min(Y->level[v],Y->level[u]); // met à jour level du père de u
        if(!G->sym) Y->cfcLevel[v]=min(Y->cfcLevel[v],Y->cfcLevel[u]);
        if((v!=source)&&(Y->level[u]>=X->d[v])&&(!bit(X->A, v))){
          ++X->na;
          bit_on(X->A, v); // v=cut-vertex
        }
      }
    }
  } // fin du while(i<d)

  ++X->nc; // ici nc=nb de composantes visitées
}

param_dfs *dfs(graph const* G, int nsources, int const sources[nsources], param_dfs *X)
/*
  Effectue un parcours en profondeur de toutes les composantes connexes
  du graphe G, en partant des éventuels sommets sources donnés puis de
  tous les sommets. L'ordre d'accès et les dates de début et fin de
  visite sont enregistrés. Version non récursive. On détermine également
  tous les sommets d'articulation (voir la définition de param_dfs pour
  lire le résultat), ainsi que les composantes connexes. On l'utilise
  comme suit :

  param_dfs *p=dfs(G,0,NULL,NULL); // DFS dans G
  ...
  free_param_dfs(p);

  ou alors, pour un DFS dans G évitant les sommets de T :

  param_dfs *p=new_param_dfs(G->n);
  ALLOCZ(p->C,G->n,-1);
  for(i=0;i<G->n;++i) p->C[T[i]]=-2;
  dfs(G,0,NULL,p);
  ...
  free_param_dfs(p);

  Si p->C[u]=-2, alors le sommet u n'est pas parcouru (il est
  virtuellement supprimé de G). Les autres sommets v (non supprimés)
  doivent avoir p->C[v]=-1. Si p->C==NULL (par défaut), alors ce
  tableau est alloué et initialisé à -1. Il sera libéré par
  free_param_dfs(p).

  Pour lister les sommets dans l'ordre du parcours DFS, il suffit de
  faire :

  param_dfs *p=dfs(G,0,NULL,NULL); // DFS dans G
  int *order=DFSOrder(p,G->n);
  for(t=0;t<G->n;++t){
     u=order[t];
     ...; // traitement des sommets u dans l'ordre dfs
  }
  free_param_dfs(p);
  free(order);
*/
{
  if(G==NULL) return NULL;
  int const n=G->n;
  if(X==NULL) X=new_param_dfs(n);
  for(int i=0;i<nsources;++i){
    if((sources[i]<0)||(sources[i]>=n)) FatalError(GGERR_NONEXISTING_VERTEX_DFS_BFS);
  }
  X->nroots=nsources;
  X->roots=sources;

  if(X->C==NULL) ALLOCZ(X->C,n,-1);
  hm_memset(X->A, 0, bitnslots(n));

  X->nc=X->na=0;
  NALLOC(int,buf,n*(G->sym? 3:8)); // on alloue tous les tableaux d'un coup
  dfs_data Y={.stack = buf, .next = buf+n, .level = buf+n*2};
  if(!G->sym){
    if(X->CFC==NULL) ALLOC(X->CFC,n);
    hm_memset(X->CFC,-1,n);
    Y.sameCC=buf+n*3, Y.roots=buf+n*4;
    Y.waiting=buf+n*5, Y.waitingBegin=buf+n*6, Y.cfcLevel=buf+n*7;
  }

  // on lance le DFS depuis toutes les sources données, puis depuis tous les sommets
  for(int k=0;k<nsources;++k) dfs_aux(G,X,&Y,sources[k]);
  for(int u=0;u<n;++u) dfs_aux(G,X,&Y,u);

  if(!G->sym){ // le graphe est orienté, il faut fusionner les composantes en cc
    int *C=buf;
    for(int c=0;c<X->nc;++c) C[c]=-1;
    int c2=0; // nouveau numéro de composante
    for(int i=0;i<X->nc;++i){
      int c=UF_Find(X->C[Y.roots[i]],Y.sameCC);
      if(C[c]<0){
        C[c]=c2;
        ++c2;
      }
    }
    X->nc=c2;
    for(int u=0;u<n;++u) X->C[u]=C[Y.sameCC[X->C[u]]];
  }

  free(buf);
  return X;
}

int * DFSOrder(param_dfs * X, int n)
/*
  Retourne un tableau order de taille n contenant les sommets dans
  l'ordre de parcours du DFS dont les données sont contenues dans X et
  qui a été exécuté sur un graphe de n sommets.
*/
{
  NALLOC(int, order, n);
  for (int u = 0; u < n; ++u) {
    order[X->d[u]] = u;
  }
  return order;
}

int * DFSRoots(param_dfs * X, int n)
/*
  Retourne un tableau R de taille X->nc contenant, pour chaque
  composante connexe, sa racine dans le DFS d'un graphe de n sommets
  dont les données sont contenues dans X. Les racines sont les sommets u
  sans parent c'est-à-dire ayant X->P[u]<0. Dans un graphe orienté, il
  peut y avoir plusieurs racines pour une même composante connexe,
  auquel cas celle qui a été atteinte en premier est prise.
*/
{
  NALLOCZ(int, R, X->nc, -1);
  for (int u = 0; u < n; ++u) {
    int c = X->C[u];
    if (c >= 0 && X->P[u] < 0) {
      if (R[c] < 0 || X->d[u] < X->d[R[c]]) {
        R[c] = u;
      }
    }
  }
  return R;
}


param_bellman *new_param_bellman(int n)
{
  NALLOCO(param_bellman,p,{.n=n,.source=-1});
  if(n>0){
    ALLOC(p->parent,n);
    ALLOC(p->dist,n);
    ALLOC(p->queue,n);
    ALLOC(p->mark,bitnslots(n));
  }
  return p;
}

void free_param_bellman(param_bellman* p)
{
  if(p){
    free(p->parent);
    free(p->dist);
    free(p->queue);
    free(p->mark);
    free(p);
  }
  return;
}


static double MinPositiveWeight(graph const* G)
/*
  Calcule le plus petit poids du graphe strictement positif.
  Renvoie 0 s'il n'existe pas. TODO : On devrait tenir compte des
  sommets éteints ?
*/
{
  double w,wmin=INFINITY;
  int const n=G->n;
  for(int u=0;u<n;u++){ // pour tous les sommets u faire
    int d=G->d[u]; // d=deg(u)
    for(int i=0;i<d;++i){ // pour les d voisins de u
      w=G->W[u][i];
      if(wmin>w && w>0) wmin=w;
    }
  }
  if(wmin==INFINITY) wmin=0;
  return wmin;
}

param_bellman* BellmanFord2(graph const* G, int nsources, int const sources[nsources], param_bellman *p)
/*
  Calcule les distances du sommet source à tous les autres de G selon
  l'algorithme de Bellman-Ford. La complexité est O(nm) dans le pire des
  cas, mais cette variante, inspirée de Sedgewick & Wayne avec une file
  (voir [SW11b]) est O(n+m) en pratique. On peut même accélérer le
  calcul en se basant sur un appel précédent sur le même graphe mais une
  racine différente à condition que les distances soient symétriques. Il
  faut alors mettre p->multiple=1 (qui après le premier appel passe à
  2). Ne tient pas compte des sommets éteints. Les appels multiples ne
  fonctionnent qu'en ayant une seule source à la fois.

  https://algs4.cs.princeton.edu/code/
  https://algs4.cs.princeton.edu/44sp/BellmanFordSP.java.html

  Renvoie le résultat dans la variable p et est aussi allouée et
  renvoyée si p=NULL. Le résultat est deux tableaux: p->parent et
  p->dist. Il permet d'avoir des poids négatifs sur les arcs, cependant
  il ne doit pas avoir de cycle absorbant sinon le programme boucle car
  il n'y a pas de détection.

  Principe
  --------

  Classiquement, l'algorithme Bellman-Ford est le suivant :

  1) Initialiser les tableaux dist[] et parent[]

  2) Répéter n-1 fois: Pour tout les arcs (u,v) de G: relax(u,v)

  où relax(u,v) correspond à: si dist[u]+w(u,v)<dist[v], alors:
   - dist[v]=dist[u]+w(u,v)
   - parent[v]=u

  La variante implémentée ici consiste à traiter uniquement les sommets
  v qui ont mené à une relaxation (u,v), c'est-à-dire aux sommets dont
  la distance a diminué, et ainsi d'éviter de répéter n-1 fois la
  relaxation de tous les arcs. Les sommets à traiter sont gérés par une
  file. Les sommets dans la file sont marqués ce qui permet de n'ajouter
  que les sommets qui ne sont pas eux-mêmes à traiter.

  Utilisations multiples
  ----------------------

  L'algorithme peut être accéléré si un appel sur le même graphe a déjà
  eu lieu, depuis une autre source. L'idée est que si l'on dispose d'une
  "bonne" borne supérieure lors de l'initialisation de dist[], alors le
  nombre de sommets à traiter sera réduit. Par défaut p->multiple=0 ce
  qui conduit au comportement normal (sans appel multiple) avec une
  initialisation complète des tableaux p->dist[], p->parent[] et
  p->mark[]. Si p->multiple=1, alors on effectue aussi l'initialisation
  normale mais on passe ensuite à p->multiple=2. Si p->multiple=2, alors
  p->dist[] et p->parent[] sont alors mises à jour. Il faut cependant
  faire très attention de ne pas mettre une mise à jour trop basse des
  distances. Par exemple si la nouvelle source est de degré 1, la
  nouvelle distance à son voisin sera, après la mise jour, exacte. La
  boucle while s'arêtera après avoir visité le voisin de la source, sans
  propager les relax() et traiter ce voisin comme il se doit, ce qui est
  incorrect. De manière générale le problème survient si la nouvelle
  source est séparée d'une partie du graphe par un ensemble de sommets
  dont les distances mises à jour se trouvent être exactes. La
  propagation des relax() ne se fera pas dans une partie du graphe. Pour
  y remédier, il faut légèrement surestimer ces distances. On ajoute
  alors aux distances la valeur du plus petit poids strictement positif
  et 0 si tous les poids étaient nuls ou négatifs.

  Le surcoût en temps est O(n) pour la mise à jour de la distance. Pour
  la mise à jour de la forêt cela coûte le nombre d'arcs du plus court
  chemin entre les deux sources. Le gain est donc appréciable pour de
  multiples appels à BellmanFord(), comme pour le calcul du stretch de
  graphes géométriques par exemple.

  Exemple d'utilisations multiples :

    param_bellman *p=new_param_bellman(n); // par défaut p->multiple=0
    p->multiple=1; // pour appels multiples

    for(s=...){ // pour différentes sources s BellmanFord(G,s,p); //
      traitement du résultat p
      ...;
      }
    free_param_bellman(p);

  Plus précisément, lors de l'initialisation, on réoriente les arcs
  allant de source à p->source, ce qui a pour effet de former une forêt
  dont la nouvelle racine est source (et non plus p->source). Les
  distances sont mises à jour en tenant compte de la distance
  p->dist[source]. Pour être correct il faut que le chemin de p->source
  à source soit de même coût que le chemin inverse de source à
  q->source, ce qui est le cas si le graphe est symétrique. Rien n'est
  recalculé si source=p->source.

  Pour la mise à jour des distances, on commence par ajouter à tous les
  sommets w0+wmin, soit la distance w0=p->dist[source] entre l'ancienne
  et la nouvelle source qu'on surestime avec le poids minimum wmin qui
  est >0. En effet, la distance à v par rapport à la nouvelle source est
  au plus la distance par rapport à l'ancienne distance + la distance
  entre les sources (w0).

  La surestimation par wmin fait qu'aucune distance n'est exacte ce qui
  va bien propager les relax() à tout le graphe. Pour les distances des
  sommets v du chemin de la nouvelle source à l'ancienne, on fait comme
  ceci : soit dv la distance d'origine entre ancienne source et v, c'est
  p->dist[v] avant toute modification. La distance exacte depuis la
  nouvelle source est: w0 - dv. Il faut donc mettre à jour avec:
  p->dist[v] = w0 - dv + wmin pour avoir une légère surestimation de la
  distance. Comme entre-temps on a posé p->dist[v] += (w0+wmin), on a dv
  = p->dist[v] - (w0+wmin). Au final, il faut donc poser :

     p->dist[v] = w0 - dv + wmin = w0 - (p->dist[v]-(w0+wmin)) + wmin =
                2(w0+wmin) - p->dist[v].

  NB : À la fin de la boucle while, tous les sommets de la composante
  connexe ont été traité et donc plus aucun sommet n'est dans la file.
  Donc mark[u]=1 pour tous les u, ce qui correspond à l'initialisation
  normale. On a donc pas besoin de s'en occuper de son initialisation
  pour les appels multiples.
*/
{
  if(G==NULL) return NULL;
  if(G->W==NULL) return NULL;
  int const n=G->n;
  for(int i=0;i<nsources;++i) if((sources[i]<0)||(sources[i]>=n)) return NULL;
  if(p==NULL) p=new_param_bellman(n);

  int u,v,i,front,back,d;
  double w;

  /* initialisations */

  if(p->multiple<2){ // initialisations standard
    for(u=0;u<n;u++){
      p->dist[u]=INFINITY; // +∞
      p->parent[u]=-1; // pères non définis, y compris pour la source
      bit_on(p->mark,u); // mark[u]=faux ssi u est dans la file
    }
    if(p->multiple==1){ // si appels multiples
      p->multiple=2; // pour les appels suivants
      p->wmin=MinPositiveWeight(G); // calcule wmin, +petit poids>0 s'il existe
    }
  }else{ // initialisations pour appels multiples
    if(nsources!=1 || p->nsources!=1) return NULL; // ne fonctionne qu'avec une seule source
    int source=sources[0];
    if(source==p->source) return p; // ne devrait pas arriver
    // mise à jour des distances en tenant compte de la nouvelle racine
    w=p->dist[source]+p->wmin; // distance entre ancienne et nouvelle source + wmin
    for(u=0;u<n;u++) p->dist[u] += w; // borne sup sur la distance
    // changement de racine de l'arbre: p->source vers source
    u=source; // source<>p->source
    v=p->parent[u]; // donc ici v<>-1
    w *= 2; // voir explications ci-dessus
    while(v>=0){
      i=p->parent[v]; // sauve parent[v], existe si v>=0
      p->parent[v]=u; // change parent[v]
      p->dist[v]=w-p->dist[v]; // distance de v à la nouvelle source + wmin
      u=v;
      v=i;
    }
  }

  p->nsources=nsources;
  p->sources=sources; // mémorise les source
  if(nsources==1){ p->source=sources[0]; p->sources=&p->source; }
  front=back=0; // indices pour la file: front=lecture, back=écriture
  for(i=0;i<nsources;++i){
    int source=sources[i];
    if(bit(p->mark,source)){ // pas de doublon
      p->dist[source]=0; // distance nulle pour la source
      p->parent[source]=-1; // la source n'a pas de parent
      p->queue[back++]=source; // empile la source dans la file. NB : n>1=back
      bit_off(p->mark,source); // source est dans la file
    }
  }

  while(front!=back){ // tant qu'il y a des sommets à traiter
    u=p->queue[front++]; if(front==n) front=0; // défile u
    bit_on(p->mark,u); // u n'est plus dans la file
    d=G->d[u]; // d=degré de u
    for(i=0;i<d;++i){ // pour tous les voisins v de u
      v=G->L[u][i]; // ici : si v est éteint, il faut le sauter
      w=p->dist[u]+G->W[u][i];
      if(w<p->dist[v]){ // relax(u,v)
        p->parent[v]=u;
        p->dist[v]=w;
        if(bit(p->mark,v)){ // enfiler v s'il n'y est pas
          p->queue[back++]=v; if(back==n) back=0;
          bit_off(p->mark,v); // v est dans la file
        }
      }
    }
  }

  return p;
}

extern inline param_bellman* BellmanFord(graph const* G, int source, param_bellman *p);


int * LexBFS(graph const * G)
/*
  Effectue un parcours en largeur lexicographique (LexBFS). La technique
  est celle des ensembles expliquée sur Wikipédia (juillet 2026). Le
  LexBFS consiste à explorer d'abord les premiers voisins vus ou le plus
  vus.

  L'algorithme s'appuie sur une partition des sommets restant à
  explorer. À chaque visite, les sommets voisins du sommet visité sont
  mis dans une nouvelle part placée juste avant celle dont ils faisaient
  partie. On utilise -1 pour séparer les parts. Complexité : O(n²+m).
*/
{
  NALLOC(int, order, G->n);

  typedef int partition_t[G->n * 2];
  NALLOC(partition_t, partition, 2); // ensembles de sommets séparés par des -1
  int partSizes[2] = { G->n };
  for (int i = 0; i < G->n; ++i) {
    partition[0][i] = i;
  }
  NALLOC0(bits_t, neighbs, bitnslots(G->n));

  for (int i = 0; i < G->n; ++i) {
    int pp = i % 2, np = (i + 1) % 2, // partitions précédente et suivante
      v = partition[pp][0]; // sommet actuel
    order[i] = v;

    for (int a = 0; a < G->d[v]; ++a) {
      bit_on(neighbs, G->L[v][a]);
    }

    int j = 1, k = 0; // position du début de l'ensemble en cours
    while (j < partSizes[pp]) { // on place les voisins dans un ensemble précédant chacun
      int j2;
      for (int step = 0; step < 2; ++step) {
        for (j2 = j; j2 < partSizes[pp] && partition[pp][j2] >= 0; ++j2) {
          if (bit(neighbs, partition[pp][j2]) == (step == 0)) {
            partition[np][k] = partition[pp][j2];
            ++k;
          }
        }
        partition[np][k] = -1;
        ++k;
      }
      j = j2 + 1;
    }
    partSizes[np] = k;

    bool emptySet = true; // si on est au début d'un ensemble, c'est-à-dire qu'on le voit vide pour l'instant
    k = 0;
    for (j = 0; j < partSizes[np]; ++j) { // on supprime les ensembles vides
      partition[np][k] = partition[np][j];
      if (!emptySet || partition[np][j] >= 0) {
        ++k;
      }
      emptySet = partition[np][j] < 0;
    }
    partSizes[np] = emptySet && k > 0 ? k - 1 : k;

    for (int a = 0; a < G->d[v]; ++a) {
      bit_off(neighbs, G->L[v][a]); // remise à zéro
    }
  }
  // ici, on a partSizes[G->n % 2] = 0

  free(partition);
  free(neighbs);
  return order;
}


/*
  À faire (TODO) : algorithme A* (incluant Dijkstra) et l'implémentation
  du tas paresseux avec un tas binaire.

  Dijkstra(G,W,s):

  1. Init(G,s)
  2. S={}
  3. Q=V(G)
  4. while Q<>{}
  5.  do u=Extract-Min(Q)
  6.     S=S u {u}
  7.     for each v in Adj[u]: Relax(u,v,W)

  Init(G,s):
  1. for each vertex v in V(G):
  2.   do d[v]=+∞
  3.      pi[v]=NULL
  4. d[s]=0

  Relax(u,v,W):
  1. if d[v]>d[u]+W[u,v]
  2.   then d[v]=d[u]+W[u,v]
  3.        pi[v]=u

  Extract-Min(Q):
  extract vertex u with smallest d[v]
*/


param_astar * new_param_astar(int n, int source, int dest, double (* heurist)(graph const * G, param_astar * p, int u))
{
  NALLOCO(param_astar, p, {
    .nsources = 1,
    .ndests = 1,
    .goal = 1,
    .heurist = heurist,
  });
  ALLOC(p->sources, 1);
  p->sources[0] = source;
  ALLOC(p->dests, 1);
  p->dests[0] = dest;
  ALLOC(p->parent, n);
  ALLOC(p->dist, n);
  return p;
}

param_astar * new_param_astar2(int n, int nsources, int const sources[nsources], int ndests, int const dests[ndests], int goal,
  double (* heurist)(graph const * G, param_astar * p, int u))
{
  NALLOCO(param_astar, p, {
    .nsources = nsources,
    .ndests = ndests,
    .goal = goal,
    .heurist = heurist,
  });
  ALLOC(p->sources, nsources);
  hm_memcpy(p->sources, sources, nsources);
  ALLOC(p->dests, ndests);
  hm_memcpy(p->dests, dests, ndests);
  ALLOC(p->parent, n);
  ALLOC(p->dist, n);
  return p;
}

void free_param_astar(param_astar * p)
{
  free(p->sources);
  free(p->dests);
  free(p->parent);
  free(p->dist);
  free(p);
}


typedef struct {
  int * indices;
  double * costs;
} astar_pq_extra;

static void AStarPQ_SetIntValue(PriorityQueue(void) * pq, size_t pos, void const * val)
{
  int * data = pq->queue.data;
  int const * intVal = val;
  data[pos] = *intVal;
  astar_pq_extra * extra = pq->extra;
  extra->indices[*intVal] = pos;
}


static int fcmp_astar(void const * up, void const * vp, void * extra)
{
  int const * u = up, * v = vp;
  astar_pq_extra * e = extra;
  return e->costs[*u] < e->costs[*v] ? -1 : e->costs[*u] == e->costs[*v] ? 0 : 1;
}


double heurist_dijkstra(graph const * G, param_astar * p, int u)
{
  (void)G;
  return p->dist[u];
}

double heurist_astar(graph const * G, param_astar * p, int u)
{
  double cost = INFINITY;
  for (int i = 0; i < p->ndests; ++i) {
    int dest = p->dests[i];
    cost = min(cost, hypot(G->pos[dest].x - G->pos[u].x, G->pos[dest].y - G->pos[u].y));
  }
  return p->dist[u] + cost;
}


void AStar(graph const * G, param_astar * p)
/* Algorithme A*. "p" doit avoir été initialisé avec new_param_astar. */
{
  int const n = G->n;

  NALLOC0(bits_t, dests, bitnslots(n));
  for (int i = 0; i < p->ndests; ++i) {
    bit_on(dests, p->dests[i]);
  }

  NALLOC(int, indicesInPQ, n);
  NALLOC(double, costs, n);
  hm_memset(p->parent, -1, n);
  for (int i = 0; i < n; ++i) {
    p->dist[i] = INFINITY;
    costs[i] = INFINITY;
  }

  PriorityQueue(int) pq = new_PQIntBasic(fcmp_astar);
  pq.setValue = AStarPQ_SetIntValue;
  pq.extra = &(astar_pq_extra){ .indices = indicesInPQ, .costs = costs };
  for (int i = 0; i < p->nsources; ++i) {
    int u = p->sources[i];
    PQ_Push(&pq, u);
    p->parent[u] = u;
    p->dist[u] = 0.;
  }

  p->done = 0;
  p->nvv = p->nve = 0;
  while (!PQ_Empty(&pq)) {
    int u = PQ_Top(&pq);
    PQ_Pop(&pq);
    if (bit(dests, u)) {
      ++p->done;
      if (p->done >= p->goal) {
        break;
      }
    }
    ++p->nvv;
    p->nve += G->d[u];
    for (int a = 0; a < G->d[u]; ++a) {
      int v = G->L[u][a];
      bool reached = p->parent[v] >= 0;
      double dist = p->dist[u] + G->W[u][a];
      if (dist < p->dist[v]) {
        p->parent[v] = u;
        p->dist[v] = p->dist[u] + G->W[u][a];
        costs[v] = p->heurist(G, p, v);
        if (reached) {
          PQ_Upgrade(&pq, indicesInPQ[v], v);
        } else {
          PQ_Push(&pq, v);
        }
      }
    }
  }

  free_PQIntBasic(&pq);
  free(dests);
  free(indicesInPQ);
  free(costs);
}


int * ParentsToPath(int const parents[], int destV)
/*
  Renvoie un chemin, terminé par "destV" et déterminé par "parents". La
  source est le premier sommet rencontré dont le parent est lui-même ou
  inférieur à zéro.
*/
{
  int n = 1, u = destV;
  while (parents[u] >= 0 && parents[u] != u) {
    ++n;
    u = parents[u];
  }
  NALLOC(int, path, n);
  u = destV;
  for (int i = n - 1; i >= 0; --i) {
    path[i] = u;
    u = parents[u];
  }
  return path;
}
