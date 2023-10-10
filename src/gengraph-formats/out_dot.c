#include "internal.h"
#include "color.h"
#include <gengraph/xy.h>
#include <gengraph-cli/settings.h>

#include <sys/wait.h>
#include <unistd.h>


#define C32 32
/* Coefficient par lequel sont multipliées les coordonnées des points
   dans le cas des graphes géométriques et le format DOT. Plus la
   valeur est élevée, plus les sommets paraissent petits et les arêtes
   fines et longues */


static double PosAspect(query const * Q)
/*
  Donne le coefficient par lequel les positions xy->pos vont
  être multipliées pour le format dot pour permettre une taille de
  sommets raisonnable par rapport à la longueur des arêtes. On tient
  compte de Q->n et de Q->xy->bbox.
*/
{
  double w = C32 * sqrt(Q->n); // la largeur est en sqrt(n)
  if (Q->xy->customBox) {
    w /= fmin(Q->xy->bbox.xMax - Q->xy->bbox.xMin, Q->xy->bbox.yMax - Q->xy->bbox.yMin);
  }
  if (SETT.label > 0) w *= 3; // augmente l'aspect si besoin des labels
  return w;
}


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
  bool const usePos = Q->xy != NULL && !VIEW.noPos;
  OUT.vSize = (usePos ? .05 : .12) * VIEW.vSize;
  if(VIEW.dot.scale){ // si "auto" on calcule une échelle en fontion de √n ou des BB
    cstring dotscale = VIEW.dot.scale;
    char dotscale_buf[20];
    if(streq(VIEW.dot.scale,"auto")){
      if(usePos) {
        double maxDim=fmax(Q->xy->bbox.xMax-Q->xy->bbox.xMin,Q->xy->bbox.yMax-Q->xy->bbox.yMin);
        sprintf(dotscale_buf,"%g",1./(1.+maxDim));
      }
      else sprintf(dotscale_buf,"%g",1./(1+trunc(sqrt(Q->n))));
      dotscale = dotscale_buf;
    }
    printf("\tgraph [scale=\"%s\"];\n",dotscale);
  }
  if(COLOR.list){
    printf("\tgraph [layout=nop, splines=line];\n");
    printf("\tnode [height=1.0, width=0.4, style=filled, shape=rectangle];\n");
    return;
  }
  if(usePos){
    rectangle bbox=Q->xy->bbox;
    double const w=PosAspect(Q);
    // layout=nop: pour dire à dot de ne pas re-calculer les positions
    printf("\tgraph [layout=nop, splines=line, bb=\"%.2lf,%.2lf,%.2lf,%.2lf\"];\n",
           w*bbox.xMin-2*VSIZEK*OUT.vSize,w*bbox.yMin-2*VSIZEK*OUT.vSize,
           w*bbox.xMax+2*VSIZEK*OUT.vSize,w*bbox.yMax+2*VSIZEK*OUT.vSize);
    // si on ne met pas le "2*" on a des sommets tronqués ...

    /* affiche éventuellement une sous-grille carrée, avant le
       graphe pour qu'elle apparaisse en arrière-plan. Le nombre
       de points vaut VIEW.grid, Q->n ou sqrt(Q->n) */
    int z=Q->n; // 1er sommet disponible après ceux de G
    if(VIEW.grid<0) VIEW.grid=(Q->xy->type==XY_PERM)? Q->n : 1+(int)(sqrt(Q->n));
    if(VIEW.grid>1){ // il faut au moins deux lignes et colonnes
      printf("\n\tsubgraph {\n");
      printf("\t\tnode [label=\"\", height=0, width=0, shape=point, style=invis];\n");
      printf("\t\tedge [color=gray, penwidth=0.6];");
      point const r={(bbox.xMax-bbox.xMin)/(VIEW.grid-1), (bbox.yMax-bbox.yMin)/(VIEW.grid-1)}; // pas de la grille
      for(int y=0;y<VIEW.grid;y++){
        for(int x=0;x<VIEW.grid;x++){
          /* affiche le sommet courant (x,y) ainsi que deux
             arêtes incidentes vers les voisins (x+1,y) et
             (x,y+1), s'ils existent */
          printf("\n\t\t%d [pos=\"%lf,%lf\"];",z,
                 w*(bbox.xMin+(double)x*r.x),
                 w*(bbox.yMin+(double)y*r.y));
          if(x+1<VIEW.grid) printf("\t%d--%d;",z,z+1); // arête vers (x+1,y)
          if(y+1<VIEW.grid) printf("\t%d--%d;",z,z+VIEW.grid); // arête vers (x,y+1)
          z++; // prochain sommet
        }
      }
      printf("\n\t}\n\n");
    }
    if(VIEW.zero){ // ajoute l'origine (0,0)
      printf("%s\tsubgraph {\n",(VIEW.grid>1)?"":"\n");
      printf("\t\tzero [label=\"\", pos=\"0,0\", shape=circle, ");
      printf("height=0.1, width=0.1, color=red, fixedsize=true];\n");
      printf("\n\t}\n\n");
    }
    if(VIEW.border){ // ajoute un bord
      cstring shape=(Q->xy->type==XY_DISK)||(Q->xy->type==XY_CIRCLE)||(Q->xy->type==XY_HYPER)? "circle" : "rectangle";
      if((VIEW.grid<=0)&&(!VIEW.zero)) printf("\n");
      printf("\tsubgraph {\n");
      printf("\t\tbord [label=\"\", pos=\"%lf,%lf\", shape=%s,",
        w * (bbox.xMax + bbox.xMin) / 2, w * (bbox.yMax + bbox.yMin) / 2, shape);
      printf(" width=2, height=2, color=blue, fixedsize=true];\n");
      printf("\n\t}\n\n");
    }
  }
  printf("\tnode [");
  if(SETT.label<=0) printf("label=\"\", shape=point, "); // sans label centré
  printf("height=%.2lf, width=%.2lf];\n",OUT.vSize,OUT.vSize);
  if(streq(VIEW.dot.filter,"neato")) printf("\tedge [len=%.2lf];\n",VIEW.dot.eLen);
  if(VIEW.dot.dirtype) printf("\tedge [dir=%s];\n",VIEW.dot.dirtype);
  OUT.termS=";";
  OUT.edgeS=(Q->directed)?"->":"--";
  if(VIEW.dot.attr) printf("\n// -dot attr\n%s\n\n",VIEW.dot.attr);
}


void OutDotEnd(query* Q)
{
  if(!COLOR.list){ // court-circuite l'affichage du graphe si "-vcolor list"
    if(OUT.cpt>0) printf("%s\n",OUT.termS); // newline si fini avant la fin de ligne

    bool const usePos = Q->xy != NULL && !VIEW.noPos;
    if(usePos || SETT.label!=0){ // affiche les labels des sommets
      // NB: si Q->xy!=NULL, alors Q->xy->pos existe forcément
      double w=PosAspect(Q);
      printf("\n");
      bool useName = abs(SETT.label) == 1 || (abs(SETT.label) == 3 && Q->xy != NULL);
      for(int y=0;y<GRAPH.NF;y++){
        int x=GRAPH.VF[y]; // le sommet x existe
        printf("%d [",GRAPH.V[x]);
        if(usePos) printf("pos=\"%lf,%lf\"",w*Q->xy->pos[x].x,w*Q->xy->pos[x].y);
        if(usePos && SETT.label!=0) printf(", ");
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
      struct deg_info info=ScanINC();
      double smin=OUT.vSize,
        alpha=(info.maxDeg==info.minDeg)? 0 : smin*(VSIZEK-1.)/(info.maxDeg-info.minDeg);
      printf("\n");
      for(int y=0;y<GRAPH.NF;y++){
        int x=GRAPH.VF[y]; // le sommet x existe
        double w=smin + alpha*(GRAPH.INC[x]-info.minDeg);
        printf("%d [height=%.2lf, width=%.2lf];\n",GRAPH.V[x],w,w);
      }
    }
  }

  color_data colData=GetColorData();
  if(colData.nb>0){ // couleur des sommets
    printf("\n");
    if(COLOR.list){
      for(int x=0;x<colData.nb;x++){
        color c=colData.colors[x];
        char label=' ';
        for(int z=0;z<ARRAY_SIZE(COLOR.rgb);z++) // on essaie de trouver la lettre correspondant à c
          if(memcmp(&COLOR.rgb[z], &c, sizeof(c)) == 0) { label=COLOR.chars[z]; break; }
        printf("\t%d [pos=\"%d,0\", color=\"#%02x%02x%02x\", label=\"%c\", fontcolor=%s];\n",
          x,10+28*x,c.r,c.g,c.b,label,(c.r+c.g+c.b<150)?"white":"black");
      }
    }else{
      for(int x=0;x<GRAPH.NF+GRAPH.NEXTRA;x++){
        color c=colData.colors[colData.vColIndices[x]]; // c=couleur du degré (ou du rang) de x
        printf("%d [style=filled, fillcolor=\"#%02x%02x%02x\"];\n",GRAPH.V[GRAPH.VF[x]],c.r,c.g,c.b);
      }
    }
    free(colData.colors);
    free(colData.vColIndices);
  }

  printf("}\n");
  if(SETT.header) Header(HEADER_EDGES); // affiche les arêtes
  if (VIEW.dot.format!=NULL) ClosePipe();
}
