#include "settings.h"
#include "util.h"
#include "check.h"
#include "graph_output.h"


int InitVertex(query const* Q, double p)
/*
  Remplit le tableau GRAPH.V[i] donnant l'étiquette finale du sommet i et
  supprime certains des Q->n sommets suivant la valeur p. Si p<0, alors
  on supprime exactement |p| sommets. Utilise aussi SETT.shift. Si Q->permute
  est vrai GRAPH.V[] est remplit d'une permutation aléatoire de
  SETT.shift+[0,n[. Si GRAPH.V[i]=-1 cela signifie que i a été supprimé (p). La
  fonction retourne le nombre final de sommets du graphe, c'est-à-dire
  le nombre d'étiquettes >=0. Si k sommets ont été supprimés, alors
  les valeurs de GRAPH.V[] sont dans SETT.shift+[0,n-k[.

  Initialise aussi le tableau GRAPH.VF[j], avec j=0...n-k, de sorte que
  GRAPH.VF[j]=i si GRAPH.VF[i] est le j-ème sommet non supprimé. Il est important
  que GRAPH.VF[] ait une taille de Q->n au départ. Un realloc() le
  redimensionne plus tard dans la fonction.
*/
{
  int const n = Q->n;
  int i,j,r; // r=n-(nb de sommets supprimés)

  /* supprime les sommets */

  if(p<0){ // ici on en supprime exactement |p| sommets
    for(i=0;i<n;i++) GRAPH.VF[i]=i; // on va se servir temporairement de GRAPH.VF
    r=-(int)p;  // les r premières valeurs de GRAPH.VF seront les sommets à supprimer
    r=min(r,n); // r ne doit pas dépasser n
    for(i=0;i<r;i++){
      j=i+randomu(n-i); // ressemble à Permute() mais pas tout à fait !
      SWAP(GRAPH.VF[i],GRAPH.VF[j]);
    }
    for(i=0;i<r;i++) GRAPH.V[GRAPH.VF[i]]=-1; // on supprime ces r sommets
    for(i=r=0;i<n;i++) // on remplit GRAPH.V et GRAPH.VF
      if(GRAPH.V[i]>=0) { GRAPH.VF[r]=i; GRAPH.V[i]=r++; }
  }
  else{ // ici on supprime chacun des n sommets avec proba p
    long const seuil=(double)p*(double)RAND_MAX;
    for(i=r=0;i<n;i++)
      if(random()<=seuil) GRAPH.V[i]=-1;
      else { GRAPH.VF[r]=i; GRAPH.V[i]=r++; }
  } // dans les deux cas r = nombre de sommets restants

  // réajuste le tableau GRAPH.VF à la taille minimum
  REALLOC(GRAPH.VF,r);
  if(Q->permute) Permute(GRAPH.V,n);

  // ne rien faire si SETT.shift=0
  if(SETT.shift>0)
    for(i=0;i<r;i++)
      GRAPH.V[GRAPH.VF[i]] += SETT.shift;

  return r;
}


void GeneratorCore(query* Q)
{
  if (Q->loadc && (Q->permute || Q->not)) FatalError(29); // options incompatibles

  int i,j,k;

  /* initialisation du graphe, calcule Q->n avant la suppression
     éventuelle de sommets, lit le graphe Q->G si adj=load, détermine
     (Q->xpos,Q->ypos) si graphe géométrique */

  Q->code=QUERY_INIT; Q->seed=SETT.seed; // seed au moment de l'initialisation du graphe
  if(Q->adj(Q)&&(Q->error)) FatalError(Q->error); // exécute l'init, vérifie code erreur
  if(Q->n<0) Q->n=0; // ne devrait jamais arriver

  if(Q->loadc){
    /* Dans le cas Q->loadc on ne fait pas adj(Q) avec QUERY_END,
       c'est-à-dire load(Q) car sinon load(Q) va libérer le graphe
       Q->G. Or on veut conserver GRAPH.GF=Q->G précisément. */
    GRAPH.GF=Q->G; GRAPH.NF=Q->n;
    Q->adj=NULL;
    return; // saute la génération d'arêtes
  }
  if(SETT.pos && Q->xpos==NULL) InitXY(Q); // il faut déterminer les positions (si pas déjà fait)
  if(abs(SETT.label)==1) Q->permute=false; // si on souhaite les labels d'origine, on ne permute rien

  ALLOC(GRAPH.V,Q->n);       // GRAPH.V[i]=étiquette du sommet i, -1 si i est supprimé
  ALLOC(GRAPH.VF,Q->n);      // GRAPH.VF[j]=indice du j-ème sommet non supprimé
  GRAPH.NF=InitVertex(Q,Q->delv); // initialise GRAPH.V[i], GRAPH.VF[i] et renvoie GRAPH.NF=#sommets final
  ALLOC(GRAPH.INC,Q->n);     // GRAPH.INC[i]=1 ssi i possède un voisin, 0 si sommet isolé
  for(j=0;j<GRAPH.NF;j++) GRAPH.INC[GRAPH.VF[j]]=0; // au départ que des sommets isolés (=deg 0)

  /* constantes pour accélérer les tests de la boucle principale */
  long const edge_threshold=(1.-Q->dele)*RAND_MAX, // dans [0,RAND_MAX]
    redirect_threshold=(double)Q->redirect*RAND_MAX; // dans [0,RAND_MAX]

  /*
    Génère les adjacences i-j en tenant compte des sommets isolés et
    des sommets supprimés. Les sommets isolés sont affichés en dernier
    à cause de l'option -redirect. On a toujours i<j lorsque l'arête
    i-j doit être sortie et que Q->directed=0. Si on a Q->fast=1, alors
    on génère le graphe à partir de Q->G, s'il existe ou si on peut le
    générer rapidement.
  */

  /* initialise le format d'affichage */
  Q->code=QUERY_INIT; Out(Q);

  if(Q->fast){ // si -fast et Q->G ou QUERY_GRAPH existe

    if(Q->G==NULL){ // si Q->G n'existe pas
      Q->code=QUERY_GRAPH; // essaye de génèrer le graphe
      if(Q->adj(Q) || Q->G==NULL) FatalError(25); // pb: -fast sans fonction QUERY_GRAPH
    }// ici Q->G existe

    /* ne teste que les arêtes de Q->G en O(m+n) */

    for(i=0;i<Q->n;i++) // pour tous les sommets
      if(GRAPH.V[i]>=0)       // si le sommet i existe
        for(int t=0,d=Q->G->d[i];t<d;t++){
          j=Q->G->L[i][t]; if((Q->G->sym)&&(j<i)) continue; // il faut i<j si Q->G symétrique
          if((GRAPH.V[j]>=0)&&((!Q->directed)||(i!=j)||(Q->loop))) // si j existe ...
            if(random()<=edge_threshold){
              if(Q->redirect){ // si redirection
                if(random()<=redirect_threshold) j=randomu(Q->n);
                if((GRAPH.V[j]<0)||(j==i)) continue; // prochain voisin
              }
              GRAPH.INC[i]++; // un voisin de plus pour i
              GRAPH.INC[j]++; // un voisin de plus pour j
              Q->code=QUERY_ADJ; Q->i=i,Q->j=j;
              Out(Q); // sort l'arête i-j avec i<j
            }
        }
  }else{

    /* teste et affiche les O(n^2) arcs ou arêtes possibles */

    for(i=0;i<Q->n;i++)    // pour tous les sommets
      if(GRAPH.V[i]>=0){         // si le sommet i existe
        for(j=(Q->directed)?0:i+(Q->loop==0);j<Q->n;j++) // pour tous les j>i
          if((GRAPH.V[j]>=0)&&((!Q->directed)||(i!=j)||(Q->loop))) // si j existe ...
            if(random()<=edge_threshold){
              Q->code=QUERY_ADJ; Q->i=i,Q->j=j; Q->adj(Q);
              Q->a |= (Q->loop==2)&&(i==j)? 1 : 0; // si boucle forcée
              if((Q->a&1)!=(Q->not? 1 : 0)){
                // ici l'arête i-j devrait être sortie
                if(!Q->redirect){ // si pas de redirection d'arête
                  GRAPH.INC[i]++; // un voisin de plus pour i
                  GRAPH.INC[j]++; // un voisin de plus pour j
                  Q->i=i,Q->j=j; // ici Q->code=QUERY_ADJ
                  Out(Q); // sort l'arête i-j
                }else{ // on redirige l'arête i-j vers i-k
                  k=(random()<=redirect_threshold)? randomu(Q->n) : j;
                  if((GRAPH.V[k]>=0)&&(k!=i)){
                    /* on affiche l'arête que si k existe et si k<>i.
                       Attention ! il ne faut toucher ni à i ni à j */
                    GRAPH.INC[i]++; // un voisin de plus pour i
                    GRAPH.INC[k]++; // un voisin de plus pour k
                    if(k<i){
                      Q->i=k,Q->j=i; // ici Q->code=QUERY_ADJ
                      Out(Q);
                    }else{
                      Q->i=i,Q->j=k; // ici Q->code=QUERY_ADJ
                      Out(Q); // pour avoir i<j
                    }
                  }
                }
              }
            }
      }
  }

  // affiche les sommets isolés
  for(Q->i=0;Q->i<Q->n;Q->i++)
    if((GRAPH.V[Q->i]>=0)&&(!GRAPH.INC[Q->i])){ Q->code=QUERY_ISOL; Out(Q); }

  // fin de l'affichage, doit être fait avant adj() avec QUERY_END
  Q->code=QUERY_END; Out(Q); // NB: calcule GRAPH.GF si CHECK.mode

  if((CHECK.mode!=CHECK_OFF)&&(SETT.pos)){ // mémorise Q->xpos,Q->ypos qui vont être supprimés par adj() avec QUERY_END
    ALLOCZ(GRAPH.GF->xpos,GRAPH.NF,Q->xpos[GRAPH.VF[_i]]);
    ALLOCZ(GRAPH.GF->ypos,GRAPH.NF,Q->ypos[GRAPH.VF[_i]]);
  }

  free(GRAPH.V);
  free(GRAPH.VF);
  free(GRAPH.INC);

  // termine la fonction Q->adj()
  Q->code=QUERY_END;
  Q->adj(Q);
  Q->adj=NULL;
}
