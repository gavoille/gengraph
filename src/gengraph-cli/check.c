#include "check.h"
#include "settings.h"
#include "util.h"
#include "help.h"
#include <gengraph/xy.h>
#include <gengraph/util/math.h>
#include <gengraph/algos/algos.h>
#include <gengraph/algos/path.h>
#include <gengraph/algos/routing_schemes.h>
#include <gengraph-formats/format.h>

#include <locale.h>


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


void Check(query* Q)
{
  InitQuery(Q); // on initialise la requête et on génère le graphe en mémoire
  Q->G = GenQueryGraphNoInitEnd(Q);

  if (Q->xy != NULL && Q->xy->pos != NULL) { // on copie les données géométriques
    ALLOC(Q->G->pos, Q->G->n);
    memcpy(Q->G->pos, Q->xy->pos, Q->n * sizeof(*Q->G->pos));
  }

  if (FORMAT.header) { // on affiche éventuellement un entête
    Header(stdout, Q, HEADER_BASE | HEADER_EDGES, "//", Q->G->d);
  }

  switch(CHECK.mode){

  case CHECK_BFS:{
    param_bfs *p=bfs(Q->G,CHECK.param.i[0],NULL);
    int t,c;
    printf("root=%d\n",p->root);
    printf("rad[%d]=%d\n",p->root,p->radius);
    printf("cycle[%d]=%d%s\n",p->root,p->cycle,(p->cycle<0)?" (undefined)":"");
    printf("#vertices traversed=%d\n",p->n);
    printf("distance:\n");
    for(int k=0;k<=p->radius;k++){
      printf(" d=%d:",k);
      for(c=t=0;t<Q->G->n;t++) if(p->D[t]==k){ c++; printf(" %d",t); }
      printf("  (×%d)\n",c);
    }
    printf("vertices not connected to the source:");
    for(t=c=0;t<Q->G->n;t++) if(p->D[t]<0) printf(" %d",t), c++;
    if(c==0) printf(" none\n");
    else printf("  (×%d)\n",c);
    printf("parent:");
    for(int k=0;k<Q->G->n;k++) printf(" %d",p->P[k]);
    printf("\n");
    free_param_bfs(p);
  }break;

  case CHECK_DFS:
  case CHECK_NCC:{
    if(Q->G->n<=0) printf("Empty graph\n");
    int s=CHECK.mode==CHECK_DFS ? CHECK.param.i[0] : 0;
    if(CHECK.mode==CHECK_DFS) printf("source: %d\n",s);
    param_dfs *p=dfs(Q->G,s,NULL);
    printf("#component: %d%s\n",p->nc,(p->nc==1)?" (connected)":"");
    printf("#cut-vertex: %d%s\n",p->na,
           ((p->nc==1)&&(p->na==0)&&(Q->G->n>2))?" (biconnected)":"");
    if(p->nc>1) PrintDistribution(p->C,Q->G->n,-2,"- composant");

    if(CHECK.mode==CHECK_DFS){
      printf("root:");
      for(int i=0;i<p->nc;i++) printf(" %d",p->R[i]);
      if(p->na) printf("\ncut-vertex:");
      for(int i=0;i<Q->G->n;i++) if(p->A[i]) printf(" %d",i);
      if(p->nc>1){
        printf("\ncomponent:");
        for(int i=0;i<Q->G->n;i++) printf(" %d",p->C[i]);
      }

      printf("\nparent:");
      int m=0;
      for(int i=0;i<Q->G->n;i++){
        if(p->P[i]<0) printf(" -");
        else printf(" %d",p->P[i]);
        m=max(m,p->H[i]); // max depth
      }

      printf("\ndepth: %d",m);
      if(m==Q->G->n-1) printf(" (hamiltonian path!)");
      printf("\n");
      PrintDistribution(p->H,Q->G->n,-2,"- depth");

      /*
      // détail des hauteurs
      int h,c;
      for(h=0;h<=m;h++){
        printf(" h=%d:",h);
        for(i=c=0;i<Q->G->n;i++) if(p->H[i]==h) printf(" %d",i), c++;
        printf("  (×%d)\n",c);
      }
      */
    }

    free_param_dfs(p);
  }break;

  case CHECK_BELLMAN:{
    if(!InitWeights(Q->G, Q->xy!=NULL? IW_GEO : IW_UNW)) FatalError(GGERR_INVALID_PARAMETER);
    int u;
    double dk,sk,d,t,s=0;
    param_bellman *p=Bellman_Ford(Q->G,CHECK.param.i[0],NULL);
    printf("source=%d\n",p->source);
    for(int k=0;k<Q->G->n;k++){
      if(p->dist[k]==DBL_MAX) p->dist[k]=INFINITY; // p->dist[k]=inf
      printf("dist[%d]=%lf \tparent=%d",k,p->dist[k],p->parent[k]);
      if(Q->xy!=NULL){ // compare à distance euclienne si graphe géométrique
        dk=hypot(Q->G->pos[p->source].x-Q->G->pos[k].x,Q->G->pos[p->source].y-Q->G->pos[k].y);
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
    if(!InitWeights(Q->G,IW_GEO)) FatalError(GGERR_NOT_GEOMETRIC_GRAPH, GetCurInstrStr().s);
    stretch_info_pair info=GetGraphStretch(Q->G);
    if(Q->G->n==0) printf("maximum stretch: %lf (empty graph)\n",info.max.s);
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
    printf("#edges: %ld\n",CountEdges(Q->G));
    PrintDistribution(Q->G->d,Q->G->n,-1,"- degree");
    break;

  case CHECK_DEGENERATE:{
    int k;
    int *T=Prune(Q->G,&k,0);
    printf("Degenerate: %d\n",k);
    for(int i=0;i<Q->G->n;i++) printf("%d ",T[i]);
    printf("\n");
    free(T);
  }break;

  case CHECK_GCOLOR:{
    int *T=Prune(Q->G,NULL,0);
    int *C=GreedyColor(Q->G,T);
    printf("#colors: %d\n",1+Q->G->int1);
    PrintMorphism("Coloring (node->color):\n",C,Q->G->n);
    free(C);
    free(T);
  }break;

  case CHECK_KCOLOR:{
    int k=CHECK.param.i[0];
    int *C=kColor(Q->G,k);
    if(C==NULL) printf("There is no %d-coloration for this graph.\n",k);
    else{
      printf("#colors: %d\n",1+Q->G->int1);
      PrintMorphism("Coloring (node->color):\n",C,Q->G->n);
      free(C);
    }
  }break;

  case CHECK_KCOLORSAT:
    kColorSat(Q->G,CHECK.param.i[0]);
    break;

  case CHECK_KINDEPSAT:
    kIndepSat(Q->G,CHECK.param.i[0]);
    break;

  case CHECK_PS1:
  case CHECK_PS1b:
  case CHECK_PS1c:
  case CHECK_PS1x:{
    ps1_options options={CHECK.mode-CHECK_PS1, .printConflict=true};
    if(CHECK.mode==CHECK_PS1x){
      options.xDataLen=CHECK.param.i[0];
      options.xData=CHECK.param.i+1;
    }
    path *P=new_path(Q->G,NULL,Q->G->n);
    int v=PS1(Q->G,P,options);
    free_path(P);
    printf("#tests: %d\nPS1: %s\n",Q->G->int1,v?"yes (PS1 for sure)":"no (probably not PS1)");
  }break;

  case CHECK_TWDEG:{
    int k;
    int *T=Prune(Q->G,&k,0);
    printf("treewidth <= %d\n",Treewidth(Q->G,0));
    printf("treewidth >= %d\n",k);
    free(T);
  }break;

  case CHECK_TW:{
    int k=Treewidth(Q->G,1);
    printf("#tests: %d\ntreewidth: %d\n",Q->G->int1,k);
  }break;

  case CHECK_VOLM: {
    if(!InitWeights(Q->G, Q->xy!=NULL? IW_GEO : IW_UNW)) FatalError(GGERR_INVALID_PARAMETER);
    int * M = GetGraphVolm(Q->G);
    PrintDistribution(M,Q->G->n,10,"monotonic volume");
    free(M);
  } break;

  case CHECK_BALL:{
    param_bfs *p=new_param_bfs();
    p->hmax=CHECK.param.i[0];
    p->clean=1; // pour effacer le bfs
    NALLOC(int,B,Q->G->n); // B[u]=|ball(u,r)|
    for(int u=0;u<Q->G->n;u++){
      bfs(Q->G,u,p);
      B[u]=p->n;
    }
    printf("- ball radius: %d\n",p->hmax);
    free_param_bfs(p);
    PrintDistribution(B,Q->G->n,10,"ball size");
    free(B);
  }break;

  case CHECK_PATHS:{ //  sort tous les chemins de x à y
    path *P=new_path(Q->G,NULL,Q->G->n); // chemin vide d'au plus Q->G->n sommets
    memcpy(P->P, CHECK.param.i, 2 * sizeof(*P->P)); // sommets début et fin
    if((P->P[0]<0)||(P->P[1]<0)||(P->P[0]>=Q->G->n)||(P->P[1]>=Q->G->n)) FatalError(GGERR_NONEXISTING_VERTEX);
    int u,v=NextPath(Q->G,P,-1); // initialise le premier chemin
    while(v){
      for(u=0;u<P->n;u++) printf("%d ",P->P[u]);
      printf("\n");
      v=NextPath(Q->G,P,0);
    }
    free_path(P);
  }break;

  case CHECK_ISO:{
    graph* H=CHECK.param.G;
    int *P=Isomorphism(Q->G,H);
    printf("#tests: %d\n",H->int1);
    if(P==NULL) printf("Non-isomorphic.\n");
    else{
      PrintMorphism("Isomorphism G->H:\n",P,Q->G->n);
      free(P);
    }
  }break;

  case CHECK_SUB:{
    graph* H=CHECK.param.G;
    graph* S=Subgraph(Q->G,H);
    printf("#tests: %d\n",H->int1);
    if(S==NULL) printf("G is not a subgraph of H.\n");
    else{
      printf("Subgraph S of H isomorphic to G:\n");
      PrintGraph(S);
      PrintMorphism("Isomorphism S->G:\n",S->pint1,S->n);
      free_graph(S);
    }
  }break;

  case CHECK_ISUB:{
    graph* H=CHECK.param.G;
    int *X=InducedSubgraph(H,Q->G);
    printf("#tests: %d\n",Q->G->int1);
    if(X==NULL) printf("H is not an induced subgraph of G.\n");
    else{
      int u;
      printf("Vertices of the induced subgraph S:");
      for(u=0;u<H->n;u++) printf(" %d",X[u]);
      for(u=0;u<H->n;u++) Q->G->pint1[u]=X[u];
      PrintMorphism("\nIsomorphism H->S:\n",Q->G->pint1,H->n);
      free(X);
    }
  }break;

  case CHECK_MINOR:{
    graph* H=CHECK.param.G;
    int *C=Minor(H,Q->G);
    printf("#tests: %d\n",H->int1);
    if(C==NULL) printf("H is not a minor of G.\n");
    else{
      int c,u;
      printf("Model of H in G:\n");
      for(c=0;c<H->n;c++){ // pour chaque couleur c
        printf("%d -> {",c);
        for(u=0;u<Q->G->n;u++) // on affiche les sommets de la couleur c
          if(C[u]==c) printf(" %d",u);
        printf(" }\n");
      }
      free(C);
    }
  }break;

  case CHECK_CLIQUE: {
    MakeGraphSym(Q->G);
    SortGraph(Q->G);
    printf("All maximal cliques:\n");
    print_array_data printData = { "- ", " (%d vertices)" };
    MaximalCliques(Q->G, &PrintArray, &printData);
    printf("%d in total\n", printData.n);
  } break;

  case CHECK_INFO:{
    printf("- command: %s\n",GetInvocationCmd().s);
    printf("- main seed: %" PRIu64 "\n", SETT.seed);
    printf("- query seeds: "); PrintSeeds(Q, stdout); printf("\n");
    printf("- time to generate or load the graph: %s\n",TopChrono(0));
    graph_info info=GraphMainInfo(Q->G);
    printf("- time to traverse and sort the graph: %s\n",TopChrono(0));
    if(Q->G->n>0){
      cstring oldLoc=setlocale(LC_NUMERIC, "");
      printf("- features:");
      QueryCall(Q, REINIT);
      Q->i = Q->j = 0;
      if (QueryCall(Q, ADJ) == 0) printf(" adj");
      if (QueryCall(Q, EDGE) == 0) printf(" edge");
      if (QueryCall(Q, LIST) == 0) { free(Q->L); printf(" list"); }
      if (QueryCall(Q, NAME) == 0) printf(" name");
      printf("\n");
      printf("- simple and undirected: %s\n",info.simpleUndir?"yes":"no");
      printf("- geometric (X,Y positions): %s\n",Q->G->pos!=NULL?"yes":"no");
      printf("- edge-weights: %s\n",Q->G->W?"yes":"no");
      printf("- #nodes: %'d\n",Q->G->n);
      printf("- #arcs: %'d\n",info.nbEdges);
      printf("- #self-loops: %'d\n",info.nbLoops);
      printf("- #multi-arcs: %'d\n",info.nbMulti);
      printf("- #asymmetric relations: %'d\n",info.nbAsym);
      printf("- #node IDs < 0: %'d\n",info.nbNegIds);
      printf("- #node IDs ≥ n: %'d\n",info.nbOverIds);
      printf("- maximum degree: %'d\n",info.degMax);
      printf("- minimum degree: %'d\n",info.degMin);
      printf("- #isolated nodes: %'d\n",info.nbIsol);
      setlocale(LC_NUMERIC, oldLoc);
    }else printf("- null graph\n");
    printf("- memory space: %'ld bytes\n",SizeOfGraph(Q->G));
  }break;

  #define RS_NI_FP "name-independent, fixed-port model"
  #define RS_L_FP  "labeled, fixed-port model"

  case CHECK_RS_CLUSTER:{
    RS_Start("cluster",RS_NI_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(sqrt((double)Q->G->n)); // ici k>=1, toujours
    if(k==-2) k=Q->G->n;
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // k=0: valeur impossible
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    if(CHECK.variant!=0) printf("- variant: %d\n",CHECK.variant);
    Bar();

    // construit, teste, puis libère les tables
    rs_cluster_tables *RT=rs_cluster(Q->G,k); // construit
    routing_test(Q->G,RT,(rt_length)rs_cluster_length,-1,NULL); // teste
    free_rs_cluster_tables(RT); // libère
  }break;

  case CHECK_RS_DCR:{
    RS_Start("dcr",RS_NI_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(Minimize(func1,&Q->G->n,1,Q->G->n,0)); // ici k>=1
    if(k==-2) k=Q->G->n;
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // il faut k>0
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    if(CHECK.variant!=0) printf("- variant: %d\n",CHECK.variant);
    Bar();

    // construit, teste, puis libère les tables
    rs_dcr_tables *RT=rs_dcr(Q->G,k);
    routing_test(Q->G,RT,(rt_length)rs_dcr_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_AGMNT:{
    RS_Start("agmnt",RS_NI_FP,Q->G,Q);

    // paramètre
    CHECK.variant |= 4; // bit-2 à 1 ssi AGMNT
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(Minimize(func1,&Q->G->n,1,Q->G->n,0)); // ici k>=1
    if(k==-2) k=Q->G->n;
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // il faut k>0
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    Bar();

    // construit, teste, puis libère les tables
    rs_dcr_tables *RT=rs_dcr(Q->G,k);
    routing_test(Q->G,RT,(rt_length)rs_agmnt_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_TZRPLG:{
    RS_Start("tz rplg",RS_L_FP,Q->G,Q);

    // paramètre
    double t=CHECK.param.d[0]; // t=paramètre (exposant du RPLG)
    if(((CHECK.variant<2)&&(0<t)&&(t<2)) || // valeurs impossibles
        ((CHECK.variant==2)&&(t<1))) {
      cmd_string valsStr; sprintf(valsStr.s, "%d %lg", CHECK.variant, t);
      FatalErrorSeeHelp(GGERR_INVALID_VALUES_SEE_HELP, "v t", valsStr.s); // valeurs impossibles
    }
    printf("- parameter: %g\n",t);
    Bar();

    // construit, teste, puis libère les tables
    rs_tzrplg_tables *RT=rs_tzrplg(Q->G,t);
    routing_test(Q->G,RT,(rt_length)rs_tzrplg_length,-1,NULL); // routage
    free_rs_tzrplg_tables(RT); // libère les tables
  }break;

  case CHECK_RS_BC:{
    RS_Start("bc",RS_L_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    printf("- parameter: %d\n",k); // ici k>=0, toujours
    if(k<0) { // k=0 est possible
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    Bar();

    // construit, teste, puis libère les tables
    rs_bc_tables *RT=rs_bc(Q->G,k); // construit
    routing_test(Q->G,RT,(rt_length)rs_bc_length,-1,RT->dist); // teste
    free_rs_bc_tables(RT); // libère les tables
  }break;

  case CHECK_RS_HDLBR:{
    RS_Start("hdlbr",RS_NI_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(sqrt((double)Q->G->n)); // ici k>=1, toujours
    k=min(k,Q->G->n); // pas plus que le nombre de sommets
    printf("- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // k<=0: valeur impossible
      cmd_string kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    Bar();

    // construit, teste, puis libère les tables
    rs_hdlbr_tables *RT=rs_hdlbr(Q->G,k);
    routing_test(Q->G,RT,(rt_length)rs_hdlbr_length,-1,NULL); // routage
    free_rs_hdlbr_tables(RT); // libère les tables
  }break;

  default: assert(false);
  }

  QueryCall(Q, END);
  free_query(Q);

  free(CHECK.param.i);
  free(CHECK.param.d);
  free_graph(CHECK.param.G);

  CHECK = (check_info){ // réinitialise les paramètres pour une éventuelle prochaine sollicitation
    .hash = H_PRIME,
  };
}
