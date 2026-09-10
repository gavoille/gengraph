#include "common.h"
#include "../comput/math.h"
#include "../comput/query.h"


int NextDyck(int *X, int n)
/*
  Calcule le prochain mot de Dyck de longueur 2n contenu dans X (qui
  doit donc être un tableau de taille au moins 2n). Renvoie 1 ssi le
  dernier mot de Dyck a été atteint. Si n<0, alors X est initialisé au
  mot X=(10)^n.  Les mots sont énumérés selon le nombre croissant de 1
  consécutifs à gauche.  L'algorithme est celui de
  https://github.com/cassioneri/Dyck

  Pour n=4:

  10101010 10101100 10110010 10110100 10111000 11001010 11001100
  11010010 11010100 11011000 11100010 11100100 11101000 11110000

*/
{
  int const m=2*n-1;
  int y=0;
  int x=0;
  int i;

  if(n<0){
    x=1;
    y=-(n<<1);
    for(i=0;i<y;++i){ X[i]=x; x=1-x; }
    return (y==2);
  }

  for(i=m;i>0;i--)
    if(X[i]){
      if(X[i-1]) x++;
      else{
        X[i-1]=1;
        X[i]=0;
        for(y=y-x;y!=0;y--) X[++i]=0;
        while(i<m){
          X[++i]=1;
          X[++i]=0;
        }
        return 0;
      }
    }else y++;

  return 1; // dernier mot atteint
}


int flip(query* Q)
/*
  words[i] = mot de Dyck = [ 1 0 1 1 0 0 ]. Ici n est le nombre de 1
  du mot = Q->param.i[0]-2 = 3.  Le mot représente un arbre binaire
  complet (chaque noeud interne à deux fils exactement). On obtient le
  codage de l'arbre en mot de Dyck par un parcours DFS et en écrivant
  1 si l'arête parcouru mène à un fils gauche et 0 si elle mène à un
  fils droit. On écrit rien lorsqu'on parcourt les arêtes vers le
  père.

  Rotation sur le noeud x:

               B   C                      A   B
                \ /                        \ /
             A   o           ->             o   C
              \ /                            \ /
               x                              x

  U=[... 1 A 0 1 B 0 C ...]  ->  V=[... 1 1 A 0 B 0 C ...]

  Algorithme d'adjacence entre les mots U et V:

  1. On cherche le plus grand suffixe commun. Soit i la position telle
     que U[i]<>V[i] et U[i+1...2n-1] = V[i+1...2n-1]. Pour cela on
     remonte de 2n-1 jusqu'à la première différence.

  2. On échange éventuellement U et V de sorte que U[i]=1 et V[i]=0.

  3. On essaye de lire [... 1 A 0 ...] dans V à partir de i et dans U
     à partir de i-1, toujours selon les indices décroissant. En même
     temps qu'on vérifie que V[i]=U[i-1], on calcule la hauteur h avec
     +1 si V[i]=0 et -1 si V[i]=1 (car on lit le mot à l'envers). On
     s'arête dès que h<0. Soit i l'indice dans V où h<0 pour la
     première fois.

  4. On vérifie alors que V[j-1]=1, puis que U[0..j-2]=V[0..j-2]. On
     conclut que U et V sont adjacents.

  https://fr.wikipedia.org/wiki/Nombre_de_Catalan#Chemins_sous-diagonaux_dans_le_carr.C3.A9
  https://en.wikipedia.org/wiki/Tree_rotation
*/
{
  int n=Q->param.i[0]-2, t=(n<<1); // t=2n

  switch(Q->code){

  case QUERY_NAME:{
    int (*words)[t]=Q->data;
    name_vector(Q->name,words[Q->i],2*(Q->param.i[0]-2),"","",1,"%d");
    return 0;
  }

  case QUERY_INIT:{
    if(n<=0) RET_n(0);
    // calcule Q->n = Catalan(n), n+2 sommets
    SET_n(Binom(t,n)/(n+1));
    NALLOC2B(int,words,Q->n,t);
    NALLOC(int,X,t);
    NextDyck(X,-n); // initialise le 1er mot
    t *= sizeof(int);
    for(int u=0;u<Q->n;u++){
      memcpy(words[u],X,t); // copie le mot de Dyck actuel vers words[u]
      NextDyck(X,n); // calcule le mot suivant
    }
    free(X);
    Q->data=words;
    return 0;
  }

  case QUERY_ADJ:{
    if(Q->i==Q->j) RET_a(0);
    int (*words)[t]=Q->data;
    int* U=words[Q->i];
    int* V=words[Q->j];
    int h=1; // hauteur de [ ... 1 A 0 ... ]
    int k=2*(Q->param.i[0]-2)-1; // k=dernière position de U ou V

    // calcule suffixe
    while(U[k]==V[k]) k--;
    if(V[k]) swap(&U,&V); // échange U et V

    // k=position du 0 dans V
    while((V[k]==U[k-1])&&(h>0)) h += 1-2*V[--k];

    // problème ?
    if((V[--k]==0)||(h>0)) RET_a(0);

    // préfixe
    while((k>=0)&&(U[k]==V[k])) k--;
    RET_a((k<0)? 1:0);
  }
  }

  return 1;
}
