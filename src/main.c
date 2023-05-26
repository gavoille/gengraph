/*
 * Graph Generator  –  © Cyril Gavoille
 *
 * https://dept-info.labri.fr/~gavoille/ – https://gitub.u-bordeaux.fr/sylchiron/gengraph
 *
 */


#include "settings.h"
#include "util.h"
#include "range.h"
#include "filters.h"
#include "routing_schemes.h"
#include "graph_output.h"
#include "color.h"
#include "check.h"
#include "cli.h"

#if !(defined(__APPLE__) && defined(__MACH__)) // Apple OSX and iOS (Darwin)
  #include <bsd/stdlib.h> // pour arc4random() sous Linux
#endif


void GeneratorCore(query* Q);

int ParseGraphArgs(query* Q, int i);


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
  int i,j,k;

  /******************************************************************

                 ANALYSE DE LA LIGNE DE COMMANDE

    o Il faut éviter de faire des traitements trop coûteux en
      temps/mémoire dans l'analyse de la ligne de commande car on peut
      être amené à la refaire une deuxième fois à cause des par, les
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

    j=i; /* mémorise i pour savoir si on a réussi à lire au moins une
            option ou un graphe */

    /***********************/
    /* les options -xxx... */
    /***********************/

    if EQUAL("-visu") Visu(i);     /* se termine par system() & exit() */
    if EQUAL("-visuh") Visuh(i);   /* se termine par system() & exit() */
    if EQUAL("-maincc") MainCC(i); /* se termine par system() & exit() */
    if EQUAL("-not"){ Q->not=!Q->not; goto param0; }
    if EQUAL("-permute"){ SETT.permute=1; goto param0; }
    if EQUAL("-undirected"){ Q->directed=0; Q->loop=0; goto param0; }
    if EQUAL("-directed")  { Q->directed=1; Q->loop=1; goto param0; }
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
        CheckProba(SETT.dele=atof(GetArgInc(&i)));
        goto fin;
      }
    if EQUAL("-redirect"){ i++;
        CheckProba(SETT.redirect=atof(GetArgInc(&i)));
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
            if(SETT.cParam==NULL) ALLOC(SETT.cParam,PARAMSIZE);
            MEM(SETT.cParam,0,int)=atoi(GetArgInc(&i)); /* SETT.cParam[0]=CLI.argv[i] */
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
        if(SETT.fParam==NULL) ALLOC(SETT.fParam,PARAMSIZE);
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
            ReadRange(GetArgInc(&i),SETT.fParam);
            ApplyFilter(k,i-2);
            goto fin;
          }
        int c; /* code pour File2Graph() */
        if EQUAL("minor"){
            SETT.ftest=ftest_minor;
            c=34; /* détection du shift et charge toujours un graphe */
          filter2:
            i++;
            MEM(SETT.fParam,0,graph*)=File2Graph(GetArgInc(&i),c);
            ApplyFilter(k,-1);
            free_graph(MEM(SETT.fParam,0,graph*));
            goto fin;
          }

        if EQUAL("ps1x"){ i++;
            SETT.ftest=ftest_ps1x;
            MEM(SETT.cParam,0,int)=atoi(GetArgInc(&i));
            for(c=MEM(SETT.cParam,0,int);c>=1;c--){ /* met les arguments à l'envers */
              MEM(SETT.cParam,(2*c-1)*sizeof(int),int)=atoi(GetArgInc(&i));
              MEM(SETT.cParam,(2*c)*sizeof(int),int)=atoi(GetArgInc(&i));
            }
            i--;
            goto filter0;
          }
        if EQUAL("ps1"){ SETT.ftest=ftest_ps1; goto filter0; }
        if EQUAL("ps1b"){ SETT.ftest=ftest_ps1b; goto filter0; }
        if EQUAL("ps1c"){ SETT.ftest=ftest_ps1c; goto filter0; }
        if EQUAL("tw2"){ SETT.ftest=ftest_tw2; goto filter0; }
        if EQUAL("unique"){ SETT.ftest=ftest_unique; MEM(SETT.fParam,0,int)=0; goto filter0; }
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
        /* par */
        if EQUAL("connected"){ SETT.ftest=ftest_component;
            ReadRange("1",SETT.fParam); goto filter0; }
        if EQUAL("bipartite"){ SETT.ftest=ftest_gcolor;
            ReadRange("<3",SETT.fParam); goto filter0; }
        if EQUAL("isforest"){ SETT.ftest=ftest_forest;
            ReadRange("t",SETT.fParam); goto filter0; }
        if EQUAL("istree"){ SETT.ftest=ftest_forest;
            ReadRange("1",SETT.fParam); goto filter0; }
        if EQUAL("cycle"){ SETT.ftest=ftest_forest;
            k=1-k; ReadRange("t",SETT.fParam); goto filter0; }
        if EQUAL("all"){ SETT.ftest=ftest_vertex;
            ReadRange("t",SETT.fParam); goto filter0; }
        FatalError(14); /* l'option après -filter n'a pas été trouvée */
      }
    if EQUAL("-check"){ NextArg(&i);
        if(SETT.check>CHECK_ON) FatalError(27); /* on ne devrait jamais avoir deux fois -check */
        if(SETT.cParam==NULL) ALLOC(SETT.cParam,PARAMSIZE); /* alloue les paramètres */
        if EQUAL("bfs"){
            SETT.check=CHECK_BFS;
          check0:
            i++;
            MEM(SETT.cParam,0,int)=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("iso"){
            SETT.check=CHECK_ISO;
          check1:
            MEM(SETT.cParam,0,int)=++i;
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
            MEM(SETT.cParam,0,int)=atoi(GetArgInc(&i));
            MEM(SETT.cParam,sizeof(int),int)=atoi(GetArgInc(&i));
            goto fin;
          }
        if EQUAL("ps1x"){ i++;
            SETT.check=CHECK_PS1x;
            MEM(SETT.cParam,0,int)=atoi(GetArgInc(&i));
            for(k=MEM(SETT.cParam,0,int);k>=1;k--){ /* met les arguments à l'envers */
              MEM(SETT.cParam,(2*k-1)*sizeof(int),int)=atoi(GetArgInc(&i));
              MEM(SETT.cParam,(2*k)*sizeof(int),int)=atoi(GetArgInc(&i));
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
                MEM(SETT.cParam,0,double)=atof(GetArgInc(&i));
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

    if (false) {
    param0:
      CheckHelp(&i); /* CheckHelp() au lieu de i++ car aucun paramètre */
      goto fin;
    }

    i = ParseGraphArgs(Q, i);

  fin:
    if(j==i){
      if PREFIX("-") FatalError(2); // option non trouvée
      FatalError(10); // graphe non trouvé
    }

  } /* fin du while(i<CLI.argc) ... */

  if((Q->adj==NULL)&&(SETT.family==NULL)) FatalError(10); // graphe non trouvé

  if(SETT.family==NULL) { // dans le cas d'une option -filter, pas de génération à faire
    // options qui ne vont pas ensemble
    if((SETT.loadc)&&(SETT.permute||Q->not)) FatalError(29); // options incompatibles
    if((SETT.loadc)&&(SETT.check<=CHECK_ON)) FatalError(30); // manque -check

    GeneratorCore(Q);
  }

  Check(Q);

  free_query(Q),Q=NULL; /* supprime la requête */
  TopChrono(-1); /* libère tous les chronos */
  return 0; /* fin de gengraph */
}
