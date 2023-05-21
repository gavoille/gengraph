#include "common.h"
#include "../graph_adjacency.h"


int ggosset(query* Q)
/*
  ggosset p d_1 v_1 ... d_k v_k
  Q->param[0..2k+2[ = 2k+1 p d_1 v_1 ... d_k v_k d

  On ajoute un dernier paramètre Q->param[2+2*k]=d_1+...+d_k pour
  accélérer le test d'adjacence. Attention! l'ajout de ce paramètre
  pourrait ne pas tenir dans le tableau Q->param.

  Les sommets sont toutes les permutations différentes du vecteur
  d'entiers (v_1,..,v_1, ..., v_k,..,v_k) et de son opposé
  (-v_1,..,-v_1, ..., -v_k,..,-v_k) telles que le nombre de valeurs
  v_t est d_t. On pose Q->rep[i] = vecteur du sommet i qui est de
  taille d=d_1+...+d_k. On a l'arête i-j ssi le produit scalaire entre
  Q->rep[i] et Q->rep[j] vaut p.

  Pour calculer tous les vecteurs possibles de taille d (les sommets)
  à partir de (v_1...v_1,...,v_k...v_k) on procède comme suit (codage
  d'un multi-ensemble à k valeurs):

  On choisit les positions de v_1 (il y en a Binom(d,d_1) possibles),
  puis on choisit les positions de v_2 parmi les d-d_1 restantes (il y
  en a Binom(d-d_1,d_2)), puis les positions de v_3 parmi les
  d-(d_1+d_2) retantes, etc. Pour chaque t, les positions des d_t
  valeurs v_t sont codées par un sous-ensemble S[t] de [0,d[ de taille
  d_t.
*/
{
  int d,t,p,m,u,v,c,z,**S;

  switch(Q->code){

  case QUERY_END:
    return free_rep(Q);

  case QUERY_NAME:
    name_vector(Q->name,Q->rep[Q->i],Q->param[1+Q->param[0]],",","[]",1,"%i");
    return 0;

  case QUERY_ADJ:
    /* calcule le produit scalaire de Q->rep[i] et Q->rep[j] */
    d=Q->param[1+Q->param[0]]; // d=sum_i d_i
    for(p=t=0;t<d;t++) p += Q->rep[Q->i][t]*Q->rep[Q->j][t];
    RET_a( (p==Q->param[1]) );

  case QUERY_INIT:;
    int const k=Q->param[0]>>1;
    if(k<=0) RET_n(0);

    /* calcule d=∑_i d_i pour accélérer l'adjacence */
    for(d=t=0;t<k;t++){
      p=Q->param[2+2*t]; if(p<1) FatalError(6); // paramètre incorrect
      d+=p;
    }
    Q->param[1+Q->param[0]]=d; // écrit la somme à la fin des paramètres

    /* calcule Q->n = 2*∏_i binomial(d-(∑_{j<i} d_i),d_i) */
    m=d; Q->n=2;
    for(t=2;m>0;t += 2){
      p=Q->param[t]; // p=d_i
      Q->n *= Binom(m,p);
      m -= p; // m=d-sum_{j<i}d_i
    }
    TEST_n(); // fin si graphe vide
    ALLOC2(Q->rep,Q->n,d); // vecteur de taille d représentant les sommets
    NALLOC(int,P,d); // tableau intermédiaire
    ALLOC2(S,k,d); // on réserve k tableaux (sous-ensembles) de taille <= d
    for(t=0;t<k;t++) NextSet(S[t],-1,d); // initialise les sous-ensembles
    // NB: taille |S[t]|=d_{t-1}=Q->param[2+2t] et v_{t-1}=Q->param[3+2t]

    for(u=0;u<Q->n;u+=2){
      /* Pour chaque sommet u on fait:

         1. on remplit rep[u] et rep[u+1] à partir des sous-ensembles S[0]...S[k-1]
         2. on incrémente les sous-ensembles S[0]...S[k-1]

         Pour l'étape 1, il faut passer par un tableau intermédiaire P
         puis remplir rep[u] et rep[u+1] à partir de P. Supposons d=5,
         k=3, et S[0]={1,3} S[1]={1}, S[2]={0,1}.  On met dans P les
         indices t des S[t] aux bons emplacements comme suit:

           - au départ P est vide: P={-,-,-,-,-}
           - puis on ajoute S[0]:  P={-,0,-,0,-}
           - puis on ajoute S[1]:  P={-,0,1,0,-}
           - puis on ajoute S[2]:  P={2,0,1,0,2}
      */

      /* Calcule P */
      for(t=0;t<d;t++) P[t]=-1; /* tableau vide au départ */
      for(t=0;t<k;t++){ /* pour chaque sous-ensemble S[t] */
        m=-1;
        z=Q->param[2+2*t]; /* z=d_t */
        for(p=v=0;p<z;p++){ /* on parcourt S[t] */
          /* mettre t dans la S[t][p]-ème case vide de P à partir de l'indice v */
          /* utilise le fait que dans S[t] les nombres sont croissant */
          /* v=position courante de P où l'on va essayer d'écrire t */
          /* c=combien de cases vides de P à partir de v faut-il encore sauter ? */
          /* si P[v]=-1 et c=0 alors on écrit P[v]=t */
          c=S[t][p]-m;
          m=S[t][p]; /* mémorise l'ancienne valeur de S[t][p] */
          while(c>0){
            if(P[v]<0){
              c--;
              if(c==0) P[v]=t; /* écrit t et passe à la case suivante */
            }
            v++;
          }
        }
      }

      /* Remplit rep[u] et rep[u+1] grâce au tableau P (et incrémenter u) */
      for(t=0;t<d;t++){
        v=Q->param[3+2*P[t]]; /* valeur v_t à écrire */
        Q->rep[u][t]=v;
        Q->rep[u+1][t]=-v;
      }

      /* Incrémente S[0]...S[k-1] grâce à NextSet() */
      t=0; /* on commence avec S[0] */
      m=d; /* S[t] dans {0...d-2} */
      v=2; /* Q->param[v] = taille de S[t] */
      while((t<k)&&(!NextSet(S[t],m,Q->param[v]))){
        t++; /* si S[t] fini on passe à S[t+1] */
        m -= Q->param[v];
        v += 2;
      }
      /* si t=k alors on a atteint le dernier sommet */
    }

    free(P);
    free(S);
    return 0;
  }

  return 1;
}


int schlafli(query* Q)
/*
  Utilise ggosset() et modifie Q->param[].

  Sous-graphe induit par le voisinage d'un sommet du graphe de Gosset
  qui a deux fois plus de sommets. Les voisins V du sommets 0 de
  Gosset sont, pour un sommet de Schlafi u=0..26 (liste obtenue par
  "gengraph gosset -format vertex 0"):

     u = 0 1 2 3 4  5  6  7  8  9  10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26
     V = 2 4 6 8 11 12 14 17 19 20 22 25 27 29 30 32 35 37 39 41 42 44 47 49 51 53 55

  2u+2 = 2 4 6 8 10 12 14 16 18 20 22 24 26 28 30 32 34 36 38 40 42 44 46 48 50 52 54
     d = 0 0 0 0 +1 0  0  +1 +1 0  0  +1 +1 +1 0  0  +1 +1 +1 +1 0  0  +1 +1 +1 +1 +1
       = 00  001    0011        00111          001111            0011111

  Ainsi V[u] est proche de 2u+2. La différence d[u] est 0 ou 1. Plutôt
  que de stocker V[u], on pourrait calculer par V[u] = 2u+2+d[u]. La
  suite d[u] est particulière. Elle forme des blocs 00, 001, 0011,
  00111, ... de la forme 001^b pour b=0..5. La position du début de
  ces bloc dans d[] vaut pos(b) = 0,2,5,9,14,20 pour b=0..5, soit
  encore pos(b) = (b+1)(b+2)/2-1. Du coup d[u] = ((u-pos(b))>1) où b
  est le plus grand entier tq pos(b) <= u.

  Comment calculer ce b ?
  1. x=2*u+2; // cherche le +grand b tq (b+1)*(b+2)<=x
  2. b=floor(sqrt(x))-1; // le +grand b tq (b+1)^2<=x (surestimation)
  3. if(x<(b+1)*(b+2)) b--; // si on avait pris b trop grand
*/
{
  switch(Q->code){

  case QUERY_END:
  case QUERY_NAME:
  case QUERY_ADJ:
    return ggosset(Q);

  case QUERY_INIT:
    /* paramètres identiques à gosset */
    Q->param[0]=5; Q->param[1]=8;
    Q->param[2]=2; Q->param[3]=3; Q->param[4]=6; Q->param[5]=-1;
    ggosset(Q); // calcule Q->rep[0..Q->n[, avec Q->n=56

    int u,x,b;
    for(u=0;u<27;u++){
      x=2*u+2;
      b=(int)(sqrt(x))-1;
      if(x<(b+1)*(b+2)) b--;
      x+=(u-(b+1)*(b+2)/2)>0; // x=(2u+2)+((u-pos(b))>1) = voisin dans Gosset
      Q->rep[u]=Q->rep[x]; // NB: u<x
    }
    // pas besoin de libérer les autres pointeurs Q->rep[26..56[ car
    // le free() de QUERY_END ne dépend pas de Q->n
    Q->n=27;
    return 0;

  }
  return 1;
}
