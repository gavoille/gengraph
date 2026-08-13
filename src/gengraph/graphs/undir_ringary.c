#include "common.h"


int ringarytree(query* Q)
/*
  Utilise i<j.

  Le sommet i est un chemin P(i)=x_1,x_2,... allant de la racine (=0)
  à i, chaque lettre x_t est le numéro du fils, numéro dans [0,r[ pour
  la racine et dans [0,k[ pour les autres nœuds internes. P(0)={} est
  vide.

  Principe : on calcule P(i) et P(j) en parallèle, lettre par lettre,
  et on décide de l'adjacence de i-j, avec i<j, si:

  - si v=0 (seulement connexion dans l'arbre) : P(j)=P(i),x
    c'est-à-dire que P(j) contient une seule lettre supplémentaire par
    rapport à P(i)

  - si p=1 (chemin entre nœuds de même niveau):
    P(i)=C,x_1,...,x_k
    P(j)=C,y_1,...,y_k
    y_1=1+x_1
    x_t=k-1 et y_t=0 pour tout t>1

  - si p=2 (cycle entre nœuds de même niveau):
    x_1=0 et y_1=r-1 ou k-1 (suivant si C={} ou pas)
    x_t=0 et y_t=k-1 pour tout t>1
*/
{
  int h=Q->param.i[0];
  int const k=Q->param.i[1];
  int const r=Q->param.i[2];
  int const p=Q->param.i[3]; // p=0,1,2

  switch(Q->code){

  case QUERY_INIT: // calcule Q->n
    if((h<0)||(k<0)||(r<0)||(p<0)||(p>2)) FatalError(GGERR_INVALID_PARAMETER);
    if((h==0)||(r==0)) RET_n(1);
    if(k==0) Q->param.i[0]=h=1; // si k=0 et h>0, alors la hauteur est 1
    if(k<=1) Q->n=1+r*h;
    else{ // ici k>1, h>0 et r>0
      int t; // taille sous-arbre = 1+r+r^2+...+r^{h-1} = (r^h-1)/(k-1)
      Q->n=1;
      for(t=0;t<h;t++) Q->n *= k; // après cette boucle, Q->n=r^h
      Q->n=1+r*(Q->n-1)/(k-1); // Q->n=racine + r x (taille sous-arbre)
    }
    return 0;

  case QUERY_NAME:
    if(Q->i==0) strcpy(Q->name,"ε"); // pour la racine
    else{
      int d=r;    // d=nombre de fils de la racine de T, d=r puis d=k
      int t=Q->n; // t=taille des fils
      int p=0;    // nombre de caractères écrit dans Q->name
      int const v=(max(k,r)>10); // vrai ssi il faut une virgule
      Q->name[0]='\0';
      while(Q->i>0){
        Q->i--;t--;t/=d;
        p+=snprintf(Q->name+p,NAMEMAX,"%d",Q->i/t); // écrit le numéro du fils f=i/t
        if(p>NAMEMAX) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
        Q->i%=t;
        d=k; // maintenant d=k
        if((v)&&(Q->i>0)) p+=sprintf(Q->name+p,","); // ajoute une ","
      }
    }
    return 0;

  case QUERY_ADJ:{
    if(Q->i==Q->j) RET_a(0); // sans ça, plantage

    // calcule le préfixe commun de P(i) et P(j)
    int x=Q->i,y=Q->j;// copies de i et j, NB: x<y
    int t=Q->n; // t=taille de T, l'arbre où x et y sont
    int d=r;    // d=nombre de fils de la racine de T, d=r puis d=k
    int fx,fy;

    /* ici x et y sont dans un arbre T de taille t ayant d fils. La
       taille des fils de T est t'=(t-1)/d. Pour trouver le fils fx de
       T contenant x il suffit de faire (x-1)/t'. Le suffixe de x dans
       ce nouveau sous-arbre est alors (x-1)%t'. */

    fx=fy=0;

    /* tant que x et y sont tout deux dans T (ils viennent du même
       fils fx=fy, et aucun d'eux n'est la racine de T: on calcule
       alors leurs fils fx et fy et met à jour la nouvelle taille de T
       ainsi que le suffixe de x et y dans ce nouveau T. */

    while((fx==fy)&&(x>0)&&(y>0)){
      --x,--y,--t; // on enlève la racine de T
      t/=d; // t=taille des fils de T
      fx=x/t,fy=y/t; // fils des sous-arbres de x et de y
      x%=t,y%=t; // suppression du préfixe de x et de y
      d=k; // maintenant d=k
    }

    /*
      Ici la situation est la suivante : x et y sont dans des
      sous-arbres isomorphes à T de taille t, dans les sous-arbres des
      fils fx et fy. Chacun de ces sous-arbres a d fils. Si fx=fy
      c'est que x est la racine (x=0) car y=0 est impossible puisque
      x<y.

                       o
                   fx / \ fy
                     o   o
                    / \ / \
                     x   y
    */

    // fx=fy: x et y sont dans le même arbre T
    if(fx==fy) RET_a((y>0 && (y-1)%((t-1)/d)==0)? 1:0); // y fils de x ? y>0 pour cas orienté
    if(p<=0) RET_a(0);

    // fx<>fy: x et y sont dans des sous-arbres différents

    // calcule dans t2 la taille de l'arbre de y
    int t2=t, y2=y;
    while(y2>0){
      t2=(t2-1)/d;
      y2=(y2-1)%t2;
      d=k;
    }
    int cycleEdges=1; // nombre d'arêtes à ajouter pour le cycle
    // si toujours 1er et dernier fils (voisins dans le cycle), on échange x et y
    if(!Q->directed && p==2 && Q->i<=h && Q->j==Q->n-t2){
      swap(&x,&y);
      if(Q->j==Q->i+t) cycleEdges=2; // cycle à deux sommets
    }else{
      int const b=(t==(Q->n-1)/r)? r:k; // fx,fy fils de niveau 1 ou > 1 ?
      if((fx+1)%b!=fy || (x==0 && Q->i>Q->j)) RET_a(0);
      // sous-arbres qui ne sont pas voisins, ou pas dans le bon sens en orienté
    }

    // x et y sont dans des sous-arbres voisins, chacun de taille t

    for(;;){
      if((x==0)&&(y==0)) RET_a(cycleEdges); // racines voisines
      if((x==0)||(y==0)) RET_a(0); // pas même niveau
      --x,--y,--t,t/=k,fx=x/t,fy=y/t,x%=t,y%=t; // met à jour x,y,t,fx,fy
      if((fx!=k-1)||(fy!=0)) RET_a(0); // il faut x fils k-1 et y fils 0
    }
  }

  case QUERY_LIST:{
    int x=Q->i, // numéro de i dans le sous-arbre
      t=Q->n, // taille du sous-arbre
      d=r, // nombre de fils de la racine du sous-arbre
      fx=0, // numéro du fils contenant x
      level=0, // profondeur
      levelsFirst=1, levelsLast=1; // nombre de niveaux depuis lesquels i est le premier ou dernier fils
    while(x>0){
      --x;
      t=(t-1)/d;
      fx=x/t;
      ++level;
      levelsFirst=fx==0? levelsFirst+1:0;
      levelsLast=fx==d-1? levelsLast+1:0;
      x%=t;
      d=k;
    }
    bool father=!Q->directed && Q->i>0,
      nocyclepath=p==0 || Q->i==0 || (r==1 && (level==1 || k==1));
    int d1=father? 1:0,
      d2=t<=1? 0:d,
      d3=nocyclepath || (p==1 && Q->i==Q->n-t)? 0:1,
      d4=nocyclepath || Q->directed || (p==1 && Q->i<=h)? 0:1;
    Q->d=d1+d2+d3+d4;
    ALLOC(Q->L, Q->d);
    if(father) Q->L[0]=Q->i-fx*t-1;
    int t2=d==0? 0:(t-1)/d;
    for(int a=0;a<d2;++a){
      Q->L[d1+a]=Q->i+1+t2*a;
    }
    if(d3==0);
    else if(Q->i!=Q->n-t) Q->L[d1+d2]=Q->i+t+levelsLast;
    else Q->L[d1+d2]=level;
    if(d4==0);
    else if(Q->i!=level) Q->L[d1+d2+d3]=Q->i-t-levelsFirst;
    else Q->L[d1+d2+d3]=Q->n-t;
    return 0;
  }
  }

  return 1;
}
