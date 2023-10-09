#include "check.h"
#include "util.h"
#include "help.h"
#include <gengraph/util/math.h>
#include <gengraph/algos/algos.h>
#include <gengraph/algos/path.h>
#include <gengraph/algos/routing_schemes.h>
#include <gengraph-formats/format.h>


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
    if (CHECK.G == NULL) CHECK.G = new_graph(0);
  }break;

  case CHECK_LINEGRAPH:
    CHECK.G = LineGraph(GRAPH.GF);
    break;

  case CHECK_INVLINEGRAPH:
    if (!GRAPH.GF->sym) FatalError(GGERR_NOT_SYMMETRIC_GRAPH, GetCurInstrStr().s);
    CHECK.G = RootOfLineGraph(GRAPH.GF, (CHECK.variant.i & 1) == 0);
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
    if(!InitWeights(GRAPH.GF, Q->xy!=NULL? IW_GEO : IW_UNW)) FatalError(GGERR_INVALID_PARAMETER);
    int u;
    double dk,sk,d,t,s=0;
    param_bellman *p=Bellman_Ford(GRAPH.GF,CHECK.param[0].i,NULL);
    printf("source=%d\n",p->source);
    for(int k=0;k<GRAPH.GF->n;k++){
      if(p->dist[k]==DBL_MAX) p->dist[k]=INFINITY; // p->dist[k]=inf
      printf("dist[%d]=%lf \tparent=%d",k,p->dist[k],p->parent[k]);
      if(Q->xy!=NULL){ // compare à distance euclienne si graphe géométrique
        dk=hypot(GRAPH.GF->pos[p->source].x-GRAPH.GF->pos[k].x,GRAPH.GF->pos[p->source].y-GRAPH.GF->pos[k].y);
        sk=(dk==0)? 1 : p->dist[k]/dk;
        if(sk>s) s=sk,u=k,d=dk; // vrai une fois car s=0 au départ
        printf(" \tstretch=%lf (=%lf/%lf)",sk,dk,p->dist[k]);
      }
      printf("\n");
    }
    t=p->dist[u]; // ici stretch s = s(k->u) = d/t
    if(Q->xy!=NULL){ // compare à distance euclienne si graphe géométrique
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
    int xLen=0;
    int *xData=NULL;
    if(CHECK.mode==CHECK_PS1x){
      xLen=CHECK.param[0].i;
      ALLOC(xData,xLen);
      for(int i=0;i<xLen;++i) xData[i]=CHECK.param[i+1].i;
    }
    path *P=new_path(GRAPH.GF,NULL,GRAPH.GF->n);
    int v=PS1(GRAPH.GF,P,k,xLen,xData);
    if(k==3) free(xData);
    free_path(P);
    printf("#tests: %d\nPS1: %s\n",GRAPH.GF->int1,v?"yes (PS1 for sure)":"no (probably not PS1)");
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

  case CHECK_VOLM: {
    if(!InitWeights(GRAPH.GF, Q->xy!=NULL? IW_GEO : IW_UNW)) FatalError(GGERR_INVALID_PARAMETER);
    int * M = GetGraphVolm(GRAPH.GF);
    PrintDistribution(M,GRAPH.GF->n,10,"monotonic volume");
    free(M);
  } break;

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
    printf("- seed: %u\n",Q->seed);
    printf("- time to generate or load the graph: %s\n",TopChrono(0));
    graph_info info=GraphMainInfo(GRAPH.GF);
    printf("- time to traverse and sort the graph: %s\n",TopChrono(0));
    if(GRAPH.GF->n>0){
      printf("- simple and undirected: %s\n",info.simpleUndir?"yes":"no");
      printf("- geometric (X,Y positions): %s\n",GRAPH.GF->pos!=NULL?"yes":"no");
      printf("- edge-weights: %s\n",GRAPH.GF->W?"yes":"no");
      printf("- #nodes: %s\n",FormatInt(GRAPH.GF->n));
      printf("- #arcs: %s\n",FormatInt(info.nbEdges));
      printf("- #self-loops: %s\n",FormatInt(info.nbLoops));
      printf("- #multi-arcs: %s\n",FormatInt(info.nbMulti));
      printf("- #asymmetric relations: %s\n",FormatInt(info.nbAsym));
      printf("- #node IDs < 0: %s\n",FormatInt(info.nbNegIds));
      printf("- #node IDs ≥ n: %s\n",FormatInt(info.nbOverIds));
      printf("- maximum degree: %s\n",FormatInt(info.degMax));
      printf("- minimum degree: %s\n",FormatInt(info.degMin));
      printf("- #isolated nodes: %s\n",FormatInt(info.nbIsol));
    }else printf("- empty graph\n");
    printf("- memory space: %s bytes\n",FormatInt(SizeOfGraph(GRAPH.GF)));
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
    Bar();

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
    Bar();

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
    Bar();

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
    Bar();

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
    Bar();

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
    Bar();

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
