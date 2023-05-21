#include "common.h"
#include "../graph_adjacency.h"


int hyperbolic(query* Q)
/*
  À FINIR (TODO)

  Q->rep[u][0..2] = représentation implicite de u, c'est au plus trois
  pères. Le 3e père ne peut se produire que si p=3.

  rep[u][0]=successeur(u) sur le dernier niveau (cycle)
  rep[u][1]=parent(u) vers le niveau précédant (-1 si non défini)
  rep[u][2]=parent(u) vers le succ du niveau précédant (-1 si non défini)

*/
{
  switch(Q->code){

  case QUERY_END:
    free_graph(Q->G); Q->G=NULL;
    return free_rep(Q);

  case QUERY_ADJ:
    return adjacency_rep(Q);

  case QUERY_GRAPH:
    return graph_rep(Q);

  case QUERY_INIT:;
    int p=Q->param[0]; // p=taille des faces
    int k=Q->param[1]; // k=degré des sommets
    int h=Q->param[2]; // h=nombre de niveaux
    if((p<3)||(k<2)||(h<1)) RET_n(0);
    if(k==2) h=1;

    int t,c,u,i,m;
    int n2=p; // =nombre de sommets de degré 2
    int n3=0; // =nombre de sommets de degré 3
    int n4=0; // =nombre de sommets de degré 4
    Q->n=p;   // =nombre total de sommets au départ

    // calcule le nombre de sommets: pour chaque niveau, on compte le
    // nombre de sommets de degré 2, 3 ou 4. En général, les sommets
    // de degré 3 sont engendrés par chaque sommet du niveau
    // précédent. Et ceux de degré 2 sont engendrés par les chemins
    // entre les ces sommets de degré 3 consécutifs nouvellement
    // crées. Il faut ensuite tenir compte des cas particuliers. Pour
    // p=3, il faut fusionner le dernier et le premier sommets de
    // degré 3. Apparaît alors un sommet de degré 4. Pour k=3, il faut
    // tenir compte des sommets de degré 3 de la couche précédante qui
    // doivent être sautés. Le cas p=k=3 doit être géré différemment
    // encore.

    for(c=1;c<h;c++){ // pour chaque nouveau niveau
      t=n3+n2+n4; // total de la couche précédante
      u=n3;
      PRINT(n2);
      PRINT(n3);
      PRINT(n4);
      PRINT(t);
      printf("\n");
      if(t==0){ h=c; break; } // il n'y a plus de sommets
      n3=(k-2)*n2+(k-3)*n3+(k-4)*n4;
      if(p==3){ n3-=2*t,n4=t,n2=0; if(k==3) n3=1,n4=0; h=2; }
      else{ n2=n3*(p-3) - t; if(k==3) n2-=u; }
      Q->n += n2+n3+n4;
    }
    PRINT(h);
    PRINT(Q->n);

    Q->k=3; // pour adjacency_rep()
    ALLOC2(Q->rep,Q->n,3);
    for(u=0;u<Q->n;u++) Q->rep[u][1]=Q->rep[u][2]=-1; // aucun parent par défaut

    // cas très particulier
    if((p==3)&&(k==3)){ // cycle ou K_4
      Q->rep[0][0]=1; Q->rep[1][0]=2; Q->rep[2][0]=0;
      if(h>1){
        Q->rep[3][0]=-1;
        Q->rep[0][1]=Q->rep[1][1]=Q->rep[2][1]=3;
      }
      return 0;
    } // ici p>3 ou k>3

    int f=0; // f=1er sommet du nouveau niveau
    int d=0; // d=1er sommet du niveau précédent
    t=p;     // t=nouveau sommet

    for(c=0;c<h;c++){ // pour chaque nouveau niveau
      for(u=d;u<f;u++){ // parcourt les sommets u du niveau précédent
        // on détermine le parent du nouveau sommet t (par défaut il
        // n'en a pas), le cycle est déterminé dans un 2e temps par un
        // parcours complet du niveau (=cycle) crée
        m=k-4+(Q->rep[u][1]<0)+(Q->rep[u][2]<0); // m=k-2 ou k-3 ou k-4 suivant deg(u)
        for(i=0;i<m;i++){ // pour chaque nouveau sommet de degré 3
          Q->rep[t][1]=u; // t sommet de deg 3 et de parent u
          t += p-2; // prochain sommet de deg 3 (saute les sommets de deg 2)
        }
        if(m) t--;
      }
      // parcourt le nouveau niveau pour créer le cycle, NB: ici u=f
      for(;u<t;u++) Q->rep[u][0]=u+1;
      Q->rep[u-1][0]=f; // termine le cycle (évite des calculs de modulo)
      d=f; f=t; // met à jour (d,f) <- (f,t)
    }

    return 0;
  }

  return 1;
}
