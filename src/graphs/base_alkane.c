#include "graphs.h"
#include "../graph_adjacency.h"


int alkane(query* Q)
/*
  Utilise i<j.

  Les sommets C ont des numéros < n.
  Les sommets H ont des numéros ≥ n.
  Pour les sommets C, dans l'ordre on trouve:
  - les sommets de degré 1
  - les sommets de degré 3
  - les sommets de degré 4
  - les sommets de degré 2
  Cette numérotation permet de gérer de manière uniforme et simple
  les adjacences C-H. Les adjacences C-C se font aux cas par cas.

  Q->wrap[0]: borne inférieure pour n
  Q->wrap[1]: nombre de sommets C de degré 1
  Q->wrap[2]: nombre de sommets C de degré 3
  Q->wrap[3]: nombre de sommets C de degré 4

  Vidéos sur le nom des alkanes:
  https://fr.khanacademy.org/science/organic-chemistry/
  bond-line-structures-alkanes-cycloalkanes#naming-alkanes
*/
{
  int const type=Q->param[0];
  int const n=Q->param[1]; // n=nombre d'atomes de C
  static int P_NOR[]={1,2,0,0};
  static int P_CYC[]={3,0,0,0};
  static int P_ISO[]={4,3,1,0};
  static int P_NEO[]={5,4,0,1};
  static int P_SEC[]={6,3,1,0};
  static int P_TER[]={7,4,0,1};
  int a,b=((n==1)&&(type==ALK_NOR)); // b=1 ssi methane: un seul C de degré 0

  switch(Q->code){

  case QUERY_END:
    Q->wrap=NULL; // ne pas faire free() car pointe sur une variable static
    return 0;

  case QUERY_INIT:
    switch(type){
    case ALK_NOR: Q->wrap=P_NOR; break;
    case ALK_CYC: Q->wrap=P_CYC; break;
    case ALK_ISO: Q->wrap=P_ISO; break;
    case ALK_NEO: Q->wrap=P_NEO; break;
    case ALK_SEC: Q->wrap=P_SEC; break;
    case ALK_TER: Q->wrap=P_TER; break;
    }
    if(n<Q->wrap[0]) RET_n(0);
    RET_n(3*n+2*(type!=ALK_CYC));

  case QUERY_NAME:
    strcpy(Q->name,(Q->i<n)?"C":"H");
    return 0;

  case QUERY_ADJ:;
    int i=Q->i,j=Q->j;
    if((i<n)&&(n<=j)){ // i dans C et j dans H
      if(b) RET_a(1); // cas du methane qui n'a qu'un seul C
      j-=n;
      if(j<3*Q->wrap[1]) RET_a(j/3==i); // deg(j)=1
      j-=3*Q->wrap[1],i-=Q->wrap[1];
      if(j<1*Q->wrap[2]) RET_a(j/1==i); // deg(j)=3
      j-=1*Q->wrap[2],i-=Q->wrap[2]+Q->wrap[3];
      RET_a(j/2==i);                    // deg(j)=2
    }
    if(j>=n) RET_a(0); // i et j >=n => pas d'arête

    switch(type){ // i et j sont dans C

    case ALK_NOR:
      // 0-2-...-1
      RET_a((j-i==n-1)||((j==i+1)&&(i>=1)));

    case ALK_CYC:
      // 0-1-2-...-0
      RET_a((j-i==n-1)||(j==i+1));

    case ALK_ISO:
      // 0
      /*  \          */
      // 1-3-4-...-2
      RET_a( ((i<2)&&(j==3))||
             ((i==2)&&(j==n-1))||
             ((j==i+1)&&(i>=3))
             );

    case ALK_NEO:
      // 0
      /*  \          */
      // 1-4-5-...-3
      //  /
      // 2
      RET_a( ((i<3)&&(j==4))||
             ((i==3)&&(j==n-1))||
             ((j==i+1)&&(i>=4))
             );

    case ALK_SEC:
      //     4-...-1
      //    /
      // 0-3-a-...-2
      a=(n-4)/2+4;
      RET_a( ((i==0)&&(j==3))||
             ((i==1)&&(j==a-1))||
             ((i==2)&&(j==n-1))||
             ((i==3)&&(j==a))||
             ((j==i+1)&&(i>=3)&&(j<a))||
             ((j==i+1)&&(i>=a))
             );

    case ALK_TER:
      //     5-...-1
      //    /
      // 0-4-a-...-2
      /*    \        */
      //     b-...-3
      a=(n-5)/3+5;
      b=a+(n-a)/2;
      RET_a( ((i==0)&&(j==4))||
             ((i==1)&&(j==a-1))||
             ((i==2)&&(j==b-1))||
             ((i==3)&&(j==n-1))||
             ((i==4)&&(j==a))||
             ((i==4)&&(j==b))||
             ((j==i+1)&&(i>=4)&&(j<a))||
             ((j==i+1)&&(i>=a)&&(j<b))||
             ((j==i+1)&&(i>=b))
             );
    }

  }
  return 1;
}
