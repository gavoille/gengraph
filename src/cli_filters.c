#include "cli.h"
#include "settings.h"
#include "range.h"
#include "filters.h"


int ParseFilterArgs(int argNum)
{
  int retCode=0;

  SETT.family=File2Graph(CLI.argv[argNum],2); // lit une famille ou un graphe
  if(SETT.fParam==NULL) ALLOC(SETT.fParam,PARAMSIZE);
  SETT.pvalue=0; // par défaut, on affiche pas "value" mais les graphes
  NextArg(&argNum);

  if EQUAL("not"){ retCode=1; NextArg(&argNum); }

   // vérifie s'il y a bien un autre argument
  if EQUAL("rename"){
      SETT.ftest=ftest_rename;
      argNum++;
      SETT.shift=atoi(GetArgInc(&argNum));
      ApplyFilter(0,-1);
      return argNum;
    }
  if EQUAL("biconnected"){
      SETT.ftest=ftest_biconnected;
      goto filter0;
    }
  if EQUAL("id"){
      SETT.ftest=ftest_id;
      goto filter1;
    }
  int c; // code pour File2Graph()
  if EQUAL("minor"){
      SETT.ftest=ftest_minor;
      c=34; // détection du shift et charge toujours un graphe
      goto filter2;
    }

  if EQUAL("ps1x"){ argNum++;
      SETT.ftest=ftest_ps1x;
      SETT.cParam->i[0]=atoi(GetArgInc(&argNum));
      for(c=SETT.cParam->i[0];c>=1;c--){ // met les arguments à l'envers
        SETT.cParam->i[2*c-1]=atoi(GetArgInc(&argNum));
        SETT.cParam->i[2*c]=atoi(GetArgInc(&argNum));
      }
      argNum--;
      goto filter0;
    }
  if EQUAL("ps1"){ SETT.ftest=ftest_ps1; goto filter0; }
  if EQUAL("ps1b"){ SETT.ftest=ftest_ps1b; goto filter0; }
  if EQUAL("ps1c"){ SETT.ftest=ftest_ps1c; goto filter0; }
  if EQUAL("tw2"){ SETT.ftest=ftest_tw2; goto filter0; }
  if EQUAL("unique"){ SETT.ftest=ftest_unique; SETT.fParam->i[0]=0; goto filter0; }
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
  // par
  if EQUAL("connected"){ SETT.ftest=ftest_component;
      ReadRange("1",SETT.fParam->i); goto filter0; }
  if EQUAL("bipartite"){ SETT.ftest=ftest_gcolor;
      ReadRange("<3",SETT.fParam->i); goto filter0; }
  if EQUAL("isforest"){ SETT.ftest=ftest_forest;
      ReadRange("t",SETT.fParam->i); goto filter0; }
  if EQUAL("istree"){ SETT.ftest=ftest_forest;
      ReadRange("1",SETT.fParam->i); goto filter0; }
  if EQUAL("cycle"){ SETT.ftest=ftest_forest;
      retCode=1-retCode; ReadRange("t",SETT.fParam->i); goto filter0; }
  if EQUAL("all"){ SETT.ftest=ftest_vertex;
      ReadRange("t",SETT.fParam->i); goto filter0; }
  FatalError(14); // l'option après -filter n'a pas été trouvée

  filter0:
    argNum++;
    ApplyFilter(retCode,-1);
    return argNum;

  filter1:
    argNum++;
    ReadRange(GetArgInc(&argNum),SETT.fParam->i);
    ApplyFilter(retCode,argNum-2);
    return argNum;

  filter2:
    argNum++;
    SETT.fParam->G=File2Graph(GetArgInc(&argNum),c);
    ApplyFilter(retCode,-1);
    free_graph(SETT.fParam->G);
    return argNum;
}
