#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/xy.h>

#ifdef _POSIX_C_SOURCE
  #include <sys/wait.h>
#endif
#include <unistd.h>


/*
  Coefficient par lequel sont multipliées les coordonnées des points
  dans le cas des graphes géométriques et le format DOT. Plus la
  valeur est élevée, plus les sommets paraissent petits et les arêtes
  fines et longues
*/
#define C32 32


static double PosAspect(query const * Q)
/*
  Donne le coefficient par lequel les positions xy->pos vont
  être multipliées pour le format DOT pour permettre une taille de
  sommets raisonnable par rapport à la longueur des arêtes. On tient
  compte de Q->n et de Q->xy->bbox.
*/
{
  double w = C32 * sqrt(Q->n); // la largeur est en sqrt(n)
  if (Q->xy != NULL && Q->xy->customBox) {
    w /= min(Q->xy->bbox.xMax - Q->xy->bbox.xMin, Q->xy->bbox.yMax - Q->xy->bbox.yMin);
  }
  if (FORMAT.label.type != 0 && !FORMAT.label.outer) {
    w *= 3; // augmente l'aspect si besoin des labels
  }
  return w;
}


#ifdef _POSIX_C_SOURCE
static struct pipe_info { // informations sur le tube mis en place
  pid_t childPid;
  cstring program;
} pipeInfo;
#endif

static FILE * PipeDot(FILE * file)
/*
  Redirige la sortie vers dot pour l'option "-format dot-<type>".
  Utilise la commande : dot.

  Renvoie le nouveau pointeur de fichier dans lequel il faut écrire.
*/
{
  fflush(stdout);
#ifdef _POSIX_C_SOURCE
  int pipeFd[2];
  pipe(pipeFd);
  pid_t childPid = fork();
  if (childPid < 0) {
    FatalError(GGERR_CANNOT_FORK_PROCESS, "dot");
  } else if (childPid > 0) {
    // processus père
    if (file != stdout) {
      fclose(file);
    }
    file = fdopen(pipeFd[1], "wb");
    close(pipeFd[0]);
    pipeInfo = (struct pipe_info){ childPid, "dot" };
  } else {
    // processus fils
    dup2(pipeFd[0], STDIN_FILENO);
    dup2(fileno(file), STDOUT_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    fclose(file);
    execlp("dot", "dot", "-T", VIEW.dot.format, "-K", VIEW.dot.filter, NULL);
    execl("dot", "dot", "-T", VIEW.dot.format, "-K", VIEW.dot.filter, NULL);
    // si on arrive ici, c'est que dot n'a pas pu être exécuté
    FatalError(GGERR_CANNOT_LAUNCH_PROGRAM, "dot");
  }
#else
  FatalError(GGERR_CANNOT_LAUNCH_PROGRAM, "dot");
#endif
  return file;
}

static void ClosePipe(FILE * file)
/* Ferme le tube. */
{
  fclose(file);
#ifdef _POSIX_C_SOURCE
  int wstatus;
  waitpid(pipeInfo.childPid, &wstatus, 0); // attend la fin du processus enfant (utile surtout pour -visu)
  if (wstatus != 0) FatalError(GGERR_PROCESS_RETURN_CODE, pipeInfo.program, wstatus); // erreur du processus enfant
#endif
}


FILE * OutDotInit(FILE * file, query * Q, int d[Q->n])
/* Début de la sortie du format DOT. */
{
  if (VIEW.dot.format!=NULL) file = PipeDot(file);

  Header(file,Q,"//",d);

  fprintf(file, "%sgraph {\n",(Q->directed)?"di":"");

  if(VIEW.caption!=NULL){
    fprintf(file, "\tgraph [label=\"%s\"];\n",FormatCaption(Q,VIEW.caption).s);
  }

  bool const usePos = Q->xy != NULL && !VIEW.noPos;
  OUT.vSize = (usePos ? .05 : .12) * VIEW.vSize;
  if(VIEW.scale!=NULL){ // si "auto" on calcule une échelle en fonction de √n ou des BB
    cstring dotscale=VIEW.scale;
    char dotscale_buf[20];
    if(strcmp(VIEW.scale,"auto")==0){
      if(usePos){
        double maxDim=max(Q->xy->bbox.xMax-Q->xy->bbox.xMin,Q->xy->bbox.yMax-Q->xy->bbox.yMin);
        sprintf(dotscale_buf,"%.3lf",1./(1.+maxDim));
      }else{
        sprintf(dotscale_buf,"%.3lf",1./(1.+trunc(sqrt(Q->n))));
      }
      dotscale = dotscale_buf;
    }
    fprintf(file, "\tgraph [scale=\"%s\"];\n",dotscale);
  }

  if(COLOR.list){
    fprintf(file, "\tgraph [layout=nop, splines=line];\n");
    fprintf(file, "\tnode [height=1.0, width=0.4, style=filled, shape=rectangle];\n");

    color_data colData=GetColorData(Q, d);
    if(colData.nb>0){ // couleur des sommets
      fprintf(file, "\n");
      for(int x=0;x<colData.nb;x++){
        color c=colData.colors[x];
        char label=' ';
        for(size_t z=0;z<array_len(COLOR.rgb);z++) // on essaie de trouver la lettre correspondant à c
          if(memcmp(&COLOR.rgb[z], &c, sizeof(c)) == 0) { label=COLOR.chars[z]; break; }
        fprintf(file, "\t%d [pos=\"%d,0\", color=\"#%02x%02x%02x\", label=\"%c\", fontcolor=%s];\n",
          x,10+28*x,c.r,c.g,c.b,label,(c.r+c.g+c.b<150)?"white":"black");
      }
      free(colData.colors);
      free(colData.vColIndices);
    }

    return file;
  }

  if(usePos){
    rectangle bbox=Q->xy->bbox;
    double const w=PosAspect(Q);
    // layout=nop : pour dire à dot de ne pas recalculer les positions
    fprintf(file, "\tgraph [layout=nop, splines=line, bb=\"%.2lf,%.2lf,%.2lf,%.2lf\"];\n",
           w*bbox.xMin-2*VSIZEK*OUT.vSize,w*bbox.yMin-2*VSIZEK*OUT.vSize,
           w*bbox.xMax+2*VSIZEK*OUT.vSize,w*bbox.yMax+2*VSIZEK*OUT.vSize);
    // si on ne met pas le "2*" on a des sommets tronqués...

    /* affiche éventuellement une sous-grille carrée, avant le
       graphe pour qu'elle apparaisse en arrière-plan. Le nombre
       de points vaut VIEW.grid, Q->n ou sqrt(Q->n) */
    int z=Q->n; // 1er sommet disponible après ceux de G
    if(VIEW.grid<0) VIEW.grid=(Q->xy->type==XY_PERM)? Q->n : 1+(int)(sqrt(Q->n));
    if(VIEW.grid>1){ // il faut au moins deux lignes et colonnes
      fprintf(file, "\n\tsubgraph {\n");
      fprintf(file, "\t\tnode [label=\"\", height=0, width=0, shape=point, style=invis];\n");
      fprintf(file, "\t\tedge [color=gray, penwidth=0.6];");
      point const r={(bbox.xMax-bbox.xMin)/(VIEW.grid-1), (bbox.yMax-bbox.yMin)/(VIEW.grid-1)}; // pas de la grille
      for(int y=0;y<VIEW.grid;y++){
        for(int x=0;x<VIEW.grid;x++){
          /* affiche le sommet courant (x,y) ainsi que deux
             arêtes incidentes vers les voisins (x+1,y) et
             (x,y+1), s'ils existent */
          fprintf(file, "\n\t\t%d [pos=\"%lf,%lf\"];",z,
                 w*(bbox.xMin+(double)x*r.x),
                 w*(bbox.yMin+(double)y*r.y));
          if(x+1<VIEW.grid) fprintf(file, "\t%d--%d;",z,z+1); // arête vers (x+1,y)
          if(y+1<VIEW.grid) fprintf(file, "\t%d--%d;",z,z+VIEW.grid); // arête vers (x,y+1)
          z++; // prochain sommet
        }
      }
      fprintf(file, "\n\t}\n\n");
    }
    if(VIEW.zero){ // ajoute l'origine (0,0)
      fprintf(file, "%s\tsubgraph {\n",(VIEW.grid>1)?"":"\n");
      fprintf(file, "\t\tzero [label=\"\", pos=\"0,0\", shape=circle, ");
      fprintf(file, "height=0.1, width=0.1, color=red, fixedsize=true];\n");
      fprintf(file, "\n\t}\n\n");
    }
    if(VIEW.border){ // ajoute un bord
      cstring shape=(Q->xy->type==XY_DISK)||(Q->xy->type==XY_CIRCLE)||(Q->xy->type==XY_HYPER)? "circle" : "rectangle";
      if((VIEW.grid<=0)&&(!VIEW.zero)) fprintf(file, "\n");
      fprintf(file, "\tsubgraph {\n");
      fprintf(file, "\t\tbord [label=\"\", pos=\"%lf,%lf\", shape=%s,",
        w * (bbox.xMax + bbox.xMin) / 2, w * (bbox.yMax + bbox.yMin) / 2, shape);
      fprintf(file, " width=2, height=2, color=blue, fixedsize=true];\n");
      fprintf(file, "\n\t}\n\n");
    }
  }

  fprintf(file, "\tnode [");
  if(FORMAT.label.type==0||FORMAT.label.outer) fprintf(file, "label=\"\", shape=point, "); // sans label centré
  fprintf(file, "height=%.2lf, width=%.2lf];\n",OUT.vSize,OUT.vSize);

  if(strcmp(VIEW.dot.filter,"neato")==0) fprintf(file, "\tedge [len=%.2lf];\n",VIEW.dot.eLen);
  if(VIEW.dot.dirtype) fprintf(file, "\tedge [dir=%s];\n",VIEW.dot.dirtype);
  if(VIEW.dot.attr) fprintf(file, "\n// -dot attr\n%s\n\n",VIEW.dot.attr);
  fprintf(file, "\n");

  if(usePos || FORMAT.label.type!=0){ // affiche les positions et étiquettes des sommets
    // NB : si Q->xy!=NULL, alors Q->xy->pos existe forcément
    double w=PosAspect(Q);
    fprintf(file, "\n");
    for(int x=0;x<Q->n;x++){
      fprintf(file, "\t%d [",x);
      if(usePos) fprintf(file, "pos=\"%lf,%lf\"",w*Q->xy->pos[x].x,w*Q->xy->pos[x].y);
      if(usePos && FORMAT.label.type!=0) fprintf(file, ", ");
      if(FORMAT.label.type!=0){
        fprintf(file, "%slabel=\"%s\"", (FORMAT.label.outer)? "x": "", QueryName(Q,x));
      }
      fprintf(file, "];\n");
    }
  }

  if(FORMAT.vSize==1){ // taille en fonction du degré
    struct vsize_deg_info sizeInfo=GetInfoForDegVSize(Q->n, d);
    fprintf(file, "\n");
    for(int x=0;x<Q->n;x++){
      double w=sizeInfo.minSize + sizeInfo.stepSize*(d[x]-sizeInfo.minDeg);
      fprintf(file, "\t%d [height=%.2lf, width=%.2lf];\n",x,w,w);
    }
  }

  color_data colData=GetColorData(Q, d);
  if(colData.nb>0){ // couleur des sommets
    fprintf(file, "\n");
    for(int x=0;x<Q->n;x++){
      color c=colData.colors[colData.vColIndices[x]]; // c=couleur du degré (ou du rang) de x
      fprintf(file, "\t%d [style=filled, fillcolor=\"#%02x%02x%02x\"];\n",x,c.r,c.g,c.b);
    }
    free(colData.colors);
    free(colData.vColIndices);
  }

  return file;
}


void OutDotEnd(FILE * file, query * Q, int d[Q->n])
/* Fin de la sortie du format DOT. */
{
  (void)d;
  fprintf(file, "}\n");
  if(VIEW.dot.format!=NULL) ClosePipe(file);
}
