#include "format.h"
#include "graph_adjacency.h"
#include "color.h"

#include <sys/wait.h>
#include <unistd.h>


#define VSIZEK 5.5 // rapport entre taille max et min des sommets (-vsize)


static struct pipe_info { // pour réinitialiser la sortie standard après mise en place de tube
  int oldStdout;
  pid_t childPid;
  cstring program;
} pipeInfo;

static void PipeDot(void)
/*
  Redirige la sortie vers dot pour l'option "-format dot-<type>".
  Utilise la commande : dot.
  Renvoie le numéro d'un descripteur de fichier qui est une copie de
  l'ancienne sortie standard, pour que celle-ci puisse être restaurée.
*/
{
  int pipeFd[2];
  pipe(pipeFd);
  pid_t childPid = fork();
  if (childPid < 0) {
    FatalError(GGERR_CANNOT_FORK_PROCESS, "dot");
  } else if (childPid > 0) {
    // processus père
    fflush(stdout);
    int oldStdout = dup(STDOUT_FILENO);
    dup2(pipeFd[1], STDOUT_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    pipeInfo = (struct pipe_info){ oldStdout, childPid, "dot" };
  } else {
    // processus fils
    dup2(pipeFd[0], STDIN_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    execlp("dot", "dot", "-T", VIEW.dot.format, "-K", VIEW.dot.filter, NULL);
    execl("dot", "dot", "-T", VIEW.dot.format, "-K", VIEW.dot.filter, NULL);
    // si on arrive ici, c'est que dot n'a pas pu être exécuté
    FatalError(GGERR_CANNOT_LAUNCH_PROGRAM, "dot");
  }
}

static void ClosePipe(void)
{
  fflush(stdout);
  dup2(pipeInfo.oldStdout, STDOUT_FILENO); // ferme la redirection et reprend l'ancien stdout
  close(pipeInfo.oldStdout);
  int wstatus;
  waitpid(pipeInfo.childPid, &wstatus, 0); // attend la fin du processus enfant (utile surtout pour -visu)
  if (wstatus != 0) FatalError(GGERR_PROCESS_RETURN_CODE, pipeInfo.program, wstatus); // erreur du processus enfant
}


void OutDotInit(query* Q)
{
  if (VIEW.dot.format!=NULL) PipeDot();
  if(SETT.header) Header(HEADER_BASE);
  printf("%sgraph {\n",(Q->directed)?"di":"");
  if(VIEW.caption){
    printf("\tgraph [label=\"%s\"];\n",VIEW.caption);
    free(VIEW.caption);
    VIEW.caption=NULL;
  }
  if(VIEW.dot.scale){ // si "auto" on calcule une échelle en fontion de √n ou des BB
    int b=(streq(VIEW.dot.scale,"auto")); // =1 ssi on fait un alloc()
    cstring dotscale = VIEW.dot.scale;
    string dotscale_buf;
    if(b){
      ALLOC(dotscale_buf,20); // alloue de la place pour écrire le facteur
      if(SETT.pos) sprintf(dotscale_buf,"%g",1.0/(1+fmax(SETT.xMax-SETT.xMin,SETT.yMax-SETT.yMin)));
      else sprintf(dotscale_buf,"%g",1.0/(1+(int)(sqrt(Q->n))));
      dotscale = dotscale_buf;
    }
    printf("\tgraph [scale=\"%s\"];\n",dotscale);
    if(b){ free(dotscale_buf); VIEW.dot.scale=NULL; }
  }
  if(SETT.vColor&VCOLOR_LIST){
    printf("\tgraph [layout=nop, splines=line];\n");
    printf("\tnode [height=1.0, width=0.4, style=filled, shape=rectangle];\n");
    return;
  }
  if(SETT.pos){
    double w=PosAspect(Q);
    // layout=nop: pour dire à dot de ne pas re-calculer les positions
    printf("\tgraph [layout=nop, splines=line, bb=\"%.2lf,%.2lf,%.2lf,%.2lf\"];\n",
           w*SETT.xMin-2*VSIZEK*VIEW.vSizeXY,w*SETT.yMin-2*VSIZEK*VIEW.vSizeXY,
           w*SETT.xMax+2*VSIZEK*VIEW.vSizeXY,w*SETT.yMax+2*VSIZEK*VIEW.vSizeXY);
    // si on ne met pas le "2*" on a des sommets tronqués ...

    /* affiche éventuellement une sous-grille carrée, avant le
       graphe pour qu'elle apparaisse en arrière-plan. Le nombre
       de points vaut SETT.XYgrid, Q->n ou sqrt(Q->n) */
    int z=Q->n; // 1er sommet disponible après ceux de G
    if(SETT.XYgrid<0) SETT.XYgrid=(SETT.XYtype==XY_PERM)? Q->n : 1+(int)(sqrt(Q->n));
    if(SETT.XYgrid>1){ // il faut au moins deux lignes et colonnes
      printf("\n\tsubgraph {\n");
      printf("\t\tnode [label=\"\", height=0, width=0, shape=point, style=invis];\n");
      printf("\t\tedge [color=gray, penwidth=0.6];");
      double const rx=(double)(SETT.xMax-SETT.xMin)/(SETT.XYgrid-1); // pas de la grille en X
      double const ry=(double)(SETT.yMax-SETT.yMin)/(SETT.XYgrid-1); // pas de la grille en Y
      for(int y=0;y<SETT.XYgrid;y++){
        for(int x=0;x<SETT.XYgrid;x++){
          /* affiche le sommet courant (x,y) ainsi que deux
             arêtes incidentes vers les voisins (x+1,y) et
             (x,y+1), s'ils existent */
          printf("\n\t\t%d [pos=\"%lf,%lf\"];",z,
                 w*(SETT.xMin+(double)x*rx),
                 w*(SETT.yMin+(double)y*ry));
          if(x+1<SETT.XYgrid) printf("\t%d--%d;",z,z+1); // arête vers (x+1,y)
          if(y+1<SETT.XYgrid) printf("\t%d--%d;",z,z+SETT.XYgrid); // arête vers (x,y+1)
          z++; // prochain sommet
        }
      }
      printf("\n\t}\n\n");
    }
    if(SETT.XYzero){ // ajoute l'origine (0,0)
      printf("%s\tsubgraph {\n",(SETT.XYgrid>1)?"":"\n");
      printf("\t\tzero [label=\"\", pos=\"0,0\", shape=circle, ");
      printf("height=0.1, width=0.1, color=red, fixedsize=true];\n");
      printf("\n\t}\n\n");
    }
    if(SETT.XYborder){ // ajoute un bord
      cstring s="rectangle";
      if((SETT.XYtype=XY_DISK)||(SETT.XYtype==XY_CIRCLE)||(SETT.XYtype==XY_HYPER)) s="circle";
      printf("%s\tsubgraph {\n",(SETT.XYgrid>1)||(SETT.XYzero)?"":"\n");
      printf("\t\tbord [label=\"\", pos=\"0,0\", shape=%s,",s);
      printf(" height=1.0, width=1.0, color=blue, fixedsize=true];\n");
      printf("\n\t}\n\n");
    }
  }
  printf("\tnode [");
  if(SETT.label<=0) printf("label=\"\", shape=point, "); // sans label centré
  double w=SETT.pos?VIEW.vSizeStd:VIEW.vSizeXY; // taille des sommets
  printf("height=%.2lf, width=%.2lf];\n",w,w);
  if(streq(VIEW.dot.filter,"neato")) printf("\tedge [len=%.2lf];\n",VIEW.eLen);
  if(VIEW.dot.dirtype) printf("\tedge [dir=%s];\n",VIEW.dot.dirtype);
  OUT.sep1=";";
  OUT.sep2="; ";
  OUT.sepe=(Q->directed)?"->":"--";
  if(VIEW.dot.attr) printf("\n// -dot attr\n%s\n\n",VIEW.dot.attr);
}


void OutDotEnd(query* Q)
{
  if((SETT.vColor&VCOLOR_LIST)==0){ // court-circuite l'affichage du graphe si "-vcolor list"
    if(OUT.cpt>0) printf("%s\n",OUT.sep1); // newline si fini avant la fin de ligne

    if(SETT.pos || SETT.label!=0){ // affiche les labels des sommets
      // NB: si SETT.pos=1, alors Q->pos existe forcément
      double w=PosAspect(Q);
      printf("\n");
      bool useName = abs(SETT.label) == 1 || (abs(SETT.label == 3) && SETT.pos);
      for(int y=0;y<GRAPH.NF;y++){
        int x=GRAPH.VF[y]; // le sommet x existe
        printf("%d [",GRAPH.V[x]);
        if(SETT.pos) printf("pos=\"%lf,%lf\"",w*Q->pos[x].x,w*Q->pos[x].y);
        if(SETT.pos && SETT.label!=0) printf(", ");
        if(SETT.label!=0){
          printf("%slabel=\"%s\"", (SETT.label<0)? "x": "", useName? VertexName(Q,x,true) : "\\N");
        }
        printf("];\n");
      }
      if (SETT.label!=0){
        for(int y=0;y<GRAPH.NEXTRA;y++){
          int x=y+GRAPH.NF;
          printf("%d [%slabel=\"%s\"];\n",x+SETT.shift, (SETT.label<0)? "x": "", useName? VertexName(Q,x,true) : "\\N");
        }
      }
    }

    if(SETT.vSize&&(GRAPH.NF>0)){ // taille en fonction du degré
      double alpha,smin;
      struct deg_info info=ScanINC();
      smin=SETT.pos?VIEW.vSizeStd:VIEW.vSizeXY;
      alpha=(info.maxDeg==info.minDeg)? 0 : smin*(VSIZEK-1)/(double)(info.maxDeg-info.minDeg);
      printf("\n");
      for(int y=0;y<GRAPH.NF;y++){
        int x=GRAPH.VF[y]; // le sommet x existe
        double w=smin + alpha*(GRAPH.INC[x]-info.minDeg);
        printf("%d [height=%.2lf, width=%.2lf];\n",GRAPH.V[x],w,w);
      }
    }
  }

  if(SETT.vColor!=0 && GRAPH.NF>0){ // couleur des sommets
    color c={0,0,0},*P; // couleur noire par défaut
    int *D;

    if(SETT.vColor&VCOLOR_PAL){ // option "pal" on initialise la COLOR.palette
      COLOR.npal=strlen(COLOR.paramPal);
      if(COLOR.npal==1) { // COLOR.paramPal="x" alors COLOR.paramPal="xx"
        COLOR.paramPal[1]=COLOR.paramPal[0];
        COLOR.paramPal[COLOR.npal=2]='\0';
      }
      ALLOC(COLOR.palette,COLOR.npal); // COLOR.palette = tableau de COLOR.npal "color"
      int z=0;
      for(int y=0;y<COLOR.npal;y++){ // z=prochaine entrée libre dans COLOR.palette
        int x=(int)(strchr(COLOR.chars,COLOR.paramPal[y])-COLOR.chars); // x=index de la couleur
        x/=sizeof(*COLOR.chars); // normalement inutile
        if((0<=x)&&(x<COLOR.nb)) COLOR.palette[z++]=COLOR.rgb[x]; // on a trouvé la couleur
      }
      if(z<2){ COLOR.palette[0]=COLOR.palette[1]=c; z=2; } // si pas trouvé au moins 2 couleurs
      COLOR.npal=z; // COLOR.npal=nb de couleurs trouvées
    }

    if(SETT.vColor&VCOLOR_FUNCS || SETT.vColor&VCOLOR_LIST){ // fonction de couleur: 1,2,3,4,5 ou "-vcolor list"
      int y;
      switch(SETT.vColor&VCOLOR_FUNCS){
      case VCOLOR_DEGM:{
        int *T=Prune(GRAPH.GF,NULL,0);
        D=GreedyColor(GRAPH.GF,T); // calcule les couleurs selon l'ordre T
        y=1+GRAPH.GF->int1; // y=nb de couleurs
        free(T); // on n'a plus besoin de T
      } break;
      case VCOLOR_RANDG:{
        NALLOCZ(int,T,GRAPH.NF,_i);
        Permute(T,GRAPH.NF); // T=permutation aléatoire
        D=GreedyColor(GRAPH.GF,T); // calcule les couleurs selon l'ordre T
        y=1+GRAPH.GF->int1; // y=nb de couleurs
        free(T); // on n'a plus besoin de T
      } break;
      case VCOLOR_KCOLOR:{
        y=COLOR.paramK; // y=nb de couleurs
        D=kColor(GRAPH.GF,y);
        if(D==NULL){ ALLOCZ(D,GRAPH.NF,0); y=1; } // pas trouvé -> une seule couleur
      } break;
      default:{ // si 1="deg" ou 2="degr", ou 10="list" et aucune fonction
        struct deg_info info=ScanINC();
        y=info.maxDeg-info.minDeg+1; // y=nb a priori de couleurs nécessaires
        ALLOCZ(D,GRAPH.NF,GRAPH.INC[GRAPH.VF[_i]]-info.minDeg);
        if((SETT.vColor&VCOLOR_FUNCS)==VCOLOR_DEGR){
          int *R=SortInt(D,NULL,Q->n,0,&y,SORT_INC_RANK);
          // après SortInt(), y=nb de degré différents
          free(D);
          D=R; // on substitue R à D
        }
      }
      }
      // ici D[x]=indice de la couleur du sommet x, et y=nb de couleurs
      P=GradColor(COLOR.palette,COLOR.npal,y); // calcule une palette P de y couleurs. NB: ici COLOR.npal>1
      printf("\n");
      if(SETT.vColor&VCOLOR_LIST){
        for(int x=0;x<y;x++){
          c=P[x];
          int z=0;
          for(z=0;z<COLOR.nb;z++) // on cherche c dans COLOR.rgb
            if(memcmp(&COLOR.rgb[z], &c, sizeof(c)) == 0) break;
          printf("\t%d [pos=\"%d,0\", color=\"#%.02x%.02x%.02x\", label=\"%c\", fontcolor=%s];\n",
                 x,10+28*x,c.r,c.g,c.b,(z<COLOR.nb)?COLOR.chars[z]:' ',
                 (c.r+c.g+c.b<150)?"white":"black");
        }
      }else{ // si pas "-vcolor list"
        for(int x=0;x<GRAPH.NF;x++){
          c=P[D[x]]; // c=couleur du degré (ou du rang) de x
          printf("%d [style=filled, fillcolor=\"#%02x%02x%02x\"];\n",GRAPH.V[GRAPH.VF[x]],c.r,c.g,c.b);
        }
      }

      free(D);
      free(P);
    }

    if(SETT.vColor&VCOLOR_PAL){
      free(COLOR.palette); // la COLOR.palette ne sert plus à rien
      COLOR.palette=COLOR.rgb; // remet à la valeur par défaut, au cas où
      COLOR.npal=COLOR.nb; // taille de la palette par défaut
    }
  }

  printf("}\n");
  if(SETT.header) Header(HEADER_EDGES); // affiche les arêtes
  if (VIEW.dot.format!=NULL) ClosePipe();
}
