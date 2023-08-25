#include "color.h"
#include "internal.h"
#include <gengraph-cli/settings.h>
#include <gengraph-lib/util/misc.h>
#include <gengraph-lib/util/sort.h>
#include <gengraph-lib/algos/algos.h>


color_settings COLOR = {
  .chars = "redjykugfocatbhsqvmpinzxlw",
  .rgb = { // palette des couleurs de base, l'ordre doit être le même que celui de .chars
                   // Noms HTML
    {255,  0,  0}, // r=red
    {210,105, 30}, // e=chocolate
    {255,140,  0}, // d=darkorange
    {255,165,  0}, // j=orange
    {255,255,  0}, // y=yellow
    {240,230,140}, // k=khaki
    {154,205, 50}, // u=yellowgreen
    {  0,255,  0}, // g (green)=lime
    { 34,139, 34}, // f=forestgreen
    {128,128,  0}, // o=olive
    {  0,255,255}, // c=cyan
    {127,255,212}, // a=aquamarine
    {  0,128,128}, // t=teal
    {  0,  0,255}, // b=blue
    {255,105,180}, // h=hotpink
    {250,128,114}, // s=salmon
    {255,192,203}, // q=pink
    {238,130,238}, // v=violet
    {255,  0,255}, // m=magenta
    {128,  0,128}, // p=purple
    { 75,  0,130}, // i=indigo
    {  0,  0,128}, // n=navy
    {  0,  0,  0}, // z=black
    {128,128,128}, // x=gray
    {230,230,250}, // l=lavender
    {255,255,255}  // w=white
  },
};


static color* GradColor(color const* T, int n, int m)
/*
  Retourne un tableau de m couleurs formant un dégradé obtenu à partir
  d'un tableau T de n couleurs. Pour avoir un dégradé simple d'une
  couleur allant de T[0] à T[1] il faut initialiser T[0],T[1] et poser
  n=2. Pour avoir un dégradé cyclique, il suffit de répéter la couleur
  T[0] en dernière position de T (et ajouter 1 à n, donc d'avoir
  T[n-1]=T[0]). Il faut dans tous les cas n>1 et m>0. On peut avoir
  m<n. Dans ce cas on prend la première couleur de T, puis la i-ème
  couleur est (i*(n-1))/(m-1).
*/
{
  color c1,c2;
  int i,j,k,r,q,n1,m1,dr,dg,db;

  if(T==NULL) return NULL; // normalement ne sert à rien

  NALLOC(color,P,m);
  c2=P[0]=T[0];
  if(m==1) return P;
  // maintenant m >= 2

  m1=m-1; n1=n-1; // valeurs utilisées souvent

  if(m<=n){ // cas où il y a moins de couleurs demandées que dans T
    for(i=1;i<m;i++) // m-1 fois
      P[i]=T[(i*n1+m1-1)/m1]; // le "+m-2" est pour arrondir à l'entier sup.
    return P;
  }

  /*
    Cas m>n.  Soient B_1,B_2,...B_(n-1) les n-1>0 blocs de couleurs,
    B_i commençant juste après la couleurs T[i-1] et se terminant avec
    la couleur T[i]. On doit répartir m-1 couleurs dans ces n-1 blocs,
    la couleurs T[0] étant déjà dans P. On met alors
    floor((m-1)/(n-1)) couleurs par blocs, et une de plus pour B_i si
    i<=(m-1)%(n-1).
   */
  r=m1%n1; // il reste r couleurs
  q=(m1/n1)+(r>0); // nombre de couleurs par blocs (+1 au départ si r>0)
  for(i=j=k=1;i<n;i++){ // on traite le bloc B_i, P[k]=prochaine couleur libre
    c1=c2;   // c1=T[i-1]
    c2=T[i]; // c2=T[i]
    dr=c2.r-c1.r;
    dg=c2.g-c1.g;
    db=c2.b-c1.b;
    for(j=1;j<=q;j++){ // extrapolation linéaire de q points dans ]c1,c2]
      P[k].r=c1.r+(j*dr)/q;
      P[k].g=c1.g+(j*dg)/q;
      P[k].b=c1.b+(j*db)/q;
      k++;
    }
    if(i==r) q--; // une couleur de moins pour B_{r+1}...B_{n-1}
  }
  return P;
}


color_data GetColorData(void)
{
  if((SETT.vColor&~VCOLOR_PAL)==0 || GRAPH.NF<=0) return (color_data){};

  color palette[ARRAY_SIZE(COLOR.paramPal)];
  int npal;
  if((SETT.vColor&VCOLOR_PAL)==0){
    memcpy(palette,COLOR.rgb,sizeof(COLOR.rgb));
    npal=ARRAY_SIZE(COLOR.rgb);
  }else{ // option "pal" on initialise la palette
    npal=strlen(COLOR.paramPal);
    if(npal==1) { // COLOR.paramPal="x" ==> COLOR.paramPal="xx"
      COLOR.paramPal[1]=COLOR.paramPal[0];
      COLOR.paramPal[npal=2]='\0';
    }
    int z=0; // prochaine entrée libre dans la palette
    for(int y=0;y<npal;y++){
      cstring col=strchr(COLOR.chars,COLOR.paramPal[y]); // x=index de la couleur
      if(col!=NULL) palette[z++]=COLOR.rgb[col-COLOR.chars]; // on a trouvé la couleur
    }
    if(z<2){ palette[0]=palette[1]=(color){}; npal=2; } // si pas trouvé au moins 2 couleurs
    else npal=z; // npal=nb de couleurs trouvées
  }

  int *D;
  int y; // nb de couleurs
  switch(SETT.vColor&VCOLOR_FUNCS){
  case VCOLOR_DEGM:{
    int *T=Prune(GRAPH.GF,NULL,0);
    D=GreedyColor(GRAPH.GF,T); // calcule les couleurs selon l'ordre T
    y=1+GRAPH.GF->int1;
    free(T); // on n'a plus besoin de T
  } break;
  case VCOLOR_RANDG:{
    NALLOCZ(int,T,GRAPH.NF,_i);
    Permute(T,GRAPH.NF); // T=permutation aléatoire
    D=GreedyColor(GRAPH.GF,T); // calcule les couleurs selon l'ordre T
    y=1+GRAPH.GF->int1;
    free(T); // on n'a plus besoin de T
  } break;
  case VCOLOR_KCOLOR:{
    y=COLOR.paramK;
    D=kColor(GRAPH.GF,y);
    if(D==NULL){ ALLOC0(D,GRAPH.NF); y=1; } // pas trouvé -> une seule couleur
  } break;
  default:{ // si 1="deg" ou 2="degr", ou bien 10="list" et aucune fonction
    struct deg_info info=ScanINC();
    y=info.maxDeg-info.minDeg+1; // y=nb a priori de couleurs nécessaires
    ALLOCZ(D,GRAPH.NF,GRAPH.INC[GRAPH.VF[_i]]-info.minDeg);
    if((SETT.vColor&VCOLOR_FUNCS)==VCOLOR_DEGR){
      int *R=SortInt(D,NULL,GRAPH.NF,0,&y,SORT_INC_RANK);
      // après SortInt(), y=nb de degrés différents
      free(D);
      D=R; // on substitue R à D
    }
  }
  }
  // ici D[x]=indice de la couleur du sommet x, et y=nb de couleurs
  return (color_data){ y, GradColor(palette,npal,y), D }; // calcule une palette P de y couleurs. NB: ici npal>1
}
