#include "check_print.h"
#include <gengraph/comput/math.h>
#include <gengraph/comput/sort.h>
#include <gengraph/algos/path.h>
#include <gengraph-formats/format.h>


HM_OStream * CHECK_OUT = NULL;


extern inline void Ruling(char const * s, int n);
extern inline void Bar(void);


void PrintMorphism(char const * s, int const * P, int n)
/*
  Affiche le tableau P de n éléments sous la forme :
  0->i0   1->i1 ... 7->i7
  8->i8   9->i9 ...
  ...
  où i_j=P[i].
*/
{
  int const k=8; // nombre de "->" affichés par ligne
  hm_printf(CHECK_OUT, "%s",s);
  for(int i=0;i<n;++i){
    hm_printf(CHECK_OUT, "%d->%d%s",i,P[i],(((i%k)<(k-1))&&(i<n-1))?"\t":"\n");
  }
}


void PrintArrayCallback(void * arg, int z, int const T[z])
/*
  Utilisé comme fonction de rappel pour afficher le contenu de T de
  taille z. arg doit pointer vers une structure de type print_array_data
  correctement initialisée. Le nombre d'invocations est compté dans le
  champ n. initialFmt et finalFmt peuvent contenir %d pour afficher la
  valeur de z.
*/
{
  if (z <= 0) return;
  print_array_data * data = arg;
  hm_printf(CHECK_OUT, data->initialFmt, z);
  for (int i = 0; i < z; ++i) {
    hm_printf(CHECK_OUT, i == 0 ? "%d" : " %d", T[i]);
  }
  hm_printf(CHECK_OUT, data->finalFmt, z);
  hm_printf(CHECK_OUT, "\n");
  ++data->n;
}

void PrintArray(char const * msg, int z, int const T[z])
/* Affiche le contenu de T de taille z, précédé de msg. */
{ PrintArrayCallback(&(print_array_data){ .initialFmt = msg, .finalFmt = "" }, z, T); }


void MinMaxMoy(int n, void const *data,
  int (*get)(int i, void const *data), bool (*test)(int i, void const *data), char const *str)
/*
  Affiche le min/max, la moyenne et l'écart type de la liste des
  éléments renvoyés par l'appel get(i, data) où i=0..n-1, en ne prenant
  en compte que les éléments pour lesquels test(i, data) est vrai (ou
  tous si test=NULL). Si le test n'est vrai pour aucun élément, alors
  les min/max et la moyenne sont évalués à 0, et on ajoute le texte
  "(undefined)".

  Si str commence par "- ", alors les tirets "- " ne sont pas affichés
  (pour être cohérent avec PrintDistribution()).
*/
{
  int m0,m1,cpt=0;
  long sum=0,sqsum=0;
  for(int i=0;i<n;i++){
    if(test==NULL || test(i,data)){
      int t=get(i,data);
      sum += t; sqsum += t*t;
      if(cpt) m0=min(m0,t), m1=max(m1,t);
      else m0=m1=t;
      cpt++;
    }
  }
  if(cpt==0) m0=m1=0;
  char const * r="- ";
  if(has_prefix(str,r)) str+=2, r="";
  double avg=cpt!=0?(double)sum/cpt:0;
  hm_printf(CHECK_OUT, "%sminimum %s: %d%s\n",r,str,m0,cpt?"":" (undefined)");
  hm_printf(CHECK_OUT, "%smaximum %s: %d%s\n",r,str,m1,cpt?"":" (undefined)");
  hm_printf(CHECK_OUT, "%saverage %s: %.2lf",r,str,avg);
  if(cpt) hm_printf(CHECK_OUT, " ± %.2lf (%ld/%d)\n",StdDev(sum,sqsum,cpt),sum,cpt);
  else hm_printf(CHECK_OUT, " (undefined)\n");
}

/* Fonctions à passer en argument à MinMaxMoy() */
int MMM_UniqueInt(int i, void const *data)
{
  (void)i;
  int const *T=data;
  return *T;
}

int MMM_Int(int i, void const *data)
{
  int const *T=data;
  return T[i];
}

bool MMM_IntNotZero(int i, void const *data)
{
  int const *T=data;
  return T[i]!=0;
}


int *FreqMinMax(int *k2, int const T[], int n, char const * str)
/*
  Calcule puis affiche la fréquence, le min et le max d'un tableau
  d'entiers.

  Ex : F=FreqMinMax(&k,T,n,"size of T");

  calcule dans F la fréquence des éléments du tableau T à n éléments,
  les valeurs de T étant des entiers de [0,k[. Le texte sert pour
  l'affichage. S'il commence par "- ", alors le tiret "- " n'est pas
  affiché (pour être cohérent avec MinMaxMoy() et PrintDistribution()).
*/
{
  int *F=SortInt(T,NULL,n,0,k2,NULL,SORT_FREQv);
  int k=*k2,u,v,i=0;
  char const * r="- ";
  for(u=v=F[i];i<k;++i) u=min(u,F[i]), v=max(v,F[i]);
  if(has_prefix(str,r)) str+=2, r="";
  hm_printf(CHECK_OUT, "%sbalance ratio of the frequency %s: %.0lf%% (ceil{n/k}=%d max=%d min=%d)\n",
    r,str,100.*u/(double)v,iceil(n,k),v,u);
  return F;
}


void PrintDistribution(int const Z[], int n, int r, char const * message)
/*
  Affiche la distribution des valeurs entières contenues dans le
  tableau Z (de taille n>0) selon r>0 intervalles et avec le message
  m. Les intervalles consécutifs nuls sont regroupés. Donc le nombre
  d'intervalles affichés peut être < r. Si r<0, alors on affiche
  toutes les valeurs (de fréquence non nulle) plutôt que des
  intervalles. En plus de la distribution, on affiche la valeur min,
  max et la moyenne avec l'écart type, sauf si r=-2. Si message
  commence par "- " alors le tiret n'est pas affiché.

  Exemple avec r=10 et m="routing table size" :

  - routing table size distribution: 10 ranges
    [339,381[   01% ▪ [× 168]
    [381,423[   08% ▪▪▪▪ [× 698]
    [423,465[   15% ▪▪▪▪▪▪▪▪▪ [× 1282]
    [465,507[   57% ▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪▪ [× 4848]
    [507,549[   11% ▪▪▪▪▪▪ [× 975]
    [549,591[   02% ▪ [× 230]
    [591,633[   02% ▪ [× 182]
    [633,675[   00%  [× 18]
    [675,717[   00%  [× 4]
    [717,752[   00%  [× 1]
  - minimum routing table size: 339
  - maximum routing table size: 751
  - average routing table size: 481.48 ± 13.84 (4047360/8406)
*/
{
  if((n<=0)||(Z==NULL)){ hm_printf(CHECK_OUT, "- empty distribution\n"); return; }
  int i,j,k,m0,m1; // calcule m0=min_i{Z[i]} et m1=max_i{Z[i]}
  int const b0=(r==-2);
  int const b1=(r<0);
  if(b1) r=n;

  m0=m1=Z[0];
  for(i=1;i<n;++i) m0=min(m0,Z[i]),m1=max(m1,Z[i]);
  int d=(++m1)-m0; // d=|[m0,m1[| = plage des valeurs de Z, d>=1
  r=min(r,d); // r=nombre d'intervalles maximum, ne peut dépasser d
  d=iceil(d,r); /* d=ceil(d/r)=taille des intervalles sauf le dernier
                   qui est plus court. NB: d>=1 car d>=r>=1 */

  /* calcule la distribution F de Z */

  NALLOC0(int,F,r); // initialise F
  for(i=0;i<n;++i) F[(Z[i]-m0)/d]++; // compte les valeurs de chaque intervalle
  for(i=k=0;i<r;k++,i=j){ // k=nombre d'intervalles (ou valeurs) qui vont être affichés
    j=i+1;
    if(F[i]==0){
      while((j<r)&&(F[j]==0)) j++; // j=prochain intervalle
      if(j==r) break;
    }
  }
  int b3=2;
  char const * dash="- ";
  if(strncmp(message,dash,2)) b3=0; else dash="";
  hm_printf(CHECK_OUT, "%s%s distribution: %d %s%s\n",
         dash,message+b3,k,b1?"value":"range",PLURAL(k));

  /* affichage des intervalles (ou valeurs) de F, éventuellement en
     fusionnant les intervalles vides consécutifs */

  double x;
  for(i=0;i<r;){
    j=i+1;
    if(F[i]==0){
      while((j<r)&&(F[j]==0)) j++; // j=prochain intervalle
      if(j==r) break;
    }
    x=(double)F[i]/(double)n;
    if(b1){ if(F[i]) hm_printf(CHECK_OUT, "%8d: ",m0+i*d); else hm_printf(CHECK_OUT, "%6c... ",' '); }
    else hm_printf(CHECK_OUT, "  [%d,%d[ \t",m0+i*d,min(m0+j*d,m1));
    hm_printf(CHECK_OUT, "%02i%% ",(int)(100*x));
    DISTRIB_RULING(x);
    hm_printf(CHECK_OUT, " [× %d]\n",F[i]);
    i=j; // ici j>=i+1
  }
  free(F); // ne sert plus à rien
  if(b0) return;

  // affichage min/max/moy écart type pour Z
  MinMaxMoy(n,Z,MMM_Int,NULL,message);
}


void PrintConflict(conflict const* c)
/* Affiche le graphe des conflits, et rien si c->G->n=0. */
{
  if(c->G->n==0) return;

  int u,v,i,t,d;
  char const *const T1="|=><", *const T2="-01*", *const T3="_/.";

  hm_printf(CHECK_OUT, "code (x,y) [comp] node-path-paire: node[type]\n");
  for(u=0;u<c->G->n;u++){
    t=c->code[u];
    if(c->nbzi>0){ // si on a des zéros indépendants
      if(t==0) t=2; // c'est un zéro indépendant
      else if(t==PS1_CONFC) t=0; // c'est un zéro marqué -> remet sa valeur d'origine
    }
    hm_printf(CHECK_OUT, " %c ",T2[t+1]);
    if(c->paire[u]==u)
      hm_printf(CHECK_OUT, "(%d,%d) [",c->x[u],c->y[u]);
    else hm_printf(CHECK_OUT, "\t [");
    for(v=0;v<c->tcomp[u];v++){
      hm_printf(CHECK_OUT, "%d",c->comp[u][v]);
      if((c->n>9)&&(v<c->tcomp[u]-1)) hm_printf(CHECK_OUT, ",");
    }
    hm_printf(CHECK_OUT, "]\t%s%d",(v<5)?"\t":"",u);
    if(u>c->path[u]) hm_printf(CHECK_OUT, "%c \t:",T3[1]); else{
      hm_printf(CHECK_OUT, "%c",T3[0]);
      if(u>c->paire[u]) hm_printf(CHECK_OUT, "%c\t:",T3[1]); else{
        hm_printf(CHECK_OUT, "%c%c\t:",T3[0],T3[2]);
      }
    }
    for(i=0,d=min(c->G->d[u],FORMAT.width);i<d;++i){
      v=c->G->L[u][i];
      t=(v>>PS1_LCONF);
      hm_printf(CHECK_OUT, " %d%c",v&PS1_CONFMASK,T1[t]);
    }
    if(c->G->d[u]>FORMAT.width) hm_printf(CHECK_OUT, "...");
    hm_printf(CHECK_OUT, "\n");
  }
  hm_printf(CHECK_OUT, "#nodes in conflict graph: %d\n",c->G->n);
  hm_printf(CHECK_OUT, "#heavy indep. components: %d\n",c->nbzi);
  hm_printf(CHECK_OUT, "#unspecified values: %d\n",c->nbi);
  if(c->outmem){
    hm_printf(CHECK_OUT, "!!! Out of Memory !!!\n");
    if(c->ncmax>=PS1_NCMAX)
      hm_printf(CHECK_OUT, "#nodes in conflict graph exceeded (%d)\n",PS1_CONFMAX);
    else
      hm_printf(CHECK_OUT, "#maximal components exceeded (%d)\n",PS1_NCMAX);
  }
}
