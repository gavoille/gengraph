#include "common.h"
#include "../util/misc.h"
#include "../xy.h"


int uno(query* Q)
/*
  Utilise Q->xy->pos pour les coordonnées.
*/
{
  switch(Q->code){

  case QUERY_INIT:{
    SET_n(Q->param.i[0]);
    int const p=Q->param.i[1],
      q=Q->param.i[2];
    if((p<=0)||(q<=0)) RET_n(0);
    REALLOC(Q->xy->pos,Q->n);

    for(int u=0;u<Q->n;u++){ // inverse (x,y) <-> (j,i)
      Q->xy->pos[u].x=randomu_r(&Q->rng,q);
      Q->xy->pos[u].y=randomu_r(&Q->rng,p);
    }

    Q->xy->type=XY_USER; // coordonnées fixées par l'utilisateur
    InitXY(Q); // pour les options -xy noise/scale ...
    return 0;
  }

  case QUERY_ADJ:{
    point const *pos=Q->xy->pos;
    RET_a((pos[Q->i].x==pos[Q->j].x)||(pos[Q->i].y==pos[Q->j].y)? 1:0);
  }
  }

  return 1;
}


int unok(query* Q)
/*
  Tout comme uno() sauf pour QUERY_INIT. Important: Les paramètres ne
  servent que pour QUERY_INIT.
*/
{
  if(Q->code==QUERY_INIT){
    SET_n(Q->param.i[0]);
    int const p=Q->param.i[1];
    int const q=Q->param.i[2];
    int const kp=(Q->param.i[3]<0)?p:Q->param.i[3];
    int const kq=(Q->param.i[4]<0)?q:Q->param.i[4];
    if((p<1)||(q<1)||(kp<1)||(kq<1)||(Q->n>min(p*kp,q*kq))) RET_n(0);

    REALLOC(Q->xy->pos,Q->n);

    NALLOC2B0(int,G,p,q); // G[i][j]=1 ssi on a mis un sommet en (i,j)
    NALLOC0(int,A,p);    // A[i]=nombre de sommets de G placés dans la ligne i
    NALLOC0(int,B,q);    // B[j]=nombre de sommets de G placés dans la colonne j
    int u,z,c,i,j,t;

    /* Principe:

       Soit z le nombre de cases libres où l'on peut placer un point,
       c'est-à-dire telles que G[i][j]=0, A[i]<kp et B[j]<kq. On
       choisit une des z cases libres avec c=randomu(z), puis on
       parcourt la grille, et quand la case libre numéro c arrive on y
       met un nouveau sommet (i,j), et on met à jour z. Pour la mise à
       jour on vérifie lorsque la ligne ou la colonne devient saturée
       en comptant les cases libres sur la croix de centre (i,j). La
       complexité en temps en environ npq/4 (en moyenne le point
       aléatoire se situe en p*q/2 et la somme (n-i)*p*q/2 donne du
       n*p*q/4).

       On optimise cet algorithme en commençant d'abord par un
       exécuter un algorithme à rejets, qui ne nécessite pas le
       parcours de toute la grille. Il est rapide au début puis va
       ralentir en fonction de la densité des cases libres de la
       grille et des rejets qui se produisent. On estime alors le
       temps dépensé par cet algorithme depuis le départ (t1) et celui
       restant si l'on continuait par l'algorithme classique (t2).
       Tant que t1<t2 on applique l'algorithme à rejets. Ensuite on
       change pour l'algorithme classique.
    */

    /* partie commune aux deux algorithmes: ajout du point(i,j) dans
       la grille avec la mise à jour des positions Q->xy->pos.x (=j),
       Q->xy->pos.y (=i), de z, des vecteurs A et B. Les instructions
       I1 et I2 servent à la mise à jour de l'estimation du temps pour
       l'algorithme à rejet (non utilisé pour l'algorithme classique). */
#define UPDATE(I1,I2)                                                   \
    do{                                                                 \
      G[i][j]=1,z--;                                                    \
      A[i]++; if(A[i]==kp){ I1; for(t=0;t<q;t++) z -= (B[t]<kq)&&(G[i][t]==0); } \
      B[j]++; if(B[j]==kq){ I2; for(t=0;t<p;t++) z -= (A[t]<kp)&&(G[t][j]==0); } \
      Q->xy->pos[u].x=j,Q->xy->pos[u].y=i;                                       \
    }while(false)

    u=0;           // u=nombre de sommets déjà tirés
    z=c=p*q;       // z=nombre de cases encore libres
    c/=4;          // c=temps moyen/sommet du temps de l'algo classique
    int t1=0;      // t1=temps dépensé par l'algo à rejet
    int t2=Q->n*c; // t2=temps estimé restant pour l'algo classique

    // Algorithme à rejets
    do{
      i=randomu_r(&Q->rng,kp);
      j=randomu_r(&Q->rng,kq);
      if((A[i]<kp)&&(B[j]<kq)&&(G[i][j]==0)){
        UPDATE(t1+=q,t1+=p);
        u++; if(u==Q->n) break;
        t2 -= c; // le temps de l'algo classique diminue
      }
    }while(t1++<t2);

    // Algorithme classique
    for(;u<Q->n;u++){
      c=randomu_r(&Q->rng,z); // c=numéro de case libre aléatoire uniforme parmi les libres
      for(i=0;i<p;++i){
        if(A[i]<kp) // sinon aucune case libre dans cette ligne
          for(j=0;j<q;j++)
            if((B[j]<kq)&&(G[i][j]==0)){
              if(c==0){ // on a trouvé la case libre aléatoire
                UPDATE(,);
                i=j=p+q; // termine les deux for()
              }else c--; // attend de trouver la case libre c
            }
      }
    }

    free(G); // /!\ alloué par ALLOC2B()
    free(A);
    free(B);
    Q->xy->type=XY_USER; // coordonnées fixées par l'utilisateur
    InitXY(Q); // pour les options -xy noise/scale ...
    return 0;
  }

  return uno(Q);
}
