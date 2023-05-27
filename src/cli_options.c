#include "cli.h"
#include "settings.h"
#include "util.h"
#include "graph_output.h"
#include "check.h"
#include "color.h"


int ParseVariousOptions(query* Q, int argNum)
{
  /*****************/
  // les aides et raccourcis
  /*****************/

  if EQUAL("-help"){ CheckHelp(&argNum); argNum--; }
  if(EQUAL("-help")||EQUAL("?")) Help(argNum);
  if EQUAL("-list"){ CheckHelp(&argNum); ListGraphs(); }
  if EQUAL("-version"){ CheckHelp(&argNum); Version(); }

  if EQUAL("-visu") Visu(argNum);     // se termine par system() & exit()
  if EQUAL("-visuh") Visuh(argNum);   // se termine par system() & exit()
  if EQUAL("-maincc") MainCC(argNum); // se termine par system() & exit()

  /***********************/
  // les options -xxx...
  /***********************/
  if EQUAL("-not"){ Q->not=!Q->not; goto param0; }
  if EQUAL("-permute"){ SETT.permute=true; goto param0; }
  if EQUAL("-undirected"){ Q->directed=false; Q->loop=0; goto param0; }
  if EQUAL("-directed")  { Q->directed=true; Q->loop=1; goto param0; }
  if EQUAL("-header"){ SETT.header=1; goto param0; }
  if EQUAL("-vsize"){ SETT.vSize=1; goto param0; }
  if EQUAL("-fast"){ SETT.fast=true; goto param0; }
  if EQUAL("-loop"){ argNum++;
      Q->loop=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("-seed"){ argNum++;
      srandom(SETT.seed=atoi(GetArgInc(&argNum)));
      return argNum;
    }
  if EQUAL("-width"){ argNum++;
      SETT.width=max(atoi(GetArgInc(&argNum)),0);
      return argNum;
    }
  if EQUAL("-shift"){ argNum++;
      SETT.shift=atoi(GetArgInc(&argNum));
      if(SETT.shift<0) FatalError(6);
      return argNum;
    }
  if EQUAL("-pos"){ argNum++;
      SETT.pos=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("-label"){ argNum++;
      SETT.label=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("-dot"){ NextArg(&argNum);
      if EQUAL("len"){ argNum++;
          LEN=atof(GetArgInc(&argNum));
          return argNum;
        }
      if EQUAL("filter"){ argNum++;
          SETT.dotfilter=GetArgInc(&argNum); // pointe sur le nom du filtre
          return argNum;
        }
      if EQUAL("scale"){ argNum++;
          SETT.dotscale=GetArgInc(&argNum); // pointe sur la/les valeurs
          return argNum;
        }
      if EQUAL("dir"){ argNum++;
          SETT.dotdirtype=GetArgInc(&argNum); // pointe sur le dirType
          return argNum;
        }
      if EQUAL("attr"){ argNum++;
          if(SETT.dotattr) FatalError(51); // une seule option possible
          SETT.dotattr=GetArgInc(&argNum); // pointe sur l'attribut
          return argNum;
        }
      FatalError(49);
      return argNum;
    }
  if EQUAL("-norm"){ NextArg(&argNum);
      SETT.norm=NORM_FAIL;
      if EQUAL("L1")    SETT.norm=NORM_L1;
      if EQUAL("L2")    SETT.norm=NORM_L2;
      if EQUAL("Lmax")  SETT.norm=NORM_LMAX;
      if EQUAL("Lmin")  SETT.norm=NORM_LMIN;
      if EQUAL("hyper") SETT.norm=NORM_HYPER;
      if EQUAL("poly"){ argNum++;
          SETT.norm=NORM_POLY;
          SETT.normPoly=atoi(GetArgInc(&argNum));
          if(SETT.normPoly<3) SETT.norm=NORM_L2;
          return argNum;
        }
      if(SETT.norm==NORM_FAIL) FatalError(43);
      argNum++;
      return argNum;
    }
  if EQUAL("-delv"){ argNum++;
      SETT.delv=atof(GetArgInc(&argNum));
      if(SETT.delv>1) SETT.delv=1;
      return argNum;
    }
  if EQUAL("-dele"){ argNum++;
      CheckProba(SETT.dele=atof(GetArgInc(&argNum)));
      return argNum;
    }
  if EQUAL("-redirect"){ argNum++;
      CheckProba(SETT.redirect=atof(GetArgInc(&argNum)));
      return argNum;
    }
  if EQUAL("-caption"){ argNum++;
      cstring c=GetArgInc(&argNum); // lecture de la légende
      if(SETT.caption) free(SETT.caption);
      SETT.caption=strdup(c);
      char seedStr[16];
      sprintf(seedStr,"%u",SETT.seed);
      gsub(SETT.caption,"%SEED",seedStr);
      return argNum;
    }
  if EQUAL("-variant"){ argNum++;
      if(SETT.variant) FatalError(52); // présence d'une autre option -variant
      SETT.variant=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("-vcolor"){ NextArg(&argNum);
      /* bits 0-2: codage de la fonction de couleur=1,2,3,4,5
         bit 3: "pal"
         bit 4: "list" */
      if EQUAL("deg"){ argNum++; SETT.vColor=SETT.vColor&~7; // efface les 3 derniers bits
          SETT.vColor |= 1; return argNum; }
      if EQUAL("degr"){ argNum++; SETT.vColor=SETT.vColor&~7;
          SETT.vColor |= 2; return argNum; }
      if EQUAL("degm"){ argNum++; SETT.vColor=SETT.vColor&~7;
          SETT.vColor |= 3; SETT.check=max(SETT.check,CHECK_ON); return argNum; }
      if EQUAL("randg"){ argNum++; SETT.vColor=SETT.vColor&~7;
          SETT.vColor |= 4; SETT.check=max(SETT.check,CHECK_ON); return argNum; }
      if EQUAL("kcolor"){ argNum++; SETT.vColor=SETT.vColor&~7;
          SETT.vColor |= 5; SETT.check=max(SETT.check,CHECK_ON);
          if(SETT.cParam==NULL) ALLOC(SETT.cParam,PARAMSIZE);
          SETT.cParam->i[0]=atoi(GetArgInc(&argNum));
          return argNum; }
      if EQUAL("pal"){ NextArg(&argNum); // teste si arg après pal existe bien
          SETT.vColor |= 0x8; // set bit-3
          if(strlen(CLI.argv[argNum])>=(int)(sizeof(COLOR.paramPal)/sizeof(char))) FatalError(20);
          strcpy(COLOR.paramPal,GetArgInc(&argNum)); // COLOR.paramPal=CLI.argv[argNum]
          return argNum; }
      if EQUAL("list"){ argNum++;
          SETT.vColor |= 0x10;
          SETT.check=max(SETT.check,CHECK_ON);
          SETT.format = F_dot;
          return argNum; }
      FatalError(9);
    }
  if EQUAL("-format"){ NextArg(&argNum);
      SETT.format=-1; // sentiennelle pour savoir si on a trouvé le SETT.format
      if EQUAL("standard") SETT.format=F_standard;
      if EQUAL("xy")       SETT.format=F_xy;
      if EQUAL("no")       SETT.format=F_no;
      if EQUAL("userdot"){ SETT.format=F_userdot; SETT.width=1; }
      if EQUAL("html")   { SETT.format=F_html; SETT.width=1; }
      if EQUAL("matrix") { SETT.format=F_matrix; SETT.check=max(SETT.check,CHECK_ON);}
      if EQUAL("smatrix"){ SETT.format=F_smatrix;SETT.check=max(SETT.check,CHECK_ON);}
      if EQUAL("list")   { SETT.format=F_list;   SETT.check=max(SETT.check,CHECK_ON);}
      if EQUAL("vertex"){ argNum++;
          SETT.format=F_list;
          SETT.check=max(SETT.check,CHECK_ON);
          SETT.vertex0=atoi(GetArgInc(&argNum));
          argNum--;
        }
      if (strncmp(CLI.argv[argNum], "dot", 3) == 0){ // si "dot" ou "dot<type>"
          if EQUAL("dot") SETT.format=F_dot; // si "dot" seul
          else PipeDot(argNum); // se termine par system() & exit()
        }
      if(SETT.format<0) FatalError(5); // le format n'a pas été trouvé
      argNum++;
      return argNum;
    }

  return argNum;

param0:
  CheckHelp(&argNum); // CheckHelp() au lieu de argNum++ car aucun paramètre
  return argNum;
}
