#include "graph_output.h"
#include "settings.h"
#include "graph_adjacency.h"
#include "check.h"
#include "color.h"
#include "cli.h"

#include <sys/wait.h>


#define VSIZEK 5.5 // rapport entre taille max et min des sommets (-vsize)


view_settings VIEW = {
    .vSizeStd = .05, .vSizeXY = .12, .len = 1.,
    .dot = { .filter = "neato" },
  };

main_graph_data GRAPH = {};


void ScanINC(int* dmax, int* dmin, int* m)
/*
  Calcule, en fonction des tableaux GRAPH.INC[] et GRAPH.VF[], le degré max, le
  degré min et le nombre d'arêtes du graphe final.
*/
{
  int d,i;
  *m=*dmax=0;
  *dmin=INT_MAX;
  if(GRAPH.NF<1) *dmin=0;
  for(i=0;i<GRAPH.NF;i++){
    d=GRAPH.INC[GRAPH.VF[i]]; // d=degré du i-ème sommet existant
    *dmax=max(*dmax,d);
    *dmin=min(*dmin,d);
    *m += d;
  }
  *m >>= 1;
  return;
}


void Header(int code)
/*
  Affiche et calcule un préambule (date, nom du graphe, nombre de
  sommets). Suivant la valeur de code, le nombre d'arêtes est donnée.
  Si le bit-0 de code est à 1, alors l'en-tête de base est affichée.
  Si le bit-1 de code est à 1, alors on affiche le nombre d'arêtes, le
  degré min et max.
*/
{
  // affichage de la date, nom du graphe, ligne de commande et de n
  if(code&1){
    printf("//\n");
    printf("// %s - seed=%u\n",DateHeure(),SETT.seed);
    printf("// %s\n",MakeCMD(0,CLI.argc).s);
    printf("// n=%d",GRAPH.NF);
  }

  // affichage du nombre d'arêtes, maxdeg et mindeg
  if(code&2){
    int maxdeg,mindeg,nbedges;
    ScanINC(&maxdeg,&mindeg,&nbedges);
    if(!(code&1)) printf("//\n//");
    printf(" m=%d",nbedges);
    printf(" maxdeg=%d",maxdeg);
    printf(" mindeg=%d",mindeg);
  }

  if(code) printf("\n//\n");
}


typedef struct {
  int oldStdout;
  pid_t childPid;
  cstring program;
} pipe_info;

pipe_info PipeDot(void)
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
    FatalError(26, "dot");
  } else if (childPid > 0) {
    // processus père
    fflush(stdout);
    int oldStdout = dup(STDOUT_FILENO);
    dup2(pipeFd[1], STDOUT_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    return (pipe_info){ oldStdout, childPid, "dot" };
  } else {
    // processus fils
    dup2(pipeFd[0], STDIN_FILENO);
    close(pipeFd[0]);
    close(pipeFd[1]);
    execlp("dot", "dot", "-T", VIEW.dot.format, "-K", VIEW.dot.filter, NULL);
    execl("dot", "dot", "-T", VIEW.dot.format, "-K", VIEW.dot.filter, NULL);
    // si on arrive ici, c'est que dot n'a pas pu être exécuté
    FatalError(27, "dot");
  }
  return (pipe_info){ -1 };
}

void ClosePipe(pipe_info info)
{
  fflush(stdout);
  dup2(info.oldStdout, STDOUT_FILENO); // ferme la redirection et reprend l'ancien stdout
  close(info.oldStdout);
  int wstatus;
  waitpid(info.childPid, &wstatus, 0); // attend la fin du processus enfant (utile surtout pour -visu)
  if (wstatus != 0) FatalError(34, info.program, wstatus); // erreur du processus enfant
}


static inline string ComputeName(query* Q, int i)
/*
  Routine servant plusieurs fois dans Out(Q) pour l'affichage à la
  volée du sommet i. On renvoie le nom du sommet à afficher dans
  Q->name. Par défaut c'est GRAPH.V[i]. Dans le cas du format standard on
  affiche le nom donné par Q->adj(Q) et QUERY_NAME, ou bien les
  coordonnées Q->pos suivant le cas (|SETT.label|==3).

  NB: Dans le cas du format dot, il faut laisser les indices (donc
  GRAPH.V[i]) car les "label"s des sommets sont codés seulement à la fin
  dans l'attribut "label".

  Modifie: Q->i, Q->code, Q->name
*/
{
  sprintf(Q->name,"%d",(GRAPH.V==NULL)?i:GRAPH.V[i]); // par défaut name="GRAPH.V[i]"
  if(SETT.format==F_simple){
    if(abs(SETT.label)==1){ Q->code=QUERY_NAME; Q->i=i; Q->adj(Q); }
    if(SETT.pos && abs(SETT.label)==3) sprintf(Q->name,"(%g,%g)",Q->pos[i].x,Q->pos[i].y);
  }
  return Q->name;
}


void Out(query* Q)
/*
  Affiche l'arête i-j suivant le format SETT.format.  Attention ! Il est
  possible que Q->code soit modifié (en QUERY_NAME).

  Si SETT.header=1, alors Out() doit se charger d'afficher un en-tête.

  Si CHECK.mode>0 alors Out() doit se charger de créer et de remplir la
  liste d'adjacence du graphe GRAPH.GF et de déterminer son nombre de
  sommets GRAPH.NF. Pour cela une liste (type "list") est créée et
  progressivement remplie. À la fin, on calcule GRAPH.GF avec List2Graph().

  Variables globales éventuellement modifiées :
  - GRAPH.GF, GRAPH.NF, GRAPH.VF
  - VIEW.caption, COLOR.npal, COLOR.palette
  - SETT.vertex0
  - VIEW.userdot, SETT.round

  Autres variables globales utilisées :
  - CHECK.mode, SETT.format, SETT.width
  - SETT.header, SETT.vColor
  - SETT.xMin, SETT.xMax, SETT.yMin, SETT.yMax
  - VIEW.vSizeStd, VIEW.vSizeXY
  - SETT.pos, SETT.label, VIEW.len
  - COLOR.paramPal, CHECK.param
  - COLOR.chars, COLOR.rgb
*/
{
  int x,y,z;
  double w;

  // variables qui conservent leurs valeurs d'un appel à l'autre
  static list *L0,*L1,*L2; // pour -check: tête, dernier, avant-dernier
  static int cpt,  // compteur d'arêtes ou de sommets isolés par ligne
    last; // extrémité de la dernière arête affichée
  static cstring sep1, // séparateur d'arête: "" (pour standard) ou ";" (dot)
    sep2, // autre séparateur
    sepe; // caractère pour une arête: "-" (pour standard) ou "--" (dot)
  static pipe_info pipeInfo = { -1 }; // pour réinitialiser la sortie standard avec -format dot-<type>

  int const i=Q->i;
  int j=Q->j;

  switch(Q->code){


  case QUERY_INIT:
    //------------------------------------
    // initialise la fonction
    //------------------------------------

    cpt=0;
    last=-1;
    if(CHECK.mode!=CHECK_OFF) L0=L1=L2=new_list(); // initialise la liste

    switch(SETT.format){

    case F_simple:
      if(SETT.header) Header(1);
      sep1="";
      sep2=" ";
      sepe=(Q->directed)?"->":"-";
      return;

    case F_userdot:
      VIEW.userdot.i=VIEW.userdot.j=-1;
      VIEW.userdot.adj=NULL;
      VIEW.userdot.ptr=NULL;
      // puis pareil que F_dot (attribut [[fallthrough]] de C23)

    case F_dot:
      if (VIEW.dot.format!=NULL) pipeInfo=PipeDot();
      if(SETT.header) Header(1);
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
          if(SETT.pos) sprintf(dotscale_buf,"%g",1.0/(1+max(SETT.xMax-SETT.xMin,SETT.yMax-SETT.yMin)));
          else sprintf(dotscale_buf,"%g",1.0/(1+(int)(sqrt(Q->n))));
          dotscale = dotscale_buf;
        }
        printf("\tgraph [scale=\"%s\"];\n",dotscale);
        if(b){ free(dotscale_buf); VIEW.dot.scale=NULL; }
      }
      if(SETT.vColor&0x10){ // "list"
        printf("\tgraph [layout=nop, splines=line];\n");
        printf("\tnode [height=1.0, width=0.4, style=filled, shape=rectangle];\n");
        return;
      }
      if(SETT.pos){
        w=PosAspect(Q);
        // layout=nop: pour dire à dot de ne pas re-calculer les positions
        printf("\tgraph [layout=nop, splines=line, bb=\"%.2lf,%.2lf,%.2lf,%.2lf\"];\n",
               w*SETT.xMin-2*VSIZEK*VIEW.vSizeXY,w*SETT.yMin-2*VSIZEK*VIEW.vSizeXY,
               w*SETT.xMax+2*VSIZEK*VIEW.vSizeXY,w*SETT.yMax+2*VSIZEK*VIEW.vSizeXY);
        // si on ne met pas le "2*" on a des sommets tronqués ...

        /* affiche éventuellement une sous-grille carrée, avant le
           graphe pour qu'elle apparaisse en arrière-plan. Le nombre
           de points vaut SETT.XYgrid, Q->n ou sqrt(Q->n) */
        z=Q->n; // 1er sommet disponible après ceux de G
        if(SETT.XYgrid<0) SETT.XYgrid=(SETT.XYtype==XY_PERM)? Q->n : 1+(int)(sqrt(Q->n));
        if(SETT.XYgrid>1){ // il faut au moins deux lignes et colonnes
          printf("\n\tsubgraph {\n");
          printf("\t\tnode [label=\"\", height=0, width=0, shape=point, style=invis];\n");
          printf("\t\tedge [color=gray, penwidth=0.6];");
          double const rx=(double)(SETT.xMax-SETT.xMin)/(SETT.XYgrid-1); // pas de la grille en X
          double const ry=(double)(SETT.yMax-SETT.yMin)/(SETT.XYgrid-1); // pas de la grille en Y
          for(y=0;y<SETT.XYgrid;y++){
              for(x=0;x<SETT.XYgrid;x++){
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
      w=SETT.pos?VIEW.vSizeStd:VIEW.vSizeXY; // taille des sommets
      printf("height=%.2lf, width=%.2lf];\n",w,w);
      if(streq(VIEW.dot.filter,"neato")) printf("\tedge [len=%.2lf];\n",VIEW.len);
      if(VIEW.dot.dirtype) printf("\tedge [dir=%s];\n",VIEW.dot.dirtype);
      sep1=";";
      sep2="; ";
      sepe=(Q->directed)?"->":"--";
      if(VIEW.dot.attr) printf("\n// -dot attr\n%s\n\n",VIEW.dot.attr);
      return; // fin du case F_dot:

    case F_html:
      #define URL_vis_js1  "vis.min.js"
      #define URL_vis_js2  "https://cdnjs.cloudflare.com/ajax/libs/vis/4.21.0/vis.min.js"
      #define URL_vis_css1 "vis.min.css"
      #define URL_vis_css2 "https://cdnjs.cloudflare.com/ajax/libs/vis/4.21.0/vis.min.css"
      printf("<!DOCTYPE html>\n");
      printf("<html lang=\"fr\">\n");
      printf("<head>\n");
      printf("<meta charset=\"utf-8\" />\n");
      printf("<title>%s</title>\n\n",MakeCMD(0,CLI.argc).s);
      printf("<script>\n");
      printf("  function load_script(url) {\n");
      printf("    var elem=document.createElement('script');\n");
      printf("    elem.src=url;\n");
      printf("    document.head.appendChild(elem);\n");
      printf("  }\n");
      printf("  function load_style(url) {\n");
      printf("    var elem=document.createElement('link');\n");
      printf("    elem.rel='stylesheet';\n");
      printf("    elem.href=url;\n");
      printf("    document.head.appendChild(elem);\n");
      printf("  }\n");
      printf("</script>\n\n");
      printf("<script src=\"%s\"",URL_vis_js1);
      printf(" onerror=\"load_script('%s');\"></script>\n\n",URL_vis_js2);
      printf("<link href=\"%s\" rel=\"stylesheet\" type=\"text/css\"",URL_vis_css1);
      printf(" onerror=\"load_style('%s');\" />\n\n",URL_vis_css2);
      printf("<style type=\"text/css\">\n");
      printf("  html, body { padding: 0; margin: 0; width: 100%%; height: 100%% }\n");
      printf("  #G { width: 100%%; height: 100%% }\n");
      printf("</style>\n\n");
      printf("</head>\n\n");
      printf("<body>\n");
      printf("<div id=\"G\"></div>\n");
      printf("<script>\nwindow.onload = function() {\n\n");
      printf("var E = new vis.DataSet([\n"); // pour les arêtes
      return; // fin du case F_html:

    }
    return; // termine QUERY_INIT


  case QUERY_END:
    //----------------------------------
    // termine la fonction
    //----------------------------------

    if(CHECK.mode!=CHECK_OFF){ // on crée GRAPH.GF en fonction de la liste L0
      free(L1); // supprime la sentinelle (dernier élément) de L0
      if(L0==L1) GRAPH.GF=new_graph(0); // si premier = dernier alors graphe vide
      else{
        L2->next=NULL; // coupe la liste à l'avant-dernier élément qui a été supprimé
        GRAPH.GF=List2Graph(L0,4); // initialise GRAPH.GF et GRAPH.NF
      }
      GRAPH.NF=GRAPH.GF->n;
    }

    switch(SETT.format){

    case F_simple:
      if(cpt>0) printf("%s\n",sep1); // newline si fini avant la fin de ligne
      if(SETT.header) Header(2);
      return;

    case F_userdot:
    case F_dot:
      if((SETT.vColor&0x10)==0){ // court-circuite l'affichage du graphe si "-vcolor list"
        if(cpt>0) printf("%s\n",sep1); // newline si fini avant la fin de ligne

        if(SETT.pos||SETT.label){ // affiche les labels des sommets (voir aussi ComputeName)
          // NB: si SETT.pos=1, alors Q->pos existe forcément
          w=PosAspect(Q);
          printf("\n");
          for(y=0;y<GRAPH.NF;y++){
            x=GRAPH.VF[y]; // le sommet x existe
            printf("%d [",GRAPH.V[x]);
            if(SETT.pos) printf("pos=\"%lf,%lf\"",w*Q->pos[x].x,w*Q->pos[x].y);
            if(SETT.label){
              strclr(Q->name);
              if(abs(SETT.label)==1){
                Q->code=QUERY_NAME;
                Q->i=x;
                Q->adj(Q); // calcule Q->name
              }
              if(SETT.pos && abs(SETT.label)==3) sprintf(Q->name,"(%g,%g)",Q->pos[x].x,Q->pos[x].y);
              printf("%s%slabel=\"%s\"",
                     SETT.pos?", ":"",
                     (SETT.label<0)? "x": "",
                     !strempty(Q->name)? Q->name : "\\N");
            }
            printf("];\n");
          }
        }

        if(SETT.vSize&&(GRAPH.NF>0)){ // taille en fonction du degré
          double alpha,smin;
          ScanINC(&x,&z,&y); // x=degmax, z=degmin
          smin=SETT.pos?VIEW.vSizeStd:VIEW.vSizeXY;
          alpha=(x==z)? 0 : smin*(VSIZEK-1)/((double)(x-z));
          printf("\n");
          for(y=0;y<GRAPH.NF;y++){
            x=GRAPH.VF[y]; // le sommet x existe
            w=smin + alpha*(GRAPH.INC[x]-z);
            printf("%d [height=%.2lf, width=%.2lf];\n",GRAPH.V[x],w,w);
          }
        }
      } // fin du if((SETT.vColor&0x10)==0) ...

      if(SETT.vColor&&(GRAPH.NF>0)){ // couleur des sommets
        color c={0,0,0},*P; // couleur noire par défaut
        int *D;

        if(SETT.vColor&0x8){ // option "pal" on initialise la COLOR.palette
          COLOR.npal=(int)strlen(COLOR.paramPal);
          if(COLOR.npal==1) { // COLOR.paramPal="x" alors COLOR.paramPal="xx"
            COLOR.paramPal[1]=COLOR.paramPal[0];
            COLOR.paramPal[COLOR.npal=2]='\0';
          }
          ALLOC(COLOR.palette,COLOR.npal); // COLOR.palette = tableau de COLOR.npal "color"
          for(y=z=0;y<COLOR.npal;y++){ // z=prochaine entrée libre dans COLOR.palette
            x=(int)(strchr(COLOR.chars,COLOR.paramPal[y])-COLOR.chars); // x=index de la couleur
            x/=sizeof(*COLOR.chars); // normalement inutile
            if((0<=x)&&(x<COLOR.nb)) COLOR.palette[z++]=COLOR.rgb[x]; // on a trouvé la couleur
          }
          if(z<2){ COLOR.palette[0]=COLOR.palette[1]=c; z=2; } // si pas trouvé au moins 2 couleurs
          COLOR.npal=z; // COLOR.npal=nb de couleurs trouvées
        }

        if(SETT.vColor&0x17){ // fonction de couleur: 1,2,3,4,5 ou "-vcolor list"
          if((SETT.vColor&0x7)>2){ // si 3="degm", 4="randg"  ou 5="kcolor"
            if((SETT.vColor&0x7)==3){ // si "degm"
              int *T=Prune(GRAPH.GF,NULL,0);
              D=GreedyColor(GRAPH.GF,T); // calcule les couleurs selon l'ordre T
              y=1+GRAPH.GF->int1; // y=nb de couleurs
              free(T); // on a plus besoin de T
            }
            if((SETT.vColor&0x7)==4){ // si "randg"
              NALLOCZ(int,T,GRAPH.NF,_i);
              Permute(T,GRAPH.NF); // T=permutation aléatoire
              D=GreedyColor(GRAPH.GF,T); // calcule les couleurs selon l'ordre T
              y=1+GRAPH.GF->int1; // y=nb de couleurs
              free(T); // on a plus besoin de T
            }
            if((SETT.vColor&0x7)==5){ // si "kcolor"
              y=CHECK.param->i[0]; // y=nb de couleur
              D=kColor(GRAPH.GF,y);
              if(D==NULL){ ALLOCZ(D,GRAPH.NF,0); y=1; } // pas trouvé -> une seule couleur
            }
          }
          else{ // si 1="deg" ou 2="degr"
            ScanINC(&x,&z,&y); // calcule x=degmax, z=degmin
            y=x-z+1; // y=nb a priori de couleurs nécessaires
            ALLOCZ(D,GRAPH.NF,GRAPH.INC[GRAPH.VF[_i]]-z);
            if((SETT.vColor&0x7)==2){ // si "degr"
              int *R=SortInt(D,NULL,Q->n,0,&y,SORT_INC_RANK);
              // après SortInt(), y=nb de degré différents
              free(D);
              D=R; // on substitue R à D
            }
          }
          // ici D[x]=indice de la couleur du sommet x, et y=nb de couleurs
          P=GradColor(COLOR.palette,COLOR.npal,y); // calcule une palette P de y couleurs. NB: ici COLOR.npal>1
          printf("\n");
          if(SETT.vColor&0x10){ // si "-vcolor list"
            for(x=0;x<y;x++){
              c=P[x];
              for(z=0;z<COLOR.nb;z++) // on cherche c dans COLOR.rgb
                if((COLOR.rgb[z].r==c.r)&&(COLOR.rgb[z].g==c.g)&&(COLOR.rgb[z].b==c.b)) break;
              printf("\t%d [pos=\"%d,0\", color=\"#%.02x%.02x%.02x\", label=\"%c\", fontcolor=%s];\n",
                     x,10+28*x,c.r,c.g,c.b,(z<COLOR.nb)?COLOR.chars[z]:' ',
                     (c.r+c.g+c.b<150)?"white":"black");
            }
          }else{ // si pas "-vcolor list"
            for(x=0;x<GRAPH.NF;x++){
              c=P[D[x]]; // c=couleur du degré (ou du rang) de x
              printf("%d [style=filled, fillcolor=\"#%02x%02x%02x\"];\n",GRAPH.V[GRAPH.VF[x]],c.r,c.g,c.b);
            }
          }

          free(D);
          free(P);
        }

        if(SETT.vColor&0x8){
          free(COLOR.palette); // la COLOR.palette ne sert plus à rien
          COLOR.palette=COLOR.rgb; // remet à la valeur par défaut, au cas où
          COLOR.npal=COLOR.nb; // taille de la palette par défaut
        }
      }

      printf("}\n"); // si F_dot on ferme le "}"
      if(SETT.header) Header(2); // affiche les arêtes
      if (VIEW.dot.format!=NULL) ClosePipe(pipeInfo);
      return;

    case F_no:
      if(SETT.header) Header(3);
      return;

    case F_list:
      if(SETT.header) Header(3);
      PrintGraphList(GRAPH.GF);
      return;

    case F_matrix:
    case F_smatrix:
      if(SETT.header) Header(3);
      PrintGraphMatrix(GRAPH.GF);
      return;

    case F_xy:;
      char fmt[17]="%lf %lf\n"; // format d'affichage Q->pos par défaut, soit 6 digits
      if(SETT.header) Header(3);
      if(Q->pos==NULL) FatalError(8);
      printf("%d\n",GRAPH.NF); // nombre de sommets final
      if(SETT.round>=DBL_DIG){ // par défaut vérifie si que coordonnées entières
        x=0; while(x<GRAPH.NF && Q->pos[x].x==floor(Q->pos[x].x) && Q->pos[x].y==floor(Q->pos[x].y)) x++;
        if(x==GRAPH.NF) SETT.round=0; // si que des coordonnées entières, on fait comme si SETT.round=0
      }
      if(SETT.round<DBL_DIG){ // construit le nouveau format
        int r=max(SETT.round,0); // si SETT.round<0 -> 0
        sprintf(fmt,"%%.%dlf %%.%dlf\n",r,r);
      }
      for(y=0;y<GRAPH.NF;y++){ // affiche les coordonnées au format fmt
        x=GRAPH.VF[y]; // le sommet x existe
        printf(fmt,Q->pos[x].x,Q->pos[x].y);
      }
      return;

    case F_html:
      printf("]);\n\n"); // fin de E = {...}
      printf("var V = new vis.DataSet([\n");
      for(y=0;y<GRAPH.NF;y++){
        x=GRAPH.VF[y]; // le sommet x existe
        strclr(Q->name);
        if(SETT.label){
          if(abs(SETT.label)==1){
            Q->code=QUERY_NAME;
            Q->i=x;
            Q->adj(Q); // calcule Q->name
          }
          if(SETT.pos && abs(SETT.label)==3) sprintf(Q->name,"(%g,%g)",Q->pos[x].x,Q->pos[x].y);
        }
        if(strempty(Q->name)) sprintf(Q->name,"%d",x);
        printf("  { id: %d, %s: \"%s\" },\n",x,(SETT.label)?"label":"title",Q->name);
      }
      printf("]);\n\n");
      printf("var container = document.getElementById('G');\n");
      printf("var data = { nodes: V, edges: E };\n");
      printf("var options = {\n");
      printf("  interaction: { hover: true, multiselect: true, selectable: true },\n");
      printf("  manipulation: { enabled: true },\n"); // pour l'edition
      printf("  layout: { randomSeed: %u },\n",SETT.seed); // pour un dessin dépendant de la seed de gengraph
      printf("  nodes: {\n");
      printf("    shape: '%s',\n",(SETT.label>0)?"ellipse":"dot");
      printf("    size: 11,\n"); // taille si pas de label interne
      printf("    color: {\n");
      printf("      border: 'black', background: '%s',\n",(SETT.label>0)?"#dddddd":"black");
      printf("      highlight: { border: 'red', background: '#ff7f7f' },\n");
      printf("      hover: { border: 'blue', background: 'lightblue' }\n");
      printf("    }\n");
      printf("  },\n");
      printf("  edges: { width: 2, color: { color: 'black', highlight: 'red', hover: 'blue' } }\n");
      printf("};\n");
      printf("new vis.Network(container, data, options);\n");
      printf("\n};\n</script>\n");
      printf("</body>\n");
      printf("</html>\n");
      return;

    default: FatalError(5); // normalement sert à rien

    }
    return; // termine QUERY_END


  case QUERY_ISOL: j=-1;
  case QUERY_ADJ:
    //-----------------------------------------
    // affichage à la volée: "i-j", "i" ou "-j"
    //-----------------------------------------

    if(CHECK.mode!=CHECK_OFF){
      L1=Insert(L2=L1,i,T_NODE); // on ajoute i
      if(j>=0) L1=Insert(L2=L1,j,(Q->directed)?T_ARC:T_EDGE); // on ajoute ->j ou -j
      if(SETT.vColor&0x10) return; /* ne rien faire d'autre si "-vcolor list".
                                 NB: CHECK.mode>0 dans ce cas */
    }

    switch(SETT.format){

    case F_simple:
    case F_dot:
      if(j<0) last=-1; // sommet isolé, donc last sera différent de i
      if(i!=last) printf("%s%s",(cpt==0)?"":sep2,ComputeName(Q,i));
      last=j; // si i=last, alors affiche -j ou ->j. Si j<0 alors last<0
      if(j>=0) printf("%s%s",sepe,ComputeName(Q,j));
      if(++cpt==SETT.width){
        cpt=0; last=-1;
        printf("%s\n",sep1);
      }
      return;
      // si format matrix, smatrix etc., ne rien faire, c'est fait par QUERY_END

    case F_userdot: // NB: ici on suppose que SETT.width=1
      if(j<0) printf("%s%s\n",ComputeName(Q,i),sep1); // sommet isolé
      else{
        Q->code=QUERY_DOT;
        if((VIEW.userdot.i!=i)||(VIEW.userdot.j!=j)) VIEW.userdot.adj(Q); // l'arête n'a pas été calculée
        // ici l'arête i-j vient d'être calculée, il reste à la dessiner
        VIEW.userdot.adj(Q);
      }
      return;

    case F_html: // NB: ici on suppose que SETT.width=1
      printf("  { from: %d, to: %d },\n",i,j);
      return;

    }
    return; // termine QUERY_ADJ

  }
}
