#include "check.h"
#include "graph_adjacency.h"
#include "routing_schemes.h"
#include "graph_output.h"
#include "cli.h"


void Check(query const* Q)
{
  // Si on a SETT.check<>0 alors le graphe généré est dans GRAPH.GF

  int i,j,k;

  if(GRAPH.GF==NULL) FatalError(32); /* ne devrait jamais arriver */

  switch(SETT.check){

  case CHECK_MAINCC:{
    param_dfs *p=dfs(GRAPH.GF,SETT.cParam->i[0],NULL);
    int d0,d1,n,c;
    for(i=c=n=d0=d1=0;i<p->nc;i++){ /* détermine c=la plus grosse cc */
      /* d1-d0=nb de sommets de la cc numéro i */
      d1=(i+1<p->nc)? p->d[p->R[i+1]] : GRAPH.GF->n;
      if(d1-d0>n){ n=d1-d0; c=i; } /* n=nb de sommets de cc max */
      d0=d1;
    }
    c=p->C[p->R[c]]; /* c=couleur de la composante max */
    NALLOC(int,T,n); /* T=sommet de GRAPH.GF à garder */
    for(i=j=0;i<GRAPH.GF->n;i++) if(p->C[i]==c) T[j++]=i;
    free_param_dfs(p); /* p ne sert plus à rien */
    graph* C=ExtractSubgraph(GRAPH.GF,T,n,1); /* construit la cc max */
    free(T); /* T ne sert plus à rien */
    SETT.check=CHECK_OFF; /* pour ne pas restocker le graphe */
    PrintGraph(C);
    free_graph(C);
  }break;

  case CHECK_SUBDIV:{
    int n=SETT.cParam->i[0];
    if(n<0) n=-n*nb_edges(GRAPH.GF);
    graph* C=subdivision(GRAPH.GF,n,SETT.variant); // SETT.variant=0 par défaut
    SETT.check=CHECK_OFF; /* pour ne pas restocker le graphe */
    PrintGraph(C);
    free_graph(C);
  }break;

  case CHECK_BFS:{
    param_bfs *p=bfs(GRAPH.GF,SETT.cParam->i[0],NULL);
    int t,c;
    printf("root=%i\n",p->root);
    printf("rad[%i]=%i\n",p->root,p->radius);
    printf("cycle[%i]=%i%s\n",p->root,p->cycle,(p->cycle<0)?" (undefined)":"");
    printf("#vertices traversed=%i\n",p->n);
    printf("distance:\n");
    for(k=0;k<=p->radius;k++){
      printf(" d=%i:",k);
      for(c=t=0;t<GRAPH.GF->n;t++) if(p->D[t]==k){ c++; printf(" %i",t); }
      printf("  (×%i)\n",c);
    }
    printf("vertices not connected to the source:");
    for(t=c=0;t<GRAPH.GF->n;t++) if(p->D[t]<0) printf(" %i",t), c++;
    if(c==0) printf(" none\n");
    else printf("  (×%i)\n",c);
    printf("parent:");
    for(k=0;k<GRAPH.GF->n;k++) printf(" %i",p->P[k]);
    printf("\n");
    free_param_bfs(p);
  }break;

  case CHECK_DFS:
  case CHECK_NCC:{
    if(GRAPH.GF->n<=0) printf("Empty graph\n");
    int m,s=(SETT.check==CHECK_DFS)? SETT.cParam->i[0] : 0;
    if(SETT.check==CHECK_DFS) printf("source: %i\n",s);
    param_dfs *p=dfs(GRAPH.GF,s,NULL);
    printf("#component: %i%s\n",p->nc,(p->nc==1)?" (connected)":"");
    printf("#cut-vertex: %i%s\n",p->na,
           ((p->nc==1)&&(p->na==0)&&(GRAPH.GF->n>2))?" (biconnected)":"");
    if(p->nc>1) PrintDistribution(p->C,GRAPH.GF->n,-2,"- composant");
    if(SETT.check==CHECK_NCC) goto check_ncc;

    printf("root:");
    for(i=0;i<p->nc;i++) printf(" %i",p->R[i]);
    if(p->na) printf("\ncut-vertex:");
    for(i=0;i<GRAPH.GF->n;i++) if(p->A[i]) printf(" %i",i);
    if(p->nc>1){
      printf("\ncomponent:");
      for(i=0;i<GRAPH.GF->n;i++) printf(" %i",p->C[i]);
    }

    printf("\nparent:");
    for(i=m=0;i<GRAPH.GF->n;i++){
      if(p->P[i]<0) printf(" -");
      else printf(" %i",p->P[i]);
      m=max(m,p->H[i]); // max depth
    }

    printf("\ndepth: %i",m);
    if(m==GRAPH.GF->n-1) printf(" (hamiltonian path!)");
    printf("\n");
    PrintDistribution(p->H,GRAPH.GF->n,-2,"- depth");

    /*
    // détail des hauteurs
    int h,c;
    for(h=0;h<=m;h++){
      printf(" h=%i:",h);
      for(i=c=0;i<GRAPH.GF->n;i++) if(p->H[i]==h) printf(" %i",i), c++;
      printf("  (×%i)\n",c);
    }
    */

  check_ncc:
    free_param_dfs(p);
  }break;

  case CHECK_BELLMAN:{
    if(!InitWeights(GRAPH.GF,IWPOS)) FatalError(6);
    int u;
    double dk,sk,d,t,s=0;
    param_bellman *p=Bellman_Ford(GRAPH.GF,SETT.cParam->i[0],NULL);
    printf("source=%i\n",p->source);
    for(k=0;k<GRAPH.GF->n;k++){
      if(p->dist[k]==DBL_MAX) p->dist[k]=INFINITY; // p->dist[k]=inf
      printf("dist[%i]=%lf \tparent=%i",k,p->dist[k],p->parent[k]);
      if(SETT.pos){ // compare à distance euclienne si graphe géométrique
        dk=hypot(GRAPH.GF->xpos[p->source]-GRAPH.GF->xpos[k],GRAPH.GF->ypos[p->source]-GRAPH.GF->ypos[k]);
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
      printf("maximum stretch pair: %i->%i\n",u,p->source);
      printf("maximum stretch path: %i",u);
      u=p->parent[u];
      while(u>=0){
        printf("->%i",u);
        u=p->parent[u];
      }
    }
    printf("\n");
    free_param_bellman(p);
  }break;

  case CHECK_STRETCH:
    /* Les appels multiples à Bellman-Ford sont optimisés et
       nécessitent que les distances soient symétriques ce qui est
       le cas des graphes géométriques. Notamment, on calcule un DFS
       de façon à minimiser les distances entre le sommet visité au
       temps t et t+1. Le gain est d'environ 20% pour un graphe
       géométrique à n=2000. TODO: Il faudrait plutôt faire un
       premier BFS puis de transformer parent[] en un tableau
       order[] de visite grâce à MakeTree().

       Pour trouver un exemple de graphe (géométrique aléatoire) à n
       sommet dont le stretch maximum dépasse sm, on peut faire:

       n=20; sm=1.97; s=0; i=0; while [[ $(echo "$s <= $sm" | bc) -eq 1 ]]; do s=$(./gengraph dtheta $n 6 -format no -seed $i -check stretch | grep -e "maximum stretch:" | awk '{print $3}'); echo "n=$n, stretch=$s, seed=$i"; i=$((i+1)); done

    */
    if(!InitWeights(GRAPH.GF,IW_GEO)) FatalError(44);
    else{
      //TopChrono(0);
      int u,v,w,a,b,x,um,vm,z;
      double sv,sw,dw,dv,tv,t,d,s=0;
      double dm,tm,sm=-1;
      NALLOC(int,T,GRAPH.GF->n+1); // T[0..]=chemin du stretch_max (se termine par -1)
      NALLOC(int,C,GRAPH.GF->n+1); // C[0..]=chemin du stretch_max min (se termine par -1)
      param_bellman *p=new_param_bellman(GRAPH.GF->n); p->multiple=1; // pour appels multiples

      // pour le DFS
      param_dfs *q=dfs(GRAPH.GF,0,NULL); // DFS dans G depuis 0
      NALLOC(int,order,GRAPH.GF->n);
      for(u=0;u<GRAPH.GF->n;u++) order[q->d[u]]=u; // order[t]=u ssi dfs[u]=t
      free_param_dfs(q);

      for(z=0;z<GRAPH.GF->n;z++){ // pour tous les sommets dans l'ordre DFS
        v=order[z]; // pour toutes les sources v
        Bellman_Ford(GRAPH.GF,v,p);
        sv=0; // sv=stretch max pour la source v
        for(w=0;w<GRAPH.GF->n;w++){
          dw=hypot(GRAPH.GF->xpos[v]-GRAPH.GF->xpos[w],GRAPH.GF->ypos[v]-GRAPH.GF->ypos[w]);
          if(p->dist[w]==DBL_MAX) p->dist[w]=INFINITY; // p->dist[w]=inf
          sw=(dw==0)? 1 : p->dist[w]/dw; // sw=stretch(w,v)
          if(sw>sv) sv=sw,u=w,dv=dw; // vrai une fois car sv=0 au départ
        }
        tv=p->dist[u]; // ici stretch_max pour v: sv = sv(v->u) = dv/tv
        if(sv>s){ // on a trouvé un stretch supérieur -> recopie dans T
          s=sv,a=u,b=v,d=dv,t=tv; // ici s = s(a,b) = d/t
          T[w=0]=x=u; while(x>=0) T[++w]=x=p->parent[x]; // termine par -1
        }
        if((sm<0)||(sv<sm)){ // stretch_max minimum
          sm=sv,um=u,vm=v,dm=dv,tm=tv; // sm = sm(um->vm) = dm/tm
          C[w=0]=x=u; while(x>=0) C[++w]=x=p->parent[x]; // termine par -1
        }
      }
      free(order);
      //printf("%s\n",TopChrono(0));
      free_param_bellman(p);

      printf("maximum stretch: %lf",s);
      if(GRAPH.GF->n==0){ printf(" (empty graph)\n"); free(T); free(C); break; }
      if(d==0) printf("\n"); else printf(" (=%lf/%lf)\n",t,d);
      printf("maximum stretch pair: %i->%i\n",a,b);
      printf("maximum stretch path: %i",T[w=0]);
      while(T[++w]>=0) printf("->%i",T[w]);
      printf("\n");
      free(T);

      printf("minimum max. stretch: %lf",sm);
      if(dm==0) printf("\n"); else printf(" (=%lf/%lf)\n",tm,dm);
      printf("minimum max. stretch pair: %i->%i\n",um,vm);
      printf("minimum max. stretch path: %i",C[w=0]);
      while(C[++w]>=0) printf("->%i",C[w]);
      printf("\n");
      free(C);
    }
    break;

  case CHECK_DEG:
    printf("#edges: %i\n",nb_edges(GRAPH.GF));
    PrintDistribution(GRAPH.GF->d,GRAPH.GF->n,-1,"- degree");
    break;

  case CHECK_DEGENERATE:{
    int *T=Prune(GRAPH.GF,&k,0);
    printf("Degenerate: %i\n",k);
    for(k=0;k<GRAPH.GF->n;k++) printf("%i ",T[k]);
    printf("\n");
    free(T);
  }break;

  case CHECK_PRUNE:{
    k=SETT.cParam->i[0];
    int *T=Prune(GRAPH.GF,&k,1); // T[0..k[ = liste des sommets à supprimer
    graph *S=ExtractSubgraph(GRAPH.GF,T,k,0);
    PrintGraph(S); // affiche le sous-graphe
    free_graph(S);
    free(T);
  }break;

  case CHECK_GCOLOR:{
    int *T=Prune(GRAPH.GF,NULL,0);
    int *C=GreedyColor(GRAPH.GF,T);
    printf("#colors: %i\n",1+GRAPH.GF->int1);
    PrintMorphism("Coloring (node->color):\n",C,GRAPH.GF->n);
    free(C);
    free(T);
  }break;

  case CHECK_KCOLOR:{
    int k=SETT.cParam->i[0];
    int *C=kColor(GRAPH.GF,k);
    if(C==NULL) printf("There is no %i-coloration for this graph.\n",k);
    else{
      printf("#colors: %i\n",1+GRAPH.GF->int1);
      PrintMorphism("Coloring (node->color):\n",C,GRAPH.GF->n);
      free(C);
    }
  }break;

  case CHECK_KCOLORSAT:
    kColorSat(GRAPH.GF,SETT.cParam->i[0]);
    break;

  case CHECK_KINDEPSAT:
    kIndepSat(GRAPH.GF,SETT.cParam->i[0]);
    break;

  case CHECK_PS1:  k=0; goto check_ps;
  case CHECK_PS1b: k=1; goto check_ps;
  case CHECK_PS1c: k=2; goto check_ps;
  case CHECK_PS1x: k=3;
  check_ps:;
    path *P=new_path(GRAPH.GF,NULL,GRAPH.GF->n);
    int v=PS1(GRAPH.GF,P,k);
    printf("#tests: %i\nPS1: %s\n",GRAPH.GF->int1,v?"yes (PS1 for sure)":"no (probably not PS1)");
    free_path(P);
    break;

  case CHECK_TWDEG:{
    int *T=Prune(GRAPH.GF,&k,0);
    printf("treewidth <= %i\n",Treewidth(GRAPH.GF,0));
    printf("treewidth >= %i\n",k);
    free(T);
  }break;

  case CHECK_TW:
    k=Treewidth(GRAPH.GF,1);
    printf("#tests: %i\ntreewidth: %i\n",GRAPH.GF->int1,k);
    break;

  case CHECK_DIAMETER:{
    param_bfs *p;
    int u,x=-1;
    for(u=0;u<GRAPH.GF->n;u++){
      p=bfs(GRAPH.GF,u,NULL);
      if(p->n<GRAPH.GF->n) break; /* non connexe */
      x=max(x,p->radius);
    }
    free_param_bfs(p);
    printf("diameter: ");
    if(x<0) printf("%s","+∞");
    else printf("%i",x);
    printf("\n");
  }break;

  case CHECK_VOLM:{
    // on supprime tous les arcs décroissant
    // on aurait pu ensuite faire un simple DFS
    param_bellman *p=new_param_bellman(GRAPH.GF->n);
    if(!InitWeights(GRAPH.GF,IWPOS)) FatalError(6);
    HalfGraph(GRAPH.GF,1); // u->v avec u<v, attention! GRAPH.GF est modifié
    NALLOC(int,M,GRAPH.GF->n); // M[u]=volume monotone de u
    int u,v;
    for(u=0;u<GRAPH.GF->n;u++){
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

  case CHECK_RADIUS:{
    param_bfs *p=new_param_bfs();
    int u,x=GRAPH.GF->n-1;
    p->clean=1;
    for(u=0;u<GRAPH.GF->n;u++){
      bfs(GRAPH.GF,u,p);
      if(p->n<GRAPH.GF->n){ x=-1; break; } /* non connexe */
      x=min(x,p->radius);
    }
    free_param_bfs(p);
    printf("radius: ");
    if(x<0) printf("%s","+∞");
    else printf("%i",x);
    printf("\n");
  }break;

  case CHECK_BALL:{
    param_bfs *p=new_param_bfs();
    p->hmax=SETT.cParam->i[0];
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

  case CHECK_GIRTH:{
    param_bfs *p=new_param_bfs();
    int u,x=1+GRAPH.GF->n;
    p->clean=1;
    for(u=0;u<GRAPH.GF->n;u++){
      bfs(GRAPH.GF,u,p);
      if(p->cycle>0) x=min(x,p->cycle);
    }
    free_param_bfs(p);
    if(x>GRAPH.GF->n) x=-1;
    printf("girth: %i%s\n",x,(x<0)?" (undefined)":"");
  }break;

  case CHECK_PATHS:{ /*  sort tous les chemins de x à y */
    path *P=new_path(GRAPH.GF,NULL,GRAPH.GF->n); /* chemin vide d'au plus GRAPH.GF->n sommets */
    P->P[0]=SETT.cParam->i[0]; /* sommet début */
    P->P[1]=SETT.cParam->i[1]; /* sommet fin */
    if((P->P[0]<0)||(P->P[1]<0)||(P->P[0]>=GRAPH.GF->n)||(P->P[1]>=GRAPH.GF->n)) FatalError(37);
    int u,v=NextPath(GRAPH.GF,P,-1); /* initialise le premier chemin */
    while(v){
      for(u=0;u<P->n;u++) printf("%i ",P->P[u]);
      printf("\n");
      v=NextPath(GRAPH.GF,P,0);
    }
    free_path(P);
  }break;

  case CHECK_ISO:{
    cstring s=CLI.argv[SETT.cParam->i[0]];
    graph* H=File2Graph(s,34);
    int *P=Isomorphism(GRAPH.GF,H);
    printf("H: %s\n#tests: %i\n",s,H->int1);
    if(P==NULL) printf("Non-isomorphic.\n");
    else{
      PrintMorphism("Isomorphism G->H:\n",P,GRAPH.GF->n);
      free(P);
    }
    free_graph(H);
  }break;

  case CHECK_SUB:{
    cstring s=CLI.argv[SETT.cParam->i[0]];
    graph* H=File2Graph(s,34);
    graph* S=Subgraph(GRAPH.GF,H);
    printf("H: %s\n#tests: %i\n",s,H->int1);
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
    cstring s=CLI.argv[SETT.cParam->i[0]];
    graph* H=File2Graph(s,34);
    int *X=InducedSubgraph(H,GRAPH.GF);
    printf("H: %s\n#tests: %i\n",s,GRAPH.GF->int1);
    if(X==NULL) printf("H is not an induced subgraph of G.\n");
    else{
      int u;
      printf("Vertices of the induced subgraph S:");
      for(u=0;u<H->n;u++) printf(" %i",X[u]);
      for(u=0;u<H->n;u++) GRAPH.GF->pint1[u]=X[u];
      PrintMorphism("\nIsomorphism H->S:\n",GRAPH.GF->pint1,H->n);
      free(X);
    }
    free_graph(H);
    }break;

  case CHECK_MINOR:{
    cstring s=CLI.argv[SETT.cParam->i[0]];
    graph* H=File2Graph(s,34);
    int *C=Minor(H,GRAPH.GF);
    printf("H: %s\n#tests: %i\n",s,H->int1);
    if(C==NULL) printf("H is not a minor of G.\n");
    else{
      int c,u;
      printf("Model of H in G:\n");
      for(c=0;c<H->n;c++){ /* pour chaque couleur c */
        printf("%i -> {",c);
        for(u=0;u<GRAPH.GF->n;u++) /* on affiche les sommets de la couleur c */
          if(C[u]==c) printf(" %i",u);
        printf(" }\n");
      }
      free(C);
    }
    free_graph(H);
    }break;

  case CHECK_INFO:{
    printf("- command: %s\n",MakeCMD(0,CLI.argc).s);
    printf("- seed: %u\n",SETT.seed);
    printf("- time to generate or load the graph: %s\n",TopChrono(0));
    int *R=SortGraph(GRAPH.GF,1);
    printf("- time to traverse and sort the graph: %s\n",TopChrono(0));
    if(R){
      printf("- simple and undirected: %s\n",R[6]?"yes":"no");
      printf("- geometric (X,Y positions): %s\n",GRAPH.GF->xpos?"yes":"no");
      printf("- edge-weights: %s\n",GRAPH.GF->W?"yes":"no");
      printf("- #nodes: %s\n",millier(GRAPH.GF->n));
      printf("- #arcs: %s\n",millier(R[2]));
      printf("- #self-loops: %s\n",millier(R[0]));
      printf("- #multi-arcs: %s\n",millier(R[1]));
      printf("- #asymmetric relations: %s\n",millier(R[3]));
      printf("- #node IDs < 0: %s\n",millier(R[4]));
      printf("- #node IDs ≥ n: %s\n",millier(R[5]));
      printf("- maximum degree: %s\n",millier(R[7]));
      printf("- minimum degree: %s\n",millier(R[8]));
      printf("- #isolated nodes: %s\n",millier(R[9]));
    }else printf("- empty graph\n");
    printf("- memory space: %s bytes\n",millier(SizeOfGraph(GRAPH.GF)));
  }break;

  case CHECK_SIMPLIFY:{
    int u,v,d,i;
    SortGraph(GRAPH.GF,0);
    for(u=0;u<GRAPH.GF->n;u++){
      d=GRAPH.GF->d[u];
      for(i=0;i<d;i++){
        v=GRAPH.GF->L[u][i];
        if(((v>u)||((Q->loop)&&(v==u)))&&
           ((i==0)||(v!=GRAPH.GF->L[u][i-1]))) printf("%i-%i\n",u,v);
      }
    }
    }break;

  #define RS_NI_FP "name-independent, fixed-port model"
  #define RS_L_FP  "labeled, fixed-port model"

  case CHECK_RS_CLUSTER:
    RS_Start("cluster",RS_NI_FP,GRAPH.GF);

    /* paramètre */
    k=SETT.cParam->i[0]; /* k=paramètre */
    if(k==-1) k=ceil(sqrt((double)GRAPH.GF->n)); /* ici k>=1, toujours */
    if(k==-2) k=GRAPH.GF->n;
    printf("- parameter: %i\n",k); /* ici k>=1, toujours */
    if(k<1) FatalError(6); /* k=0: valeur impossible */
    if(SETT.variant) printf("- variant: %i\n",SETT.variant);
    BAR();

    /* construit, teste, puis libère les tables */
    rs_cluster_tables *RT=rs_cluster(GRAPH.GF,k); /* construit */
    routing_test(GRAPH.GF,RT,(rt_length)rs_cluster_length,-1,NULL); /* teste */
    free_rs_cluster_tables(RT); /* libère */
    break;

  case CHECK_RS_DCR:{
    RS_Start("dcr",RS_NI_FP,GRAPH.GF);

    /* paramètre */
    k=SETT.cParam->i[0]; /* k=paramètre */
    if(k==-1) k=ceil(Minimize(func1,&GRAPH.GF->n,1,GRAPH.GF->n,0)); /* ici k>=1 */
    if(k==-2) k=GRAPH.GF->n;
    printf("- parameter: %i\n",k); /* ici k>=1, toujours */
    if(k<1) FatalError(6); /* il faut k>0 */
    if(SETT.variant) printf("- variant: %i\n",SETT.variant);
    BAR();

    /* construit, teste, puis libère les tables */
    rs_dcr_tables *RT=rs_dcr(GRAPH.GF,k);
    routing_test(GRAPH.GF,RT,(rt_length)rs_dcr_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_AGMNT:{
    RS_Start("agmnt",RS_NI_FP,GRAPH.GF);

    /* paramètre */
    SETT.variant |= 4; // bit-2 a 1 ssi AGMNT
    k=SETT.cParam->i[0]; /* k=paramètre */
    if(k==-1) k=ceil(Minimize(func1,&GRAPH.GF->n,1,GRAPH.GF->n,0)); /* ici k>=1 */
    if(k==-2) k=GRAPH.GF->n;
    printf("- parameter: %i\n",k); /* ici k>=1, toujours */
    if(k<1) FatalError(6); /* il faut k>0 */
    BAR();

    /* construit, teste, puis libère les tables */
    rs_dcr_tables *RT=rs_dcr(GRAPH.GF,k);
    routing_test(GRAPH.GF,RT,(rt_length)rs_agmnt_length,-1,RT->dist);
    free_rs_dcr_tables(RT);
  }break;

  case CHECK_RS_TZRPLG:{
    RS_Start("tz rplg",RS_L_FP,GRAPH.GF);

    /* paramètre */
    double t=SETT.cParam->d[0]; /* t=paramètre (exposant du RPLG) */
    if((SETT.variant<2)&&(0<t)&&(t<2)) FatalError(6); /* valeurs impossibles */
    if((SETT.variant==2)&&(t<1)) FatalError(6); /* valeurs impossibles */
    printf("- parameter: %g\n",t);
    BAR();

    /* construit, teste, puis libère les tables */
    rs_tzrplg_tables *RT=rs_tzrplg(GRAPH.GF,t);
    routing_test(GRAPH.GF,RT,(rt_length)rs_tzrplg_length,-1,NULL); /* routage */
    free_rs_tzrplg_tables(RT); /* libère les tables */
  }break;

  case CHECK_RS_BC:{
    RS_Start("bc",RS_L_FP,GRAPH.GF);

    /* paramètre */
    k=SETT.cParam->i[0]; /* k=paramètre */
    printf("- parameter: %i\n",k); /* ici k>=0, toujours */
    if(k<0) FatalError(6); /* k=0 est possible */
    BAR();

    /* construit, teste, puis libère les tables */
    rs_bc_tables *RT=rs_bc(GRAPH.GF,k); /* construit */
    routing_test(GRAPH.GF,RT,(rt_length)rs_bc_length,-1,RT->dist); /* teste */
    free_rs_bc_tables(RT); /* libère les tables */
  }break;

  case CHECK_RS_HDLBR:{
    RS_Start("hdlbr",RS_NI_FP,GRAPH.GF);

    /* paramètre */
    k=SETT.cParam->i[0]; /* k=paramètre */
    if(k==-1) k=ceil(sqrt((double)GRAPH.GF->n)); /* ici k>=1, toujours */
    k=min(k,GRAPH.GF->n); /* pas plus que le nombre de sommets */
    printf("- parameter: %i\n",k); /* ici k>=1, toujours */
    if(k<=0) FatalError(6); /* k<=0: valeur impossible */
    BAR();

    /* construit, teste, puis libère les tables */
    rs_hdlbr_tables *RT=rs_hdlbr(GRAPH.GF,k);
    routing_test(GRAPH.GF,RT,(rt_length)rs_hdlbr_length,-1,NULL); /* routage */
    free_rs_hdlbr_tables(RT); /* libère les tables */
  }break;

  default: if(SETT.check==CHECK_ON) break;
    FatalError(47); // on ne devrait jamais avoir cette erreur
  }// fin du switch(SETT.check)

  free(SETT.cParam),SETT.cParam=NULL; /* supprime les paramètres pour SETT.check */
  free(SETT.fParam),SETT.fParam=NULL; /* supprime les paramètres pour FILTER */
  if(GRAPH.GF!=Q->G) free_graph(GRAPH.GF),GRAPH.GF=NULL; /* supprime le graphe (évite le double-free) */
}
