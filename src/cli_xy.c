#include "cli.h"
#include "settings.h"


int ParseXYArgs(int argNum)
{
  SETT.pos=true;
  if EQUAL("unif"){ CheckHelp(&argNum);
      SETT.XYtype=XY_UNIF;
      return argNum;
    }
  if EQUAL("load"){ argNum++;
      SETT.XYtype=XY_FILE;
      SETT.fileXY=GetArgInc(&argNum); // pointe sur le nom du fichier
      return argNum;
    }
  if EQUAL("noise"){ argNum++;
      SETT.XYnoiser=atof(GetArgInc(&argNum));
      SETT.XYnoisep=atof(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("box"){ argNum++;
      SETT.boxX=atof(GetArgInc(&argNum));
      SETT.boxY=atof(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("seed"){ argNum++;
      SETT.XYseedk=atoi(GetArgInc(&argNum));
      SETT.XYpower=atof(GetArgInc(&argNum));
      SETT.XYtype=XY_PLAW;
      return argNum;
    }
  if EQUAL("hyper"){ argNum++;
      SETT.XYpower=atof(GetArgInc(&argNum));
      SETT.XYtype=XY_HYPER;
      return argNum;
    }
  if EQUAL("round"){ argNum++;
      SETT.round=min(atoi(GetArgInc(&argNum)),DBL_DIG);
      return argNum;
    }
  if EQUAL("mesh"){ argNum++;
      SETT.round=0; // a priori coordonnées entières dans ce cas
      SETT.XYtype=XY_MESH;
      SETT.Xmesh=atoi(GetArgInc(&argNum));
      SETT.Ymesh=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("grid"){ argNum++;
      SETT.XYgrid=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("ratio"){ argNum++;
      SETT.XYratio=atof(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("vsize"){ argNum++;
      SETT.XYvsize=atof(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("polygon"){ argNum++;
      SETT.XYtype=XY_RPOLY;
      SETT.XYpoly=atoi(GetArgInc(&argNum));
      return argNum;
    }
  if EQUAL("surface"){ NextArg(&argNum);
      cstring s=NULL; // s=signature
      if EQUAL("square")     s="bb";
      if EQUAL("plane")      s="bb";
      if EQUAL("cylinder")   s="hb";
      if EQUAL("mobius")     s="cb";
      if EQUAL("torus")      s="hh";
      if EQUAL("klein")      s="ch";
      if EQUAL("projective") s="cc";
      if(s) argNum++; else s=GetArgInc(&argNum);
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
      return argNum;
    }
  if EQUAL("zero"){ CheckHelp(&argNum);
      SETT.XYzero=1;
      return argNum;
    }
  if EQUAL("border"){ CheckHelp(&argNum);
      SETT.XYborder=1;
      return argNum;
    }
  if EQUAL("permutation"){ CheckHelp(&argNum);
      SETT.round=0; // a priori coordonnées entières dans ce cas
      SETT.XYtype=XY_PERM;
      return argNum;
    }
  if EQUAL("circle"){ CheckHelp(&argNum);
      SETT.XYtype=XY_CIRCLE;
      return argNum;
    }
  if EQUAL("cycle"){ CheckHelp(&argNum);
      SETT.XYtype=XY_CYCLE;
      return argNum;
    }
  if EQUAL("disk") { CheckHelp(&argNum);
      SETT.XYtype=XY_DISK;
      return argNum;
    }
  if EQUAL("convex"){ CheckHelp(&argNum);
      SETT.XYtype=XY_CONVEX;
      return argNum;
    }
  if EQUAL("convex2"){ CheckHelp(&argNum);
      SETT.XYtype=XY_CONVEX2;
      return argNum;
    }
  if EQUAL("unique"){ CheckHelp(&argNum);
      SETT.XYunique=1;
      return argNum;
    }
  FatalError(1); // l'option après -xy n'a pas été trouvée
  return argNum;
}
