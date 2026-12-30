#include "check.h"
#include "check_print.h"
#include "../help.h"
#include <gengraph/xy.h>
#include <gengraph/comput/math.h>
#include <gengraph/comput/misc.h>
#include <gengraph/algos/algos.h>
#include <gengraph/algos/path.h>
#include <gengraph-formats/format.h>

#include <locale.h>


check_info CHECK = {};


static void InitWeightsForCheck(query * Q)
/*
  Initialise les poids des arêtes en s'arrêtant sur une erreur
  éventuelle.
*/
{
  if (Q->G->W != NULL) { // on ne fait rien si le graphe a déjà des poids
    return;
  }
  Q->G->iwMode = InitWeights(Q->G, (weights_options){ .mode = IW_DFL, .rng = &Q->auxRng });
  if (Q->G->iwMode == IW_FAIL) {
    FatalError(GGERR_INIT_WEIGHTS_FAILED, GetCurInstrStr().s);
  }
}


static graph * GetCheckSecondGraph(void)
/* Fournit le second graphe pour des options comme -check iso. */
{
  query * Q = CHECK.param.Q[1];
  graph * G = GenQueryGraph(Q);
  free_query(Q);
  return G;
}


static void RS_Start(char const * name, char const * type, graph * G, query const * Q)
/*
  Vérifications et affichages faits pour tous les schémas de routage, au
  début de la procédure.
  - name : le nom du schéma
  - type : sa catégorie (name-independent...)
  - G : le graphe sur lequel le schéma doit être appliqué
*/
{
  hm_printf(CHECK_OUT, "\nROUTING SCHEME\n");
  Bar();
  hm_printf(CHECK_OUT, "- name: %s\n",name);
  hm_printf(CHECK_OUT, "- type: %s\n",type);
  hm_printf(CHECK_OUT, "- command: "); PrintInvocationCmd(CHECK_OUT); hm_printf(CHECK_OUT, "\n");
  hm_printf(CHECK_OUT, "- date: %s\n",CurDateTimeStr());
  hm_printf(CHECK_OUT, "- seed: %" PRIu64 "\n",Q->seed);
  hm_printf(CHECK_OUT, "- time for loading/generating the graph: %s\n",TopChrono(1));
  if(CountEdges(G)<1) FatalError(GGERR_NO_EDGE_IN_GRAPH); // il faut au moins 1 arête
  param_dfs *X=dfs(G,0,NULL,NULL);
  int c=X->nc;
  free_param_dfs(X);
  if(c!=1) FatalError(GGERR_NOT_CONNECTED_GRAPH, 0); // il doit être connexe
  hm_printf(CHECK_OUT, "- checking connectivity: Ok (%s)\n",TopChrono(1));
  graph_info info=GraphMainInfo(G);
  hm_printf(CHECK_OUT, "- checking graph type: simple and undirected (%s)\n",TopChrono(1));
  hm_printf(CHECK_OUT, "- #nodes: %d\n",G->n);
  hm_printf(CHECK_OUT, "- #edges: %ld\n",G->m); // G->m est a jour
  hm_printf(CHECK_OUT, "- average degree: %.2lf\n",(double)(G->m<<1)/(double)G->n);
  if(!info.simpleUndir) FatalError(GGERR_NOT_SIMPLE_UNDIRECTED_GRAPH); // le graphe doit être simple
  static char const *const hashNames[] =
      { [H_MIX] = "mix", [H_PRIME] = "prime", [H_SHUFFLE] = "shuffle", [H_MOD] = "mod" },
    *const scenarioNames[] = {
        [SC_NONE] = "none", [SC_ALL] = "all", [SC_NPAIRS] = "n pairs", [SC_PAIR] = "pair",
        [SC_EDGES] = "edges", [SC_ONE] = "one-to-all", [SC_UV] = "u->v",
      };
  hm_printf(CHECK_OUT, "- hash: %s\n- scenario: ", take_if_present(hashNames, CHECK.rscen.hash, "?"));
  if(CHECK.rscen.mode==SC_UNTIL) hm_printf(CHECK_OUT, "until stretch ≥ %lg\n", CHECK.rscen.stretch);
  else hm_printf(CHECK_OUT, "%s\n", take_if_present(scenarioNames, CHECK.rscen.mode, "?"));
}


void Check(void)
{
  if (CHECK_OUT == NULL) {
    CHECK_OUT = hm_stdout;
  }

  query * Q = CHECK.param.Q[0]; // on prend la première requête
  QueryInit(Q);
  if (Q->G == NULL) {
    Q->G = GenQueryGraph(Q); // on génère le graphe en mémoire
  }

  if (Q->xy != NULL) { // on copie les données géométriques
    ALLOC(Q->G->pos, Q->G->n);
    hm_memcpy(Q->G->pos, Q->xy->pos, Q->n);
  }

  if (FORMAT.header) { // on affiche éventuellement un préambule
    Header(CHECK_OUT, Q, "//", Q->G->d);
  }

  switch(CHECK.mode){

  case CHECK_BFS:{
    param_bfs *p=bfs2(Q->G,CHECK.param.i[0],CHECK.param.i+1,NULL);
    int i,c;
    PrintArray("roots: ",p->nroots,p->roots);
    if(p->nroots==1){
      hm_printf(CHECK_OUT, "rad[%d]=%d\n",p->roots[0],p->radius);
      if(p->cycle>=0) hm_printf(CHECK_OUT, "cycle[%d]=%d\n",p->roots[0],p->cycle);
      else hm_printf(CHECK_OUT, "cycle[%d]=undefined\n",p->roots[0]);
    }
    hm_printf(CHECK_OUT, "#vertices traversed=%d\n",p->n);
    hm_printf(CHECK_OUT, "distances:\n");
    for(int k=0;k<=p->radius;k++){
      hm_printf(CHECK_OUT, " d=%d:",k);
      for(c=i=0;i<Q->G->n;i++) if(p->D[i]==k){ c++; hm_printf(CHECK_OUT, " %d",i); }
      hm_printf(CHECK_OUT, "  (×%d)\n",c);
    }
    hm_printf(CHECK_OUT, "vertices not connected to the sources:");
    for(i=c=0;i<Q->G->n;i++) if(p->D[i]<0) hm_printf(CHECK_OUT, " %d",i), c++;
    if(c==0) hm_printf(CHECK_OUT, " none\n");
    else hm_printf(CHECK_OUT, "  (×%d)\n",c);
    hm_printf(CHECK_OUT, "parent:");
    for(i=0;i<Q->G->n;i++){
      if(p->D[i]<0 || p->P[i]<0) hm_printf(CHECK_OUT, " -");
      else hm_printf(CHECK_OUT, " %d",p->P[i]);
    }
    hm_printf(CHECK_OUT, "\n");
    free_param_bfs(p);
  }break;

  case CHECK_DFS:
  case CHECK_NCC:{
    param_dfs *p;
    if(CHECK.mode==CHECK_DFS){
      p=dfs(Q->G,CHECK.param.i[0],CHECK.param.i+1,NULL);
      PrintArray("sources: ",CHECK.param.i[0],CHECK.param.i+1);
    }else{
      p=dfs(Q->G,0,NULL,NULL);
    }

    hm_printf(CHECK_OUT, "#components: %d%s\n",p->nc,(p->nc==1)?" (connected)":"");
    if(p->nc>1){
      PrintDistribution(p->C,Q->G->n,-2,"- component");
      if(CHECK.mode==CHECK_DFS){
        PrintArray("component: ",Q->G->n,p->C);
      }
    }
    hm_printf(CHECK_OUT, "#cut-vertices: %d%s\n",p->na,
      ((p->nc==1)&&(p->na==0)&&(Q->G->n>2))?" (biconnected)":"");

    if(CHECK.mode==CHECK_DFS){
      if(p->na>0){
        hm_printf(CHECK_OUT, "cut-vertices:");
        for(int i=0;i<Q->G->n;++i) if(bit(p->A, i)) hm_printf(CHECK_OUT, " %d",i);
        hm_printf(CHECK_OUT, "\n");
      }

      if(p->CFC!=NULL){
        hm_printf(CHECK_OUT, "#CFCs: %d\n",p->ncfc);
        if(p->ncfc>1){
          PrintDistribution(p->CFC,Q->G->n,-2,"- CFC");
          PrintArray("CFC: ",Q->G->n,p->CFC);
        }
      }

      int *order=DFSOrder(p,Q->G->n);
      PrintArray("visit order: ",Q->G->n,order);
      free(order);
      PrintArray("visit start date: ",Q->G->n,p->db);
      PrintArray("visit end date: ",Q->G->n,p->de);

      hm_printf(CHECK_OUT, "parent:");
      int m=-1; // profondeur max
      for(int i=0;i<Q->G->n;++i){
        if(p->P[i]<0) hm_printf(CHECK_OUT, " -");
        else hm_printf(CHECK_OUT, " %d",p->P[i]);
        m=max(m,p->H[i]);
      }

      hm_printf(CHECK_OUT, "\ndepth: %d",m);
      if(m==Q->G->n-1) hm_printf(CHECK_OUT, " (hamiltonian path!)");
      hm_printf(CHECK_OUT, "\n");
      if(Q->G->n>0) PrintDistribution(p->H,Q->G->n,-2,"- depth");

    }else if(p->CFC!=NULL){
      hm_printf(CHECK_OUT, "#CFCs: %d\n",p->ncfc);
    }

    free_param_dfs(p);
  }break;

  case CHECK_BELLMAN:{
    InitWeightsForCheck(Q);
    int u;
    double dk,sk,d,t,s=0;
    param_bellman *p=BellmanFord2(Q->G,CHECK.param.i[0],CHECK.param.i+1,NULL);
    if(p==NULL) FatalError(GGERR_INVALID_PARAMETER);
    hm_printf(CHECK_OUT, "sources:");
    for(int i=0;i<p->nsources;++i) hm_printf(CHECK_OUT, " %d", p->sources[i]);
    hm_printf(CHECK_OUT, "\n");
    int const nfigures=floor(log10(Q->G->n-1))+1;
    bool const stretches=Q->G->iwMode==IW_GEO && p->nsources==1;
    for(int k=0;k<Q->G->n;k++){
      if(p->dist[k]==HUGE_VAL) p->dist[k]=INFINITY; // p->dist[k]=inf
      hm_printf(CHECK_OUT, "dist[%*d]=%-15lf parent=%-*d",nfigures,k,p->dist[k],stretches?nfigures+5:0,p->parent[k]);
      if(stretches){ // compare à distance euclienne si distances géométriques
        dk=hypot(Q->G->pos[p->source].x-Q->G->pos[k].x,Q->G->pos[p->source].y-Q->G->pos[k].y);
        sk=(dk==0)? 1 : p->dist[k]/dk;
        if(sk>s) s=sk,u=k,d=dk; // vrai une fois car s=0 au départ
        hm_printf(CHECK_OUT, " stretch=%lf (=%lf/%lf)",sk,dk,p->dist[k]);
      }
      hm_printf(CHECK_OUT, "\n");
    }
    if(stretches){ // compare à distance euclienne si distances géométriques
      t=p->dist[u]; // ici stretch s = s(k->u) = d/t
      hm_printf(CHECK_OUT, "maximum stretch: %lf",s);
      if(d==0) hm_printf(CHECK_OUT, "\n"); else hm_printf(CHECK_OUT, " (=%lf/%lf)\n",t,d);
      hm_printf(CHECK_OUT, "maximum stretch pair: %d->%d\n",u,p->source);
      hm_printf(CHECK_OUT, "maximum stretch path: %d",u);
      u=p->parent[u];
      while(u>=0){
        hm_printf(CHECK_OUT, "->%d",u);
        u=p->parent[u];
      }
      hm_printf(CHECK_OUT, "\n");
    }
    free_param_bellman(p);
  }break;

  case CHECK_LEXBFS: {
    int * order = LexBFS(Q->G);
    PrintArray("visit order: ", Q->G->n, order);
    bool elimination = IsReversedEliminationOrder(Q->G, order);
    hm_printf(CHECK_OUT, "is reversed elimination order: %s\n", elimination ? "true (chordal graph)" : "false");
    free(order);
  } break;

  case CHECK_STRETCH: {
    if (Q->xy == NULL) {
      FatalError(GGERR_NOT_GEOMETRIC_GRAPH, GetCurInstrStr().s);
    }
    InitWeightsForCheck(Q);
    stretch_info_pair info=GetGraphStretch(Q->G);
    if(Q->G->n==0) hm_printf(CHECK_OUT, "maximum stretch: %lf (null graph)\n",info.max.s);
    else{
      char const * const names[]={"maximum", "minimum max."};
      for(int i=0;i<2;++i){
        stretch_info stch=((stretch_info*)&info)[i];
        hm_printf(CHECK_OUT, "%s stretch: %lf",names[i],stch.s);
        if(stch.d==0) hm_printf(CHECK_OUT, "\n"); else hm_printf(CHECK_OUT, " (=%lg/%lg)\n",stch.t,stch.d);
        hm_printf(CHECK_OUT, "%s stretch pair: %d->%d\n",names[i],stch.u,stch.v);
        int w;
        hm_printf(CHECK_OUT, "%s stretch path: %d",names[i],stch.T[w=0]);
        while(stch.T[++w]>=0) hm_printf(CHECK_OUT, "->%d",stch.T[w]);
        hm_printf(CHECK_OUT, "\n");
      }
    }
    free(info.max.T);
    free(info.min.T);
  } break;

  case CHECK_DEG: {
    int const verbose = CHECK.param.i[0],
      distribR = verbose >= 1 ? -1 : 10;
    hm_printf(CHECK_OUT, "#vertices: %d\n", Q->G->n);
    hm_printf(CHECK_OUT, "#edges: %ld\n", CountEdges(Q->G));
    if (Q->G->sym) {
      PrintDistribution(Q->G->d, Q->G->n, distribR, "- degree");
      if (verbose >= 2) {
        PrintArray("degree: ", Q->G->n, Q->G->d);
      }
    } else {
      PrintDistribution(Q->G->d, Q->G->n, distribR, "- out-degree");
      if (verbose >= 2) {
        PrintArray("out-degree: ", Q->G->n, Q->G->d);
      }
      NALLOC0(int, D, Q->G->n);
      for (int u = 0; u < Q->G->n; ++u) {
        for (int a = 0; a < Q->G->d[u]; ++a) {
          ++D[Q->G->L[u][a]];
        }
      }
      PrintDistribution(D, Q->G->n, distribR, "- in-degree");
      if (verbose >= 2) {
        PrintArray("in-degree: ", Q->G->n, D);
      }
      for (int u = 0; u < Q->G->n; ++u) {
        D[u] += Q->G->d[u];
      }
      PrintDistribution(D, Q->G->n, distribR, "- total degree");
      if (verbose >= 2) {
        PrintArray("total degree: ", Q->G->n, D);
      }
      free(D);
    }
  } break;

  case CHECK_DEGENERATE:{
    int k;
    int *T=Prune(Q->G,&k,false);
    hm_printf(CHECK_OUT, "Degenerate: %d\n",k);
    for(int i=0;i<Q->G->n;++i) hm_printf(CHECK_OUT, "%d ",T[i]);
    hm_printf(CHECK_OUT, "\n");
    free(T);
  }break;

  case CHECK_GCOLOR:{
    int *T=Prune(Q->G,NULL,false);
    int *C=GreedyColor(Q->G,T);
    hm_printf(CHECK_OUT, "#colors: %d\n",1+Q->G->int1);
    PrintMorphism("Coloring (node->color):\n",C,Q->G->n);
    free(C);
    free(T);
  }break;

  case CHECK_KCOLOR:{
    int k=CHECK.param.i[0];
    int *C=kColor(Q->G,k);
    if(C==NULL) hm_printf(CHECK_OUT, "There is no %d-coloration for this graph.\n",k);
    else{
      hm_printf(CHECK_OUT, "#colors: %d\n",1+Q->G->int1);
      PrintMorphism("Coloring (node->color):\n",C,Q->G->n);
      free(C);
    }
  }break;

  case CHECK_KCOLOR_SAT:
    kColorSat(CHECK_OUT,Q->G,CHECK.param.i[0]);
    break;

  case CHECK_KINDEP_SAT:
    kIndepSat(CHECK_OUT,Q->G,CHECK.param.i[0]);
    break;

  case CHECK_PS1:
  case CHECK_PS1b:
  case CHECK_PS1c:
  case CHECK_PS1x:{
    conflict c;
    ps1_options options={CHECK.mode-CHECK_PS1,.cfl=&c};
    if(CHECK.mode==CHECK_PS1x){
      options.xDataLen=CHECK.param.i[0];
      options.xData=CHECK.param.i+1;
    }
    path *P=new_path(Q->G,NULL,Q->G->n);
    bool v=PS1(Q->G,P,options);
    free_path(P);
    if(CHECK.mode!=CHECK_PS1){
      if(!v) PrintConflict(&c);
      free_conflict(&c);
    }
    hm_printf(CHECK_OUT, "#tests: %d\nPS1: %s\n",Q->G->int1,v?"yes (PS1 for sure)":"no (probably not PS1)");
  }break;

  case CHECK_TWDEG:{
    int k;
    int *T=Prune(Q->G,&k,false);
    hm_printf(CHECK_OUT, "treewidth <= %d\n",Treewidth(Q->G,false));
    hm_printf(CHECK_OUT, "treewidth >= %d\n",k);
    free(T);
  }break;

  case CHECK_TW:{
    int k=Treewidth(Q->G,true);
    hm_printf(CHECK_OUT, "#tests: %d\ntreewidth: %d\n",Q->G->int1,k);
  }break;

  case CHECK_VOLM: {
    InitWeightsForCheck(Q);
    int *M=GetGraphVolm(Q->G);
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
    hm_printf(CHECK_OUT, "- ball radius: %d\n",p->hmax);
    free_param_bfs(p);
    PrintDistribution(B,Q->G->n,10,"ball size");
    free(B);
  }break;

  case CHECK_PATHS:{ // sort tous les chemins de x à y
    path *P=new_path(Q->G,NULL,Q->G->n); // chemin vide d'au plus Q->G->n sommets
    hm_memcpy(P->P, CHECK.param.i, 2); // sommets début et fin
    if((P->P[0]<0)||(P->P[1]<0)||(P->P[0]>=Q->G->n)||(P->P[1]>=Q->G->n)) FatalError(GGERR_NONEXISTING_VERTEX);
    int u,v=NextPath(Q->G,P,-1); // initialise le premier chemin
    while(v){
      for(u=0;u<P->n;u++) hm_printf(CHECK_OUT, "%d ",P->P[u]);
      hm_printf(CHECK_OUT, "\n");
      v=NextPath(Q->G,P,0);
    }
    free_path(P);
  }break;

  case CHECK_EULERIAN:{
    int *path=EulerianTrailSym(Q->G);
    if(path==NULL){
      if(!Q->G->sym){
        hm_printf(CHECK_OUT, "-check eulerian is not implemented for directed graphs.\n");
      }else if(Q->G->n==0){
        hm_printf(CHECK_OUT, "The graph is the null graph.\n");
      }else{
        hm_printf(CHECK_OUT, "The graph does not have an Eulerian trail.\n");
      }
    }else{
      CountEdges(Q->G);
      PrintArray("eulerian trail: ", Q->G->m+1, path);
      free(path);
    }
  }break;

  case CHECK_ISO:{
    graph* H=GetCheckSecondGraph();
    int *P=Isomorphism(Q->G,H);
    hm_printf(CHECK_OUT, "#tests: %d\n",H->int1);
    if(P==NULL) hm_printf(CHECK_OUT, "Non-isomorphic.\n");
    else{
      PrintMorphism("Isomorphism G->H:\n",P,Q->G->n);
      free(P);
    }
    free_graph(H);
  }break;

  case CHECK_SUB:{
    graph* H=GetCheckSecondGraph();
    graph* S=Subgraph(Q->G,H);
    hm_printf(CHECK_OUT, "#tests: %d\n",H->int1);
    if(S==NULL) hm_printf(CHECK_OUT, "G is not a spanning subgraph of H.\n");
    else{
      hm_printf(CHECK_OUT, "Subgraph S of H isomorphic to G:\n");
      PrintGraph(CHECK_OUT, S);
      PrintMorphism("Isomorphism S->G:\n",S->pint1,S->n);
      free_graph(S);
    }
    free_graph(H);
  }break;

  case CHECK_ISUB:{
    graph* H=GetCheckSecondGraph();
    int *X=InducedSubgraph(H,Q->G);
    hm_printf(CHECK_OUT, "#tests: %d\n",Q->G->int1);
    if(X==NULL) hm_printf(CHECK_OUT, "H is not an induced subgraph of G.\n");
    else{
      int u;
      hm_printf(CHECK_OUT, "Vertices of the induced subgraph S:");
      for(u=0;u<H->n;u++) hm_printf(CHECK_OUT, " %d",X[u]);
      for(u=0;u<H->n;u++) Q->G->pint1[u]=X[u];
      PrintMorphism("\nIsomorphism H->S:\n",Q->G->pint1,H->n);
      free(X);
    }
    free_graph(H);
  }break;

  case CHECK_MINOR:{
    graph* H=GetCheckSecondGraph();
    int *C=Minor(H,Q->G);
    hm_printf(CHECK_OUT, "#tests: %d\n",H->int1);
    if(C==NULL) hm_printf(CHECK_OUT, "H is not a minor of G.\n");
    else{
      int c,u;
      hm_printf(CHECK_OUT, "Model of H in G:\n");
      for(c=0;c<H->n;c++){ // pour chaque couleur c
        hm_printf(CHECK_OUT, "%d -> {",c);
        for(u=0;u<Q->G->n;u++) // on affiche les sommets de la couleur c
          if(C[u]==c) hm_printf(CHECK_OUT, " %d",u);
        hm_printf(CHECK_OUT, " }\n");
      }
      free(C);
    }
    free_graph(H);
  }break;

  case CHECK_CLIQUE: {
    MakeGraphSym(Q->G);
    SortGraph(Q->G);
    hm_printf(CHECK_OUT, "All maximal cliques:\n");
    print_array_data printData = { .initialFmt = "- ", .finalFmt = " (%d vertices)" };
    MaximalCliques(Q->G, &PrintArrayCallback, &printData);
    hm_printf(CHECK_OUT, "%d in total\n", printData.n);
  } break;

  case CHECK_ASTAR:
    if (Q->G->pos == NULL) {
      FatalError(GGERR_NOT_GEOMETRIC_GRAPH, GetCurInstrStr().s);
    }
    FALLTHROUGH;
  case CHECK_DIJKSTRA: {
    InitWeightsForCheck(Q);
    int source = CHECK.param.i[0], dest = CHECK.param.i[1];
    param_astar * p = new_param_astar(Q->n, source, dest, CHECK.mode == CHECK_ASTAR ? heurist_astar : heurist_dijkstra);
    AStar(Q->G, p);
    if (p->done < 1) {
      hm_printf(CHECK_OUT, "no path from %d to %d\n", source, dest);
    } else {
      int * path = ParentsToPath(p->parent, dest);
      hm_printf(CHECK_OUT, "dist %d -> %d: %lf\n", source, dest, p->dist[dest]);
      hm_printf(CHECK_OUT, "path:");
      for (int i = 0; path[i] != dest; ++i) {
        hm_printf(CHECK_OUT, " %d", path[i]);
      }
      hm_printf(CHECK_OUT, " %d\n", dest);
      free(path);
    }
    hm_printf(CHECK_OUT, "%d visited vertices, %d visited edges\n", p->nvv, p->nve);
    free_param_astar(p);
  } break;

  case CHECK_ASTAR_EXT:
    if (Q->G->pos == NULL) {
      FatalError(GGERR_NOT_GEOMETRIC_GRAPH, GetCurInstrStr().s);
    }
    FALLTHROUGH;
  case CHECK_DIJKSTRA_EXT: {
    InitWeightsForCheck(Q);
    int nsources = CHECK.param.i[0], ndests = CHECK.param.i[1 + nsources], goal = CHECK.param.i[2 + nsources + ndests];
    param_astar * p = new_param_astar2(Q->n, nsources, CHECK.param.i + 1, ndests, CHECK.param.i + 2 + nsources,
      goal == 0 ? 1 : goal, CHECK.mode == CHECK_ASTAR_EXT ? heurist_astar : heurist_dijkstra);
    AStar(Q->G, p);
    hm_printf(CHECK_OUT, "reached %d/%d\n", p->done, goal);
    hm_printf(CHECK_OUT, "parent:");
    for (int i = 0; i < Q->n; ++i) {
      int par = p->parent[i];
      hm_printf(CHECK_OUT, par < 0 ? " -" : par == i ? " _" : " %d", par);
    }
    hm_printf(CHECK_OUT, "\ndist:");
    for (int i = 0; i < Q->n; ++i) {
      hm_printf(CHECK_OUT, isinf(p->dist[i]) ? " -" : " %lf", p->dist[i]);
    }
    hm_printf(CHECK_OUT, "\n%d visited vertices, %d visited edges\n", p->nvv, p->nve);
    free_param_astar(p);
  } break;

  case CHECK_MAX_FLOW: {
    InitWeightsForCheck(Q);
    int s = CHECK.param.i[0], t = CHECK.param.i[1];
    hm_printf(CHECK_OUT, "flow from %d to %d\n", s, t);
    double * * flow = MaxFlow(Q->G, s, t);
    for (int i = 0; i < Q->n; ++i) {
      for (int a = 0; a < Q->G->d[i]; ++a) {
        hm_printf(CHECK_OUT, "%3d -> %3d : %10lf / %10lf\n", i, Q->G->L[i][a], flow[i][a], Q->G->W[i][a]);
      }
    }
    double value = 0.;
    for (int a = 0; a < Q->G->d[s]; ++a) {
      value += flow[s][a];
    }
    hm_printf(CHECK_OUT, "flow value: %lf\n", value);
    FREE2(flow, Q->n);
  } break;

  case CHECK_INFO:{
    hm_printf(CHECK_OUT, "- command: "); PrintInvocationCmd(CHECK_OUT); hm_printf(CHECK_OUT, "\n");
    hm_printf(CHECK_OUT, "- main seed: %" PRIu64 "\n", FORMAT.mainSeed);
    hm_printf(CHECK_OUT, "- query seeds: "); PrintGraphName(CHECK_OUT, Q, true); hm_printf(CHECK_OUT, "\n");
    hm_printf(CHECK_OUT, "- time to generate or load the graph: %s\n",TopChrono(0));
    graph_info info=GraphMainInfo(Q->G);
    hm_printf(CHECK_OUT, "- time to traverse and sort the graph: %s\n",TopChrono(0));
    if(Q->G->n>0){
      char const * oldLoc=setlocale(LC_NUMERIC, "");
      hm_printf(CHECK_OUT, "- features:");
      QueryReinit(Q, NULL);
      Q->i = Q->j = 0;
      if (QueryCall(Q, ADJ) == 0) hm_printf(CHECK_OUT, " adj");
      if (QueryCall(Q, EDGE) == 0) hm_printf(CHECK_OUT, " edge");
      Q->i = Q->j = 0;
      if (QueryCall(Q, LIST) == 0) { free(Q->L); hm_printf(CHECK_OUT, " list"); }
      if (QueryCall(Q, NAME) == 0) hm_printf(CHECK_OUT, " name");
      hm_printf(CHECK_OUT, "\n");
      hm_printf(CHECK_OUT, "- simple and undirected: %s\n",info.simpleUndir?"yes":"no");
      hm_printf(CHECK_OUT, "- geometric (X,Y positions): %s\n",Q->G->pos!=NULL?"yes":"no");
      if (Q->G->W!=NULL) hm_printf(CHECK_OUT, "- edge weights: yes\n");
      hm_printf(CHECK_OUT, "- #nodes: %'d\n",Q->G->n);
      hm_printf(CHECK_OUT, "- #arcs: %'d\n",info.nbArcs);
      hm_printf(CHECK_OUT, "- #self-loops: %'d\n",info.nbLoops);
      hm_printf(CHECK_OUT, "- #multi-arcs: %'d\n",info.nbMulti);
      hm_printf(CHECK_OUT, "- #asymmetric relations: %'d\n",info.nbAsym);
      DEBUG({
        hm_printf(CHECK_OUT, "- #node IDs < 0: %'d\n",info.nbNegIds);
        hm_printf(CHECK_OUT, "- #node IDs ≥ n: %'d\n",info.nbOverIds);
      });
      hm_printf(CHECK_OUT, "- maximum degree: %'d\n",info.degMax);
      hm_printf(CHECK_OUT, "- minimum degree: %'d\n",info.degMin);
      hm_printf(CHECK_OUT, "- #isolated nodes: %'d\n",info.nbIsol);
      setlocale(LC_NUMERIC, oldLoc);
    }else hm_printf(CHECK_OUT, "- null graph\n");
    hm_printf(CHECK_OUT, "- memory space: %'ld bytes\n",SizeOfGraph(Q->G));
  }break;

  case CHECK_WEIGHTS: {
    InitWeightsForCheck(Q);
    for (int u = 0; u < Q->G->n; ++u) {
      for (int a = 0; a < Q->G->d[u]; ++a) {
        int v = Q->G->L[u][a];
        if (!Q->G->sym || u <= v) {
          hm_printf(CHECK_OUT, "%d%s%d: ", u, Q->G->sym ? "-" : "->", v);
          hm_printf(CHECK_OUT, CHECK.param.i[0] == 1 ? "%lf\n" : "%lg\n", Q->G->W[u][a]);
        }
      }
    }
  } break;

  #define RS_NI_FP "name-independent, fixed-port model"
  #define RS_L_FP  "labeled, fixed-port model"

  case CHECK_RS_CLUSTER:{
    RS_Start("cluster",RS_NI_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(sqrt((double)Q->G->n)); // ici k>=1, toujours
    if(k==-2) k=Q->G->n;
    hm_printf(CHECK_OUT, "- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // k=0: valeur impossible
      fixed_str kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    if(CHECK.rscen.variant!=0) hm_printf(CHECK_OUT, "- variant: %d\n",CHECK.rscen.variant);
    Bar();

    // construit, teste, puis libère les tables
    rs_cluster_tables *RT=rs_cluster(CHECK.rscen,Q->G,k); // construit
    routing_test(CHECK.rscen,Q->G,RT,rs_cluster_length,-1,NULL); // teste
    free_rs_cluster_tables(RT); // libère
  }break;

  case CHECK_RS_DCR:{
    RS_Start("dcr",RS_NI_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(Minimize(func1,&Q->G->n,1,Q->G->n,0)); // ici k>=1
    if(k==-2) k=Q->G->n;
    hm_printf(CHECK_OUT, "- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // il faut k>0
      fixed_str kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    if(CHECK.rscen.variant!=0) hm_printf(CHECK_OUT, "- variant: %d\n",CHECK.rscen.variant);
    Bar();

    // construit, teste, puis libère les tables
    rs_dcr_tables *RT=rs_dcr(CHECK.rscen,Q->G,k);
    routing_test(CHECK.rscen,Q->G,RT,rs_dcr_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_AGMNT:{
    RS_Start("agmnt",RS_NI_FP,Q->G,Q);

    // paramètre
    CHECK.rscen.variant |= 4; // bit-2 à 1 ssi AGMNT
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(Minimize(func1,&Q->G->n,1,Q->G->n,0)); // ici k>=1
    if(k==-2) k=Q->G->n;
    hm_printf(CHECK_OUT, "- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // il faut k>0
      fixed_str kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    Bar();

    // construit, teste, puis libère les tables
    rs_dcr_tables *RT=rs_dcr(CHECK.rscen,Q->G,k);
    routing_test(CHECK.rscen,Q->G,RT,rs_agmnt_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_TZRPLG:{
    RS_Start("tz rplg",RS_L_FP,Q->G,Q);

    // paramètre
    double t=CHECK.param.d[0]; // t=paramètre (exposant du RPLG)
    if(((CHECK.rscen.variant<2)&&(0<t)&&(t<2)) || // valeurs impossibles
        ((CHECK.rscen.variant==2)&&(t<1))) {
      fixed_str valsStr; sprintf(valsStr.s, "%d %lg", CHECK.rscen.variant, t);
      FatalErrorSeeHelp(GGERR_INVALID_VALUES_SEE_HELP, "v t", valsStr.s); // valeurs impossibles
    }
    hm_printf(CHECK_OUT, "- parameter: %lg\n",t);
    Bar();

    // construit, teste, puis libère les tables
    rs_tzrplg_tables *RT=rs_tzrplg(CHECK.rscen,Q->G,t);
    routing_test(CHECK.rscen,Q->G,RT,rs_tzrplg_length,-1,NULL); // routage
    free_rs_tzrplg_tables(RT); // libère les tables
  }break;

  case CHECK_RS_BC:{
    RS_Start("bc",RS_L_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    hm_printf(CHECK_OUT, "- parameter: %d\n",k); // ici k>=0, toujours
    if(k<0) { // k=0 est possible
      fixed_str kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    Bar();

    // construit, teste, puis libère les tables
    rs_bc_tables *RT=rs_bc(Q->G,k); // construit
    routing_test(CHECK.rscen,Q->G,RT,rs_bc_length,-1,RT->dist); // teste
    free_rs_bc_tables(RT); // libère les tables
  }break;

  case CHECK_RS_HDLBR:{
    RS_Start("hdlbr",RS_NI_FP,Q->G,Q);

    // paramètre
    int k=CHECK.param.i[0]; // k=paramètre
    if(k==-1) k=ceil(sqrt((double)Q->G->n)); // ici k>=1, toujours
    k=min(k,Q->G->n); // pas plus que le nombre de sommets
    hm_printf(CHECK_OUT, "- parameter: %d\n",k); // ici k>=1, toujours
    if(k<1) { // k<=0: valeur impossible
      fixed_str kStr; sprintf(kStr.s, "%d", k);
      FatalErrorSeeHelp(GGERR_INVALID_VALUE_SEE_HELP, "k", kStr.s);
    }
    Bar();

    // construit, teste, puis libère les tables
    rs_hdlbr_tables *RT=rs_hdlbr(CHECK.rscen,Q->G,k);
    routing_test(CHECK.rscen,Q->G,RT,rs_hdlbr_length,-1,NULL); // routage
    free_rs_hdlbr_tables(RT); // libère les tables
  }break;

  default: assert(false);
  }

  free_query(Q);

  free(CHECK.param.i);
  free(CHECK.param.d);
  free(CHECK.param.Q);

  CHECK = (check_info){}; // réinitialise les paramètres pour une éventuelle prochaine sollicitation
}
