#include "cli.h"
#include "settings.h"
#include "check.h"
#include "routing_schemes.h"
#include "graph_output.h"


int ParseCheckArgs(int argNum)
{
  if(SETT.check>CHECK_ON) FatalError(27); // on ne devrait jamais avoir deux fois -check
  if(SETT.cParam==NULL) ALLOC(SETT.cParam,PARAMSIZE); // alloue les paramètres
  if EQUAL("bfs"){
      SETT.check=CHECK_BFS;
      goto check0;
    }
  if EQUAL("iso"){
      SETT.check=CHECK_ISO;
      goto check1;
    }
  if(EQUAL("deg")||EQUAL("edge")||EQUAL("edges")){
    SETT.check=CHECK_DEG;
    goto check_fin;
  }
  if EQUAL("paths"){ argNum++;
      SETT.check=CHECK_PATHS;
      SETT.cParam->i[0]=atoi(GetArgInc(&argNum));
      SETT.cParam->i[1]=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("ps1x"){ argNum++;
      SETT.check=CHECK_PS1x;
      SETT.cParam->i[0]=atoi(GetArgInc(&argNum));
      for(int k=SETT.cParam->i[0];k>=1;k--){ // met les arguments à l'envers
        SETT.cParam->i[2*k-1]=atoi(GetArgInc(&argNum));
        SETT.cParam->i[2*k]=atoi(GetArgInc(&argNum));
      }
      return argNum;
    }
  if EQUAL("routing"){ NextArg(&argNum);
      SETT.format=F_no; // pour tous les routing schemes
      if EQUAL("hash"){ NextArg(&argNum);
          for(;;){ // pour faire break (importants à cause des argNum++)
            if EQUAL("mix")    { NextArg(&argNum); SETT.hash=H_MIX; break; }
            if EQUAL("prime")  { NextArg(&argNum); SETT.hash=H_PRIME; break; }
            if EQUAL("shuffle"){ NextArg(&argNum); SETT.hash=H_SHUFFLE; break; }
            if EQUAL("mod")    { NextArg(&argNum); SETT.hash=H_MOD; break; }
            FatalError(40); // option après "hash" non trouvé
          }
        }
      SCENARIO.mode=SC_NONE; // par défaut aucun scenario
      SCENARIO.dist=1; // par défaut on stocke les distance
      if EQUAL("scenario"){ NextArg(&argNum);
          if EQUAL("nomem"){ NextArg(&argNum); SCENARIO.dist=0; }
          for(;;){ // pour faire break (importants à cause des argNum++)
            if EQUAL("none")  { NextArg(&argNum); SCENARIO.mode=SC_NONE; break; }
            if EQUAL("all")   { NextArg(&argNum); SCENARIO.mode=SC_ALL; break; }
            if EQUAL("npairs"){ NextArg(&argNum); SCENARIO.mode=SC_NPAIRS; break; }
            if EQUAL("edges") { NextArg(&argNum); SCENARIO.mode=SC_EDGES; break; }
            if EQUAL("one")   { argNum++;
                SCENARIO.mode=SC_ONE;
                SCENARIO.u=atoi(GetArgInc(&argNum));
                argNum--;NextArg(&argNum);
                break;
              }
            if EQUAL("until"){ argNum++;
                SCENARIO.mode=SC_UNTIL;
                SCENARIO.stretch=atof(GetArgInc(&argNum));
                argNum--;NextArg(&argNum);
                break;
              }
            if EQUAL("pair"){ argNum++;
                long p=atol(GetArgInc(&argNum));
                SCENARIO.u=abs((int)p);
                if(p<0L){
                  if(-p>(long)INT_MAX) FatalError(46);
                  SCENARIO.mode=SC_PAIR;
                }else{
                  SCENARIO.mode=SC_UV;
                  SCENARIO.v=atoi(GetArgInc(&argNum));
                }
                argNum--;NextArg(&argNum);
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
      if EQUAL("tzrplg"){ argNum++;
          SETT.check=CHECK_RS_TZRPLG;
          SETT.cParam->d[0]=atof(GetArgInc(&argNum));
          return argNum;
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
  FatalError(12); // l'option après -check n'a pas été trouvée

check0:
  argNum++;
  SETT.cParam->i[0]=atoi(GetArgInc(&argNum));
  return argNum;

check1:
  SETT.cParam->i[0]=++argNum;
  GetArgInc(&argNum); // pour vérifier si argNum existe
  return argNum;

check_fin:
  argNum++;
  return argNum;
}
