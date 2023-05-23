/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "settings.h"
#include "range.h"
#include "graph_adjacency.h"
#include "graphs/graphs.h"
#include "filters.h"
#include "routing_schemes.h"
#include "graph_output.h"
#include "color.h"
#include "cli.h"

#if !(defined(__APPLE__) && defined(__MACH__)) // Apple OSX and iOS (Darwin)
  #include <bsd/stdlib.h> // pour arc4random() sous Linux
#endif


/*
  Codes pour les algorithmes via l'option -check. La variable CHECK
  vaut l'une de ces constantes. Par défaut, SETT.check=CHECK_OFF(=0). Si
  CHECK>0, alors le graphe sera stocké en mémoire. Si
  CHECK>1=CHECK_ON, alors en plus l'algorithme spécifique sera
  appliqué au graphe de sortie.
*/
enum {
  CHECK_OFF=0, // valeur par défaut
  CHECK_ON,    // graphe chargé en mémoire
  // liste des algorithmes
  CHECK_BFS,
  CHECK_DFS,
  CHECK_NCC,
  CHECK_BELLMAN,
  CHECK_STRETCH,
  CHECK_DEGENERATE,
  CHECK_PRUNE,
  CHECK_GCOLOR,
  CHECK_DEG,
  CHECK_ISO,
  CHECK_SUB,
  CHECK_ISUB,
  CHECK_MINOR,
  CHECK_TWDEG,
  CHECK_TW,
  CHECK_PS1,
  CHECK_PS1b,
  CHECK_PS1c,
  CHECK_PS1x,
  CHECK_GIRTH,
  CHECK_RADIUS,
  CHECK_BALL,
  CHECK_DIAMETER,
  CHECK_VOLM,
  CHECK_PATHS,
  CHECK_MAINCC,
  CHECK_SUBDIV,
  CHECK_KCOLOR,
  CHECK_KCOLORSAT,
  CHECK_KINDEPSAT,
  CHECK_INFO,
  CHECK_SIMPLIFY,
  CHECK_RS_CLUSTER,
  CHECK_RS_DCR,
  CHECK_RS_AGMNT,
  CHECK_RS_TZRPLG,
  CHECK_RS_BC,
  CHECK_RS_HDLBR,
};


/* variables globales */

settings SETT = {
    .vertex0 = -1,
    .norm = NORM_L2,
    .normPoly = 3,
    .format = F_standard,
    .width = 12,
    .dotfilter = "neato",

    .boxX = -1,
    .xMax = 1, .yMax = 1,
    .round = DBL_DIG, // DBL_DIG (=15) est considérée comme valeur impossible pour round et signifie aucun arrondi
    .XYnoiser = -1,
    .XYtype = XY_UNIF,
    .XYratio = 1,
    .XYvsize = 1,
    .hash = H_PRIME,
  };

#define PARAMSIZE 1024 // taille mémoire des buffers FPARAM et CPARAM (en octets)

void* CPARAM=NULL; /* liste de paramètres (pointeur tout type, en octets) pour -check */
void* FPARAM=NULL; /* liste de paramètres (pointeur tout type, en octets) pour -filter */

userdot_data USERDOT;


/***********************************

        FONCTIONS DU PROGRAMME
              PRINCIPAL

***********************************/

int InitVertex(int n, double p)
/*
  Remplit le tableau GRAPH.V[i] donnant l'étiquette finale du sommet i et
  supprime certains des n sommets suivant la valeur p. Si p<0, alors
  on supprime exactement |p| sommets. Utilise aussi SETT.shift.  Si SETT.permute
  est vrai GRAPH.V[] est remplit d'une permutation aléatoire de
  SETT.shift+[0,n[. Si GRAPH.V[i]=-1 cela signifie que i a été supprimé (p).  La
  fonction retourne le nombre de sommets final du graphe, c'est-à-dire
  le nombre d'étiquettes >=0. Si k sommets ont été supprimés, alors
  les valeurs de GRAPH.V[] sont dans SETT.shift+[0,n-k[.

  Initialise aussi le tableau GRAPH.VF[j], avec j=0...n-k, de sorte que
  GRAPH.VF[j]=i si GRAPH.VF[i] est le j-ème sommet non supprimé. Il est important
  que GRAPH.VF[] ait une taille de Q->n au départ. Un realloc() le
  redimensionne plus tard dans la fonction.
*/
{
  int i,j,r; // r=n-(nb de sommets supprimés)

  /* supprime les sommets */

  if(p<0){ // ici on en supprime exactement |p| sommets
    for(i=0;i<n;i++) GRAPH.VF[i]=i; // on va se servir temporairement de GRAPH.VF
    r=-(int)p;  // les r premières valeurs de GRAPH.VF seront les sommets à supprimer
    r=min(r,n); // r ne doit pas dépasser n
    for(i=0;i<r;i++){
      j=i+randomu(n-i); // ressemble à Permute() mais pas tout à fait !
      SWAP(GRAPH.VF[i],GRAPH.VF[j]);
    }
    for(i=0;i<r;i++) GRAPH.V[GRAPH.VF[i]]=-1; // on supprime ces r sommets
    for(i=r=0;i<n;i++) // on remplit GRAPH.V et GRAPH.VF
      if(GRAPH.V[i]>=0) { GRAPH.VF[r]=i; GRAPH.V[i]=r++; }
  }
  else{ /* ici on supprime chacun des n sommets avec proba p */
    long const seuil=(double)p*(double)RAND_MAX;
    for(i=r=0;i<n;i++)
      if(random()<=seuil) GRAPH.V[i]=-1;
      else { GRAPH.VF[r]=i; GRAPH.V[i]=r++; }
  } /* dans les deux cas r = nombre de sommets restant */

  /* réajuste le tableau GRAPH.VF à la taille minimum */

  REALLOC(GRAPH.VF,r);
  if(SETT.permute) Permute(GRAPH.V,n);

  /* ne rien faire si SETT.shift=0 */

  if(SETT.shift>0)
    for(i=0;i<r;i++)
      GRAPH.V[GRAPH.VF[i]] += SETT.shift;

  return r;
}


static inline double CheckProba(double const p)
/* Vérifie que p est bien une probabilité */
{
  if((p<0)||(p>1)) FatalError(38);
  return p;
}


#define EQUAL(s)   (strcmp(CLI.argv[i],s)==0)
#define PREFIX(s)  (strncmp(CLI.argv[i],s,strlen(s))==0)
#define SUFFIX(s)  (strncmp(CLI.argv[i]+max((int)(strlen(CLI.argv[i])-strlen(s)),0),s,strlen(s))==0)

int main(int argc, cstring argv[])
{
  DEBUG(
        // précaution utile car sinon on peut chercher longtemps une
        // erreur alors qu'elle provient simplement d'effets de bord
        // liés au débogage, potentiellement étranges dans certaines
        // situations
        fprintf(stderr,"//////////////////////////////////////\n");
        fprintf(stderr,"//!!! WARNING !!! DEBUGGING MODE !!!//\n");
        fprintf(stderr,"//////////////////////////////////////\n");
  );

  CLI.argc=argc;
  CLI.argv=argv;

  if(CLI.argc<=1) Help(0);   /* aide si aucun argument */

  /* initialisations */

  TopChrono(0); /* intialise tous les chronomètres internes */
  VIDE(COLOR.paramPal);
  SETT.seed=arc4random()&0xFFFF; // initialisation vraiment aléatoire sur 16 bits
  srandom(SETT.seed); // seed sur 16 bits plus facile à recopier à la main
  query *Q=new_query(); /* pour les entrées/sorties d'une fonction d'adjacence */
  int i,j,k,t;

  /******************************************************************

                 ANALYSE DE LA LIGNE DE COMMANDE

    o Il faut éviter de faire des traitements trop coûteux en
      temps/mémoire dans l'analyse de la ligne de commande car on peut
      être amené à la refaire une deuxième fois à cause des alias, les
      options comme -visu, -maincc, -format dot<type> qui causent la
      réécriture puis la ré-analyse de la nouvelle ligne de commande.

    o Il faut éviter d'utiliser random() dans l'analyse de la ligne de
      commande, car si l'option -seed est présente, le comportement
      dépendra de sa position dans la ligne de commande.  Cependant,
      dans certains cas comme "caterpillar" cela est inévitable.

    o Il y a essentiellement quatre cas de figure pour la lecture
      d'arguments ou d'options de la ligne de commande. Il faut
      respecter la structure suivante pour que l'aide en ligne
      fonctionne bien et pour éviter les "Segmentation fault" lors de
      lecture d'argument. Cela arrive dès qu'on essaye de faire
      EQUAL("...") avec une valeur de i en dehors de CLI.argv[]. En
      général, il faut éviter de faire un "i++" ou un "GetArgInc(&i)"
      suivit d'un EQUAL("...").

      1. option ou graphe avec au moins un argument:

         if EQUAL("kpage"){ i++;
           Q->adj=kpage;
           Q->param[0]=atoi(GetArgInc(&i));
           Q->param[1]=atoi(GetArgInc(&i));
           ...
           goto fin;
         }

      2. option ou graphe sans argument attendu:

         if EQUAL("tutte"){ CheckHelp(&i);
           Q->adj=tutte;
           goto fin;
         }

      3. option avec une ou plusieurs variantes (de type 1, 2 ou 3):

         if EQUAL("-xy"){ NextArg(&i);
           if EQUAL("load"){ ...; goto fin; }
           if EQUAL("unif"){ ...; goto fin; }
           ...
           FatalError(...);
         }

      4. option avec plusieurs variantes et argument:

         if EQUAL("-xy"){ i++;
           Q->param[0]=atoi(GetArgInc(&i));
           i--;NextArg(&i);
           if EQUAL("load"){ ...; goto fin; }
           if EQUAL("unif"){ ...; goto fin; }
           ...
           FatalError(...);
         }

  ******************************************************************/

  i=1; /* on démarre avec le 1er argument */
  while(i<CLI.argc){

    /*****************/
    /* les aides ... */
    /*****************/

    if EQUAL("-help"){ CheckHelp(&i); i--; }
    if(EQUAL("-help")||EQUAL("?")) Help(i);
    if EQUAL("-list"){ CheckHelp(&i); ListGraphs(); }
    if EQUAL("-version"){ CheckHelp(&i); Version(); }

    j=i; /* mémorise i pour savoir si on a réussit à lire au moins une
            option ou un graphe */

    /***********************/
    /* les options -xxx... */
    /***********************/

    if EQUAL("-visu") Visu(i);     /* se termine par system() & exit() */
    if EQUAL("-visuh") Visuh(i);   /* se termine par system() & exit() */
    if EQUAL("-maincc") MainCC(i); /* se termine par system() & exit() */
    if EQUAL("-not"){ Q->not=!Q->not; goto param0; }
    if EQUAL("-permute"){ SETT.permute=1; goto param0; }
    if EQUAL("-undirected"){ Q->directed=Q->loop=0; goto param0; }
    if EQUAL("-directed")  { Q->directed=Q->loop=1; goto param0; }
    if EQUAL("-header"){ SETT.header=1; goto param0; }
    if EQUAL("-vsize"){ SETT.vSize=1; goto param0; }
    if EQUAL("-fast"){ SETT.fast=1; goto param0; }
    if EQUAL("-loop"){ i++;
        Q->loop=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-seed"){ i++;
        srandom(SETT.seed=atoi(GetArgInc(&i)));
        goto fin;
      }
    if EQUAL("-width"){ i++;
        SETT.width=max(atoi(GetArgInc(&i)),0);
        goto fin;
      }
    if EQUAL("-shift"){ i++;
        SETT.shift=atoi(GetArgInc(&i));
        if(SETT.shift<0) FatalError(6);
        goto fin;
      }
    if EQUAL("-pos"){ i++;
        SETT.pos=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-label"){ i++;
        SETT.label=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-dot"){ NextArg(&i);
        if EQUAL("len"){ i++;
            LEN=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("filter"){ i++;
            SETT.dotfilter=GetArgInc(&i); /* pointe sur le nom du filtre */
            goto fin;
          }
        if EQUAL("scale"){ i++;
            SETT.dotscale=GetArgInc(&i); /* pointe sur la/les valeurs */
            goto fin;
          }
        if EQUAL("dir"){ i++;
            SETT.dotdirtype=GetArgInc(&i); /* pointe sur le dirType */
            goto fin;
          }
        if EQUAL("attr"){ i++;
            if(SETT.dotattr) FatalError(51); /* une seule option possible */
            SETT.dotattr=GetArgInc(&i); /* pointe sur l'attribut */
            goto fin;
          }
        FatalError(49);
        goto fin;
      }
    if EQUAL("-norm"){ NextArg(&i);
        SETT.norm=NORM_FAIL;
        if EQUAL("L1")    SETT.norm=NORM_L1;
        if EQUAL("L2")    SETT.norm=NORM_L2;
        if EQUAL("Lmax")  SETT.norm=NORM_LMAX;
        if EQUAL("Lmin")  SETT.norm=NORM_LMIN;
        if EQUAL("hyper") SETT.norm=NORM_HYPER;
        if EQUAL("poly"){ i++;
            SETT.norm=NORM_POLY;
            SETT.normPoly=atoi(GetArgInc(&i));
            if(SETT.normPoly<3) SETT.norm=NORM_L2;
            goto fin;
          }
        if(SETT.norm==NORM_FAIL) FatalError(43);
        i++;
        goto fin;
      }
    if EQUAL("-delv"){ i++;
        SETT.delv=atof(GetArgInc(&i));
        if(SETT.delv>1) SETT.delv=1;
        goto fin;
      }
    if EQUAL("-dele"){ i++;
        SETT.dele=CheckProba(atof(GetArgInc(&i)));
        goto fin;
      }
    if EQUAL("-redirect"){ i++;
        SETT.redirect=CheckProba(atof(GetArgInc(&i)));
        goto fin;
      }
    if EQUAL("-caption"){ i++;
        cstring c=GetArgInc(&i); // lecture de la légende
        if(SETT.caption) free(SETT.caption);
        SETT.caption=strdup(c);
        char seedStr[16];
        sprintf(seedStr,"%u",SETT.seed);
        gsub(SETT.caption,"%SEED",seedStr);
        goto fin;
      }
    if EQUAL("-variant"){ i++;
        if(SETT.variant) FatalError(52); // présence d'une autre option -variant
        SETT.variant=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("-vcolor"){ NextArg(&i);
        /* bits 0-2: codage de la fonction de couleur=1,2,3,4,5
           bit 3: "pal"
           bit 4: "list" */
        if EQUAL("deg"){ i++; SETT.vColor=SETT.vColor&~7; /* efface les 3 derniers bits */
            SETT.vColor |= 1; goto fin; }
        if EQUAL("degr"){ i++; SETT.vColor=SETT.vColor&~7;
            SETT.vColor |= 2; goto fin; }
        if EQUAL("degm"){ i++; SETT.vColor=SETT.vColor&~7;
            SETT.vColor |= 3; SETT.check=max(SETT.check,CHECK_ON); goto fin; }
        if EQUAL("randg"){ i++; SETT.vColor=SETT.vColor&~7;
            SETT.vColor |= 4; SETT.check=max(SETT.check,CHECK_ON); goto fin; }
        if EQUAL("kcolor"){ i++; SETT.vColor=SETT.vColor&~7;
            SETT.vColor |= 5; SETT.check=max(SETT.check,CHECK_ON);
            if(CPARAM==NULL) ALLOC(CPARAM,PARAMSIZE);
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i)); /* CPARAM[0]=CLI.argv[i] */
            goto fin; }
        if EQUAL("pal"){ NextArg(&i); /* teste si arg après pal existe bien */
            SETT.vColor |= 0x8; /* set bit-3 */
            if(strlen(CLI.argv[i])>=(int)(sizeof(COLOR.paramPal)/sizeof(char))) FatalError(20);
            strcpy(COLOR.paramPal,GetArgInc(&i)); /* COLOR.paramPal=CLI.argv[i] */
            goto fin; }
        if EQUAL("list"){ i++;
            SETT.vColor |= 0x10;
            SETT.check=max(SETT.check,CHECK_ON);
            SETT.format = F_dot;
            goto fin; }
        FatalError(9);
      }
    if EQUAL("-format"){ NextArg(&i);
        SETT.format=-1; /* sentiennelle pour savoir si on a trouvé le SETT.format */
        if EQUAL("standard") SETT.format=F_standard;
        if EQUAL("xy")       SETT.format=F_xy;
        if EQUAL("no")       SETT.format=F_no;
        if EQUAL("userdot"){ SETT.format=F_userdot; SETT.width=1; }
        if EQUAL("html")   { SETT.format=F_html; SETT.width=1; }
        if EQUAL("matrix") { SETT.format=F_matrix; SETT.check=max(SETT.check,CHECK_ON);}
        if EQUAL("smatrix"){ SETT.format=F_smatrix;SETT.check=max(SETT.check,CHECK_ON);}
        if EQUAL("list")   { SETT.format=F_list;   SETT.check=max(SETT.check,CHECK_ON);}
        if EQUAL("vertex"){ i++;
            SETT.format=F_list;
            SETT.check=max(SETT.check,CHECK_ON);
            SETT.vertex0=atoi(GetArgInc(&i));
            i--;
          }
        if PREFIX("dot"){ /* si "dot" ou "dot<type>" */
            if EQUAL("dot") SETT.format=F_dot; /* si "dot" seul */
            else PipeDot(i); /* se termine par system() & exit() */
          }
        if(SETT.format<0) FatalError(5); /* le format n'a pas été trouvé */
        i++;
        goto fin;
      }
    if EQUAL("-xy"){ NextArg(&i);
        SETT.pos=1; /* il faut SETT.pos=1 */
        if EQUAL("unif"){ CheckHelp(&i);
            SETT.XYtype=XY_UNIF;
            goto fin;
          }
        if EQUAL("load"){ i++;
            SETT.XYtype=XY_FILE;
            SETT.fileXY=GetArgInc(&i); /* pointe sur le nom du fichier */
            goto fin;
          }
        if EQUAL("noise"){ i++;
            SETT.XYnoiser=atof(GetArgInc(&i));
            SETT.XYnoisep=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("box"){ i++;
            SETT.boxX=atof(GetArgInc(&i));
            SETT.boxY=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("seed"){ i++;
            SETT.XYseedk=atoi(GetArgInc(&i));
            SETT.XYpower=atof(GetArgInc(&i));
            SETT.XYtype=XY_PLAW;
            goto fin;
          }
        if EQUAL("hyper"){ i++;
            SETT.XYpower=atof(GetArgInc(&i));
            SETT.XYtype=XY_HYPER;
            goto fin;
          }
        if EQUAL("round"){ i++;
            SETT.round=min(atoi(GetArgInc(&i)),DBL_DIG);
            goto fin;
          }
        if EQUAL("mesh"){ i++;
            SETT.round=0; /* a priori coordonnées entières dans ce cas */
            SETT.XYtype=XY_MESH;
            SETT.Xmesh=atoi(GetArgInc(&i));
            SETT.Ymesh=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("grid"){ i++;
            SETT.XYgrid=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("ratio"){ i++;
            SETT.XYratio=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("vsize"){ i++;
            SETT.XYvsize=atof(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("polygon"){ i++;
            SETT.XYtype=XY_RPOLY;
            SETT.XYpoly=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("surface"){ NextArg(&i);
            cstring s=NULL; // s=signature
            if EQUAL("square")     s="bb";
            if EQUAL("plane")      s="bb";
            if EQUAL("cylinder")   s="hb";
            if EQUAL("mobius")     s="cb";
            if EQUAL("torus")      s="hh";
            if EQUAL("klein")      s="ch";
            if EQUAL("projective") s="cc";
            if(s) i++; else s=GetArgInc(&i);
            int g=0,v; // g=taille de la signature
            while(s[g]){
              v=2; // sentinelle
              if(s[g]=='b') v=0;  // border
              if(s[g]=='h') v=+1; // handle
              if(s[g]=='c') v=-1; // crosscap
              if(v==2) FatalError(45); // caractère non reconnu
              SETT.XYsurface[g++]=v;
              if(g>SURFACEMAX) FatalError(45); // trop grand
            }
            if(g%2) FatalError(45); // problème si g est impaire
            SETT.XYsurfacesize=g;
            SETT.XYtype=XY_RPOLY; // génération dans un polygone
            SETT.XYpoly=2*g; // nombre de cotés du polygone = genre
            SETT.XYratio=1; // polygone régulier
            goto fin;
          }
        if EQUAL("zero"){ CheckHelp(&i);
            SETT.XYzero=1;
            goto fin;
          }
        if EQUAL("border"){ CheckHelp(&i);
            SETT.XYborder=1;
            goto fin;
          }
        if EQUAL("permutation"){ CheckHelp(&i);
            SETT.round=0; /* a priori coordonnées entières dans ce cas */
            SETT.XYtype=XY_PERM;
            goto fin;
          }
        if EQUAL("circle"){ CheckHelp(&i);
            SETT.XYtype=XY_CIRCLE;
            goto fin;
          }
        if EQUAL("cycle"){ CheckHelp(&i);
            SETT.XYtype=XY_CYCLE;
            goto fin;
          }
        if EQUAL("disk") { CheckHelp(&i);
            SETT.XYtype=XY_DISK;
            goto fin;
          }
        if EQUAL("convex"){ CheckHelp(&i);
            SETT.XYtype=XY_CONVEX;
            goto fin;
          }
        if EQUAL("convex2"){ CheckHelp(&i);
            SETT.XYtype=XY_CONVEX2;
            goto fin;
          }
        if EQUAL("unique"){ CheckHelp(&i);
            SETT.XYunique=1;
            goto fin;
          }
        FatalError(1); /* l'option après -xy n'a pas été trouvée */
      }
    if EQUAL("-filter"){ NextArg(&i);
        SETT.family=File2Graph(CLI.argv[i],2); /* lit une famille ou un graphe */
        if(FPARAM==NULL) ALLOC(FPARAM,PARAMSIZE);
        SETT.pvalue=0; /* par défaut, on affiche pas "value" mais les graphes */
        NextArg(&i);
        if EQUAL("not"){ k=1; NextArg(&i); } else k=0;
         /* vérifie s'il y a bien un autre argument */
        if EQUAL("rename"){
            SETT.ftest=ftest_rename;
            i++;
            SETT.shift=atoi(GetArgInc(&i));
            ApplyFilter(0,-1);
            goto fin;
          }
        if EQUAL("biconnected"){
            SETT.ftest=ftest_biconnected;
          filter0:
            i++;
            ApplyFilter(k,-1);
            goto fin;
          }
        if EQUAL("id"){
            SETT.ftest=ftest_id;
          filter1:
            i++;
            ReadRange(GetArgInc(&i),FPARAM);
            ApplyFilter(k,i-2);
            goto fin;
          }
        int c; /* code pour File2Graph() */
        if EQUAL("minor"){
            SETT.ftest=ftest_minor;
            c=34; /* détection du shift et charge toujours un graphe */
          filter2:
            i++;
            MEM(FPARAM,0,graph*)=File2Graph(GetArgInc(&i),c);
            ApplyFilter(k,-1);
            free_graph(MEM(FPARAM,0,graph*));
            goto fin;
          }

        if EQUAL("ps1x"){ i++;
            SETT.ftest=ftest_ps1x;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            for(c=MEM(CPARAM,0,int);c>=1;c--){ /* met les arguments à l'envers */
              MEM(CPARAM,(2*c-1)*sizeof(int),int)=atoi(GetArgInc(&i));
              MEM(CPARAM,(2*c)*sizeof(int),int)=atoi(GetArgInc(&i));
            }
            i--;
            goto filter0;
          }
        if EQUAL("ps1"){ SETT.ftest=ftest_ps1; goto filter0; }
        if EQUAL("ps1b"){ SETT.ftest=ftest_ps1b; goto filter0; }
        if EQUAL("ps1c"){ SETT.ftest=ftest_ps1c; goto filter0; }
        if EQUAL("tw2"){ SETT.ftest=ftest_tw2; goto filter0; }
        if EQUAL("unique"){ SETT.ftest=ftest_unique; MEM(FPARAM,0,int)=0; goto filter0; }
        if EQUAL("vertex"){ SETT.ftest=ftest_vertex; goto filter1; }
        if(EQUAL("edge")||EQUAL("edges")){ SETT.ftest=ftest_edge; goto filter1; }
        if EQUAL("deg"){ SETT.ftest=ftest_deg; goto filter1; }
        if EQUAL("degenerate"){ SETT.ftest=ftest_degenerate; goto filter1; }
        if EQUAL("degmax"){ SETT.ftest=ftest_degmax; goto filter1; }
        if EQUAL("degmin"){ SETT.ftest=ftest_degmin; goto filter1; }
        if EQUAL("gcolor"){ SETT.ftest=ftest_gcolor; goto filter1; }
        if EQUAL("component"){ SETT.ftest=ftest_component; goto filter1; }
        if EQUAL("cut-vertex"){ SETT.ftest=ftest_cutvertex; goto filter1; }
        if EQUAL("radius"){ SETT.ftest=ftest_radius; goto filter1; }
        if EQUAL("girth"){ SETT.ftest=ftest_girth; goto filter1; }
        if EQUAL("diameter"){ SETT.ftest=ftest_diameter; goto filter1; }
        if EQUAL("hyper"){ SETT.ftest=ftest_hyper; goto filter1; }
        if EQUAL("tw"){ SETT.ftest=ftest_tw; goto filter1; }
        if EQUAL("forest"){ SETT.ftest=ftest_forest; goto filter1; }
        if EQUAL("minor-inv"){ SETT.ftest=ftest_minor_inv; c=34; goto filter2; }
        if EQUAL("sub"){ SETT.ftest=ftest_sub; c=34; goto filter2; }
        if EQUAL("sub-inv"){ SETT.ftest=ftest_sub_inv; c=34; goto filter2; }
        if EQUAL("isub"){ SETT.ftest=ftest_isub; c=34; goto filter2; }
        if EQUAL("isub-inv"){ SETT.ftest=ftest_isub_inv; c=34; goto filter2; }
        if EQUAL("iso"){ SETT.ftest=ftest_iso; c=34; goto filter2; }
        if EQUAL("minus"){ SETT.ftest=ftest_minus; c=2; goto filter2; }
        if EQUAL("minus-id"){ SETT.ftest=ftest_minus_id; c=10; goto filter2; }
        /* alias */
        if EQUAL("connected"){ SETT.ftest=ftest_component;
            ReadRange("1",FPARAM); goto filter0; }
        if EQUAL("bipartite"){ SETT.ftest=ftest_gcolor;
            ReadRange("<3",FPARAM); goto filter0; }
        if EQUAL("isforest"){ SETT.ftest=ftest_forest;
            ReadRange("t",FPARAM); goto filter0; }
        if EQUAL("istree"){ SETT.ftest=ftest_forest;
            ReadRange("1",FPARAM); goto filter0; }
        if EQUAL("cycle"){ SETT.ftest=ftest_forest;
            k=1-k; ReadRange("t",FPARAM); goto filter0; }
        if EQUAL("all"){ SETT.ftest=ftest_vertex;
            ReadRange("t",FPARAM); goto filter0; }
        FatalError(14); /* l'option après -filter n'a pas été trouvée */
      }
    if EQUAL("-check"){ NextArg(&i);
        if(SETT.check>CHECK_ON) FatalError(27); /* on ne devrait jamais avoir deux fois -check */
        if(CPARAM==NULL) ALLOC(CPARAM,PARAMSIZE); /* alloue les paramètres */
        if EQUAL("bfs"){
            SETT.check=CHECK_BFS;
          check0:
            i++;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("iso"){
            SETT.check=CHECK_ISO;
          check1:
            MEM(CPARAM,0,int)=++i;
            GetArgInc(&i); /* pour vérifier si i existe */
            goto fin;
          }
        if(EQUAL("deg")||EQUAL("edge")||EQUAL("edges")){
          SETT.check=CHECK_DEG;
        check_fin:
          i++;
          goto fin;
        }
        if EQUAL("paths"){ i++;
            SETT.check=CHECK_PATHS;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            MEM(CPARAM,sizeof(int),int)=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("ps1x"){ i++;
            SETT.check=CHECK_PS1x;
            MEM(CPARAM,0,int)=atoi(GetArgInc(&i));
            for(k=MEM(CPARAM,0,int);k>=1;k--){ /* met les arguments à l'envers */
              MEM(CPARAM,(2*k-1)*sizeof(int),int)=atoi(GetArgInc(&i));
              MEM(CPARAM,(2*k)*sizeof(int),int)=atoi(GetArgInc(&i));
            }
            goto fin;
          }
        if EQUAL("routing"){ NextArg(&i);
            SETT.format=F_no; /* pour tous les routing schemes */
            if EQUAL("hash"){ NextArg(&i);
                for(;;){ /* pour faire break (importants à cause des i++) */
                  if EQUAL("mix")    { NextArg(&i); SETT.hash=H_MIX; break; }
                  if EQUAL("prime")  { NextArg(&i); SETT.hash=H_PRIME; break; }
                  if EQUAL("shuffle"){ NextArg(&i); SETT.hash=H_SHUFFLE; break; }
                  if EQUAL("mod")    { NextArg(&i); SETT.hash=H_MOD; break; }
                  FatalError(40); /* option après "hash" non trouvé */
                }
              }
            SCENARIO.mode=SC_NONE; /* par défaut aucun scenario */
            SCENARIO.dist=1; /* par défaut on stocke les distance */
            if EQUAL("scenario"){ NextArg(&i);
                if EQUAL("nomem"){ NextArg(&i); SCENARIO.dist=0; }
                for(;;){ /* pour faire break (importants à cause des i++) */
                  if EQUAL("none")  { NextArg(&i); SCENARIO.mode=SC_NONE; break; }
                  if EQUAL("all")   { NextArg(&i); SCENARIO.mode=SC_ALL; break; }
                  if EQUAL("npairs"){ NextArg(&i); SCENARIO.mode=SC_NPAIRS; break; }
                  if EQUAL("edges") { NextArg(&i); SCENARIO.mode=SC_EDGES; break; }
                  if EQUAL("one")   { i++;
                      SCENARIO.mode=SC_ONE;
                      SCENARIO.u=atoi(GetArgInc(&i));
                      i--;NextArg(&i);
                      break;
                    }
                  if EQUAL("until"){ i++;
                      SCENARIO.mode=SC_UNTIL;
                      SCENARIO.stretch=atof(GetArgInc(&i));
                      i--;NextArg(&i);
                      break;
                    }
                  if EQUAL("pair"){ i++;
                      long p=atol(GetArgInc(&i));
                      SCENARIO.u=abs((int)p);
                      if(p<0L){
                        if(-p>(long)INT_MAX) FatalError(46);
                        SCENARIO.mode=SC_PAIR;
                      }else{
                        SCENARIO.mode=SC_UV;
                        SCENARIO.v=atoi(GetArgInc(&i));
                      }
                      i--;NextArg(&i);
                      break;
                    }
                  FatalError(41);
                }
              }
            if EQUAL("cluster"){ SETT.check=CHECK_RS_CLUSTER; goto check0; }
            if EQUAL("dcr"){ SETT.check=CHECK_RS_DCR; goto check0; }
            if EQUAL("agmnt"){ SETT.check=CHECK_RS_AGMNT; goto check0; }
            if EQUAL("bc"){ SETT.check=CHECK_RS_BC; goto check0; }
            if EQUAL("hdlbr"){ SETT.check=CHECK_RS_HDLBR; goto check0; }
            if EQUAL("tzrplg"){ i++;
                SETT.check=CHECK_RS_TZRPLG;
                MEM(CPARAM,0,double)=atof(GetArgInc(&i));
                goto fin;
              }
            FatalError(39);
          }
        if EQUAL("dfs"){ SETT.check=CHECK_DFS; goto check0; }
        if EQUAL("bellman"){ SETT.check=CHECK_BELLMAN; goto check0; }
        if EQUAL("kcolor"){ SETT.check=CHECK_KCOLOR; goto check0; }
        if EQUAL("prune"){ SETT.check=CHECK_PRUNE; SETT.format=F_no; goto check0; }
        if EQUAL("kcolorsat"){ SETT.check=CHECK_KCOLORSAT; SETT.format=F_no; goto check0; }
        if EQUAL("kindepsat"){ SETT.check=CHECK_KINDEPSAT; SETT.format=F_no; goto check0; }
        if EQUAL("subdiv"){ SETT.check=CHECK_SUBDIV; SETT.format=F_no; goto check0; }
        if EQUAL("ball"){ SETT.check=CHECK_BALL; goto check0; }
        //
        if(EQUAL("sub")||EQUAL("span")){ SETT.check=CHECK_SUB; goto check1; }
        if EQUAL("isub"){ SETT.check=CHECK_ISUB; goto check1; }
        if EQUAL("minor"){ SETT.check=CHECK_MINOR; goto check1; }
        //
        if EQUAL("degenerate"){ SETT.check=CHECK_DEGENERATE; goto check_fin; }
        if EQUAL("gcolor"){ SETT.check=CHECK_GCOLOR; goto check_fin; }
        if EQUAL("ps1"){ SETT.check=CHECK_PS1; goto check_fin; }
        if EQUAL("ps1b"){ SETT.check=CHECK_PS1b; goto check_fin; }
        if EQUAL("ps1c"){ SETT.check=CHECK_PS1c; goto check_fin; }
        if EQUAL("twdeg"){ SETT.check=CHECK_TWDEG; goto check_fin; }
        if EQUAL("tw"){ SETT.check=CHECK_TW; goto check_fin; }
        if EQUAL("girth"){ SETT.check=CHECK_GIRTH; goto check_fin; }
        if EQUAL("info"){ SETT.check=CHECK_INFO; SETT.format=F_no; goto check_fin; }
        if(EQUAL("simplify")){ SETT.check=CHECK_SIMPLIFY; SETT.format=F_no; goto check_fin; }
        if EQUAL("stretch"){ SETT.check=CHECK_STRETCH; goto check_fin; }
        if EQUAL("maincc"){ SETT.check=CHECK_MAINCC; SETT.format=F_no; goto check_fin; }
        if(EQUAL("ncc")||EQUAL("connected")){ SETT.check=CHECK_NCC; goto check_fin; }
        if EQUAL("diameter"){ SETT.check=CHECK_DIAMETER; goto check_fin; }
        if EQUAL("volm"){ SETT.check=CHECK_VOLM; goto check_fin; }
        if EQUAL("radius"){ SETT.check=CHECK_RADIUS; goto check_fin; }
        FatalError(12); /* l'option après -check n'a pas été trouvée */
      }

    /*******************/
    /* graphes de base */
    /*******************/

    if EQUAL("tutte"){
        Q->adj=tutte;
      param0:
        CheckHelp(&i); /* CheckHelp() au lieu de i++ car aucun paramètre */
        goto fin;
      }
    if EQUAL("prime"){
        Q->adj=prime;
      param1:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("arboricity"){
        Q->adj=arboricity;
      param2:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("sat"){
        Q->adj=sat;
      param3:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("ringarytree"){
        Q->adj=ringarytree;
      param4:
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[3]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("unok"){
        Q->adj=unok; SETT.pos=1;
      //param5: // non utilisé
        i++;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[3]=atoi(GetArgInc(&i));
        Q->param[4]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("grid"){
        Q->adj=grid;
      param_grid: // "p_1 ... p_n ." -> param[0]=n, param[1..n] = p_i
        k=++i; while(strcmp(GetArgInc(&i),".")); // NB: i-k = taille séquence avec "."
        if(i-k>PARMAX) REALLOC(Q->param,i-k); // extension du tableau
        for(t=k;t<i;t++) Q->param[t-k+1]=atoi(CLI.argv[t]); // lit les valeurs
        Q->param[0]=i-k-1; // nombre de valeurs sans le "."
        goto fin;
      }
    if EQUAL("hypercube"){
        Q->adj=grid;
      param_hypercube:
        i++;
        int d=atoi(GetArgInc(&i));
        if(d+1>PARMAX){ free(Q->param); ALLOC(Q->param,d+1); }
        for(k=1;k<=d;k++) Q->param[k]=2;
        Q->param[0]=d;
        goto fin;
      }
    if EQUAL("udg"){ i++;
        Q->adj=udg; SETT.pos=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        if(Q->dparam[0]<0) Q->dparam[0]=sqrt(log((double)Q->param[0])/(double)Q->param[0]);
        /* Threshold théorique rc (cf. [EMY07], Theorem 6 avec d=p=2):
           pour n=10,    rc=0.4798
           pour n=100,   rc=0.2145
           pour n=1000,  rc=0.08311
           pour n=10000, rc=0.03034
         */
        goto fin;
      }
    if EQUAL("squashed"){ i++;
        Q->adj=squashed;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        if(Q->dparam[0]<0) Q->dparam[0]=1.0/3; /* proba par défaut */
        Q->dparam[0]=CheckProba(Q->dparam[0]);
        goto fin;
      }
    if EQUAL("rig"){ i++;
        Q->adj=rig;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[0]=max(Q->param[0],1); /* n>0 */
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[1]=max(Q->param[1],1); /* k>0 */
        Q->dparam[0]=atof(GetArgInc(&i));
        if(Q->dparam[0]<0){
          Q->dparam[0]=log((double)Q->param[0])/(double)Q->param[1];
          if(Q->param[1]>Q->param[0]) Q->dparam[0]=sqrt(Q->dparam[0]/(double)Q->param[0]);
        }
        Q->dparam[0]=CheckProba(Q->dparam[0]); /* proba */
        goto fin;
      }
    if EQUAL("rplg"){ i++;
        Q->adj=rplg;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("thetagone"){ i++;
        Q->adj=thetagone; SETT.pos=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        Q->dparam[0]=CheckProba(atof(GetArgInc(&i)));
        goto fin;
      }
    if(EQUAL("deltohedron")||EQUAL("trapezohedron")){ i++;
        Q->adj=deltohedron;
        Q->param[0]=(atoi(GetArgInc(&i))<<1);
        goto fin;
      }
    if EQUAL("load"){
      param_load:
        i++;
        Q->adj=load;
        Q->sparam=strdup(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("ngon2"){ i++;
        SETT.pos=1;
        Q->adj=ngon2;
        Q->sparam=strdup(GetArgInc(&i));
        Q->param[0]=strlen(Q->sparam)/2+1;
        if(t>PARMAX){ free(Q->param); ALLOC(Q->param,t); }
        for(k=1;k<=Q->param[0];k++) Q->param[k]=atoi(GetArgInc(&i)); // lit les valeurs
        goto fin;
      }
    if EQUAL("rlt"){ i++;
        Q->adj=rlt;
        SETT.pos=1; SETT.round=0; SETT.XYtype=XY_MESH;
        Q->param[0]=SETT.Ymesh=atoi(GetArgInc(&i)); // nb de colonnes
        Q->param[1]=SETT.Xmesh=atoi(GetArgInc(&i)); // nb de lignes
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("alkane"){ NextArg(&i);
        Q->adj=alkane; SETT.label=1;
        Q->param[0]=-1;
        if(EQUAL("normal")||EQUAL("no")) Q->param[0]=ALK_NOR;
        if(EQUAL("cyclo") ||EQUAL("cy")) Q->param[0]=ALK_CYC;
        if(EQUAL("iso")   ||EQUAL("is")) Q->param[0]=ALK_ISO;
        if(EQUAL("neo")   ||EQUAL("ne")) Q->param[0]=ALK_NEO;
        if(EQUAL("sec")   ||EQUAL("se")) Q->param[0]=ALK_SEC;
        if(EQUAL("tert")  ||EQUAL("te")) Q->param[0]=ALK_TER;
        if(Q->param[0]<0) FatalError(6);
        i++;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if SUFFIX("ane"){
        Q->param[0]=ALK_NOR; Q->param[1]=-1;
        if PREFIX("cyclo-")  Q->param[0]=ALK_CYC;
        if PREFIX("iso-")    Q->param[0]=ALK_ISO;
        if PREFIX("neo-")    Q->param[0]=ALK_NEO;
        if PREFIX("sec-")    Q->param[0]=ALK_SEC;
        if PREFIX("tert-")   Q->param[0]=ALK_TER;
        if SUFFIX("ethane")  Q->param[1]=2; // "ethane" prefix de "methane"
        if SUFFIX("methane") Q->param[1]=1; // attention à l'ordre
        if SUFFIX("propane") Q->param[1]=3;
        if SUFFIX("butane")  Q->param[1]=4;
        if SUFFIX("pentane") Q->param[1]=5;
        if SUFFIX("hexane")  Q->param[1]=6;
        if SUFFIX("heptane") Q->param[1]=7;
        if SUFFIX("octane")  Q->param[1]=8;
        if SUFFIX("nonane")  Q->param[1]=9;
        if SUFFIX("alkane"){ i++; Q->param[1]=atoi(GetArgInc(&i)); }
        if(Q->param[1]>=0){ Q->adj=alkane; SETT.label=1; goto param0; }
      }

    /* graphes de base avec type de paramètres déjà rencontrés */

    if EQUAL("clebsch"){ Q->adj=clebsch; goto param_hypercube; }
    if EQUAL("loadc"){ SETT.loadc=1; SETT.format=F_no; goto param_load; }
    //
    if EQUAL("ring"){ Q->adj=ring; goto param_grid; }
    if EQUAL("cage"){ Q->adj=cage; goto param_grid; }
    if EQUAL("bdrg"){ Q->adj=bdrg; goto param_grid; }
    if EQUAL("fdrg"){ Q->adj=fdrg; goto param_grid; }
    if EQUAL("ggosset"){ Q->adj=ggosset; goto param_grid; }
    if EQUAL("rectree"){ Q->adj=rectree; goto param_grid; }
    if EQUAL("rpartite"){ Q->adj=rpartite; goto param_grid; }
    if EQUAL("aqua"){ Q->adj=aqua; Q->directed=1; goto param_grid; }
    if EQUAL("collatz"){ Q->adj=collatz; Q->directed=Q->loop=1; goto param_grid; }
    //
    if EQUAL("icosahedron"){ Q->adj=icosahedron; goto param0; }
    if EQUAL("rdodecahedron"){ Q->adj=rdodecahedron; goto param0; }
    if EQUAL("herschel"){ Q->adj=herschel; goto param0; }
    if EQUAL("goldner-harary"){ Q->adj=goldner_harary; goto param0; }
    if EQUAL("triplex"){ Q->adj=triplex; goto param0; }
    if EQUAL("jaws"){ Q->adj=jaws; goto param0; }
    if EQUAL("starfish"){ Q->adj=starfish; goto param0; }
    if EQUAL("fritsch"){ Q->adj=fritsch; goto param0; }
    if EQUAL("zamfirescu"){ Q->adj=zamfirescu; goto param0; }
    if EQUAL("hatzel"){ Q->adj=hatzel; goto param0; }
    if EQUAL("soifer"){ Q->adj=soifer; goto param0; }
    if EQUAL("poussin"){ Q->adj=poussin; goto param0; }
    if EQUAL("errera"){ Q->adj=errera; goto param0; }
    if EQUAL("kittell"){ Q->adj=kittell; goto param0; }
    if EQUAL("frucht"){ Q->adj=frucht; goto param0; }
    if EQUAL("moser"){ Q->adj=moser; goto param0; }
    if EQUAL("markstrom"){ Q->adj=markstrom; goto param0; }
    if EQUAL("robertson"){ Q->adj=robertson; goto param0; }
    if EQUAL("heawood4"){ Q->adj=heawood4; goto param0; }
    if EQUAL("wiener-araya"){ Q->adj=wiener_araya; goto param0; }
    if EQUAL("hgraph"){ Q->adj=hgraph; goto param0; }
    if(EQUAL("rgraph")||EQUAL("fish")){ Q->adj=rgraph; goto param0; }
    if EQUAL("cricket"){ Q->adj=cricket; goto param0; }
    if EQUAL("moth"){ Q->adj=moth; goto param0; }
    if EQUAL("dart"){ Q->adj=dart; goto param0; }
    if EQUAL("antenna"){ Q->adj=antenna; goto param0; }
    if EQUAL("suzuki"){ Q->adj=suzuki; goto param0; }
    if EQUAL("bull"){ Q->adj=bull; goto param0; }
    if EQUAL("harborth"){ Q->adj=harborth; goto param0; }
    if EQUAL("doily"){ Q->adj=doily; goto param0; }
    if EQUAL("schlafli"){ Q->adj=schlafli; goto param0; }
    //
    if EQUAL("gear"){ Q->adj=gear; goto param1; }
    if EQUAL("pstar"){ Q->adj=pstar; Q->param[1]=2; goto param1; }
    if EQUAL("paley"){ Q->adj=paley; goto param1; }
    if(EQUAL("comb")||EQUAL("centipede")){ Q->adj=comb; goto param1; }
    if EQUAL("sunlet"){ Q->adj=sunlet; goto param1; }
    if EQUAL("mycielski"){ Q->adj=mycielski; goto param1; }
    if EQUAL("treep"){ Q->adj=treep; goto param1; }
    if EQUAL("halin"){ Q->adj=halin; goto param1; }
    if EQUAL("windmill"){ Q->adj=windmill; goto param1; }
    if EQUAL("interval"){ Q->adj=interval; goto param1; }
    if EQUAL("circle"){ Q->adj=circle; goto param1; }
    if EQUAL("permutation"){ Q->adj=permutation; goto param1; }
    if EQUAL("pancake"){ Q->adj=pancake; goto param1; }
    if EQUAL("bpancake"){ Q->adj=bpancake; goto param1; }
    if EQUAL("crown"){ Q->adj=crown; goto param1; }
    if EQUAL("shuffle"){ Q->adj=shuffle; goto param1; }
    if EQUAL("flip"){ Q->adj=flip; goto param1; }
    if EQUAL("apollonian"){ Q->adj=apollonian; goto param1; }
    if EQUAL("flower_snark"){ Q->adj=flower_snark; goto param1; }
    if EQUAL("gabriel"){ Q->adj=gabriel; SETT.pos=1; goto param1; }
    if EQUAL("sgabriel"){ Q->adj=sgabriel; SETT.pos=1; /*SETT.format=F_userdot;*/ goto param1; }
    if EQUAL("rng"){ Q->adj=rng; SETT.pos=1; goto param1; }
    if EQUAL("mst"){ Q->adj=mst; SETT.pos=1; goto param1; }
    if EQUAL("mikado"){ Q->adj=mikado; SETT.pos=1; goto param1; }
    if EQUAL("antiprism"){ Q->adj=antiprism; Q->param[1]=1; goto param1; }
    if EQUAL("butterfly"){ Q->adj=butterfly; goto param1; }
    if EQUAL("matching"){ Q->adj=matching; goto param1; }
    if EQUAL("polygon"){ Q->adj=polygon; goto param1; }
    if EQUAL("cactus"){ Q->adj=cactus; goto param1; }
    if EQUAL("helm"){ Q->adj=helm; goto param1; }
    if EQUAL("haar"){ Q->adj=haar; goto param1; }
    if EQUAL("margulis"){ Q->adj=margulis; goto param1; }
    if EQUAL("parachute"){ Q->adj=parachute; goto param1; }
    if EQUAL("biggs"){ Q->adj=biggs; goto param1; }
    if EQUAL("tree_fibo"){ Q->directed=1; Q->adj=tree_fibo; goto param1; }
    //
    if EQUAL("kout"){ Q->adj=kout; goto param2; }
    if EQUAL("ktree"){ Q->adj=ktree; Q->param[2]=0; goto param2; }
    if EQUAL("gpetersen"){ Q->adj=gpetersen; goto param2; }
    if EQUAL("debruijn"){ Q->adj=debruijn; goto param2; }
    if EQUAL("kautz"){ Q->adj=kautz; goto param2; }
    if EQUAL("gpstar"){ Q->adj=gpstar; goto param2; }
    if EQUAL("hexagon"){ Q->adj=hexagon; goto param2; }
    if EQUAL("whexagon"){ Q->adj=whexagon; goto param2; }
    if EQUAL("hanoi"){ Q->adj=hanoi; goto param2; }
    if EQUAL("sierpinski"){ Q->adj=sierpinski; goto param2; }
    if EQUAL("banana"){ Q->adj=banana; goto param2; }
    if EQUAL("kpage"){ Q->adj=kpage; goto param2; }
    if EQUAL("line-graph"){ Q->adj=linegraph; goto param2; }
    if EQUAL("linial"){ Q->adj=linial; goto param2; }
    if EQUAL("linialc"){ Q->adj=linialc; goto param2; }
    if EQUAL("expander"){ Q->adj=expander; goto param2; }
    if EQUAL("fan"){ Q->adj=fan; goto param2; }
    if EQUAL("split"){ Q->adj=split; goto param2; }
    if EQUAL("behrend"){ Q->adj=behrend; goto param2; }
    if EQUAL("turan"){ Q->adj=turan; goto param2; }
    if EQUAL("klein"){ Q->adj=klein; SETT.pos=1; goto param2; }
    if EQUAL("knng"){ Q->adj=knng; SETT.pos=1; goto param2; }
    if EQUAL("tree_part"){ Q->directed=1; Q->adj=tree_part; goto param2; }
    if EQUAL("tree_binom"){ Q->directed=1; Q->adj=tree_binom; goto param2; }
    //
    if EQUAL("rarytree"){ Q->adj=rarytree; goto param3; }
    if EQUAL("barbell"){ Q->adj=barbell; goto param3; }
    if EQUAL("planar"){ Q->adj=planar; goto param3; }
    if EQUAL("hyperbolic"){ Q->adj=hyperbolic; goto param3; }
    if EQUAL("kneser"){ Q->adj=kneser; goto param3; }
    if EQUAL("pat"){ Q->adj=pat; SETT.pos=1; goto param3; }
    if EQUAL("uno"){ Q->adj=uno; SETT.pos=1; goto param3; }
    if EQUAL("ngon"){ Q->adj=ngon; SETT.pos=1; goto param3; }
    if EQUAL("wpsl") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=0; goto param3; }
    if EQUAL("wpsld"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=1; goto param3; }
    if EQUAL("upsl") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=2; goto param3; }
    if EQUAL("upsld"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=3; goto param3; }
    if EQUAL("wdis") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=4; goto param3; }
    if EQUAL("wdisd"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=5; goto param3; }
    if EQUAL("udis") { Q->adj=wpsl; SETT.pos=1; Q->param[3]=6; goto param3; }
    if EQUAL("udisd"){ Q->adj=wpsl; SETT.pos=1; Q->param[3]=7; goto param3; }
    //
    if EQUAL("chess"){ Q->adj=chess; goto param4; }

    /********************/
    /* graphes composés */
    /********************/

    if EQUAL("theta"){ i++;
        Q->adj=thetagone; SETT.pos=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=3;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[2]=max(1,Q->param[2]);
        Q->dparam[0]=6.0/Q->param[2];
        goto fin;
      }
    if EQUAL("dtheta"){ i++;
        Q->adj=thetagone; SETT.pos=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=3;
        Q->param[2]=atoi(GetArgInc(&i))/2;
        Q->param[2]=max(1,Q->param[2]);
        Q->dparam[0]=3.0/Q->param[2];
        goto fin;
      }
    if EQUAL("yao"){ i++;
        Q->adj=thetagone; SETT.pos=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=0;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[2]=max(1,Q->param[2]);
        Q->dparam[0]=2.0/Q->param[2];
        goto fin;
      }
    if EQUAL("path"){ i++;
        Q->adj=grid;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("torus"){ i++;
        Q->adj=grid;
        Q->param[0]=2;
        Q->param[1]=-atoi(GetArgInc(&i));
        Q->param[2]=-atoi(GetArgInc(&i));
        goto fin;
    }
    if EQUAL("mesh"){ i++;
        Q->adj=grid;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("mobius"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->param[0]=3;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        Q->param[3]=Q->param[1]/2;
        goto fin;
      }
    if EQUAL("ladder"){ i++;
        Q->adj=grid;
        Q->param[0]=Q->param[1]=2;
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("johnson"){ i++;
        Q->adj=kneser;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=Q->param[1]-2;
        Q->not=!Q->not;
        goto fin;
      }
    if EQUAL("odd"){ i++;
        Q->adj=kneser;
        int n=atoi(GetArgInc(&i));
        Q->param[0]=2*n-1;
        Q->param[1]=n-1;
        Q->param[2]=0;
        goto fin;
      }
    if EQUAL("star"){ i++;
        Q->adj=rpartite;
        Q->param[0]=2;
        Q->param[1]=1;
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("bipartite"){ i++;
        Q->adj=rpartite;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("clique"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->not=!Q->not;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("cycle"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        goto fin;
      }
    if EQUAL("star-polygon"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        SETT.pos=1;
        SETT.XYtype=XY_DISK;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        goto fin;
      }
    if EQUAL("convex-polygon"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        SETT.pos=1;
        SETT.XYtype=XY_CONVEX;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1;
        goto fin;
      }
    if(EQUAL("stable")||EQUAL("empty")){ i++;
      Q->adj=ring; // attention ! paramètres de type "grid"
      Q->param[0]=1;
      Q->param[1]=atoi(GetArgInc(&i));
      goto fin;
    }
    if EQUAL("point"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        SETT.pos=1;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("random"){ i++;
        Q->adj=ring; // attention ! paramètres de type "grid"
        Q->not=!Q->not;
        Q->param[0]=1;
        Q->param[1]=atoi(GetArgInc(&i));
        SETT.dele=1-atof(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("cylinder"){ i++;
        Q->adj=grid;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=-atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("caterpillar"){ i++;
        //Q->adj=grid;
        //k=atoi(GetArgInc(&i)); /* nb de sommets total */
        //STAR=randomu(k); /* entre 0...k-1 sommets de deg=1. Active l'opération star() */
        //Q->param[0]=1;
        //Q->param[1]=k-STAR; /* Q->param[0]=nb de sommets du chemin, qui est >=1 */
        Q->adj=NULL; // graphe désactivé
        goto fin;
      }
    if EQUAL("sunflower"){ i++;
        Q->adj=cage;
        Q->param[0]=3;
        Q->param[1]=2*atoi(GetArgInc(&i));
        Q->param[2]=2;
        Q->param[3]=0;
        goto fin;
      }
    if EQUAL("wheel"){ i++;
        Q->adj=ringarytree;
        Q->param[0]=1;
        Q->param[1]=0;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[3]=2;
        goto fin;
      }
    if(EQUAL("tadpole")||EQUAL("dragon")){ i++;
      Q->adj=barbell;
      Q->param[0]=-atoi(GetArgInc(&i));
      Q->param[1]=1;
      Q->param[2]=atoi(GetArgInc(&i));
      goto fin;
    }
    if EQUAL("pan"){ i++;
        Q->adj=barbell;
        Q->param[0]=-atoi(GetArgInc(&i));
        Q->param[1]=1;
        Q->param[2]=1;
        goto fin;
      }
    if EQUAL("web"){ i++;
        Q->adj=ringarytree;
        Q->param[2]=atoi(GetArgInc(&i));
        Q->param[0]=atoi(GetArgInc(&i));
        Q->param[1]=1;
        Q->param[3]=2;
        goto fin;
      }
    if EQUAL("percolation"){ i++;
        Q->adj=udg; SETT.pos=1; SETT.XYtype=XY_MESH; SETT.round=0;
        SETT.Xmesh=atoi(GetArgInc(&i));
        SETT.Ymesh=atoi(GetArgInc(&i));
        Q->param[0]=SETT.Xmesh*SETT.Ymesh; /* nombre de sommets */
        Q->dparam[0]=1; /* rayon */
        SETT.dele=1-CheckProba(atof(GetArgInc(&i))); /* proba existence arête */
        SETT.norm=NORM_L1;
        goto fin;
      }
    if EQUAL("hudg"){ i++; /* paramétrage à revoir */
        Q->adj=udg; SETT.pos=1;
        Q->param[0]=atoi(GetArgInc(&i));
        Q->dparam[0]=atof(GetArgInc(&i));
        SETT.XYtype=XY_HYPER;
        SETT.XYpower=Q->dparam[0];
        SETT.norm=NORM_HYPER;
        goto fin;
      }
    if EQUAL("plrg"){ i++;
        Q->adj=bdrg;
        int *S=power_law_seq(atoi(GetArgInc(&i)),atof(GetArgInc(&i)),NULL);
        if(S==NULL) FatalError(6);
        // attention ! S pourrait être de taille < PARMAX
        if(S[0]+1<PARMAX) REALLOC(S,PARMAX);
        free(Q->param); Q->param=S;
        goto fin;
      }
    if EQUAL("cubic"){ i++;
        Q->adj=fdrg;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=3;
        goto fin;
      }
    if EQUAL("regular"){ i++;
        Q->adj=fdrg;
        Q->param[0]=2;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=atoi(GetArgInc(&i));
        goto fin;
      }
    if EQUAL("syracuse"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=5;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1; Q->param[3]=0;
        Q->param[4]=3; Q->param[5]=1;
        goto fin;
      }
    if EQUAL("kakutami_3x+1"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=5;
        Q->param[1]=atoi(GetArgInc(&i));
        Q->param[2]=1; Q->param[3]=0;
        Q->param[4]=6; Q->param[5]=2;
        goto fin;
      }
    if EQUAL("kakutami_5x+1"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=13;
        Q->param[1]=atoi(GetArgInc(&i));
        //                                 mod6  relation
        Q->param[ 2]= 3; Q->param[3]= 0; //  0    div2
        Q->param[ 4]=30; Q->param[5]= 6; //  1    5x+1
        Q->param[ 6]= 3; Q->param[7]= 0; //  2    div2
        Q->param[ 8]= 2; Q->param[9]= 0; //  3    div3
        Q->param[10]= 3; Q->param[11]=0; //  4    div2
        Q->param[12]=30; Q->param[13]=6; //  5    5x+1
        goto fin;
      }
    if EQUAL("kakutami_7x+1"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=61;
        Q->param[1]=atoi(GetArgInc(&i));
        //                                   mod30  relation
        Q->param[ 2]= 15; Q->param[3]=  0; //  0     div2
        Q->param[ 4]=210; Q->param[5]= 30; //  1     7x+1
        Q->param[ 6]= 15; Q->param[7]=  0; //  2     div2
        Q->param[ 8]= 10; Q->param[9]=  0; //  3     div3
        Q->param[10]= 15; Q->param[11]= 0; //  4     div2
        Q->param[12]=  6; Q->param[13]= 0; //  5     div5
        Q->param[14]= 15; Q->param[15]= 0; //  6     div2
        Q->param[16]=210; Q->param[17]=30; //  7     7x+1
        Q->param[18]= 15; Q->param[19]= 0; //  8     div2
        Q->param[20]= 10; Q->param[21]= 0; //  9     div3
        Q->param[22]= 15; Q->param[23]= 0; // 10     div2
        Q->param[24]=210; Q->param[25]=30; // 11     7x+1
        Q->param[26]= 15; Q->param[27]= 0; // 12     div2
        Q->param[28]=210; Q->param[29]=30; // 13     7x+1
        Q->param[30]= 15; Q->param[31]= 0; // 14     div2
        Q->param[32]= 10; Q->param[33]= 0; // 15     div3
        Q->param[34]= 15; Q->param[35]= 0; // 16     div2
        Q->param[36]=210; Q->param[37]=30; // 17     7x+1
        Q->param[38]= 15; Q->param[39]= 0; // 18     div2
        Q->param[40]=210; Q->param[41]=30; // 19     7x+1
        Q->param[42]= 15; Q->param[43]= 0; // 20     div2
        Q->param[44]= 10; Q->param[45]= 0; // 21     div3
        Q->param[46]= 15; Q->param[47]= 0; // 22     div2
        Q->param[48]=210; Q->param[49]=30; // 23     7x+1
        Q->param[50]= 15; Q->param[51]= 0; // 24     div2
        Q->param[52]=  6; Q->param[53]= 0; // 25     div5
        Q->param[54]= 15; Q->param[55]= 0; // 26     div2
        Q->param[56]= 10; Q->param[57]= 0; // 27     div3
        Q->param[58]= 15; Q->param[59]= 0; // 28     div2
        Q->param[60]=210; Q->param[61]=30; // 29     7x+1
        goto fin;
      }
    if EQUAL("farkas"){ i++;
        Q->adj=collatz;
        Q->directed=Q->loop=1;
        // attention ! paramètres de type "grid"
        Q->param[0]=25;
        Q->param[1]=atoi(GetArgInc(&i));
        //                                 mod12 relation
        Q->param[ 2]= 6; Q->param[3]= 0; //  0    div2
        Q->param[ 4]= 6; Q->param[5]= 6; //  1    (x+1)/2
        Q->param[ 6]= 6; Q->param[7]= 0; //  2    div2
        Q->param[ 8]= 4; Q->param[9]= 0; //  3    div3
        Q->param[10]= 6; Q->param[11]=0; //  4    div2
        Q->param[12]= 6; Q->param[13]=6; //  5    (x+1)/2
        Q->param[14]= 6; Q->param[15]=0; //  6    div2
        Q->param[16]=18; Q->param[17]=6; //  7    (3x+1)/2
        Q->param[18]= 6; Q->param[19]=0; //  8    div2
        Q->param[20]= 4; Q->param[21]=0; //  9    div3
        Q->param[22]= 6; Q->param[23]=0; // 10    div2
        Q->param[24]=18; Q->param[25]=6; // 11    (3x+1)/2
        goto fin;
      }

    /* graphes composés avec type de paramètres déjà rencontrés */

    if EQUAL("tree"){ Q->adj=arboricity; Q->param[1]=1; goto param1; }
    if EQUAL("rbinary"){ Q->adj=rarytree; Q->param[1]=2; Q->param[2]=0; goto param1; }
    if EQUAL("rbinaryz"){ Q->adj=rarytree; Q->param[1]=2; Q->param[2]=1; goto param1; }
    if EQUAL("outerplanar"){ Q->adj=kpage; Q->param[1]=1; goto param1; }
    if EQUAL("squaregraph"){ Q->adj=planar; Q->param[1]=Q->param[2]=4; goto param1; }
    if EQUAL("prism"){ Q->adj=gpetersen; Q->param[1]=1; goto param1; }
    if EQUAL("d-octahedron"){ Q->adj=matching; Q->not=!Q->not; goto param1; }
    if EQUAL("nng"){ Q->adj=knng; Q->param[1]=1; SETT.pos=1; goto param1; }
    if EQUAL("biggs-smith"){ Q->adj=biggs; Q->param[1]=17; goto param1; }
    if EQUAL("binary"){ Q->adj=ringarytree;
        Q->param[1]=Q->param[2]=2;Q->param[3]=0; goto param1; }
    if EQUAL("td-delaunay"){ Q->adj=thetagone;
        SETT.pos=1; Q->param[1]=Q->param[2]=3; Q->dparam[0]=1; goto param1; }
    //
    if EQUAL("kpath"){ Q->adj=ktree; Q->param[2]=1; goto param2; }
    if EQUAL("kstar"){ Q->adj=ktree; Q->param[2]=2; goto param2; }
    if EQUAL("tw"){ Q->adj=ktree; Q->param[2]=0; SETT.dele=.5; goto param2; }
    if EQUAL("pw"){ Q->adj=ktree; Q->param[2]=1; SETT.dele=.5; goto param2; }
    if EQUAL("knight"){ Q->adj=chess; Q->param[2]=1;Q->param[3]=2; goto param2; }
    if EQUAL("camel"){ Q->adj=chess; Q->param[2]=1;Q->param[3]=3; goto param2; }
    if EQUAL("giraffe"){ Q->adj=chess; Q->param[2]=1;Q->param[3]=4; goto param2; }
    if EQUAL("zebra"){ Q->adj=chess; Q->param[2]=2;Q->param[3]=3; goto param2; }
    if EQUAL("antelope"){ Q->adj=chess; Q->param[2]=2;Q->param[3]=4; goto param2; }
    if EQUAL("lollipop"){ Q->adj=barbell; Q->param[2]=0; goto param2; }
    //
    if EQUAL("arytree"){ Q->adj=ringarytree; Q->param[3]=0; goto param3; }

    /* graphes sans paramètres mais composés d'un graphe de base
       contenant des paramètres, on doit donc passer par CheckHelp()
       avec goto param0; */

    // 1 paramètre
    if(EQUAL("cube")||EQUAL("hexahedron")){ Q->adj=crown; Q->param[0]=4; goto param0; }
    if EQUAL("octahedron"){ Q->adj=antiprism; Q->param[0]=3; goto param0; }
    if EQUAL("dodecahedron"){ Q->adj=gpetersen; Q->param[0]=10; Q->param[1]=2; goto param0; }
    if EQUAL("associahedron"){ Q->adj=flip; Q->param[0]=6; goto param0; }
    if EQUAL("tietze"){ Q->adj=flower_snark; Q->param[0]=3; goto param0; }
    if EQUAL("grotzsch"){ Q->adj=mycielski; Q->param[0]=4; goto param0; }
    if EQUAL("egraph"){ Q->adj=comb; Q->param[0]=3; goto param0; }
    if EQUAL("parapluie"){ Q->adj=parachute; Q->not=!Q->not; goto param0; }
    // 2 paramètres
    if EQUAL("nauru"){ Q->adj=pstar; Q->param[0]=4;Q->param[1]=2; goto param0; }
    if EQUAL("hajos"){ Q->adj=sierpinski; Q->param[0]=2;Q->param[1]=3; goto param0; }
    if EQUAL("netgraph"){ Q->adj=sierpinski;Q->not=!Q->not;Q->param[0]=2;Q->param[1]=3; goto param0; }
    if EQUAL("house"){ Q->adj=grid; Q->not=!Q->not; Q->param[0]=1;Q->param[1]=5; goto param0; }
    if EQUAL("tetrahedron"){ Q->adj=ring; Q->not=!Q->not; Q->param[0]=4; Q->param[1]=0; goto param0; }
    if EQUAL("claw"){ Q->adj=rpartite; Q->param[0]=2;Q->param[1]=1;Q->param[2]=3; goto param0; }
    if EQUAL("desargues"){ Q->adj=gpetersen; Q->param[0]=10;Q->param[1]=3; goto param0; }
    if EQUAL("durer"){ Q->adj=gpetersen; Q->param[0]=6;Q->param[1]=2; goto param0; }
    if EQUAL("mobius-kantor"){ Q->adj=gpetersen; Q->param[0]=8;Q->param[1]=3; goto param0; }
    if EQUAL("gem"){ Q->adj=fan; Q->param[0]=4;Q->param[1]=1; goto param0; }
    if EQUAL("diamond"){ Q->adj=fan; Q->param[0]=Q->param[1]=2; goto param0; }
    if EQUAL("cross"){ Q->adj=banana; Q->param[0]=1; Q->param[1]=4; goto param0; }
    if(EQUAL("tgraph")||EQUAL("fork")){ Q->adj=banana;Q->param[0]=1;Q->param[1]=3; goto param0; }
    if EQUAL("ygraph"){ Q->adj=banana; Q->param[0]=3;Q->param[1]=1; goto param0; }
    if EQUAL("cuboctahedron"){ Q->adj=linial; Q->param[0]=4;Q->param[1]=2; goto param0; }
    // 3 paramètres
    if EQUAL("petersen"){ Q->adj=kneser; Q->param[0]=5;Q->param[1]=2;Q->param[2]=0; goto param0; }
    if EQUAL("banner"){ Q->adj=barbell; Q->param[0]=-4;Q->param[1]=1;Q->param[2]=1; goto param0; }
    if EQUAL("paw"){ Q->adj=barbell; Q->param[0]=-3;Q->param[1]=1;Q->param[2]=1; goto param0; }
    if EQUAL("theta0"){ Q->adj=barbell; Q->param[0]=Q->param[1]=-5;Q->param[2]=-2; goto param0; }
    if EQUAL("utility"){ Q->adj=rpartite; Q->param[0]=2;Q->param[1]=Q->param[2]=3; goto param0; }
    if EQUAL("domino"){ Q->adj=grid; Q->param[0]=Q->param[1]=2;Q->param[2]=3; goto param0; }
    if EQUAL("kite"){ Q->adj=banana; Q->not=!Q->not;Q->param[0]=1;Q->param[1]=3; goto param0; }
    if EQUAL("hourglass"){ Q->adj=barbell; Q->param[0]=Q->param[1]=3;Q->param[2]=0; goto param0; }
    // 4 paramètres
    if EQUAL("wagner"){ Q->adj=ring;
        Q->param[0]=3;
        Q->param[1]=8;
        Q->param[2]=1; Q->param[3]=4;
        goto param0;
      }
    if EQUAL("heawood"){ Q->adj=cage;
        Q->param[0]=3;
        Q->param[1]=14;
        Q->param[2]=5; Q->param[3]=-5;
        goto param0;
      }
    if EQUAL("franklin"){ Q->adj=cage;
        Q->param[0]=3;
        Q->param[1]=12;
        Q->param[2]=5; Q->param[3]=-5;
        goto param0;
      }
    // 5 paramètres
    if EQUAL("mcgee"){ Q->adj=cage;
        Q->param[0]=4;
        Q->param[1]=24;
        Q->param[2]=12; Q->param[3]=7; Q->param[4]=-7;
        goto param0;
      }
    if EQUAL("bidiakis"){ Q->adj=cage;
        Q->param[0]=4;
        Q->param[1]=12;
        Q->param[2]=-4; Q->param[3]=6; Q->param[4]=4;
        goto param0;
      }
    // 6 paramètres
    if EQUAL("dyck"){ Q->adj=cage;
        Q->param[0]=5;
        Q->param[1]=32;
        Q->param[2]=5; Q->param[3]=0; Q->param[4]=13; Q->param[5]=-13;
        goto param0;
      }
    if EQUAL("gosset"){ Q->adj=ggosset;
        Q->param[0]=5;
        Q->param[1]=8;
        Q->param[2]=2; Q->param[3]=3; Q->param[4]=6; Q->param[5]=-1;
        goto param0;
      }
    // 8 paramètres
    if EQUAL("pappus"){ Q->adj=cage;
        Q->param[0]=7;
        Q->param[1]=18;
        Q->param[2]=5; Q->param[3]=7; Q->param[4]=-7;
        Q->param[5]=7; Q->param[6]=-7; Q->param[7]=-5;
        goto param0;
      }
    if EQUAL("tutte-coexter"){ Q->adj=cage;
        Q->param[0]=7;
        Q->param[1]=30;
        Q->param[2]=-7; Q->param[3]=9; Q->param[4]=13;
        Q->param[5]=-13; Q->param[6]=-9; Q->param[7]=7;
        goto param0;
      }
    if EQUAL("gray"){ Q->adj=cage;
        Q->param[0]=7;
        Q->param[1]=54;
        Q->param[2]=7; Q->param[3]=-7;
        Q->param[4]=25; Q->param[5]=-25; Q->param[6]=13; Q->param[7]=-13;
        goto param0;
      }
    // 14 paramètres
    if EQUAL("chvatal"){ Q->adj=cage;
        Q->param[0]=13;
        Q->param[1]=12;
        Q->param[2]=Q->param[4]=Q->param[7]=Q->param[10]=Q->param[12]=Q->param[13]=3;
        Q->param[3]=Q->param[5]=Q->param[6]=Q->param[8]=6;
        Q->param[9]=Q->param[11]=-3;
        goto param0;
      }

  fin:
    if(j==i){
      if PREFIX("-") FatalError(2); /* option non trouvée */
      FatalError(10); /* graphe non trouvé */
    }

  } /* fin du while(i<CLI.argc) ... */

  if((Q->adj==NULL)&&(SETT.family==NULL)) FatalError(10); // graphe non trouvé
  if(SETT.family) goto check; // cas d'une option -filter, on saute à la fin

  /* options qui ne vont pas ensemble */

  if((SETT.loadc)&&(SETT.permute||Q->not)) FatalError(29); // options incompatibles
  if((SETT.loadc)&&(SETT.check<=CHECK_ON)) FatalError(30); // manque -check


  /***********************************

           CŒUR DU GÉNÉRATEUR

  ***********************************/

  /* initialisation du graphe, calcule Q->n avant la suppression
     éventuelle de sommets, lit le graphe Q->G si adj=load, détermine
     (Q->xpos,Q->ypos) si graphe géométrique */

  Q->code=QUERY_INIT; Q->seed=SETT.seed; // seed au moment de l'initialisation du graphe
  if(Q->adj(Q)&&(Q->error)) FatalError(Q->error); // exécute l'init, vérifie code erreur
  if(Q->n<0) Q->n=0; // ne devrait jamais arriver

  if(SETT.loadc){ SETT.GF=Q->G; GRAPH.NF=Q->n; Q->adj=NULL; goto check; } // saute la génération d'arêtes
  if(SETT.pos && Q->xpos==NULL) InitXY(Q); // il faut déterminer les positions (si pas déjà fait)
  if(abs(SETT.label)==1) SETT.permute=0; // si on souhaite les labels d'origine, on ne permute rien

  ALLOC(GRAPH.V,Q->n);       // GRAPH.V[i]=étiquette du sommet i, -1 si i est supprimé
  ALLOC(GRAPH.VF,Q->n);      // GRAPH.VF[j]=indice du j-ème sommet non supprimé
  GRAPH.NF=InitVertex(Q->n,SETT.delv); // initialise GRAPH.V[i], GRAPH.VF[i] et renvoie GRAPH.NF=#sommets final
  ALLOC(GRAPH.INC,Q->n);     // GRAPH.INC[i]=1 ssi i possède un voisin, 0 si sommet isolé
  for(j=0;j<GRAPH.NF;j++) GRAPH.INC[GRAPH.VF[j]]=0; // au départ que des sommets isolés (=deg 0)

  /* constantes pour accélérer les tests de la boucle principale */
  long const seuil_edge=(1.0-SETT.dele)*RAND_MAX; // dans [0,RAND_MAX]
  long const seuil_redirect=(double)(SETT.redirect)*RAND_MAX; // dans [0,RAND_MAX]

  /*
    Génère les adjacences i-j en tenant compte des sommets isolés et
    des sommets supprimés. Les sommets isolés sont affichés en dernier
    à cause de l'option -redirect. On a toujours i<j lorsque l'arête
    i-j doit être sortie et que Q->directed=0. Si on a SETT.fast=1, alors
    on génère le graphe à partir de Q->G, s'il existe ou si on peut le
    générer rapidement.
  */

  /* initialise le format d'affichage */
  Q->code=QUERY_INIT; Out(Q);

  if(SETT.fast){ // si -fast et Q->G ou QUERY_GRAPH existe

    if(Q->G==NULL){ // si Q->G n'existe pas
      Q->code=QUERY_GRAPH; // essaye de génèrer le graphe
      if(Q->adj(Q) || Q->G==NULL) FatalError(25); // pb: -fast sans fonction QUERY_GRAPH
    }// ici Q->G existe

    /* ne teste que les arêtes de Q->G en O(m+n) */

    int const redirect=(SETT.redirect!=0);

    for(i=0;i<Q->n;i++) // pour tous les sommets
      if(GRAPH.V[i]>=0)       // si le sommet i existe
        for(int t=0,d=Q->G->d[i];t<d;t++){
          j=Q->G->L[i][t]; if((Q->G->sym)&&(j<i)) continue; // il faut i<j si Q->G symétrique
          if((GRAPH.V[j]>=0)&&((!Q->directed)||(i!=j)||(Q->loop))) // si j existe ...
            if(random()<=seuil_edge){
              if(redirect){ // si redirection
                j=(random()<=seuil_redirect)? randomu(Q->n) : j;
                if((GRAPH.V[j]<0)||(j==i)) continue; // prochain voisin
              }
              GRAPH.INC[i]++; // un voisin de plus pour i
              GRAPH.INC[j]++; // un voisin de plus pour j
              Q->code=QUERY_ADJ; Q->i=i,Q->j=j;
              Out(Q); // sort l'arête i-j avec i<j
            }
        }
  }else{

    /* teste et affiche les O(n^2) arcs ou arêtes possibles */

    int const noredirect=(SETT.redirect==0);

    for(i=0;i<Q->n;i++)    // pour tous les sommets
      if(GRAPH.V[i]>=0){         // si le sommet i existe
        for(j=(Q->directed)?0:i+(Q->loop==0);j<Q->n;j++) // pour tous les j>i
          if((GRAPH.V[j]>=0)&&((!Q->directed)||(i!=j)||(Q->loop))) // si j existe ...
            if(random()<=seuil_edge){
              Q->code=QUERY_ADJ; Q->i=i,Q->j=j; Q->adj(Q);
              Q->a |= (Q->loop==2)&&(i==j); // si boucle forcée
              if((Q->a)^(Q->not)){
                /* ici l'arête i-j devrait être sortie */
                if(noredirect){ // si pas de redirection d'arête
                  GRAPH.INC[i]++; // un voisin de plus pour i
                  GRAPH.INC[j]++; // un voisin de plus pour j
                  Q->i=i,Q->j=j; // ici Q->code=QUERY_ADJ
                  Out(Q); // sort l'arête i-j
                }else{ // on redirige l'arête i-j vers i-k
                  k=(random()<=seuil_redirect)? randomu(Q->n) : j;
                  if((GRAPH.V[k]>=0)&&(k!=i)){
                    /* on affiche l'arête que si k existe et si k<>i.
                       Attention ! il ne faut toucher ni à i ni à j */
                    GRAPH.INC[i]++; // un voisin de plus pour i
                    GRAPH.INC[k]++; // un voisin de plus pour k
                    if(k<i){
                      Q->i=k,Q->j=i; // ici Q->code=QUERY_ADJ
                      Out(Q);
                    }else{
                      Q->i=i,Q->j=k; // ici Q->code=QUERY_ADJ
                      Out(Q); // pour avoir i<j
                    }
                  }
                }
              }
            }
      }

  }

  /* affiche les sommets isolés */
  for(Q->i=0;Q->i<Q->n;Q->i++)
    if((GRAPH.V[Q->i]>=0)&&(!GRAPH.INC[Q->i])){ Q->code=QUERY_ISOL; Out(Q); }

  /* fin de l'affichage, doit être fait avant adj() avec QUERY_END */
  Q->code=QUERY_END; Out(Q); /* NB: calcule SETT.GF si SETT.check */

  if((SETT.check)&&(SETT.pos)){ // mémorise Q->xpos,Q->ypos qui vont être supprimés par adj() avec QUERY_END
    ALLOCZ(SETT.GF->xpos,GRAPH.NF,Q->xpos[GRAPH.VF[_i]]);
    ALLOCZ(SETT.GF->ypos,GRAPH.NF,Q->ypos[GRAPH.VF[_i]]);
  }

  free(GRAPH.V);
  free(GRAPH.VF);
  free(GRAPH.INC);

 /* termine la fonction Q->adj() */
  Q->code=QUERY_END;
  Q->adj(Q);
  Q->adj=NULL;

  /***********************************

           FIN DU GÉNÉRATEUR

         Si on a SETT.check<>0 alors :
         - le graphe généré est SETT.GF
         - son nombre de sommets est GRAPH.NF

  ***********************************/

 check:
  /* NB: dans le cas SETT.loadc on ne fait pas adj(Q) avec QUERY_END,
     c'est-à-dire load(Q) car sinon load(Q) va libérer le graphe
     Q->G. Or on veut conserver SETT.GF=Q->G précisément. */

  if(SETT.check){
    if((SETT.GF==NULL)||(SETT.GF->n!=GRAPH.NF)) FatalError(32); /* ne devrait jamais arriver */

    switch(SETT.check){

    case CHECK_MAINCC:{
      param_dfs *p=dfs(SETT.GF,MEM(CPARAM,0,int),NULL);
      int d0,d1,n,c;
      for(i=c=n=d0=d1=0;i<p->nc;i++){ /* détermine c=la plus grosse cc */
        /* d1-d0=nb de sommets de la cc numéro i */
        d1=(i+1<p->nc)? p->d[p->R[i+1]] : GRAPH.NF;
        if(d1-d0>n){ n=d1-d0; c=i; } /* n=nb de sommets de cc max */
        d0=d1;
      }
      c=p->C[p->R[c]]; /* c=couleur de la composante max */
      NALLOC(int,T,n); /* T=sommet de SETT.GF à garder */
      for(i=j=0;i<GRAPH.NF;i++) if(p->C[i]==c) T[j++]=i;
      free_param_dfs(p); /* p ne sert plus à rien */
      graph* C=ExtractSubgraph(SETT.GF,T,n,1); /* construit la cc max */
      free(T); /* T ne sert plus à rien */
      SETT.check=CHECK_OFF; /* pour ne pas restocker le graphe */
      PrintGraph(C);
      free_graph(C);
    }break;

    case CHECK_SUBDIV:{
      int n=MEM(CPARAM,0,int);
      if(n<0) n=-n*nb_edges(SETT.GF);
      graph* C=subdivision(SETT.GF,n,SETT.variant); // SETT.variant=0 par défaut
      SETT.check=CHECK_OFF; /* pour ne pas restocker le graphe */
      PrintGraph(C);
      free_graph(C);
    }break;

    case CHECK_BFS:{
      param_bfs *p=bfs(SETT.GF,MEM(CPARAM,0,int),NULL);
      int t,c;
      printf("root=%i\n",p->root);
      printf("rad[%i]=%i\n",p->root,p->radius);
      printf("cycle[%i]=%i%s\n",p->root,p->cycle,(p->cycle<0)?" (undefined)":"");
      printf("#vertices traversed=%i\n",p->n);
      printf("distance:\n");
      for(k=0;k<=p->radius;k++){
        printf(" d=%i:",k);
        for(c=t=0;t<GRAPH.NF;t++) if(p->D[t]==k){ c++; printf(" %i",t); }
        printf("  (×%i)\n",c);
      }
      printf("vertices not connected to the source:");
      for(t=c=0;t<GRAPH.NF;t++) if(p->D[t]<0) printf(" %i",t), c++;
      if(c==0) printf(" none\n");
      else printf("  (×%i)\n",c);
      printf("parent:");
      for(k=0;k<GRAPH.NF;k++) printf(" %i",p->P[k]);
      printf("\n");
      free_param_bfs(p);
    }break;

    case CHECK_DFS:
    case CHECK_NCC:{
      if(GRAPH.NF<=0) printf("Empty graph\n");
      int m,s=(SETT.check==CHECK_DFS)? MEM(CPARAM,0,int) : 0;
      if(SETT.check==CHECK_DFS) printf("source: %i\n",s);
      param_dfs *p=dfs(SETT.GF,s,NULL);
      printf("#component: %i%s\n",p->nc,(p->nc==1)?" (connected)":"");
      printf("#cut-vertex: %i%s\n",p->na,
             ((p->nc==1)&&(p->na==0)&&(GRAPH.NF>2))?" (biconnected)":"");
      if(p->nc>1) PrintDistribution(p->C,GRAPH.NF,-2,"- composant");
      if(SETT.check==CHECK_NCC) goto check_ncc;

      printf("root:");
      for(i=0;i<p->nc;i++) printf(" %i",p->R[i]);
      if(p->na) printf("\ncut-vertex:");
      for(i=0;i<GRAPH.NF;i++) if(p->A[i]) printf(" %i",i);
      if(p->nc>1){
        printf("\ncomponent:");
        for(i=0;i<GRAPH.NF;i++) printf(" %i",p->C[i]);
      }

      printf("\nparent:");
      for(i=m=0;i<GRAPH.NF;i++){
        if(p->P[i]<0) printf(" -");
        else printf(" %i",p->P[i]);
        m=max(m,p->H[i]); // max depth
      }

      printf("\ndepth: %i",m);
      if(m==GRAPH.NF-1) printf(" (hamiltonian path!)");
      printf("\n");
      PrintDistribution(p->H,GRAPH.NF,-2,"- depth");

      /*
      // détail des hauteurs
      int h,c;
      for(h=0;h<=m;h++){
        printf(" h=%i:",h);
        for(i=c=0;i<GRAPH.NF;i++) if(p->H[i]==h) printf(" %i",i), c++;
        printf("  (×%i)\n",c);
      }
      */

    check_ncc:
      free_param_dfs(p);
    }break;

    case CHECK_BELLMAN:{
      if(!InitWeights(SETT.GF,IWPOS)) FatalError(6);
      int u;
      double dk,sk,d,t,s=0;
      param_bellman *p=Bellman_Ford(SETT.GF,MEM(CPARAM,0,int),NULL);
      printf("source=%i\n",p->source);
      for(k=0;k<GRAPH.NF;k++){
        if(p->dist[k]==DBL_MAX) p->dist[k]=INFINITY; // p->dist[k]=inf
        printf("dist[%i]=%lf \tparent=%i",k,p->dist[k],p->parent[k]);
        if(SETT.pos){ // compare à distance euclienne si graphe géométrique
          dk=hypot(SETT.GF->xpos[p->source]-SETT.GF->xpos[k],SETT.GF->ypos[p->source]-SETT.GF->ypos[k]);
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
      if(!InitWeights(SETT.GF,IW_GEO)) FatalError(44);
      else{
        //TopChrono(0);
        int u,v,w,a,b,x,um,vm,z;
        double sv,sw,dw,dv,tv,t,d,s=0;
        double dm,tm,sm=-1;
        NALLOC(int,T,GRAPH.NF+1); // T[0..]=chemin du stretch_max (se termine par -1)
        NALLOC(int,C,GRAPH.NF+1); // C[0..]=chemin du stretch_max min (se termine par -1)
        param_bellman *p=new_param_bellman(GRAPH.NF); p->multiple=1; // pour appels multiples

        // pour le DFS
        param_dfs *q=dfs(SETT.GF,0,NULL); // DFS dans G depuis 0
        NALLOC(int,order,GRAPH.NF);
        for(u=0;u<GRAPH.NF;u++) order[q->d[u]]=u; // order[t]=u ssi dfs[u]=t
        free_param_dfs(q);

        for(z=0;z<GRAPH.NF;z++){ // pour tous les sommets dans l'ordre DFS
          v=order[z]; // pour toutes les sources v
          Bellman_Ford(SETT.GF,v,p);
          sv=0; // sv=stretch max pour la source v
          for(w=0;w<GRAPH.NF;w++){
            dw=hypot(SETT.GF->xpos[v]-SETT.GF->xpos[w],SETT.GF->ypos[v]-SETT.GF->ypos[w]);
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
        if(GRAPH.NF==0){ printf(" (empty graph)\n"); free(T); free(C); break; }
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
      printf("#edges: %i\n",nb_edges(SETT.GF));
      PrintDistribution(SETT.GF->d,GRAPH.NF,-1,"- degree");
      break;

    case CHECK_DEGENERATE:{
      int *T=Prune(SETT.GF,&k,0);
      printf("Degenerate: %i\n",k);
      for(k=0;k<GRAPH.NF;k++) printf("%i ",T[k]);
      printf("\n");
      free(T);
    }break;

    case CHECK_PRUNE:{
      k=MEM(CPARAM,0,int);
      int *T=Prune(SETT.GF,&k,1); // T[0..k[ = liste des sommets à supprimer
      graph *S=ExtractSubgraph(SETT.GF,T,k,0);
      PrintGraph(S); // affiche le sous-graphe
      free_graph(S);
      free(T);
    }break;

    case CHECK_GCOLOR:{
      int *T=Prune(SETT.GF,NULL,0);
      int *C=GreedyColor(SETT.GF,T);
      printf("#colors: %i\n",1+SETT.GF->int1);
      PrintMorphism("Coloring (node->color):\n",C,SETT.GF->n);
      free(C);
      free(T);
    }break;

    case CHECK_KCOLOR:{
      int k=MEM(CPARAM,0,int);
      int *C=kColor(SETT.GF,k);
      if(C==NULL) printf("There is no %i-coloration for this graph.\n",k);
      else{
        printf("#colors: %i\n",1+SETT.GF->int1);
        PrintMorphism("Coloring (node->color):\n",C,SETT.GF->n);
        free(C);
      }
    }break;

    case CHECK_KCOLORSAT:
      kColorSat(SETT.GF,MEM(CPARAM,0,int));
      break;

    case CHECK_KINDEPSAT:
      kIndepSat(SETT.GF,MEM(CPARAM,0,int));
      break;

    case CHECK_PS1:  k=0; goto check_ps;
    case CHECK_PS1b: k=1; goto check_ps;
    case CHECK_PS1c: k=2; goto check_ps;
    case CHECK_PS1x: k=3;
    check_ps:;
      path *P=new_path(SETT.GF,NULL,GRAPH.NF);
      int v=PS1(SETT.GF,P,k);
      printf("#tests: %i\nPS1: %s\n",SETT.GF->int1,v?"yes (PS1 for sure)":"no (probably not PS1)");
      free_path(P);
      break;

    case CHECK_TWDEG:{
      int *T=Prune(SETT.GF,&k,0);
      printf("treewidth <= %i\n",Treewidth(SETT.GF,0));
      printf("treewidth >= %i\n",k);
      free(T);
    }break;

    case CHECK_TW:
      k=Treewidth(SETT.GF,1);
      printf("#tests: %i\ntreewidth: %i\n",SETT.GF->int1,k);
      break;

    case CHECK_DIAMETER:{
      param_bfs *p;
      int u,x=-1;
      for(u=0;u<GRAPH.NF;u++){
        p=bfs(SETT.GF,u,NULL);
        if(p->n<GRAPH.NF) break; /* non connexe */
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
      param_bellman *p=new_param_bellman(GRAPH.NF);
      if(!InitWeights(SETT.GF,IWPOS)) FatalError(6);
      HalfGraph(SETT.GF,1); // u->v avec u<v, attention! SETT.GF est modifié
      NALLOC(int,M,GRAPH.NF); // M[u]=volume monotone de u
      int u,v;
      for(u=0;u<GRAPH.NF;u++){
        Bellman_Ford(SETT.GF,u,p);
        // calcule la densité (nombre d'arcs) de la boule couverte
        // par l'arbre de racine u
        M[u]=SETT.GF->d[u];
        for(v=0;v<GRAPH.NF;v++) if(p->parent[v]>=0) M[u] += SETT.GF->d[v];
      }
      free_param_bellman(p);
      PrintDistribution(M,GRAPH.NF,10,"monotonic volume");
      free(M);
    }break;

    case CHECK_RADIUS:{
      param_bfs *p=new_param_bfs();
      int u,x=GRAPH.NF-1;
      p->clean=1;
      for(u=0;u<GRAPH.NF;u++){
        bfs(SETT.GF,u,p);
        if(p->n<GRAPH.NF){ x=-1; break; } /* non connexe */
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
      p->hmax=MEM(CPARAM,0,int);
      p->clean=1; // pour effacer le bfs
      NALLOC(int,B,GRAPH.NF); // B[u]=|ball(u,r)|
      for(int u=0;u<GRAPH.NF;u++){
        bfs(SETT.GF,u,p);
        B[u]=p->n;
      }
      printf("- ball radius: %d\n",p->hmax);
      free_param_bfs(p);
      PrintDistribution(B,GRAPH.NF,10,"ball size");
      free(B);
    }break;

    case CHECK_GIRTH:{
      param_bfs *p=new_param_bfs();
      int u,x=1+GRAPH.NF;
      p->clean=1;
      for(u=0;u<GRAPH.NF;u++){
        bfs(SETT.GF,u,p);
        if(p->cycle>0) x=min(x,p->cycle);
      }
      free_param_bfs(p);
      if(x>GRAPH.NF) x=-1;
      printf("girth: %i%s\n",x,(x<0)?" (undefined)":"");
    }break;

    case CHECK_PATHS:{ /*  sort tous les chemins de x à y */
      path *P=new_path(SETT.GF,NULL,GRAPH.NF); /* chemin vide d'au plus GRAPH.NF sommets */
      P->P[0]=MEM(CPARAM,0,int);           /* sommet début */
      P->P[1]=MEM(CPARAM,sizeof(int),int); /* sommet fin */
      if((P->P[0]<0)||(P->P[1]<0)||(P->P[0]>=GRAPH.NF)||(P->P[1]>=GRAPH.NF)) FatalError(37);
      int u,v=NextPath(SETT.GF,P,-1); /* initialise le premier chemin */
      while(v){
        for(u=0;u<P->n;u++) printf("%i ",P->P[u]);
        printf("\n");
        v=NextPath(SETT.GF,P,0);
      }
      free_path(P);
    }break;

    case CHECK_ISO:{
      cstring s=CLI.argv[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      int *P=Isomorphism(SETT.GF,H);
      printf("H: %s\n#tests: %i\n",s,H->int1);
      if(P==NULL) printf("Non-isomorphic.\n");
      else{
        PrintMorphism("Isomorphism G->H:\n",P,GRAPH.NF);
        free(P);
      }
      free_graph(H);
    }break;

    case CHECK_SUB:{
      cstring s=CLI.argv[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      graph* S=Subgraph(SETT.GF,H);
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
      cstring s=CLI.argv[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      int *X=InducedSubgraph(H,SETT.GF);
      printf("H: %s\n#tests: %i\n",s,SETT.GF->int1);
      if(X==NULL) printf("H is not an induced subgraph of G.\n");
      else{
        int u;
        printf("Vertices of the induced subgraph S:");
        for(u=0;u<H->n;u++) printf(" %i",X[u]);
        for(u=0;u<H->n;u++) SETT.GF->pint1[u]=X[u];
        PrintMorphism("\nIsomorphism H->S:\n",SETT.GF->pint1,H->n);
        free(X);
      }
      free_graph(H);
      }break;

    case CHECK_MINOR:{
      cstring s=CLI.argv[MEM(CPARAM,0,int)];
      graph* H=File2Graph(s,34);
      int *C=Minor(H,SETT.GF);
      printf("H: %s\n#tests: %i\n",s,H->int1);
      if(C==NULL) printf("H is not a minor of G.\n");
      else{
        int c,u;
        printf("Model of H in G:\n");
        for(c=0;c<H->n;c++){ /* pour chaque couleur c */
          printf("%i -> {",c);
          for(u=0;u<GRAPH.NF;u++) /* on affiche les sommets de la couleur c */
            if(C[u]==c) printf(" %i",u);
          printf(" }\n");
        }
        free(C);
      }
      free_graph(H);
      }break;

    case CHECK_INFO:{
      printf("- command: %s\n",MakeCMD(NULL,0,CLI.argc)); // ne pas libérer ce pointeur
      printf("- seed: %u\n",SETT.seed);
      printf("- time to generate or load the graph: %s\n",TopChrono(0));
      int *R=SortGraph(SETT.GF,1);
      printf("- time to traverse and sort the graph: %s\n",TopChrono(0));
      if(R){
        printf("- simple and undirected: %s\n",R[6]?"yes":"no");
        printf("- geometric (X,Y positions): %s\n",SETT.GF->xpos?"yes":"no");
        printf("- edge-weights: %s\n",SETT.GF->W?"yes":"no");
        printf("- #nodes: %s\n",millier(GRAPH.NF));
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
      printf("- memory space: %s bytes\n",millier(SizeOfGraph(SETT.GF)));
    }break;

    case CHECK_SIMPLIFY:{
      int u,v,d,i;
      SortGraph(SETT.GF,0);
      for(u=0;u<GRAPH.NF;u++){
        d=SETT.GF->d[u];
        for(i=0;i<d;i++){
          v=SETT.GF->L[u][i];
          if(((v>u)||((Q->loop)&&(v==u)))&&
             ((i==0)||(v!=SETT.GF->L[u][i-1]))) printf("%i-%i\n",u,v);
        }
      }
      }break;

#define RS_NI_FP "name-independent, fixed-port model"
#define RS_L_FP  "labeled, fixed-port model"

    case CHECK_RS_CLUSTER:
      RS_Start("cluster",RS_NI_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(sqrt((double)GRAPH.NF)); /* ici k>=1, toujours */
      if(k==-2) k=GRAPH.NF;
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<1) FatalError(6); /* k=0: valeur impossible */
      if(SETT.variant) printf("- variant: %i\n",SETT.variant);
      BARRE();

      /* construit, teste, puis libère les tables */
      rs_cluster_tables *RT=rs_cluster(SETT.GF,k); /* construit */
      routing_test(SETT.GF,RT,(rt_length)rs_cluster_length,-1,NULL); /* teste */
      free_rs_cluster_tables(RT); /* libère */
      break;

    case CHECK_RS_DCR:{
      RS_Start("dcr",RS_NI_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(Minimize(func1,&GRAPH.NF,1,GRAPH.NF,0)); /* ici k>=1 */
      if(k==-2) k=GRAPH.NF;
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<1) FatalError(6); /* il faut k>0 */
      if(SETT.variant) printf("- variant: %i\n",SETT.variant);
      BARRE();

      /* construit, teste, puis libère les tables */
      rs_dcr_tables *RT=rs_dcr(SETT.GF,k);
      routing_test(SETT.GF,RT,(rt_length)rs_dcr_length,-1,RT->dist);
      free_rs_dcr_tables(RT);
    }break;

    case CHECK_RS_AGMNT:{
      RS_Start("agmnt",RS_NI_FP,SETT.GF);

      /* paramètre */
      SETT.variant |= 4; // bit-2 a 1 ssi AGMNT
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(Minimize(func1,&GRAPH.NF,1,GRAPH.NF,0)); /* ici k>=1 */
      if(k==-2) k=GRAPH.NF;
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<1) FatalError(6); /* il faut k>0 */
      BARRE();

      /* construit, teste, puis libère les tables */
      rs_dcr_tables *RT=rs_dcr(SETT.GF,k);
      routing_test(SETT.GF,RT,(rt_length)rs_agmnt_length,-1,RT->dist);
      free_rs_dcr_tables(RT);
    }break;

    case CHECK_RS_TZRPLG:{
      RS_Start("tz rplg",RS_L_FP,SETT.GF);

      /* paramètre */
      double t=MEM(CPARAM,0,double); /* t=paramètre (exposant du RPLG) */
      if((SETT.variant<2)&&(0<t)&&(t<2)) FatalError(6); /* valeurs impossibles */
      if((SETT.variant==2)&&(t<1)) FatalError(6); /* valeurs impossibles */
      printf("- parameter: %g\n",t);
      BARRE();

      /* construit, teste, puis libère les tables */
      rs_tzrplg_tables *RT=rs_tzrplg(SETT.GF,t);
      routing_test(SETT.GF,RT,(rt_length)rs_tzrplg_length,-1,NULL); /* routage */
      free_rs_tzrplg_tables(RT); /* libère les tables */
    }break;

    case CHECK_RS_BC:{
      RS_Start("bc",RS_L_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      printf("- parameter: %i\n",k); /* ici k>=0, toujours */
      if(k<0) FatalError(6); /* k=0 est possible */
      BARRE();

      /* construit, teste, puis libère les tables */
      rs_bc_tables *RT=rs_bc(SETT.GF,k); /* construit */
      routing_test(SETT.GF,RT,(rt_length)rs_bc_length,-1,RT->dist); /* teste */
      free_rs_bc_tables(RT); /* libère les tables */
    }break;

    case CHECK_RS_HDLBR:{
      RS_Start("hdlbr",RS_NI_FP,SETT.GF);

      /* paramètre */
      k=MEM(CPARAM,0,int); /* k=paramètre */
      if(k==-1) k=ceil(sqrt((double)GRAPH.NF)); /* ici k>=1, toujours */
      k=min(k,GRAPH.NF); /* pas plus que le nombre de sommets */
      printf("- parameter: %i\n",k); /* ici k>=1, toujours */
      if(k<=0) FatalError(6); /* k<=0: valeur impossible */
      BARRE();

      /* construit, teste, puis libère les tables */
      rs_hdlbr_tables *RT=rs_hdlbr(SETT.GF,k);
      routing_test(SETT.GF,RT,(rt_length)rs_hdlbr_length,-1,NULL); /* routage */
      free_rs_hdlbr_tables(RT); /* libère les tables */
    }break;

    default: if(SETT.check==CHECK_ON) break;
      FatalError(47); // on ne devrait jamais avoir cette erreur
    }// fin du switch(SETT.check)

    free(CPARAM),CPARAM=NULL; /* supprime les paramètres pour SETT.check */
    free(FPARAM),FPARAM=NULL; /* supprime les paramètres pour FILTER */
    if(SETT.GF!=Q->G) free_graph(SETT.GF),SETT.GF=NULL; /* supprime le graphe (évite le double-free) */
  }
  /* fin du "if(SETT.check)" */

  free_query(Q),Q=NULL; /* supprime la requête */
  TopChrono(-1); /* libère tous les chronos */
  return 0; /* fin de gengraph */
}
