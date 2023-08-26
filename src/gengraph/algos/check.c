#include "check.h"
#include "../util/math.h"
#include "algos.h"
#include "path.h"
#include "routing_schemes.h"
#include <gengraph-formats/format.h>
#include <gengraph-cli/settings.h>
#include <gengraph-cli/cli.h>


void PrintMorphism(cstring s, int const* P, int n)
/*
  Affiche le tableau P de n éléments sous la forme :
  0->i0   1->i1 ... 7->i7
  8->i8   9->i9 ...
  ...
  où i_j=P[i].
*/
{
  int const k=8; // nombre de "->" affichés par ligne
  printf("%s",s);
  for(int i=0;i<n;i++)
    printf("%d->%d%s",i,P[i],(((i%k)<(k-1))&&(i<n-1))?"\t":"\n");
}


typedef struct {
  cstring initialFmt, finalFmt;
  int n;
} print_array_data;

void PrintArray(void * arg, int z, int const T[])
/*
  Utilisé comme fonction de rappel pour afficher le contenu de T de taille z.
  Compte le nombre d'invocations dans le champ n.
*/
{
  if (z <= 0) return;
  print_array_data * data = arg;
  printf(data->initialFmt, z);
  for (int i = 0; i < z; ++i) {
    printf(i == 0 ? "%d" : " %d", T[i]);
  }
  printf(data->finalFmt, z);
  printf("\n");
  ++data->n;
}


graph* SimplifiedGraph(graph* G, bool loops)
/* Trie G et renvoie sa forme simplifiée. Si loops vaut vrai, les boucles ne sont pas supprimées. */
{
  SortGraphIfNeeded(G);
  graph* H=new_subgraph(G);
  for(int u=0;u<G->n;u++){
    int d=G->d[u];
    for(int i=0;i<d;i++){
      int v=G->L[u][i];
      if((i==0 || v!=G->L[u][i-1])&& // pas d'arc parallèle
          (u!=v || loops)){ // pas de boucle ou boucles autorisées
        AddArc(H, u, v);
      }
    }
  }
  GraphRealloc(H, H->d);
  return H;
}


graph* MainCC(graph const* G)
/* Renvoie la composante connexe principale de G. */
{
  graph const* G2=G;
  graph* G3;
  if(!G->sym){ G3=clone_graph(G); MakeGraphSym(G3); G2=G3; }
  param_dfs *p=dfs(G2,0,NULL);
  if(!G->sym) free_graph(G3);
  int d0,d1,n,c;
  c=n=d0=d1=0;
  for(int i=0;i<p->nc;i++){ // détermine c=la plus grosse cc
    // d1-d0=nb de sommets de la cc numéro i
    d1=(i+1<p->nc)? p->d[p->R[i+1]] : G->n;
    if(d1-d0>n){ n=d1-d0; c=i; } // n=nb de sommets de cc max
    d0=d1;
  }
  c=p->C[p->R[c]]; // c=couleur de la composante max
  NALLOC(int,T,n); // T=sommets de G à garder
  for(int i=0,j=0;i<G->n;i++) if(p->C[i]==c) T[j++]=i;
  free_param_dfs(p);
  G3=ExtractSubgraph(G,T,n,0);
  free(T);
  return G3;
}


typedef struct {
  int u, v;
  double t, d, s;
  int * T; // T[0..]=chemin (se termine par -1)
} stretch_info;

typedef struct {
  stretch_info max, min; // max=stretch_max, min=stretch_max min
} stretch_info_pair;

stretch_info_pair GetGraphStretch(graph const* G)
/*
  Les appels multiples à Bellman-Ford sont optimisés et
  nécessitent que les distances soient symétriques ce qui est
  le cas des graphes géométriques. Notamment, on calcule un DFS
  de façon à minimiser les distances entre le sommet visité au
  temps t et t+1. Le gain est d'environ 20% pour un graphe
  géométrique à n=2000. TODO: Il faudrait plutôt faire un
  premier BFS puis transformer parent[] en un tableau
  order[] de visite grâce à MakeTree().

  Pour trouver un exemple de graphe (géométrique aléatoire) à n
  sommet dont le stretch maximum dépasse sm, on peut faire:

  n=20; sm=1.97; s=0; i=0;
  while [[ $(echo "$s <= $sm" | bc) -eq 1 ]]; do
    s=$(./gengraph dtheta $n 6 -format no -seed $i -check stretch | grep -e "maximum stretch:" | awk '{print $3}');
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
  param_dfs *q=dfs(G,0,NULL); // DFS dans G depuis 0
  NALLOC(int,order,G->n);
  for(int u=0;u<G->n;u++) order[q->d[u]]=u; // order[t]=u ssi dfs[u]=t
  free_param_dfs(q);

  for(int z=0;z<G->n;z++){ // pour tous les sommets dans l'ordre DFS
    int u,v=order[z]; // pour toutes les sources v
    Bellman_Ford(G,v,p);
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


check_info CHECK = { .hash = H_PRIME };


void Check(query const* Q)
{
  assert(GRAPH.GF!=NULL);

  CHECK.G=NULL;

  switch(CHECK.mode){

  /* supportés par -algo */

  case CHECK_SIMPLIFY:
    CHECK.G = SimplifiedGraph(GRAPH.GF, Q->loop != 0);
    break;

  case CHECK_MAINCC:
    CHECK.G = MainCC(GRAPH.GF);
    break;

  case CHECK_SUBDIV:{
    int n=CHECK.param[0].i;
    if(n<0) n=-n*CountEdges(GRAPH.GF);
    CHECK.G=Subdivision(GRAPH.GF,n,CHECK.variant.i); // CHECK.variant.i=0 par défaut
  }break;

  case CHECK_PRUNE:{
    int k=CHECK.param[0].i;
    int *T=Prune(GRAPH.GF,&k,1); // T[0..k[ = liste des sommets à supprimer
    CHECK.G=ExtractSubgraph(GRAPH.GF,T,k,GRAPH_EXCLUSIVE);
    free(T);
  }break;

  case CHECK_LINEGRAPH:
    CHECK.G = LineGraph(GRAPH.GF);
    break;

  case CHECK_INVLINEGRAPH:
    if (!GRAPH.GF->sym) FatalError(GGERR_NOT_SYMMETRIC_GRAPH, GetCurInstrStr().s);
    CHECK.G = RootOfLineGraph(GRAPH.GF, !(CHECK.variant.i & 1));
    if (CHECK.G == NULL) CHECK.G = new_graph(0);
    break;

  /* non supportés par -algo */

  case CHECK_BFS:{
    param_bfs *p=bfs(GRAPH.GF,CHECK.param[0].i,NULL);
    int t,c;
    printf("root=%d\n",p->root);
    printf("rad[%d]=%d\n",p->root,p->radius);
    printf("cycle[%d]=%d%s\n",p->root,p->cycle,(p->cycle<0)?" (undefined)":"");
    printf("#vertices traversed=%d\n",p->n);
    printf("distance:\n");
    for(int k=0;k<=p->radius;k++){
      printf(" d=%d:",k);
      for(c=t=0;t<GRAPH.GF->n;t++) if(p->D[t]==k){ c++; printf(" %d",t); }
      printf("  (×%d)\n",c);
    }
    printf("vertices not connected to the source:");
    for(t=c=0;t<GRAPH.GF->n;t++) if(p->D[t]<0) printf(" %d",t), c++;
    if(c==0) printf(" none\n");
    else printf("  (×%d)\n",c);
    printf("parent:");
    for(int k=0;k<GRAPH.GF->n;k++) printf(" %d",p->P[k]);
    printf("\n");
    free_param_bfs(p);
  }break;

  case CHECK_DFS:
  case CHECK_NCC:{
    if(GRAPH.GF->n<=0) printf("Empty graph\n");
    int s=CHECK.mode==CHECK_DFS ? CHECK.param[0].i : 0;
    if(CHECK.mode==CHECK_DFS) printf("source: %d\n",s);
    param_dfs *p=dfs(GRAPH.GF,s,NULL);
    printf("#component: %d%s\n",p->nc,(p->nc==1)?" (connected)":"");
    printf("#cut-vertex: %d%s\n",p->na,
           ((p->nc==1)&&(p->na==0)&&(GRAPH.GF->n>2))?" (biconnected)":"");
    if(p->nc>1) PrintDistribution(p->C,GRAPH.GF->n,-2,"- composant");

    if(CHECK.mode==CHECK_DFS){
      printf("root:");
      for(int i=0;i<p->nc;i++) printf(" %d",p->R[i]);
      if(p->na) printf("\ncut-vertex:");
      for(int i=0;i<GRAPH.GF->n;i++) if(p->A[i]) printf(" %d",i);
      if(p->nc>1){
        printf("\ncomponent:");
        for(int i=0;i<GRAPH.GF->n;i++) printf(" %d",p->C[i]);
      }

      printf("\nparent:");
      int m=0;
      for(int i=0;i<GRAPH.GF->n;i++){
        if(p->P[i]<0) printf(" -");
        else printf(" %d",p->P[i]);
        m=max(m,p->H[i]); // max depth
      }

      printf("\ndepth: %d",m);
      if(m==GRAPH.GF->n-1) printf(" (hamiltonian path!)");
      printf("\n");
      PrintDistribution(p->H,GRAPH.GF->n,-2,"- depth");

      /*
      // détail des hauteurs
      int h,c;
      for(h=0;h<=m;h++){
        printf(" h=%d:",h);
        for(i=c=0;i<GRAPH.GF->n;i++) if(p->H[i]==h) printf(" %d",i), c++;
        printf("  (×%d)\n",c);
      }
      */
    }

    free_param_dfs(p);
  }break;

  case CHECK_BELLMAN:{
    if(!InitWeights(GRAPH.GF,IWPOS)) FatalError(GGERR_INVALID_PARAMETER);
    int u;
    double dk,sk,d,t,s=0;
    param_bellman *p=Bellman_Ford(GRAPH.GF,CHECK.param[0].i,NULL);
    printf("source=%d\n",p->source);
    for(int k=0;k<GRAPH.GF->n;k++){
      if(p->dist[k]==DBL_MAX) p->dist[k]=INFINITY; // p->dist[k]=inf
      printf("dist[%d]=%lf \tparent=%d",k,p->dist[k],p->parent[k]);
      if(SETT.pos){ // compare à distance euclienne si graphe géométrique
        dk=hypot(GRAPH.GF->pos[p->source].x-GRAPH.GF->pos[k].x,GRAPH.GF->pos[p->source].y-GRAPH.GF->pos[k].y);
        sk=(dk==0)? 1 : p->dist[k]/dk;
        if(sk>s) s=sk,u=k,d=dk; // vrai une fois car s=0 au départ
        printf(" \tstretch=%lf (=%lf/%lf)",sk,dk,p->dist[k]);
      }
      printf("\n");
    }
    t=p->dist[u]; // ici stretch s = s(k->u) = d/t
    if(SETT.pos){ // compare à distance euclienne si graphe géométrique
      printf("maximum stretch: %lf",s);
      if(d==0) printf("\n"); else printf(" (=%lf/%lf)\n",t,d);
      printf("maximum stretch pair: %d->%d\n",u,p->source);
      printf("maximum stretch path: %d",u);
      u=p->parent[u];
      while(u>=0){
        printf("->%d",u);
        u=p->parent[u];
      }
    }
    printf("\n");
    free_param_bellman(p);
  }break;

  case CHECK_STRETCH: {
    if(!InitWeights(GRAPH.GF,IW_GEO)) FatalError(GGERR_NOT_GEOMETRIC_GRAPH, GetCurInstrStr().s);
    stretch_info_pair info=GetGraphStretch(GRAPH.GF);
    if(GRAPH.GF->n==0) printf("maximum stretch: %lf (empty graph)\n",info.max.s);
    else{
      cstring const names[]={"maximum", "minimum max."};
      for(int i=0;i<2;++i){
        stretch_info stch=((stretch_info*)&info)[i];
        printf("%s stretch: %lf",names[i],stch.s);
        if(stch.d==0) printf("\n"); else printf(" (=%lg/%lg)\n",stch.t,stch.d);
        printf("%s stretch pair: %d->%d\n",names[i],stch.u,stch.v);
        int w;
        printf("%s stretch path: %d",names[i],stch.T[w=0]);
        while(stch.T[++w]>=0) printf("->%d",stch.T[w]);
        printf("\n");
      }
    }
    free(info.max.T);
    free(info.min.T);
  } break;

  case CHECK_DEG:
    printf("#edges: %d\n",CountEdges(GRAPH.GF));
    PrintDistribution(GRAPH.GF->d,GRAPH.GF->n,-1,"- degree");
    break;

  case CHECK_DEGENERATE:{
    int k;
    int *T=Prune(GRAPH.GF,&k,0);
    printf("Degenerate: %d\n",k);
    for(int i=0;i<GRAPH.GF->n;i++) printf("%d ",T[i]);
    printf("\n");
    free(T);
  }break;

  case CHECK_GCOLOR:{
    int *T=Prune(GRAPH.GF,NULL,0);
    int *C=GreedyColor(GRAPH.GF,T);
    printf("#colors: %d\n",1+GRAPH.GF->int1);
    PrintMorphism("Coloring (node->color):\n",C,GRAPH.GF->n);
    free(C);
    free(T);
  }break;

  case CHECK_KCOLOR:{
    int k=CHECK.param[0].i;
    int *C=kColor(GRAPH.GF,k);
    if(C==NULL) printf("There is no %d-coloration for this graph.\n",k);
    else{
      printf("#colors: %d\n",1+GRAPH.GF->int1);
      PrintMorphism("Coloring (node->color):\n",C,GRAPH.GF->n);
      free(C);
    }
  }break;

  case CHECK_KCOLORSAT:
    kColorSat(GRAPH.GF,CHECK.param[0].i);
    break;

  case CHECK_KINDEPSAT:
    kIndepSat(GRAPH.GF,CHECK.param[0].i);
    break;

  {
    int k;
    case CHECK_PS1:  k=0; goto ps1;
    case CHECK_PS1b: k=1; goto ps1;
    case CHECK_PS1c: k=2; goto ps1;
    case CHECK_PS1x: k=3; goto ps1;
  ps1: ;
    path *P=new_path(GRAPH.GF,NULL,GRAPH.GF->n);
    int v=PS1(GRAPH.GF,P,k);
    printf("#tests: %d\nPS1: %s\n",GRAPH.GF->int1,v?"yes (PS1 for sure)":"no (probably not PS1)");
    free_path(P);
  }break;

  case CHECK_TWDEG:{
    int k;
    int *T=Prune(GRAPH.GF,&k,0);
    printf("treewidth <= %d\n",Treewidth(GRAPH.GF,0));
    printf("treewidth >= %d\n",k);
    free(T);
  }break;

  case CHECK_TW:{
    int k=Treewidth(GRAPH.GF,1);
    printf("#tests: %d\ntreewidth: %d\n",GRAPH.GF->int1,k);
  }break;

  case CHECK_VOLM:{
    if(!InitWeights(GRAPH.GF,IWPOS)) FatalError(GGERR_INVALID_PARAMETER);
    // on supprime tous les arcs décroissants
    // on aurait pu ensuite faire un simple DFS
    param_bellman *p=new_param_bellman(GRAPH.GF->n);
    HalfGraph(GRAPH.GF,1); // u->v avec u<v, attention! GRAPH.GF est modifié
    NALLOC(int,M,GRAPH.GF->n); // M[u]=volume monotone de u
    int v;
    for(int u=0;u<GRAPH.GF->n;u++){
      Bellman_Ford(GRAPH.GF,u,p);
      // calcule la densité (nombre d'arcs) de la boule couverte
      // par l'arbre de racine u
      M[u]=GRAPH.GF->d[u];
      for(v=0;v<GRAPH.GF->n;v++) if(p->parent[v]>=0) M[u] += GRAPH.GF->d[v];
    }
    free_param_bellman(p);
    PrintDistribution(M,GRAPH.GF->n,10,"monotonic volume");
    free(M);
  }break;

  case CHECK_BALL:{
    param_bfs *p=new_param_bfs();
    p->hmax=CHECK.param[0].i;
    p->clean=1; // pour effacer le bfs
    NALLOC(int,B,GRAPH.GF->n); // B[u]=|ball(u,r)|
    for(int u=0;u<GRAPH.GF->n;u++){
      bfs(GRAPH.GF,u,p);
      B[u]=p->n;
    }
    printf("- ball radius: %d\n",p->hmax);
    free_param_bfs(p);
    PrintDistribution(B,GRAPH.GF->n,10,"ball size");
    free(B);
  }break;

  case CHECK_PATHS:{ //  sort tous les chemins de x à y
    path *P=new_path(GRAPH.GF,NULL,GRAPH.GF->n); // chemin vide d'au plus GRAPH.GF->n sommets
    P->P[0]=CHECK.param[0].i; // sommet début
    P->P[1]=CHECK.param[1].i; // sommet fin
    if((P->P[0]<0)||(P->P[1]<0)||(P->P[0]>=GRAPH.GF->n)||(P->P[1]>=GRAPH.GF->n)) FatalError(GGERR_NONEXISTING_VERTEX);
    int u,v=NextPath(GRAPH.GF,P,-1); // initialise le premier chemin
    while(v){
      for(u=0;u<P->n;u++) printf("%d ",P->P[u]);
      printf("\n");
      v=NextPath(GRAPH.GF,P,0);
    }
    free_path(P);
  }break;

  case CHECK_ISO:{
    graph* H=CHECK.param[0].G;
    int *P=Isomorphism(GRAPH.GF,H);
    printf("#tests: %d\n",H->int1);
    if(P==NULL) printf("Non-isomorphic.\n");
    else{
      PrintMorphism("Isomorphism G->H:\n",P,GRAPH.GF->n);
      free(P);
    }
    free_graph(H);
  }break;

  case CHECK_SUB:{
    graph* H=CHECK.param[0].G;
    graph* S=Subgraph(GRAPH.GF,H);
    printf("#tests: %d\n",H->int1);
    if(S==NULL) printf("G is not a subgraph of H.\n");
    else{
      printf("Subgraph S of H isomorphic to G:\n");
      PrintGraph(S);
      PrintMorphism("Isomorphism S->G:\n",S->pint1,S->n);
      free_graph(S);
    }
    free_graph(H);
  }break;

  case CHECK_ISUB:{
    graph* H=CHECK.param[0].G;
    int *X=InducedSubgraph(H,GRAPH.GF);
    printf("#tests: %d\n",GRAPH.GF->int1);
    if(X==NULL) printf("H is not an induced subgraph of G.\n");
    else{
      int u;
      printf("Vertices of the induced subgraph S:");
      for(u=0;u<H->n;u++) printf(" %d",X[u]);
      for(u=0;u<H->n;u++) GRAPH.GF->pint1[u]=X[u];
      PrintMorphism("\nIsomorphism H->S:\n",GRAPH.GF->pint1,H->n);
      free(X);
    }
    free_graph(H);
  }break;

  case CHECK_MINOR:{
    graph* H=CHECK.param[0].G;
    int *C=Minor(H,GRAPH.GF);
    printf("#tests: %d\n",H->int1);
    if(C==NULL) printf("H is not a minor of G.\n");
    else{
      int c,u;
      printf("Model of H in G:\n");
      for(c=0;c<H->n;c++){ // pour chaque couleur c
        printf("%d -> {",c);
        for(u=0;u<GRAPH.GF->n;u++) // on affiche les sommets de la couleur c
          if(C[u]==c) printf(" %d",u);
        printf(" }\n");
      }
      free(C);
    }
    free_graph(H);
  }break;

  case CHECK_CLIQUE: {
    MakeGraphSym(GRAPH.GF);
    SortGraph(GRAPH.GF);
    printf("All maximal cliques:\n");
    print_array_data printData = { "- ", " (%d vertices)" };
    MaximalCliques(GRAPH.GF, &PrintArray, &printData);
    printf("%d in total\n", printData.n);
  } break;

  case CHECK_INFO:{
    printf("- command: %s\n",GetInvocationCmd().s);
    printf("- seed: %u\n",SETT.seed);
    printf("- time to generate or load the graph: %s\n",TopChrono(0));
    graph_info info=GraphMainInfo(GRAPH.GF);
    printf("- time to traverse and sort the graph: %s\n",TopChrono(0));
    if(GRAPH.GF->n>0){
      printf("- simple and undirected: %s\n",info.simpleUndir?"yes":"no");
      printf("- geometric (X,Y positions): %s\n",GRAPH.GF->pos!=NULL?"yes":"no");
      printf("- edge-weights: %s\n",GRAPH.GF->W?"yes":"no");
      printf("- #nodes: %s\n",millier(GRAPH.GF->n));
      printf("- #arcs: %s\n",millier(info.nbEdges));
      printf("- #self-loops: %s\n",millier(info.nbLoops));
      printf("- #multi-arcs: %s\n",millier(info.nbMulti));
      printf("- #asymmetric relations: %s\n",millier(info.nbAsym));
      printf("- #node IDs < 0: %s\n",millier(info.nbNegIds));
      printf("- #node IDs ≥ n: %s\n",millier(info.nbOverIds));
      printf("- maximum degree: %s\n",millier(info.degMax));
      printf("- minimum degree: %s\n",millier(info.degMin));
      printf("- #isolated nodes: %s\n",millier(info.nbIsol));
    }else printf("- empty graph\n");
    printf("- memory space: %s bytes\n",millier(SizeOfGraph(GRAPH.GF)));
  }break;

  #define RS_NI_FP "name-independent, fixed-port model"
  #define RS_L_FP  "labeled, fixed-port model"

  case CHECK_RS_CLUSTER:{
    RS_Start("cluster",RS_NI_FP,GRAPH.GF);

    // paramètre
    int k=CHECK.param[0].i; // k=paramètre
    if(k==-1) k=ceil(sqrt((double)GRAPH.GF->n)); // ici k>=1, toujours
    if(k==-2) k=GRAPH.GF->n;
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // k=0: valeur impossible
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, kStr.s, "k");
    }
    if(CHECK.variant.i!=0) printf("- variant: %d\n",CHECK.variant.i);
    bar();

    // construit, teste, puis libère les tables
    rs_cluster_tables *RT=rs_cluster(GRAPH.GF,k); // construit
    routing_test(GRAPH.GF,RT,(rt_length)rs_cluster_length,-1,NULL); // teste
    free_rs_cluster_tables(RT); // libère
  }break;

  case CHECK_RS_DCR:{
    RS_Start("dcr",RS_NI_FP,GRAPH.GF);

    // paramètre
    int k=CHECK.param[0].i; // k=paramètre
    if(k==-1) k=ceil(Minimize(func1,&GRAPH.GF->n,1,GRAPH.GF->n,0)); // ici k>=1
    if(k==-2) k=GRAPH.GF->n;
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // il faut k>0
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, kStr.s, "k");
    }
    if(CHECK.variant.i!=0) printf("- variant: %d\n",CHECK.variant.i);
    bar();

    // construit, teste, puis libère les tables
    rs_dcr_tables *RT=rs_dcr(GRAPH.GF,k);
    routing_test(GRAPH.GF,RT,(rt_length)rs_dcr_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_AGMNT:{
    RS_Start("agmnt",RS_NI_FP,GRAPH.GF);

    // paramètre
    CHECK.variant.i |= 4; // bit-2 a 1 ssi AGMNT
    int k=CHECK.param[0].i; // k=paramètre
    if(k==-1) k=ceil(Minimize(func1,&GRAPH.GF->n,1,GRAPH.GF->n,0)); // ici k>=1
    if(k==-2) k=GRAPH.GF->n;
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // il faut k>0
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, kStr.s, "k");
    }
    bar();

    // construit, teste, puis libère les tables
    rs_dcr_tables *RT=rs_dcr(GRAPH.GF,k);
    routing_test(GRAPH.GF,RT,(rt_length)rs_agmnt_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_TZRPLG:{
    RS_Start("tz rplg",RS_L_FP,GRAPH.GF);

    // paramètre
    double t=CHECK.param[0].d; // t=paramètre (exposant du RPLG)
    if(((CHECK.variant.i<2)&&(0<t)&&(t<2)) || // valeurs impossibles
        ((CHECK.variant.i==2)&&(t<1))) {
      cmd_string valsStr; sprintf(valsStr.s, "%d %lg", CHECK.variant.i, t);
      FatalErrorSeeHelp(GGERR_INVALID_VALUES_SEE_HELP, valsStr.s, "v t"); // valeurs impossibles
    }
    printf("- parameter: %g\n",t);
    bar();

    // construit, teste, puis libère les tables
    rs_tzrplg_tables *RT=rs_tzrplg(GRAPH.GF,t);
    routing_test(GRAPH.GF,RT,(rt_length)rs_tzrplg_length,-1,NULL); // routage
    free_rs_tzrplg_tables(RT); // libère les tables
  }break;

  case CHECK_RS_BC:{
    RS_Start("bc",RS_L_FP,GRAPH.GF);

    // paramètre
    int k=CHECK.param[0].i; // k=paramètre
    printf("- parameter: %d\n",k); // ici k>=0, toujours
    if(k<0) { // k=0 est possible
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, kStr.s, "k");
    }
    bar();

    // construit, teste, puis libère les tables
    rs_bc_tables *RT=rs_bc(GRAPH.GF,k); // construit
    routing_test(GRAPH.GF,RT,(rt_length)rs_bc_length,-1,RT->dist); // teste
    free_rs_bc_tables(RT); // libère les tables
  }break;

  case CHECK_RS_HDLBR:{
    RS_Start("hdlbr",RS_NI_FP,GRAPH.GF);

    // paramètre
    int k=CHECK.param[0].i; // k=paramètre
    if(k==-1) k=ceil(sqrt((double)GRAPH.GF->n)); // ici k>=1, toujours
    k=min(k,GRAPH.GF->n); // pas plus que le nombre de sommets
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // k<=0: valeur impossible
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, kStr.s, "k");
    }
    bar();

    // construit, teste, puis libère les tables
    rs_hdlbr_tables *RT=rs_hdlbr(GRAPH.GF,k);
    routing_test(GRAPH.GF,RT,(rt_length)rs_hdlbr_length,-1,NULL); // routage
    free_rs_hdlbr_tables(RT); // libère les tables
  }break;

  default: assert(false);
  }

  free(CHECK.param);

  if (GRAPH.GF != Q->G) {
    free_graph(GRAPH.GF), GRAPH.GF = NULL;
  }

  CHECK = (check_info){ // réinitialise les paramètres pour une éventuelle prochaine sollicitation
    .hash = H_PRIME,
    .G = CHECK.G, // laisse à disposition le graphe résultat éventuel
  };
}
