#include "out.h"
#include "format.h"
#include "color.h"
#include <gengraph/xy.h>

#if defined USE_WX
  #include <cwx/cwx.h>
#elif defined _POSIX_C_SOURCE
  #include <sys/wait.h>
  #include <threads.h>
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


#if defined USE_WX
  static cwxProcess * pipeProcess; // processus vers lequel un tube est effectué
  static cwxThread * transferThread; // processus léger de transfert de la sortie de dot vers un vrai fichier
#elif defined _POSIX_C_SOURCE
  static pid_t pipeChildPid; // ID du processus vers lequel un tube est effectué
  static thrd_t transferThread; // processus léger de transfert de la sortie de dot vers un vrai fichier
#endif

typedef struct { // deux flux pour écrire dans out ce qui est lu de in
  HM_InputStream * in;
  HM_OutputStream * out;
} transfer_streams_t;

static int TransferInToOut(void * arg)
/*
  Écrit dans le second champ (out) tout ce que contient le premier (in).
  Cela permet d'écrire la sortie du programme dot dans le fichier de
  sortie. Cette fonction est prévue pour être lancée dans un processus
  léger, ce qui est utile car on utilise des tubes, qui sont des files
  à taille maximale limitée, risquant de bloquer le programme si on ne
  les vide pas constamment.
*/
{
  transfer_streams_t * streams = arg;
  char buf[512];
  while (!hm_eof(streams->in)) {
    size_t nbRead = hm_read(streams->in, buf, sizeof(buf));
    hm_write(streams->out, buf, nbRead);
  }
  hm_i_close(streams->in);
  hm_o_close(streams->out);
  free(streams);
  return EXIT_SUCCESS;
}

static HM_OutputStream * PipeDot(HM_OutputStream * stream)
/*
  Lance le programme dot (pour l'option "-format dot-<type>"), en :
  - redirigeant sa sortie vers file ;
  - redirigeant son entrée vers le fichier donné en retour.
*/
{
  (void)stream;
  (void)TransferInToOut;
  fflush(stdout);

  char const * const argv[] =
    { "dot", "-T", VIEW.dot.format, "-K", VIEW.dot.filter, NULL };
  (void)argv;

  #if defined USE_WX
    pipeProcess = cwxProcess_create(argv, true);
    usleep(20000); // requis sous Windows, sinon la sortie de dot n'est pas récupérée
    NALLOCO(transfer_streams_t, streams, { .in = cwxProcess_getInputStream(pipeProcess), .out = stream });
    transferThread = cwxThread_create(&TransferInToOut, streams);
    return cwxProcess_getOutputStream(pipeProcess);

  #elif defined _POSIX_C_SOURCE
    int pipeFd1[2], pipeFd2[2];
    pipe(pipeFd1);
    pipe(pipeFd2);
    pid_t childPid = fork();
    if (childPid < 0) {
      FatalError(GGERR_CANNOT_FORK_PROCESS, "dot");

    } else if (childPid > 0) {
      // processus père
      pipeChildPid = childPid;

      close(pipeFd1[0]);
      close(pipeFd2[1]);

      FILE * graphvizInput = fdopen(pipeFd2[0], "rb");
      NALLOCO(transfer_streams_t, streams, { .in = hm_use_i_file(graphvizInput), .out = stream });
      thrd_create(&transferThread, &TransferInToOut, streams);

      FILE * intermediaryFile = fdopen(pipeFd1[1], "wb");
      return hm_use_o_file(intermediaryFile);

    } else {
      // processus fils
      hm_o_close(stream);
      dup2(pipeFd1[0], STDIN_FILENO);
      close(pipeFd1[0]);
      close(pipeFd1[1]);
      dup2(pipeFd2[1], STDOUT_FILENO);
      close(pipeFd2[0]);
      close(pipeFd2[1]);

      // requis pour problème de typage
      size_t maxArgLen = 0;
      for (size_t argi = 0; argv[argi] != NULL; ++argi) {
        maxArgLen = zmax(strlen(argv[argi]), maxArgLen);
      }
      char argvBuf[array_len(argv)][maxArgLen + 1], * argv2[array_len(argv)];
      for (size_t argi = 0; argi < array_len(argv); ++argi) {
        if (argv[argi] == NULL) {
          argv2[argi] = NULL;
        } else {
          strcpy(argvBuf[argi], argv[argi]);
          argv2[argi] = argvBuf[argi];
        }
      }

      execvp("dot", argv2);
      execv("dot", argv2);

      // si on arrive ici, c'est que dot n'a pas pu être exécuté
      FatalError(GGERR_CANNOT_LAUNCH_PROGRAM, "dot");
    }
  #else
    FatalError(GGERR_CANNOT_LAUNCH_PROGRAM, "dot");
  #endif
}

static void ClosePipe(HM_OutputStream * stream)
/* Ferme le tube. */
{
  hm_o_close(stream);

  int wstatus = 0;
  #if defined USE_WX
    //wstatus = cwxProcess_waitForTermination(pipeProcess); // malheureusement, pour l'instant, cela bloque le programme
  #elif defined _POSIX_C_SOURCE
    waitpid(pipeChildPid, &wstatus, 0); // récupère la valeur de retour
  #endif
  if (wstatus != 0) {
    FatalError(GGERR_PROCESS_RETURN_CODE, "dot", wstatus); // erreur du processus enfant
  }

  #if defined USE_WX
    cwxThread_join(transferThread);
  #elif defined _POSIX_C_SOURCE
    thrd_join(transferThread, NULL); // attend la fin du processus léger faisant le transfert
  #endif
}


HM_OutputStream * OutDotInit(HM_OutputStream * stream, query * Q, int d[Q->n])
/* Début de la sortie du format DOT. */
{
  if (VIEW.dot.format != NULL) {
    stream = PipeDot(stream);
  }

  Header(stream,Q,"//",d);

  hm_printf(stream, "%sgraph {\n",(Q->directed)?"di":"");

  if(VIEW.caption!=NULL){
    hm_printf(stream, "\tgraph [label=\"%s\"];\n",FormatCaption(Q,VIEW.caption).s);
  }

  bool const usePos = Q->xy != NULL && !VIEW.noPos;
  OUT.vSize = (usePos ? .05 : .12) * VIEW.vSize;
  if(VIEW.scale!=NULL){ // si "auto" on calcule une échelle en fonction de √n ou des BB
    char const *dotscale=VIEW.scale;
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
    hm_printf(stream, "\tgraph [scale=\"%s\"];\n",dotscale);
  }

  if(COLOR.list){
    hm_printf(stream, "\tgraph [layout=nop, splines=line];\n");
    hm_printf(stream, "\tnode [height=1.0, width=0.4, style=filled, shape=rectangle];\n");

    color_data colData=GetColorData(Q, d);
    if(colData.nb>0){ // couleur des sommets
      hm_printf(stream, "\n");
      for(int x=0;x<colData.nb;x++){
        color c=colData.colors[x];
        char label=' ';
        for(size_t z=0;z<array_len(COLOR.rgb);z++) // on essaie de trouver la lettre correspondant à c
          if(memcmp(&COLOR.rgb[z], &c, sizeof(c)) == 0) { label=COLOR.chars[z]; break; }
        hm_printf(stream, "\t%d [pos=\"%d,0\", color=\"#%02x%02x%02x\", label=\"%c\", fontcolor=%s];\n",
          x,10+28*x,c.r,c.g,c.b,label,(c.r+c.g+c.b<150)?"white":"black");
      }
      free(colData.colors);
      free(colData.vColIndices);
    }

    return stream;
  }

  if(usePos){
    rectangle bbox=Q->xy->bbox;
    double const w=PosAspect(Q);
    // layout=nop : pour dire à dot de ne pas recalculer les positions
    hm_printf(stream, "\tgraph [layout=nop, splines=line, bb=\"%.2lf,%.2lf,%.2lf,%.2lf\"];\n",
           w*bbox.xMin-2*VSIZEK*OUT.vSize,w*bbox.yMin-2*VSIZEK*OUT.vSize,
           w*bbox.xMax+2*VSIZEK*OUT.vSize,w*bbox.yMax+2*VSIZEK*OUT.vSize);
    // si on ne met pas le "2*" on a des sommets tronqués...

    /* affiche éventuellement une sous-grille carrée, avant le
       graphe pour qu'elle apparaisse en arrière-plan. Le nombre
       de points vaut VIEW.grid, Q->n ou sqrt(Q->n) */
    int z=Q->n; // 1er sommet disponible après ceux de G
    if(VIEW.grid<0) VIEW.grid=(Q->xy->xyMain.type==XY_PERM)? Q->n : 1+(int)(sqrt(Q->n));
    if(VIEW.grid>1){ // il faut au moins deux lignes et colonnes
      hm_printf(stream, "\n\tsubgraph {\n");
      hm_printf(stream, "\t\tnode [label=\"\", height=0, width=0, shape=point, style=invis];\n");
      hm_printf(stream, "\t\tedge [color=gray, penwidth=0.6];");
      point const r={(bbox.xMax-bbox.xMin)/(VIEW.grid-1), (bbox.yMax-bbox.yMin)/(VIEW.grid-1)}; // pas de la grille
      for(int y=0;y<VIEW.grid;y++){
        for(int x=0;x<VIEW.grid;x++){
          /* affiche le sommet courant (x,y) ainsi que deux
             arêtes incidentes vers les voisins (x+1,y) et
             (x,y+1), s'ils existent */
          hm_printf(stream, "\n\t\t%d [pos=\"%lf,%lf\"];",z,
                 w*(bbox.xMin+(double)x*r.x),
                 w*(bbox.yMin+(double)y*r.y));
          if(x+1<VIEW.grid) hm_printf(stream, "\t%d--%d;",z,z+1); // arête vers (x+1,y)
          if(y+1<VIEW.grid) hm_printf(stream, "\t%d--%d;",z,z+VIEW.grid); // arête vers (x,y+1)
          z++; // prochain sommet
        }
      }
      hm_printf(stream, "\n\t}\n\n");
    }
    if(VIEW.zero){ // ajoute l'origine (0,0)
      hm_printf(stream, "%s\tsubgraph {\n",(VIEW.grid>1)?"":"\n");
      hm_printf(stream, "\t\tzero [label=\"\", pos=\"0,0\", shape=circle, ");
      hm_printf(stream, "height=0.1, width=0.1, color=red, fixedsize=true];\n");
      hm_printf(stream, "\n\t}\n\n");
    }
    if(VIEW.border){ // ajoute un bord
      char const * shape = is_among(int, Q->xy->xyMain.type, { XY_DISK, XY_CIRCLE, XY_HYPER })? "circle" : "rectangle";
      if((VIEW.grid<=0)&&(!VIEW.zero)) hm_printf(stream, "\n");
      hm_printf(stream, "\tsubgraph {\n");
      hm_printf(stream, "\t\tbord [label=\"\", pos=\"%lf,%lf\", shape=%s,",
        w * (bbox.xMax + bbox.xMin) / 2, w * (bbox.yMax + bbox.yMin) / 2, shape);
      hm_printf(stream, " width=2, height=2, color=blue, fixedsize=true];\n");
      hm_printf(stream, "\n\t}\n\n");
    }
  }

  hm_printf(stream, "\tnode [");
  if(FORMAT.label.type==0||FORMAT.label.outer) hm_printf(stream, "label=\"\", shape=point, "); // sans label centré
  hm_printf(stream, "height=%.2lf, width=%.2lf];\n",OUT.vSize,OUT.vSize);

  if(strcmp(VIEW.dot.filter,"neato")==0) hm_printf(stream, "\tedge [len=%.2lf];\n",VIEW.dot.eLen);
  if(VIEW.dot.dirtype) hm_printf(stream, "\tedge [dir=%s];\n",VIEW.dot.dirtype);
  if(VIEW.dot.attr) hm_printf(stream, "\n// -dot attr\n%s\n\n",VIEW.dot.attr);
  hm_printf(stream, "\n");

  if(usePos || FORMAT.label.type!=0){ // affiche les positions et étiquettes des sommets
    // NB : si Q->xy!=NULL, alors Q->xy->pos existe forcément
    double w=PosAspect(Q);
    hm_printf(stream, "\n");
    for(int x=0;x<Q->n;x++){
      hm_printf(stream, "\t%d [",x);
      if(usePos) hm_printf(stream, "pos=\"%lf,%lf\"",w*Q->xy->pos[x].x,w*Q->xy->pos[x].y);
      if(usePos && FORMAT.label.type!=0) hm_printf(stream, ", ");
      if(FORMAT.label.type!=0){
        hm_printf(stream, "%slabel=\"%s\"", (FORMAT.label.outer)? "x": "", QueryName(Q,x));
      }
      hm_printf(stream, "];\n");
    }
  }

  if(FORMAT.vSize==1){ // taille en fonction du degré
    struct vsize_deg_info sizeInfo=GetInfoForDegVSize(Q->n, d);
    hm_printf(stream, "\n");
    for(int x=0;x<Q->n;x++){
      double w=sizeInfo.minSize + sizeInfo.stepSize*(d[x]-sizeInfo.minDeg);
      hm_printf(stream, "\t%d [height=%.2lf, width=%.2lf];\n",x,w,w);
    }
  }

  color_data colData=GetColorData(Q, d);
  if(colData.nb>0){ // couleur des sommets
    hm_printf(stream, "\n");
    for(int x=0;x<Q->n;x++){
      color c=colData.colors[colData.vColIndices[x]]; // c=couleur du degré (ou du rang) de x
      hm_printf(stream, "\t%d [style=filled, fillcolor=\"#%02x%02x%02x\"];\n",x,c.r,c.g,c.b);
    }
    free(colData.colors);
    free(colData.vColIndices);
  }

  return stream;
}


void OutDotEnd(HM_OutputStream * stream, query * Q, int d[Q->n])
/* Fin de la sortie du format DOT. */
{
  (void)d;
  hm_printf(stream, "}\n");
  if (VIEW.dot.format != NULL) {
    ClosePipe(stream);
  }
}
