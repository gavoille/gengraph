#include "common.h"
#include "../util/misc.h"


typedef struct {
  int a, b;
} interval_t;


int interval(query* Q)
/*
  À chaque sommet i correspond un intervalle [a,b] de [0,2n[, avec
  a=I[i].a et b=I[i].b.
*/
{
  switch(Q->code){

  case QUERY_INIT:{
    SET_n(Q->param.i[0]);
    int const m=(Q->n<<1);
    int k, x;

    // génère un intervalle I[k] pour k, [a,b] dans [0,2n[ avec a<=b
    NALLOC(interval_t,I,Q->n);
    for(k=0;k<Q->n;k++){
      x=randomu_r(&Q->rng,m);
      I[k].a=x;
      I[k].b=x+randomu_r(&Q->rng,m-x);
    }
    Q->data=I;
    return 0;
  }

  case QUERY_ADJ:{
    if(Q->i==Q->j) RET_a(false);
    interval_t *I=Q->data;
    RET_a(
      ((I[Q->i].a<=I[Q->j].a)&&(I[Q->j].a<=I[Q->i].b)) ||
      ((I[Q->i].a<=I[Q->j].b)&&(I[Q->j].b<=I[Q->i].b)) ||
      ((I[Q->j].a<=I[Q->i].a)&&(I[Q->i].b<=I[Q->j].b))
    );
  }

  case QUERY_NAME:{
    interval_t *I=Q->data;
    sprintf(Q->name,"[%d,%d]",I[Q->i].a,I[Q->i].b);
    return 0;
  }
  }

  return 1;
}


int circle(query* Q)
/*
  Graphe de chevauchement (intersections sans inclusion) d'intervalle de
  [0,2n[, avec a=I[i].i et b=I[i].j.
*/
{
  if(Q->code==QUERY_ADJ){
    if(Q->i==Q->j) RET_a(false);
    interval_t *I=Q->data;
    RET_a(
      ((I[Q->i].a<=I[Q->j].a)&&(I[Q->j].b<=I[Q->i].b)) ||
      ((I[Q->j].a<=I[Q->i].a)&&(I[Q->i].b<=I[Q->j].b))
    );
  }
  return interval(Q);
}
