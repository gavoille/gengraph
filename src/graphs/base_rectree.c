#include "common.h"
#include "../graph_adjacency.h"


int n_rectree(int h, int const *f, int d)
/*
  Fonction auxiliaire pour rectree() renvoyant le nombre t[h] de
  sommets d'un arbre de hauteur h, chaque fils f_i étant un arbre
  hauteur h-f[i], pour i=0..d-1.

  Cette fonction utilise une technique de mémorisation qui fait que le
  temps de calcul est en O(h+d), ce qui en général est bien plus petit
  que le nombre final de sommets de l'arbre, soit t[h]. Si f=NULL,
  alors le tableau static interne t[] est libéré. Et dans ce cas la
  fonction renvoie 0.
*/
{
  static int *t=NULL;
  static int hmax=-1; // hauteur max = taille-1 de t[]
  int i;

  if(f==NULL){ free(t); hmax=-1; return 0; }
  if(h<0) return 1;

  if(h>hmax){ // il faut agrandir le tableau existant
    REALLOC(t,h+1);
    for(i=hmax+1;i<=h;i++) t[i]=1;
    hmax=h;
  }
  if((h>0)&&(t[h]==1)) for(i=0;i<d;i++) t[h] += n_rectree(h-f[i],f,d);
  return t[h];
}


int rectree(query* Q)
/*
  Utilise i<j.

  param[]={ d+2, h, f_1, ..., f_d }.

  Principe: on route vers i dans l'arbre à partir de la racine, puis
  une fois atteint (c'est-à-dire que i se retrouve à la racine du
  sous-arbre le contenant), on vérifie si j est un fils de i. Pour
  cela, on s'appuye sur n_rectree(p-f[k],...) donnant le nombre de
  sommets du sous-arbre k de i, et où p est la profondeur de l'arbre
  moins celle de i. La complexité pour l'adjacence est de O(hd).

  Le nom du sommet i est un mot représentant le chemin P(i) =
  a_1,a_2,...,a_h allant de la racine (=0) à i, chaque lettre a_t est
  le numéro du fils que l'on prend dans l'ordre pour atteindre
  i. C'est un numéro dans [0,d[. Si i=0, alors P(i)={} est vide.
*/
{
  int const d=Q->param[0]-1;
  int const h=Q->param[1];
  int const *f=Q->param+2;
  int i,s,x,y,n,p=h;

  switch(Q->code){

  case QUERY_INIT: // calcule Q->n
    if((h<0)||(d<0)) RET_error(GGERR_INVALID_PARAMETER); // il faut h>=0 et d>=0
    for(i=0;i<d;i++) if(f[i]<=0) RET_error(GGERR_INVALID_PARAMETER); // il faut f[i]>0
    RET_n(n_rectree(h,f,d));

  case QUERY_NAME: // nom du sommet i
    if(Q->i==0) strcpy(Q->name,"ε"); // pour la racine
    else{
      strclr(Q->name); // name=""
      int t=0; // taille du nom de i
      y=(d>10); // vrai ssi il faut des virgules pour name
      x=Q->i; // x = copie du sommet i
      while(x>0){
        x--;
        for(i=s=0;i<d;i++){ // parcourt les fils
          n=n_rectree(p-f[i],f,d); // taille du fils i
          if((s<=x)&&(x<s+n)){ // x est dans le le fils i
            t += sprintf(Q->name+t,"%i",i); // écrit le numéro du fils i
            if(t>NAMEMAX) FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG); // nom trop long
            x -= s;
            p -= f[i]; // hauteur du fils i
            if((y)&&(x>0)) t += sprintf(Q->name+t,","); // ajoute une ","
            break; // sort du for(i=...)
          }
          s += n; // mise à jour de la somme des tailles des fils
        }
      }
    }
    return 0;

  case QUERY_ADJ:;
    // calcule le préfixe commun de P(i) et P(j)
    x=Q->i, y=Q->j;// copies de i et j, NB: x<y

    for(;;){ // p = profondeur de l'arbre
      y--; // y est dans l'un des sous-arbres
      if(x==0){ // x est la racine
        for(i=s=0;i<d;i++){
          if(y==s) RET_a(1); // y fils i de x
          s += n_rectree(p-f[i],f,d); // taille du fils i
        }
        RET_a(0); // y n'est pas un fils de x
      }
      x--; // x est dans l'un des sous-arbres
      for(i=s=0;i<d;i++){ // trouver le sous-arbre contenant x
        n=n_rectree(p-f[i],f,d); // taille du fils i
        if((s<=x)&&(x<s+n)){ // x est dans le le fils i
          x -= s, y -= s; // renumérote x,y à partir de s
          if(y>=n) RET_a(0); // y est dans un sous-arbre différent
          // x et y sont dans le même sous-arbre, le fils i
          p -= f[i]; // hauteur du fils i
          break; // sort du for(i=...)
        }
        s += n; // mise à jour de la somme des tailles des fils
      }
    }
  }

  return 1;
}
