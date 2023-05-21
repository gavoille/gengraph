#include "common.h"
#include "../graph_adjacency.h"


int mikado(query* Q)
/*
  À FINIR (TODO)

  mikado n: graphe planaire aléatoire généré par le processus
  suivant. On tire au hasard n segments de lignes dans le plan. Les
  sommets sont les intersections et les extrémités des segments, et
  les arêtes sont les sous-segments lorsque les sommets sont supprimés
  (c'est-à-dire les sous-segments en deux sommets consécutifs d'un
  même segment). Tout graphe planaire sans sommet isolé peut être
  généré par ce procéder, chaque segment étant précisément une
  arête. C'est un graphe géométrique. Pour le dessiner, il suffit de
  dessiner les segments, puis d'ajouter les intersections. On pourrait
  avoir la variante, mikado -n, où tous les extrémités des segments
  (les sommets de degré 1) ont été supprimés. Le nombre maximum de
  sommets est (n+1)*(n+2)/2-1 et n*(n-1)*25/216 + 2n en moyenne (pour
  un tirage uniforme dans [0,1]^2). Dans le tirage, il ne peut avoir
  deux segments colinéaires s'intersectant.

  Comme une ligne coupe au plus toutes les autres, le nombre de
  sommets maximum vérifie Nmax(n) = Nmax(n-1) + (n+1) avec Nmax(1)=2
  car un segment a deux extrémités qui sont des sommets. Cela fait
  Nmax(n) = 2 + 3 + ... + n + (n+1) = (n+1)*(n+2)/2-1. En moyenne le
  nombre de sommets est binom(n,2)*1/3*p(4) = n(n-1)*25/216 où
  p(4)=(5/6)^2 est la probabilité d'avoir 4 points en position
  convexe. En effet, étant donnés 4 points A,B,C,D en position
  convexe, exactement une paire de segments sur ces 4 points peut
  s'intersecter parmi les 3 cas suivants: soit AB intersecte CD, soit
  AC intersecte BD, soit AD intersecte BC. En position non-convexe
  aucune intersection n'est possible. En passant, la probabilité
  d'avoir n points du carré en position convexe vaut p(n) =
  (binom{2(n-1)}{n-1}/n!)^2 [Valtr95].
*/
{
  int const n=Q->param[0];

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:;
    int v,i,j,i2,j2;
    int const p=2*n; // p=nombre de points, n=nombre de segments
    // tirage de 2n points qui doit être valide: il ne faut pas deux
    // segments colinéaires s'intersectant.
    SET_n(p);
    do{
      InitXY(Q);
      /*
        Pour tester qu'il n'y a pas deux segments colinéaires et
        intersectant, disons [A,B] et [C,D] où A,B,C,D sont des points
        du plan, il faut faire:

        - tester si C ou D est dans [A,B] ou bien A ou B est dans [C,D] (sinon pas de problème)
        - tester si det(B-A,C-A)=0 (sinon pas de problème)
        - tester si det(C-A,D-A)=0 (sinon pas de problème)
      */
      for(i=1,i2=2;i<n;i++,i2+=2){ // pour chaque paires (i,j) de segments
        point const A={Q->xpos[i2],Q->ypos[i2]};
        point const B={Q->xpos[i2+1],Q->ypos[i2+1]};
        for(j=j2=0;j<i;j++,j2+=2){
          point const C={Q->xpos[j2],Q->ypos[j2]};
          point const D={Q->xpos[j2+1],Q->ypos[j2+1]};
          // voir seg_intersection();
          v=seg_intersection(A,B,C,D);
        }
      }
    }while(v);
    SET_n(n);
    int const m=(n+1)*(n+2)/2; // nombre maximum de points
    REALLOC(Q->xpos,m);
    REALLOC(Q->ypos,m);
    return 1;

  case QUERY_ADJ:
    RET_a(1);
  }

  return 1;
}
