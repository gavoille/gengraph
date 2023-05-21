#include "graphs.h"
#include "../graph_adjacency.h"


int pat(query* Q)
/*
  Graphe issu du jeu de Pat Morin. Un sommet correspond à un sommet
  (x,y) d'une des k grilles. On suppose que i<j, ce qui revient à dire
  que la grille de i est placée avant ou est égale à celle de j.

  Exemple: p=q=3 et k=4

  06 07 08  15 16 17  24 25 26  33 34 35
  03 04 05  12 13 14  21 22 23  30 31 32
  00 01 02  09 10 11  18 19 20  27 28 29

  Grille 0  Grille 1  Grille 2  Grille 3

*/
{
  int const p=Q->param[0];
  int const q=Q->param[1];
  int const r=Q->param[2]; // r=round
  int const pq=p*q;

  switch(Q->code){

  case QUERY_END:
    return free_pos(Q);

  case QUERY_INIT:
    SET_n(pq*r);
    if((p<=0)||(q<=0)||(r<=0)) RET_n(0);

    /* Détermine les coordonnées des points pour en controler le
       dessin. Les grilles sont placées à des hauteurs de plus en plus
       grandes pour "voir" les arêtes. Au départ (z=0), la première
       grille est mise à une hauteur 0, puis à une hauteur 1, puis à
       une hauteur 3, puis à une hauteur 6, etc. La hauteur de la
       grille pour z quelconque est z(z+1)/2. En fait, on utilise
       z*(z+1)/2.5 pour une meilleure lisibilité. */

    ALLOC(Q->xpos,Q->n);
    ALLOC(Q->ypos,Q->n);
    int u,x,y,z;
    double h;

    for(u=0;u<Q->n;u++){// pour tous les sommets, faire:
      z=u/(pq);      // z=grille
      x=u%p;         // x=colonne
      y=(u%(pq))/p;  // y=ligne
      h=z*(z+1)/2.5; // h=décalage vers le haut de la grille z
      Q->xpos[u]=(double)(x+z*p)/(double)max(p,q);
      Q->ypos[u]=(double)(y+h*q)/(double)max(p,q);
    }

    SETT.XYtype=XY_USER; // coordonnées fixées par l'utilisateur
    return InitXY(Q); // pour les options -xy noise/scale ...

  case QUERY_ADJ:;
    // z=grille
    int const zi = Q->i/pq;
    int const zj = Q->j/pq;

    /* ici: zi<=zj car i<j */

    // x=colonne
    int const xi = Q->i%p;
    int const xj = Q->j%p;

    // y=ligne
    int const yi = (Q->i%pq)/p;
    int const yj = (Q->j%pq)/p;

    if(zj==zi) RET_a( ((xj>=xi)&&(yj<=yi)) || ((xj<=xi)&&(yj>=yi)) );
    /* ici: zj>zi */

    RET_a( ((xj>=xi)&&(yj==yi)) || ((xj==xi)&&(yj>=yi)) );
  }

  return 1;
}
