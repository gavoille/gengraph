/* ISOMORPHISM, SUBGRAPH, MINOR, INDUCEDSUBGRAPH, PATHS, TREEWIDTH ... */

#include "graph.h"
#include "util.h"
#include "graph_adjacency.h"
#include "path_finding.h"


int *Isomorphism(graph* G, graph* H)
/*
  Renvoie un tableau P <> NULL ssi G est isomorphe à H. Si tel est le
  cas, le tableau P indique le morphisme de H vers G. Après l'appel,
  le graphe H est modifié: ses listes sont triées si H->sort=0 est
  faux (sauf si G=H - même pointeur). Le graphe G n'est par contre pas
  modifié. Dans H->int1 est retourné le nombre de tests effectués.
  Moins le graphe possède de symétrie, plus faible est le nombre de
  tests (et rapide est la fonction).

  On applique l'algorithme suivant. Pour chacun des deux graphes et
  chaque sommet u, on calcule son "profile" un tableau noté
  profile[u]: profile[u][i+2] = le nombre de sommets à distance i de
  u, en commençant à partir de i=1. Donc, profile[u][3] est le degré
  de u. Ceci est calculé par un simple BFS, les indices 0,1,2 étant
  réservés. On utilise profile[u][0] pour coder la taille du tableau
  profile[u], profile[u][1] pour stocker le nom de u (plutôt que le
  nombre de sommet à distance 0 qui est toujours 1) et profile[u][2]
  pour stocker la longueur du plus petit cycle passant par u. Cette
  dernière information étant calculée "gratuitement" par le BFS.

  On ordonne ensuite les sommets des graphes suivant les profiles des
  sommets avec qsort(). On ne renumérote pas les sommets dans le
  graphe, mais plutôt on donne un ordre: c'est possible avec qsort()
  car le nom original u est dans profile[u][1] le sommet u. Si bien
  que profile[i][1] sera le sommet u de rang i. On priviligie les
  profiles le grande taille (que l'on classe en premier) ce qui est
  plus discriminant. Les isomorphismes (=permutations) à tester ne
  concernent que les sommets de même profile. On construit les
  contraintes dans un tableau C, C[j] indiquant que les sommets de
  rang C[j-1] à C[j] (exclu) ont même profile, et sur lequel se base
  NextPermutation().

  Sur le même principe, on pourrait imaginer un profile plus complexe,
  comme suit: à chaque distance i et sommet u, on calcule le graphe
  G[u][i] induit par les sommets à distance i de u. On peut alors
  calculer le profile de chaque sommet de G[u][i] et ordonner les
  sommets selon celui-ci.
*/
{
  if(H) H->int1=0; /* par défaut, 0 tests */
  if((G==NULL)||(H==NULL)) return NULL;
  if(G->n!=H->n) return NULL;

  int *P; /* isomorphisme final */
  int const n=G->n;

  if(G==H){ /* isomorphisme trivial si même emplacement mémoire */
    ALLOCZ(P,n,_i);
    return P;
  }

  param_bfs *param=new_param_bfs(); /* pour le BFS */
  int **profile,**profileG=NULL,**profileH;
  int *R,*C; /* permutation et contraintes (sur les rangs) */
  int u,v,t,r,i;
  graph* M;

  for(M=G;;){ /* on fait la même chose pour M=G puis M=H */
    ALLOC(profile,n); /* profile[u] */
    for(u=0;u<n;u++){ /* faire un BFS pour tous les sommets u */
      bfs(M,u,param); /* le premier BFS va allouer param->D et param->P */
      t=3+param->radius; /* taille du tableau profile[u] */
      ALLOCZ(profile[u],t,0); /* initialise le profile */
      for(v=0;v<n;v++){
        i=param->D[v];
        if(i>0) profile[u][i+2]++; /* compte les sommets à distance i>0 de v */
        param->D[v]=-1; /* réinitialise les distances pour les BFS suivants */
      }
      profile[u][0]=t; /* taille du profile */
      profile[u][1]=u; /* nom du sommet, pour qsort() */
      profile[u][2]=param->cycle; /* maille */
    }
    QSORT(profile,n,fcmp_profile); /* trie les profiles */

    if(M==H){ profileH=profile; break; } /* on s'arête si M=H */
    profileG=profile; /* on refait la boucle pour H */
    M=H;
  }
  free_param_bfs(param);

  /* on verifie que profileG "=" profileH */
  for(u=0;u<n;u++)
    if(fcmp_profile(profileG+u,profileH+u)){
      P=NULL;
      goto fin_noniso;
    }

  /* calcule les contraintes */
  /* ici les profiles de G et H sont identiques */
  ALLOC(C,n);
  R=profile[0]; /* R=profile du premier sommet. NB: profile=profileH. */
  for(u=t=0;u<n;u++){
    if(fcmp_profile(&R,profile+u)){ /* si profiles différent */
      R=profile[u];
      C[t++]=u;
    }
  }
  C[t]=n;

  ALLOC(P,n);
  ALLOCZ(R,n,_i); /* initialise l'isomorphisme sur les rangs des profiles */
  if(!H->sort) SortGraph(H,0); /* on trie H pour la recherche dichotomique */
  H->int1=0; /* compte le nb de tests */

  /* vérifie, pour chaque permutation P, que P(G)=H */

  do{
    H->int1++;

    /* calcule P en fonction de R */
    for(r=0;r<n;r++) P[profileG[r][1]]=profileH[R[r]][1];
    for(r=0;r<n;r++){ /* on commence par les profiles longs: r=0,1,2, ... */
      u=profileG[r][1]; /* v=P[u] est le sommet correspondant à u dans H */
      for(i=0,t=G->d[u];i<t;i++) /* on regarde si chaque voisin de u est dans H->L[v] */
        if(BSEARCH(P+(G->L[u][i]),H->L[P[u]],t,fcmp_int)==NULL){
          /* alors élément non trouvé */
          i=t;r=n; /* prochaine permutation à tester */
        }
    } /* ici r=n (trouvé) ou n+1 (pas encore trouvé) */
    if(r==n) goto fin_iso; /* on a trouvé un isomorphisme P */
  }
  while(NextPermutation(R,n,C));

  /* si on arrive ici, c'est qu'on a pas trouvé l'isomorphisme */
  free(P);
  P=NULL;

 fin_iso:
  free(R);
  free(C);

 fin_noniso:
  FREE2(profileG,n);
  FREE2(profileH,n);

  return P;
}


edge *ListEdges(graph* G)
/*
  Construit la liste des arêtes de G, chaque arête uv ne figure qu'une
  seule fois. On a, pour tout i, E[i].u < E[i].v. Le champ G->m est
  mis à jour.
*/
{
  int const m=nb_edges(G);
  int const n=G->n;
  int u,v,i,j,d;

  NALLOC(edge,E,m);
  for(u=j=0;u<n;u++){
    for(i=0,d=G->d[u];i<d;i++){
      v=G->L[u][i];
      if(u<v) E[j].u=u, E[j].v=v, j++;
    }
  }
  return E;
}

graph* Subgraph(graph* G, graph* H)
/*
  Détermine si G est un sous-graphe de H dans le cas où ils ont même
  nombre de sommets. On renvoie un sous-graphe S de H isomorphe à G,
  et on renvoie NULL si H ne possède pas G comme sous-graphe ou si G
  et H n'ont pas le même nombre de sommets.

  Effets de bord:
  - les listes de G sont triées et donc G->sort=1,
  - H->int1 contient le nombre total de tests effectués,
  - S->pint1 contient l'isomorphisme de S vers G, et donc de H vers G.

  L'algorithme est le suivant: on teste d'abord si la séquence des
  degrés de H est bien supérieure à celle de G (ceci prend un temps
  O(n)). Si c'est le cas, on effectue, pour tous les sous-graphes S de
  H qui ont autant d'arêtes que G, un test d'isomorphisme entre S et G
  grâce à isomorphisme(S,G).
*/
{
  int const n=H->n;
  H->int1=0; /* nb de tests = 0 par défaut */
  if(n!=G->n) return NULL; /* pas le même nombre de sommets */

  /* on trie en O(n) les deux listes */
  int* const Eh=SortInt(H->d,NULL,n,0,NULL,SORT_INC);
  int* const Eg=SortInt(G->d,NULL,n,0,NULL,SORT_INC);
  int i;

  /* on s'arrête si, pour un rang i donné, degH(i)<degG(i) */
  for(i=0;i<n;i++) if(Eh[i]<Eg[i]) break;
  free(Eh);
  free(Eg);
  if(i<n) return NULL; /* G ne peut pas être un sous-graphe de H */

  int mg=nb_edges(G);
  int mh=nb_edges(H);
  graph* S=new_subgraph(H); /* S=sous-graphe de H, alloue S->L et dimensionne S->d */
  edge* const E=ListEdges(H); /* liste des arêtes de H: e_j=(u,v) -> E[j].u=u et E[j].v=v */
  int *B; /* les arêtes de S, sous-ensemble d'indices d'arêtes de H */
  int *P; /* isomorphisme S->G */
  int u,v,j,d;

  /* initialise le sous-ensemble d'arêtes B de H avec mg arêtes */
  ALLOC(B,mg);
  NextSet(B,-1,mg);
  d=0; /* d=compteur pour le nombre total de tests */

  do{

    /* remplit S avec les arêtes de B */
    degres_zero(S); /* position libre pour le sommet u de S */
    for(i=0;i<mg;i++){ j=B[i]; /* j=numéro de la i-ème arête de B */
      u=E[j].u; v=E[j].v; /* l'arête j de E est (u,v) */
      ADD_EDGE(S,u,v); /* ajoute l'arête u,v */
    }

    /* il vaut mieux que G soit le 2e paramètre, car il va être trié
       la première fois par Isomorphism(), puis plus jamais grâce au
       test de G->sort, alors que S serait trié à chaque appel */
    P=Isomorphism(S,G);
    d += 1+G->int1; /* on ajoute 1 pour donner le nombre d'ensembles testés */
  }while((P==NULL)&&(NextSet(B,mh,mg)));

  H->int1=d; /* nombre total de tests */

  if(P==NULL){ /* on a pas trouvé de sous-graphe de H isomorphe à G */
    free_graph(S);
    S=NULL;
  }
  else S->pint1=P; /* S isomorphe à G, sous-graphe de H */

  free(E);
  free(B);
  return S;
}


graph* MatrixToGraph(int **M, int n)
{
/*
  Renvoie le graphe correspondant à la matrice d'adjacence n x n où
  seule la partie inférieure est utilisée. Les listes du graphe de
  retour sont triées et les champs ->m et ->sort sont mise à jour.
*/
  if((M==NULL)||(n<=0)) return NULL;
  int u,v,m;
  graph* G=new_fullgraph(n);

  for(u=m=0;u<n;u++)
    for(v=0;v<u;v++)
      if(M[u][v]){
        ADD_EDGE(G,u,v); /* ajoute u-v et v-u */
        m++; /* une arête de plus */
      }

  /* réduit les listes */
  GraphRealloc(G,G->d);

  G->m=m;
  G->sort=1;
  return G;
}

graph* GraphOfColor(graph const* G, int* col, int k)
{
/*
  Renvoie un graphe C dont les sommets sont les entiers de [0,k[ (les
  valeurs du tableau col[] qui doit avoir une taille G->n) et les
  arêtes les paires uv telle qu'il existe une arête xy de G avec
  col[x]=u et col[y]=v. La valeur C->m est mise à jour, et les listes
  de C sont triées (C->sort=1).
*/
  if((k<0)||(col==NULL)||(G==NULL)) return NULL;

  int const n=G->n;
  int u,v,cu,cv,i,d;
  graph* C; /* le graphe des couleurs renvoyé */

  /* matrice d'adjacence inférieure à 0 */
  NALLOC2(int,M,k,k-1); /* matrice d'adjacence du graphe des couleurs */
  for(u=0;u<k;u++)
    for(v=0;v<u;M[u][v++]=0);

  for(u=0;u<n;u++) /* parcourt G et remplit la partie inférieure de M */
    for(i=0,d=G->d[u];i<d;i++){
      v=G->L[u][i];
      if(u<v){ /* si cu=cv, on ne fait rien */
        cu=col[u];
        cv=col[v];
        if(cu>cv) M[cu][cv]=1;
        if(cv>cu) M[cv][cu]=1;
      }
    }

  C=MatrixToGraph(M,k);
  free(M);
  return C;
}


int *Minor(graph* H, graph* G)
/*
  Détermine si H est un mineur de G. Si c'est le cas, un tableau T est
  renvoyé, sinon NULL est renvoyé. Le tableau T code un modèle du
  mineur de H dans G. Plus précisément, T[u]=c, où u est un sommet de
  G, est le nom du sommet c de H si bien que l'ensemble des sommets u
  de G tel que T[u]=c forme le super-noeud c.

  L'algorithme est le suivant: on effectue, pour tous les ensembles de
  contractions d'arêtes de G produisant un mineur avec autant de
  sommets que H, un test de sous-graphe grâce à Subgraph().
*/
{
  graph* C; /* graphe des couleurs = graphe contracté */
  graph* S=NULL; /* sous-graphe éventuellement isomorphe à C */
  int *B; /* sous-ensemble (d'indices) d'arêtes de G à contracter */
  int *couleur; /* les sommets de même couleurs seront contractés */
  int *rang; /* pour union-find rapide */
  edge e;

  int nh=H->n;
  int ng=G->n;
  int c=ng-nh; /* c=nb de contractions à effectuer */
  int t;
  H->int1=t=0; /* initialise le nb de tests */
  if(c<0) return NULL; /* pas de mineur */

  edge *E=ListEdges(G); /* E=liste des arêtes de G, met à jour G->m */
  int mg=G->m;
  if(c>mg){ /* fini s'il faut contracter plus d'arêtes qu'il y a dans G */
    free(E);
    return NULL;
  }

  int i,u,v,x,y;
  int test=((c<<1)<ng); /* vrai ssi on liste suivant les arêtes ou suivant les sommets */
  ALLOC(B,c); NextSet(B,-1,c); /* B=premier sous-ensemble de c arêtes de E */
  ALLOC(couleur,ng); /* couleur des sommets */
  ALLOC(rang,ng); /* rang des sommets, sert pour UNION-FIND */

  /*
    On pourrait générer des sous-ensembles acycliques d'arêtes
    directement, en combinant NextSet() et le test d'acyclicité.
   */

  do{

    t++; /* on compte 1 test par ensemble B testés */

    /* initialise la couleur et le rang des sommets */
    for(u=0;u<ng;u++){ couleur[u]=u; rang[u]=0; }

    /* on teste rapidement (avec UNION-FIND) si B contient un cycle */
    for(i=0;i<c;i++){ e=E[B[i]]; /* e=i-ème arête de B */
      u=e.u; x=UF_Find(u,couleur);
      v=e.v; y=UF_Find(v,couleur);
      if(x==y) break; /* y'a un cycle, sinon on fait UNION */
      UF_Union(x,y,couleur,rang);
    }

    if(i==c){ /* si B est acyclique, on fait un test de sous-graphe */
      if(test)
        /* on met à jour la couleur de chaque sommet. Suivant les
           valeurs respectives de c et ng (test) on met à jour soit
           suivant les arêtes ou suivant les sommets. */
        for(i=0;i<c;i++){
          e=E[B[i]]; /* e=i-ème arête de B */
          UF_Find(e.u,couleur); // couleur[u]=UF_Find(u,...)
          UF_Find(e.v,couleur); // couleur[v]=UF_Find(v,...)
        }
      else
        for(u=0;u<ng;u++) UF_Find(u,couleur);

      /* on recadre les couleurs dans [0,c[. Complexité: 4ng */
      for(i=0;i<ng;rang[i++]=0);
      for(i=0;i<ng;i++) rang[couleur[i]]++; /* rang=fréquence */
      for(i=u=0;i<ng;i++) /* repère les couleurs manquantes */
        if(rang[i]==0) u++; else rang[i]=u;
      /* ici rang[i]=nb de zéros (=valeurs manquantes) dans rang[0..i[ */
      for(i=0;i<ng;i++) couleur[i] -= rang[couleur[i]];

      C=GraphOfColor(G,couleur,nh);
      S=Subgraph(H,C); /* avant l'appel, S=NULL nécessairement */
      t += C->int1;
      free_graph(C); /* on a plus besoin du graphe des couleurs */
    }

  }while((S==NULL)&&(NextSet(B,mg,c)));

  H->int1=t;
  free(B);
  free(E);

  /* on a rien trouvé */
  if(S==NULL){
    free(couleur);
    free(rang);
    return NULL;
  }

  /* on a trouvé un mineur, on construit le modèle dans rang[] */
  for(u=0;u<ng;u++) rang[u]=S->pint1[couleur[u]];
  free_graph(S);
  free(couleur);
  return rang;
}


int *InducedSubgraph(graph* H, graph* G)
/*
  Indique si H est un sous-graphe induit de G. La fonction renvoie un
  ensemble X de sommets tel que G[X] est ismomorphe à H. Évidemment
  |X|=H->n. On renvoie dans G->int1 le nombre de tests effectués, et
  dans G->pint1 l'isomorphisme entre H et G[X].

  L'algorithme consiste à générer tous les ensembles X possibles de
  |V(H)| sommets et à tester l'isomorphisme entre G[X] et H.
 */
{
  if((G==NULL)||(H==NULL)) return NULL;
  int ng=G->n,nh=H->n;
  if(nh>ng) return NULL;

  graph* S;
  int *P,t=0;
  NALLOC(int,X,nh);
  NextSet(X,-1,nh); /* premier sous-ensemble */

  do{
    t++;
    S=ExtractSubgraph(G,X,nh,1);
    P=Isomorphism(S,H);
    t += H->int1;
    free_graph(S);
  }while((P==NULL)&&(NextSet(X,ng,nh)));

  G->int1=t;
  free(G->pint1); /* pour éviter les fuites mémoires */
  G->pint1=P;
  if(P==NULL){ free(X); X=NULL; }
  return X;
}


int NextPath(graph* G, path* P, int j)
/*
  Cette fonction (récursive) permet de trouver tous les chemins
  simples entre deux sommets. Plus précisément, on met à jour le
  chemin P de sorte qu'on trouve un nouveau chemin allant du j-ème
  sommet de P au dernier tout en évitant la première partie du chemin
  allant du premier sommet de P au j-ème. Si un tel chemin a pu être
  trouvé on renvoie 1, sinon on renvoie 0. On met j=-1 s'il s'agit de
  la création d'un chemin de P->P[0] à P->P[1].

  On l'utilise comme ceci:

    path *P=new_path(G,NULL,G->n); // crée un chemin vide P mais avec G->n sommets possibles
    P->P[0]=x; // origine du chemin
    P->P[1]=y; // destination du chemin, y=x possible
    if(NextPath(G,P,-1)==0){ ... } // crée le premier chemin, =0 s'il n'y en a pas
    do{ // traitement du chemin P
      ...
    }while(NextPath(G,P,0); // tantqu'il existe un nouveau chemin P
    free_path(P); // libère le chemin P

  Plus précisément, étant donnés un chemin P=x-...-v_j-...-y du graphe
  G et un sommet v_j du chemin (v_j=j-ème sommet du chemin), la
  fonction tente de compléter P par un autre chemin de v_j à y évitant
  x-...-v_(j-1). Si ce chemin à été trouvé, alors la partie de v_j à y
  de P est mise à jour et on renvoie 1. Sinon, le chemin est coupé
  après v_j et on renvoie 0. Dans tous les cas P est un chemin à jour
  de G. Si j<0, alors on initialise P par un chemin allant de
  x=P->P[0] à y=P->P[1].

  Algorithme: on essaye d'améliorer en premier le sous-chemin de
  v_{j+1} à y (récursivement). Si cela n'est pas possible, on calcule
  un nouveau chemin de v_j à y passant par un autre voisin v de v_j
  (autre que v_{j+1}) et évitant le chemin x-...-v_j. On passe en
  revue ainsi tous les voisins v de v_j qui ne sont pas dans
  P[0]...P[j]. Si aucun des voisins ne possède un tel chemin, c'est
  qu'il y en a plus et on retourne 0.

  Comme il faut tester les voisins v de v_j qu'une seule fois (pour un
  chemin P[0]...P[j] donné), on utilise le champ aux[v_j][i] de P qui
  donne le i-ème voisin libre de v_j avec la convention que
  aux[v_j][0] est le nombre de voisins encore possibles.

  Effet de bord: P est mis à jour.
*/
{
  if((P==NULL)||(G==NULL)) FatalError(-1); /* ne devrait jamais arriver */
  param_bfs *p;
  int i,x,y,u,v,n;

  if(j<0){ /* initialisation du premier chemin */
    n=G->n;
    if(P->aux==NULL) ALLOC2(P->aux,n,n);
    for(u=0;u<n;P->V[u++]=-1); /* vide le chemin */
    x=P->P[0];
    y=P->P[1];
    if((x<0)||(y<0)||(x>=n)||(y>=n)){ P->n=0; p=NULL; goto fin_0; } /* sommets inexistant */
    p=bfs(G,x,NULL); /* calcule le chemin */
    i=p->D[y];
    if(i<0){
      P->V[x]=0; /* x est en première position dans P */
      P->n=1;
      goto fin_0;
    }
    /* on initialise aux[x] et aux[y] qu'une seule fois */
    P->aux[y][0]=0;
    j=-1; /* pour que la longueur soit correcte */
    goto fin_1;
  }

  n=P->n;

  if(j+1==n) return 0; /* si x=y, alors pas de prochain chemin */
  if(NextPath(G,P,j+1)) return 1; /* c'est le NextPath à partir du voisin de v_j */

  /* Ici on ne peut pas augmenter v_(j+1)...y. Donc, il faut calculer
     un premier chemin depuis le prochain voisin v disponible de u=v_j
     et y qui évite x=P[0]-...-P[j]. Si cela ne marche pas avec le
     voisin v, il faut essayer le suivant, etc. */

  /* efface depuis P la fin du chemin P[j+1]...P[n-1] */
  /* pour ne garder que P[0]...P[j] */
  for(i=j+1;i<n;i++) P->V[P->P[i]]=-1;

  /* rem: ici t<d */
  p=new_param_bfs();
  ALLOC(p->D,G->n);
  y=P->P[n-1];
  u=P->P[j];
  i=-1;

  while((P->aux[u][0])&&(i<0)){ /* tant qu'il y a encore des voisins de u non testés */
    v=P->aux[u][(P->aux[u][0])--]; /* lit et enlève le dernier voisin dispo */
    if(P->V[v]>=0) continue; /* si le voisin est dans P[0] ... P[j] on le saute */

    /* initialise p->D: on doit le faire à chaque appel */
    for(i=0;i<G->n;i++) p->D[i]=-1;
    /* on enlève P[0]...P[j] du graphe pour le BFS */
    for(i=0;i<=j;i++) p->D[P->P[i]]=-2;

    /* calcule un chemin de v à y dans G\(P[0]-...-P[j]) */
    bfs(G,v,p);

    /* a-t-on trouvé un chemin ? */
    i=p->D[y]; /* si i>=0, c'est oui */
  }

  /* ici i=distance de u=v_j à y */
  if(i<0){ /* on a pas trouvé de chemin */
  fin_0:
    free_param_bfs(p);
    return 0;
  }

  /* on a trouvé un chemin, on met à jour P */
 fin_1:
  P->n=i+j+2; /* nouvelle longueur */
  /* ajoute à P[0]...P[j] le chemin de P[j+1] à y en partant de y */
  while(i>=0){
    P->P[i+j+1]=y;
    P->V[y]=i+j+1;
    y=p->P[y];
    i--;
  }

  /* initialise aux[u] pour tous les sommets u de P[j+1] à y non
     compris. Pour P[j] on le fait au moment de la lecture de v dans
     aux[u], et pour y on le fait une seule fois à la création
     (avec aux[y][0]=0) */

  for(i=j+1,n=P->n-1;i<n;i++){ /* si j=-1, alors on fait pour x aussi */
    u=P->P[i];
    P->aux[u][0]=0;
    for(v=0;v<G->d[u];v++){
      j=G->L[u][v]; /* j=voisin de u */
      /* si pas dans P on l'ajoute comme voisin possible */
      if(P->V[j]<0) P->aux[u][++P->aux[u][0]]=j;
    }
  }

  free_param_bfs(p);
  return 1;
}


int AdjGraph(graph const* G, int u, int v)
/*
  Renvoie 1 ssi dans le graphe G le sommet v apparaît dans la liste
  d'adjacence de u. Si les listes du graphe G sont triées (G->sort est
  vrai), une dichotomie est effectuée (donc en log(deg(u))) sinon
  c'est un parcours séquentiel (en deg(u)).
*/
{
  /* recherche dichotomique si le graphe est trié */
  if(G->sort)
    return (BSEARCH(&v,G->L[u],G->d[u],fcmp_int)!=NULL);

  /* sinon, recherche séquentielle */
  int i;
  for(i=G->d[u];i>0;)
    if(G->L[u][--i]==v) return 1; /* on a trouvé v dans la liste de u */
  return 0;
}
