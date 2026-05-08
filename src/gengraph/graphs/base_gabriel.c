#include "common.h"
#include "../util/math.h"
#include "../util/query.h"
#include "../xy.h"


int gabriel(query* Q)
/*
  L'initialisation est commune à plusieurs graphes géométriques.
  L'adjacence est en O(n). Il est important de tester les n sommets
  (même ceux supprimés par -delv), sinon le résultat n'est plus
  forcément un sous-graphe.

  Cas de la distance hyperbolique (-norm hyper). Le modèle du plan
  hyperbolique est celui du disque de Poincaré, un disque unité de
  centre (0,0). Les cercles de centre c et de rayon hyperbolique r
  sont aussi des cercles euclidiens rayon r, mais dont le centre c'
  est situé plus près de l'origine. Pour l'adjacence, il faut calculer
  le milieu hyperbolique C du segment i-j (hyperbolic midpoint) et
  utiliser la distance hyperbolique entre C et tous les autres points
  k≠i et k≠j, en évitant l'usage de Norme_dxy().
*/
{
  if(Q->code==QUERY_ADJ){
    int const n=Q->param.i[0];
    point const * pos=Q->xy->pos;
    point const pu=pos[Q->i],pv=pos[Q->j];
    point C; // C = milieu du segment i-j

    if(Q->xy->norm==NORM_HYPER){ // calcul du milieu, cf. [WVZ21, Th.1.4] 
      double const du=pu.x*pu.x + pu.y*pu.y;
      double const dv=pv.x*pv.x + pv.y*pv.y;
      double const duv=(pu.x-pv.x)*(pu.x-pv.x) + (pu.y-pv.y)*(pu.y-pv.y);
      double const K = 1-du*dv + sqrt( ((1-du)*(1-dv) + duv)*(1-du)*(1-dv) );
      C=(point){
        ((1-dv)*pu.x + (1-du)*pv.x)/K,
        ((1-dv)*pu.y + (1-du)*pv.y)/K,
        0.0
      };
    }else{ // si c'est une norme, le centre est au milieu du segment i-j
      C=(point){
        (pu.x+pv.x)/2,
        (pu.y+pv.y)/2,
        (pu.z+pv.z)/2
      };
    }

    double const r=(dist_pq(Q->xy,C,pu)+dist_pq(Q->xy,C,pv))/2.;
    /*
      r = rayon du disque centré au milieu de i-j. Attention au fait
      qu'en général dist(C,i) ≠ dist(C,j), ceci à cause des erreurs
      d'arrondis. On prend la moyenne pour limiter cette erreur. Il
      faut également bien mettre dist(C,k) <= r, et pas dist(C,k) < r,
      sinon le graphe peut ne pas être planaire comme dans le cas de 4
      points situés sur un carré (cf. gabriel 4 -xy mesh 2 2).
    */

    for(int k=0;k<n;k++){
      if(k == Q->i || k == Q->j) continue; // on saute les points i et j
      if(dist_pq(Q->xy,C,pos[k])<=r) RET_a(0);
    }
    RET_a(1);
  }

  return graphxyaux(Q);
}


/*
  Une surface S de genre g orientée ou non, avec ou sans bord est
  modélisée par un polygone convexe régulier P à p=4g côtés numérotés
  de 0 à p-1 de manière alternée comme suit (on parle de polygone
  fondamental https://en.wikipedia.org/wiki/Fundamental_polygon). Le
  côté 0 est positionné verticalement et le plus à droit. Une fois le
  côté i positionné, le côté i+1 est, si i est pair, situé deux côtés
  après le côté i en tournant dans le sens direct (le sens contraire
  des aiguilles d'une montre), et si i est impair, situé deux côtés
  avant. Voir l'exemple suivant pour g=2.

                                   1
                                _______
                               /       \
                            3 /         \ 2
                             /           \
                             |           |
                           4 |     S     | 0
                             |           |
                             \           /
                            6 \         / 7
                               \_______/
                                   5

  Les côtés sont appariés pour former les coutures de S. La surface S
  possède donc 2g coutures. C'est la taille du tableau xy->surface.sig
  codant la signature de S, c'est-à-dire la façon dont les coutures
  sont réalisées. Si l'on découpe S le long de ses coutures, alors on
  obtient tout simplement P. Le côté i est apparié au côté i+1 si i
  est pair, et au côté i-1 sinon. Dit autrement, le côté i est apparié
  avec le côté i^1 (i xor 1 = inversion du bit de poids faible de
  i). Les coutures sont numérotées de 0 à 2g-1, le numéro de la
  couture du côté i étant simplement i>>1 (soit floor(i/2)). Les côtés
  appariés doivent avoir la même longueur. Pour simplifier, on
  supposera que tous les côtés de P sont de même longueur, soit
  2sin(𝜋/p) en supposant que P est inscrit dans un cercle de rayon
  unité.

  Chaque couture de numéro c correspond donc à l'appariement des côtés
  2c et 2c+1. Elle possède une signature xy->surface.sig[c] qui peut prendre
  trois valeurs (+1,-1,0) codant les trois façons de réaliser une
  couture. La signature >0 signifie que les côtés 2c et 2c+1 sont
  recollés sans inversion (handle) comme dans une surface
  orientable. La signature <0 signifie que les côtés 2c et 2c+1 sont
  recollés avec une inversion (crosscap) comme dans une surface
  non-orientable. Enfin, la signature =0 signifie que les côtés 2c et
  2c+1 forment un bord (ou trou) de la surface (border).

  On peut assembler des copies de P pour former un graphe de
  polygones. Ce graphe est a priori infini. Les sommets sont des
  copies de P recollés par les côtés appariés (les coutures) après
  rotation, translation voir renversement. Un polygone Q a autant de
  voisins qu'il a de côté i qui ne correspond pas à un bord (il faut
  donc que xy->surface.sig[i>>1] soit non nul). On va voir ci-après qu'on
  peut en fait limiter le graphe des polygones à un arbre d'environ
  g^O(g) polygones. Un chemin sur la surface correspond donc à un
  chemin dans le graphe des polygones, passant d'un polygone à un
  polygone voisin chaque fois qu'il tranverse une couture.

  Pour obtenir le voisin R du côté i du polygone Q, on procède comme
  suit (qui reste valide pour le disque hyperbolique):

  1) on fait une copie de Q, appelée R, qu'on supperpose à Q;

  2) on fait une rotation de R correspondant à deux côtés du polygone
     (4𝜋/p) dans le sens direct si i est impair, et inverse si i est
     pair, si bien que les côtés i de Q et i^1 de R sont confondus;

  3) on effectue une inversion de R autour du côté i de Q, soit une
     symétrie par rapport au côté i. (Dans le cas hyperbolique, c'est
     une inversion par rapport à le cercle représentant le côté i);

  4) si la signature de la couture i>>1 est négative il faut de plus
     faire une symétrie axiale de R selon la perpendiculaire passant
     par le côté i^1 (=renversement).

  Sans avoir de preuve, on va supposer qu'une géodésique d'un point u
  à un point v sur la surface S correspond sur P (une fois S découpée)
  à une suite de segments de droite, chaque segment ayant comme
  extrémité u, v ou un point du périmètre de P. De plus, ces segments
  peuvent être juxtaposés pour former une droite allant de u à une
  copie de v dans l'un des polygones du graphe des polygones. On va
  aussi supposer qu'une géodésique ne coupe jamais deux fois la même
  couture. Ainsi on peut restreindre le graphe des polygones à un
  arbre dont la racine est une copie de P et de profondeur <= 2g, avec
  la restriction que polygone n'a pas de fils ni avec les côtés
  correspondant avec une couture déjà utilisée par un de ces ancêtres
  (en particulier par son père si ce n'est pas la racine).

  Ainsi, chaque point u de P se retrouve copié dans chacun des
  polygones de l'arbre. On repère chaque copie par la suite des
  numéros des côtés permettant de passer d'un polygone à son voisin,
  soit un chemin dans l'arbre des polygones. On supposera que les
  chemins sont valides, c'est-à-dire qu'il ne contient pas de côté
  correspondant à un bord et que deux côtés appariés ne se suivent
  jamais.

  double surface_geodesic(point u,point v,int *C,point *D)

  // construit la géodésique allant du point u au point v(C). Renvoie
  // la longueur de la géodésique ou -1 si elle n'existe pas. Pour
  // qu'elle existe il faut que la droite entre u et v(C) traverse
  // effectivement dans l'ordre les côtés indiqués par C. On renvoie
  // également dans le tableau D (qui sera supposé de taille assez
  // grande) la liste des points d'intersections de u à v(C).

  Ainsi pour trouver une géodésique entre u et v, il faut calculer une
  géodésique vers v(C) pour toutes les copies possibles de v, et de
  prendre la plus courte. Notons qu'elle existe bien toujours car la
  géodésique entre u et v(C) avec C={-1} existe toujours.

  Pour la construction d'une droite sur le disque poincaré, voir:
  https://en.wikipedia.org/wiki/Poincar%C3%A9_disk_model#Compass_and_straightedge_construction
*/


static int surface_next(query_xy const *xy, int *C)
/*
  Détermine le chemin valide (sans bord ni deux fois la même couture)
  immédiatement après le chemin C, vu comme un compteur qu'on essaye
  d'incrémenter. Renvoie 1 si on a pu le faire, 0 sinon. Le chemin
  doit être valide en entrée. Le chemin C identifie la copie d'un
  polygone en précisant la suite (terminée par -1) des côtés qu'il
  faut traverser depuis le polygone racine pour y arriver.

  On utilise la fonction comme ceci:

    C[0]=-1; // initialisation du chemin
    do{
    ...; // traitement du chemin C
    }while(surface_next(xy,C)); // chemin suivant

  Ex:  signature: bb      signature: hb      signature: hh
       1 chemin:          3 chemin:          13 chemins:
         C = -1             C = -1             C = -1
                            C = 0 -1           C = 0 -1
                            C = 1 -1           C = 1 -1
                                               C = 2 -1
                                               C = 3 -1
                                               C = 2 0 -1
                                               C = 3 0 -1
                                               C = 2 1 -1
                                               C = 3 1 -1
                                               C = 0 2 -1
                                               C = 1 2 -1
                                               C = 0 3 -1
                                               C = 1 3 -1

  Comme on le voit, les chemins sont parcourus par longueur
  croissante, puis par valeur (comme un entier écrit en base p=#côté
  du polygone) lu de droit à gauche. Certains chemins générés peuvent
  mener au même polygone, comme [0 2] et [2 0] dans le cas d'un
  tore. Il y a donc 13 chemins valides, mais seulement 9 polygones
  différents. L'orientation de la surface n'a pas d'impact sur la
  sortie de la fonction. Seuls les bords en ont un.

  Pour améliorer la complexité, on utilise des variables statiques en
  supposant que les appels à la fonction se suivent, c'est-à-dire
  qu'on ne change pas à la main C[] (sinon en faisant C[0]=-1) entre
  deux appels à la fonction. La complexité amortie est en 2^O(g), où
  g=xy->surface.sig, car pour visiter tous les environ g! chemins valides on
  énumère environ g^g chemins (compteurs en base g de taille g). En
  moyenne, cela fait donc g^g/g! ≃ e^g pour chaque appel, à des
  polynômes en g près. Comme il s'agit d'une permutation contrainte,
  on pourrait s'inspirer de l'algo de NextPermutation() qui serait
  bien plus efficace (en g! au lieu de g^g) et qui est le suivant: (il
  faudrait en fait raisonner sur les coutures plutôt que les côtés)

  1. Trouver le plus grand index i tel que C[i] < C[i+1].
     S'il n'existe pas, la dernière permutation est atteinte.
  2. Trouver le plus grand indice j tel que C[i] < C[j].
  3. Echanger C[i] avec C[j].
  4. Renverser la suite de C[i+1] jusqu'au dernier élément.

  Autres points d'améliorations:

  1. Certains chemins mêmes au même polygone, et donc il n'ont pas
     besoin d'être tous testés. Par exemple, pour le tore, [0 2] et [2
     0]. Il faudrait arriver à n'en prendre qu'un seul ou le rendre
     canonique.

  2. Certaines successions de côtés ne peuvent correspondre à un plus
     court chemin. La distance la plus grande dans un polygone inscrit
     dans un cercle de rayon 1 est 2. Cela interdit a priori des
     successions de côtés, comme la succession de trois côtés
     diamétralement opposés.
*/
{
  static int F[SURFACEMAX]; // F[c]=fréquence des coutures de C[]
  static int ok=0; // ok=vrai ssi le chemin courant est valide
  static int p; // p=nombre de côtés du polygone, p>=4

  int i,j,c,z;

  if((C[0]<0)||(!ok)){ // initialisation de F[]
    for(c=i=0;c<xy->surface.size;F[c++]=0); // met tout à 0
    while(C[i]>=0) F[C[i++]/2]=1; // met des 1 pour chaque couture (suppose C valide)
    ok=1; p=2*xy->surface.size;
  }

  for(i=0;;){

    // ici on suppose qu'on a pas réussit à incrémenter aucune des
    // valeurs d'indice < i, que F[] et ok sont à jour. On essaye
    // d'incrémenter C[i] de sorte que le nouveau côté C[i] ne soit ni
    // un bord ni corresponde à une couture déjà utilisée.

    if(C[i]<0){ // on arrive à la fin du chemin courant
      if(i==xy->surface.size) return ok=0; // on a tout exploré
      C[i+1]=-1; // il reste à mettre à jour C[i] qui vaut ici -1
    }

    // ici on cherche le plus petit côté après C[i] (modulo p) qui
    // n'est pas un bord. On passe en revue tous les côtés possibles.
    // Il faut répéter le for(j=...) p fois si C[i]=-1, sinon p-1 fois
    // pour ne pas retomber sur C[i]. NB: on entre toujours dans le
    // for(j=...) car p>1, et à la fin de la boucle, on a toujours
    // C[i]<>c.

    c=C[i]; // c=C[i] initial
    z=1; // z=vrai si le côté trouvé est > c (sinon on est passé par 0)
    for(j=(C[i]>=0);j<p;j++){ // répète p ou p-1 fois
      C[i]++;
      if(C[i]==p) C[i]=z=0; // il faudra incrémenter C[i+1] (retenue)
      if(xy->surface.sig[C[i]/2]) break; // on a trouvé un côté qui n'est pas un bord
    }
    if(j==p) return ok=0; // on a pas trouvé de côté valide

    // on met à jour F[] et ok car on a modifié C[i]
    if(c>=0){ // enlève la couture initiale, si elle existe
      F[c/2]--; // NB: au départ F[c/2]>0, forcément
      // met à jour ok qui peut rester constant ou passer de faux à vrai
      if(!ok){ ok=1; j=0; while(C[j]>=0) ok &= (F[C[j++]/2]<=1); }
    }
    F[C[i]/2]++; // ajoute la nouvelle couture
    ok &= (F[C[i]/2]<=1); // met à jour ok qui peut rester constant ou passer à faux

    if(z){ // on a trouvé le côté sans boucler (incrément sans retenue)
      if(ok) return 1; // on a terminé
      i=0; // on aurait du finir ici, mais ok=0, donc on recommence
    }else i++; // on a trouvé un côté mais il y a eut une retenue (-> i+1)
  }

}


static double surface_geodesic(point u, point v, int *C)
/* TODO */
{
  (void)u; (void)v; (void)C;
  return -1;
}


static point surface_image(query_xy const *xy, point u, int *C)
/*
  Donne les coordonnées du point u(C) correspondant à la copie de u en
  suivant le chemin C dans l'arbre des polygones. C est une suite
  d'entiers terminée par -1 et supposé valide. En particulier elle ne
  contient aucun côté qui est un bord. L'algorithme est en complexité
  O(|C|).

  Algorithme: On se déplace de polygone en polygone suivant le chemin
  C en construisant le chemin décrit par les centres. Le polygone
  courant est repéré par trois éléments:

    (1) son centre (x,y);
    (2) son décalage d (d=numéro de côté du polygone le + à droit);
    (3) son orientation s (s=1 pour le sens direct, s=-1 sinon).

  Au départ, x=y=0, d=0, et s=1. L'objectif est donc de mettre à jour
  le centre, le décalage et l'orientation pour le polygone voisin en
  traversant le côté i. Une fois le polygone final calculé (centre,
  décalage, orientation), on calcule les coordonnées de v dans ce
  polygone là. Pour cela on effectue une rotation dont l'angle dépend
  du décalage d et dont le sens (direct ou non) dépend de
  l'orientation s.

  Pour trouver de numéro de secteur j correspondant au côté de numéro
  i, c'est-à-dire l'entier j de [0,2p[ tel que le côté i est la corde
  du cône d'angle compris entre j*2𝜋/p et (j+1)*2𝜋/p, il suffit
  d'échanger les deux derniers bits de i:

                         côté    T   secteur

                         ...00  <->  ...00
                         ...01  <->  ...10
                         ...10  <->  ...01
                         ...11  <->  ...11

  Et bien sûr la même transformation, notée T, permet de passer du
  numéro de secteur j au numéro de côté i. On a donc i=T(T(i)).
  L'échange des deux derniers bits de la variable i peut se faire
  ainsi:

     Méthode 1: b=i&3; j=i+(b==1)-(b==2);
     Méthode 2: int const T[]={0,-1,1,0}; j=i+T[i&3];

  Pour calculer le nouveau décalage d' du polygone P' voisin par le
  côté i d'un polygone P de décalage courant d et d'orientation s, on
  peut faire ainsi. On imagine qu'on se déplasse du centre de P au
  centre de P' en traversant le côté i de P. On arrive alors par le
  côté i'=i^1 de P'. Si j est un numéro de secteur, on note opp(j) le
  numéro de secteur opposé à j. Il ne dépend pas de l'orientation.
  Bien sûr on a opp(j)=(j+p/2)%p où p est le nombre de côtés des
  polygones. Le secteur correspondant à d' vaut alors:

          ( opp(T(i')) + T(d)-T(i) + p/2 )%p  si s'=s
          ( opp(T(i')) + T(i)-T(d) + p/2 )%p  sinon

  Pour les décalages (d), on a donc a priori intérêt à travailler avec
  les numéros de secteur plutôt que les numéros de côté.
*/
{
  static int const T[]={0,-1,1,0}; // transformation côté <-> secteur
  int const p=2*xy->surface.size; // p=nombre de côtés du polygone
  double const a0=M_2xPI/p; // a0=angle du segment reliant deux centres de polygones voisins
  double const r0=2*cos(a0/2); // r0=distance entre deux centres de polygones voisins

  double a;
  int t,j,i;

  // configuration du polygone courant
  double x=0,y=0; // x,y=position du centre
  int d=0; // d=numéro de côté vertical le plus à droite
  int s=1; // s=orientation

  // calcule la position du centre du polygone déterminé par le chemin C
  for(t=0;C[t]>=0;t++){ // pour chaque côté C[t]
    i=C[t]; // i=côté courant
    j=i+T[i&3]; // j=numéro de secteur
    a=s*a0*(j-d); // a=angle du segment reliant le centre courant au prochain
    x += r0*cos(a);
    y += r0*sin(a);
    s *= -xy->surface.sig[t];
    // À FINIR (TODO): mise à jour de d ? (voir plus haut)
  }

  // À FINIR (TODO): il reste à ajouter le point v au polygone final
  point v={x,y, 0.0};
  u.x += x;
  u.y += y;
  return v;
}


int sgabriel(query* Q)
/*
  Graphe de Gabriel défini sur une surface, elle-même définie par
  l'option -xy surface. En partie codée par Louis Démoulins
  (stagiaire de Licence 2 en juin/juillet 2016).
*/
{
  if(Q->xy->surface.size==0) return gabriel(Q);
  // ici genre>0

  if(Q->code==QUERY_ADJ){
    int const n=Q->param.i[0];
    point const *pos=Q->xy->pos;
    double const dmax=Norme_dxy(Q->xy,2,2,0.0); // distance max dans la surface [-1,-1]x[+1,+1]
    point const pi={pos[Q->i].x,pos[Q->i].y, pos[Q->i].z}; // pi=point i
    point const pj={pos[Q->j].x,pos[Q->j].y, pos[Q->j].z}; // pj=point j

    NALLOC(int,cj,Q->xy->surface.size+1);
    NALLOC(int,cz,Q->xy->surface.size+1);

    double dz,d; // distances
    double r; // r=distance entre milieu m de pi-pj et pi
    point m,pz;
    int z;
    cj[0]=-1; // cj=chemin pour la copie de pj

    do{ // pour toutes les copies cj de j faire:
      z=0; // il faut définir z à cause du "continue"
      if(surface_geodesic(pi,pj,cj)<0) continue; // la géodésique n'existe pas
      m=surface_image(Q->xy,pj,cj); // m=pj(cj)
      m.x=(m.x+pi.x)/2, m.y=(m.y+pi.y)/2; // m=milieu entre pi et pj(cj)
      r=Norme_dxy(Q->xy,fabs(m.x-pos[Q->i].x),fabs(m.y-pos[Q->i].y),0.0); // r=distance(pi,m)
      // il faut vérifier qu'aucun sommet est dans le disque de rayon r autour de m
      for(;z<n;z++){ // NB: ici z=0
        if(z==Q->j) continue;
        // cherche la copie de z la plus proche de m
        pz.x=pos[z].x, pz.y=pos[z].y; // pz=point d'indice z, cz=chemin de z
        cz[0]=-1; // cz=chemin pour le copie de pz
        dz=dmax; // dz=distance entre le meilleur z et m
        do{
          d=surface_geodesic(m,pz,cz);
          if(d>=0) dz=min(dz,d); // met à jour la distance
        }while(surface_next(Q->xy,cz));
        if(dz<r) break; // pz est dans le disque -> on sort du for(z=...) avec z<n
      }
    }while((z<n)&&(surface_next(Q->xy,cj))); // si z<n, il faut essayer une autre copie de pj

    // ici:
    // z=n (-> 1, car il y a aucun point dans le disque de rayon r)
    // z<n (-> 0, un des points est dans le disque)

    free(cz), free(cj);
    RET_a((z==n)? 1:0);
  }

  return graphxyaux(Q);
}
