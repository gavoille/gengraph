#include "xy.h"
#include "query.h"
#include "util/misc.h"
#include "util/sort.h"
#include "util/math.h"


query_xy * new_query_xy(void)
{
  NALLOCO(query_xy, xy, {
    .xyMain.type = XY_UNIF,
    .norm = NORM_L2, .normLp = 2., .normPoly = 3,
    .round = DBL_DIG, // DBL_DIG (=15) est considérée comme valeur impossible pour round et signifie aucun arrondi
    .ratio = 1.,
  });
  return xy;
}

query_xy * clone_query_xy(query_xy const * xy, int n)
/*
  Clone les données d'une requête de graphe géométrique. Le nombre de
  sommets est nécessaire si les positions sont déjà calculées.
*/
{
  NALLOCO(query_xy, xy2, *xy);
  if (xy->pos != NULL) {
    ALLOC(xy2->pos, n);
    hm_memcpy(xy2->pos, xy->pos, n);
  }
  xy2->xyMain = clone_query_xy_command(&xy->xyMain);
  xy2->xyBefore = (DynArr(query_xy_command)){ .len = xy->xyBefore.len };
  dynarr_grow(&xy2->xyBefore);
  for (size_t i = 0; i < xy2->xyBefore.len; ++i) {
    xy2->xyBefore.data[i] = clone_query_xy_command(&xy->xyBefore.data[i]);
  }
  xy2->xyAfter = (DynArr(query_xy_command)){ .len = xy->xyAfter.len };
  dynarr_grow(&xy2->xyAfter);
  for (size_t i = 0; i < xy2->xyAfter.len; ++i) {
    xy2->xyAfter.data[i] = clone_query_xy_command(&xy->xyAfter.data[i]);
  }
  return xy2;
}

void free_query_xy(query_xy * xy)
{
  if (xy == NULL) return;
  free(xy->pos);
  for_slice_ref (query_xy_command, cmd, xy->xyBefore) {
    free_query_xy_command(cmd);
  }
  free(xy->xyBefore.data);
  for_slice_ref (query_xy_command, cmd, xy->xyAfter) {
    free_query_xy_command(cmd);
  }
  free(xy->xyAfter.data);
  free(xy);
}

query_xy_command clone_query_xy_command(query_xy_command const * xyCmd)
{
  query_xy_command xyCmd2 = *xyCmd;
  if (xyCmd2.param.iLen > 0) {
    ALLOC(xyCmd2.param.i, xyCmd2.param.iLen);
    hm_memcpy(xyCmd2.param.i, xyCmd->param.i, xyCmd2.param.iLen);
  }
  if (xyCmd2.param.dLen > 0) {
    ALLOC(xyCmd2.param.d, xyCmd2.param.dLen);
    hm_memcpy(xyCmd2.param.d, xyCmd->param.d, xyCmd2.param.dLen);
  }
  ALLOCZ(xyCmd2.param.s, xyCmd2.param.sLen, StrDup(xyCmd->param.s[_i]));
  xyCmd2.param.Q = clone_query(xyCmd->param.Q);
}

void free_query_xy_command(query_xy_command * xyCmd)
{
  free(xyCmd->param.i);
  free(xyCmd->param.d);
  for (size_t i = 0; i < xyCmd->param.sLen; ++i) {
    free(xyCmd->param.s[i]),
  }
  free(xyCmd->param.s);
  free_query(xyCmd->param.Q);
}


static int fcmp_angle(void const *P, void const *Q)
/* Compare deux angles <XP,YP> et <XQ,YQ>. */
{
  double const *p = P, *q = Q;
  return dblcmp(angle(p[0], p[1]), angle(q[0], q[1]));
}

static int fcmp_point(void const *P, void const *Q)
/*
  Compare deux points (paire de deux flottants) selon x, puis selon y en
  cas d'égalité.
*/
{
  point const *p = P, *q = Q;
  return dblcmp(p->x, q->x, dblcmp(p->y, q->y));
}


static rectangle BoundingBox(int n, point const pos[n])
/* Renvoie la boîte englobante correspondant aux points donnés. */
{
  if (n <= 0) return (rectangle){};
  rectangle bbox = { pos[0].x, pos[0].y, pos[0].x, pos[0].y };
  for (int i = 1; i < n; ++i) {
    bbox.xMin = min(bbox.xMin, pos[i].x);
    bbox.yMin = min(bbox.yMin, pos[i].y);
    bbox.xMax = max(bbox.xMax, pos[i].x);
    bbox.yMax = max(bbox.yMax, pos[i].y);
  }
  return bbox;
}


static int LoadXY(query_xy* xy, int n)
/*
  Remplit le tableau xy->pos à partir d'un fichier (xy->file), et
  renvoie le nombre de points lus. Le paramètre n est le nombre de
  positions voulues. xy->pos doit être déjà alloué et de taille n.
*/
{
  FILE * f = stdin;
  int n2, i;
  char c;
  if (strcmp(xy->file, "-") != 0) {
    f = fopen(xy->file, "rb"); // ouvre en lecture
    if (f == NULL) FatalError(GGERR_CANNOT_ACCESS_FILE, xy->file);
  }
  while (fscanf(f, " //%*[^\n]%c", &c) > 0); // saute les commentaires
  i = fscanf(f, "%d", &n2); // lit n2
  if (i <= 0 || n2 < 0) n2 = 0;
  if (n2 > n) n2 = n;
  for (i = 0; i < n2 && !feof(f); ++i) {
    while (fscanf(f, " //%*[^\n]%c", &c) > 0);
    if (fscanf(f, "%lf %lf", &xy->pos[i].x, &xy->pos[i].y) < 2) break;
  }
  for (int i2 = i; i2 < n; ++i2) {
    xy->pos[i2] = (point){ -1., -1. };
  }
  if (f != stdin) fclose(f);
  return i; // i=le nb de valeurs lues
}


static double TreeXY(query_xy * xy, int vertex, bits_t marks[], double startPos, int depth)
/*
  Parcourt en profondeur le graphe xy->G, en partant du sommet vertex et
  en sautant les sommets marqués dans le tableau marks, afin de
  positionner les sommets sur un arbre, sur lequel chaque nœud est au
  milieu de ses enfants sur l'axe des abscisses (ou des ordonnées si
  xy->direction<>0), entre startPos et endPos. depth est utilisé pour
  choisir l'autre coordonnée du sommet.
*/
{
  if (bit(marks, vertex)) { // sommet déjà marqué
    return startPos;
  }
  bit_on(marks, vertex);
  double endPos = startPos - 1.;
  for (int a = 0; a < xy->G->d[vertex]; ++a) {
    int j = xy->G->L[vertex][a];
    if (bit(marks, j)) continue;
    endPos = TreeXY(xy, j, marks, endPos + 1., depth + 1);
  }
  if (endPos < startPos) endPos = startPos;
  xy->pos[vertex] = xy->direction == 0 ?
      (point){ (startPos + endPos) / 2., depth } :
      (point){ depth, (startPos + endPos) / 2. };
  return endPos;
}


void InitXY(query* Q)
/*
  Initialise le tableau Q->xy->pos suivant les options
  éventuelles de -xy. Aussi, la boîte englobante est écrite
  dans xy->bbox (BoundingBox).

  Il y a deux étapes :
   1. génération des points xy->pos selon xy->type
   2. application des options : xy->unique...
*/
{
  if (Q->xy == NULL) {
    Q->xy = new_query_xy();
  }
  if (Q->n <= 0) {
    return;
  }

  query_xy * xy = Q->xy;
  int i;

  pcg32_random_t * rng = &Q->auxRng; // générateur de nombres aléatoires pour xy


  /*************************************
    1. Initialisation de xy->pos
  *************************************/

  REALLOC(xy->pos, Q->n);

  switch(xy->type){ // type de génération des points

  case XY_USER: break; // coordonnées définies par l'utilisateur (la fonction d'adjacence)


  case XY_FILE:
    // charge à partir d'un fichier
    LoadXY(xy, Q->n);
    break;


  case XY_UNIF:
    // uniforme dans [0,1[ x [0,xy->ratio[

    for(i=0;i<Q->n;++i){
      xy->pos[i].x=RAND01_r(rng);
      xy->pos[i].y=xy->ratio*RAND01_r(rng);
    }
    break;


  case XY_SEED:{
    // loi puissance autour des graines choisies dans [0,1]

    NALLOC(point,pos,xy->seed.k);
    double sx=0,sy=0; // calcule (sx,sy), le barycentre des xy->seed.k graines
    for(i=0;i<xy->seed.k;++i){
      pos[i].x=RAND01_r(rng);
      pos[i].y=RAND01_r(rng)*xy->ratio;
      sx+=pos[i].x;
      sy+=pos[i].y;
    }
    sx /= xy->seed.k; sy /= xy->seed.k;
    sx -= 0.5; sy -= xy->ratio/2;
    for(i=0;i<xy->seed.k;++i){ // centre par rapport au barycentre
      pos[i].x -= sx; // enlève le barycentre puis décale de 0.5
      pos[i].y -= sy;
    }
    // on génère les points autour des graines
    double const r=sqrt(log(xy->seed.k+1)/xy->seed.k); // rayon r
    // le +1 est important car abérant pour xy->seed.k=1
    int k;
    for(i=0;i<Q->n;++i){
      k=randomu_r(rng,xy->seed.k);    // on choisit la graine numéro k au hasard
      sx=M_2xPI*RAND01_r(rng);  // angle aléatoire
      sy=r*pow(RAND01_r(rng),xy->power); // longueur aléatoire
      xy->pos[i].x=pos[k].x+sy*cos(sx);
      xy->pos[i].y=pos[k].y+sy*sin(sx)*xy->ratio;
    }
    free(pos);
    break;
  }

  case XY_PERM:{
    // permutation de [0,Q->n[

    NALLOC(int,P,Q->n);
    for(i=0;i<Q->n;++i) xy->pos[i].x=P[i]=i; // initialise aussi P[i]
    Permute(P,Q->n); // modifie P[i]
    for(i=0;i<Q->n;++i) xy->pos[i].y=P[i];
    free(P);
    break;
  }

  case XY_MESH:{
    // On construit le point en remplissant les bords successifs, donc
    // selon un L à partir du point (0,0).

    int x=0,y=0;
    for(i=0;i<Q->n;++i){
      // ajoute le point courant (x,y)
      xy->pos[i].x=x;
      xy->pos[i].y=y;
      // calcule le prochain point
      if(y==0) y=x+1, x=0; // on commence un nouveau bord
      else if(x<y) x++; // on continue sur la même ligne
      else y--;    // on prend le virage
    }
    break;
  }

  case XY_MESH_X:
    // grille de largeur xy->width (et de hauteur indéterminée)

    for(i=0;i<Q->n;++i){
      xy->pos[i].x=i%xy->width;
      xy->pos[i].y=(int)(i/xy->width);
    }
    break;

  case XY_MESH_Y:
    // grille de hauteur xy->width (et de largeur indéterminée)

    for(i=0;i<Q->n;++i){
      xy->pos[i].x=(int)(i/xy->width);
      xy->pos[i].y=i%xy->width;
    }
    break;

  case XY_HEXA_X:{
    // grille d'hexagones, xy->width par ligne (hauteur adaptée)

    int i=0, j=0; // j : ligne en cours
    while(i<Q->n){
      int y=xy->width*2+(j==0? 1:2), // nombre de points sur la ligne
        x=i+y>=Q->n && j%2==0? 1:0; // première abscisse sur la ligne
      int k=0;
      while(k<y && i<Q->n){
        xy->pos[i].x=x+k;
        xy->pos[i].y=j*2+((x+k+j)%2==0? 1:0);
        ++i;
        ++k;
      }
      ++j;
    }
    break;
  }

  case XY_HEXA_Y:{
    // grille d'hexagones, xy->width par colonne (largeur adaptée)

    int i=0, j=0; // j : ligne en cours
    while(i<Q->n){
      int y=xy->width*2+(j==0? 1:2), // nombre de points sur la colonne
        x=i+y>=Q->n && j%2==0? 1:0; // première abscisse sur la colonne
      int k=0;
      while(k<y && i<Q->n){
        xy->pos[i].x=j*2+((x+k+j)%2==0? 1:0);
        xy->pos[i].y=x+k;
        ++i;
        ++k;
      }
      ++j;
    }
    break;
  }

  case XY_BRICKS_X:{
    // mur de briques de largeur xy->width (et de hauteur adaptée),
    // fonctionne bien avec les hexagones

    int i=0, j=0; // j : ligne en cours
    while(i<Q->n){
      int y=xy->width*2+(j==0? 1:2), // nombre de points sur la ligne
        x=i+y>=Q->n && j%2==0? 1:0; // première abscisse sur la ligne
      int k=0;
      while(k<y && i<Q->n){
        xy->pos[i].x=x+k;
        xy->pos[i].y=j;
        ++i;
        ++k;
      }
      ++j;
    }
    break;
  }

  case XY_BRICKS_Y:{
    // mur de briques de hauteur xy->width (et de largeur adaptée),
    // fonctionne bien avec les hexagones

    int i=0, j=0; // j : colonne en cours
    while(i<Q->n){
      int x=xy->width*2+(j==0? 1:2), // nombre de points sur la colonne
        y=i+x>=Q->n && j%2==0? 1:0; // première ordonnée sur la colonne
      int k=0;
      while(k<x && i<Q->n){
        xy->pos[i].x=j;
        xy->pos[i].y=y+k;
        ++i;
        ++k;
      }
      ++j;
    }
    break;
  }

  case XY_CYCLE:{
    // point sur un cercle de rayon 1 et de centre (0,0)

    double t=0.0;
    double const a=M_2xPI/Q->n;
    for(i=0;i<Q->n;++i){
      xy->pos[i].x=cos(t);
      xy->pos[i].y=sin(t)*xy->ratio;
      t += a;
    }
    break;
  }

  case XY_CIRCLE:
  case XY_DISK:
  case XY_HYPER:{
    /*
      Points sur un cercle, dans un disque (star-shaped polygon), ou
      dans un disque hyperbolique, de centre (0,0) et rayon <= 1.

      Attention ! pour générer des points aléatoires uniformes sur un
      disque unité, il faut faire: a=M_2xPI*RAND01(),
      r=sqrt(RAND01()), puis (x,y)=(r*cos(a),r*sin(a)). Si on utilise
      seulement r=RAND01() (sans le sqrt) alors les points se
      retrouvent plus concentrés au centre du disque :
      http://mathworld.wolfram.com/DiskPointPicking.html
    */
    NALLOCZ(double,A,Q->n,M_2xPI*RAND01_r(rng)); // Q->n angles aléatoires de [0,2𝜋[
    QSORT(A,Q->n,fcmp_double); // trie les angles (ne tient pas compte de xy->round ...)
    double r;
    for(i=0;i<Q->n;++i){ // transforme coordonnées polaires en cartésiennes
      switch(xy->type){
      case XY_CIRCLE: r=1; break;
      case XY_DISK:   r=sqrt(RAND01_r(rng)); break;
      case XY_HYPER:  r=exp(-RAND01_r(rng)*xy->power); break;
      default:        r=RAND01_r(rng);
      }
      xy->pos[i].x=r*cos(A[i]);
      xy->pos[i].y=r*sin(A[i])*xy->ratio;
    }
    free(A);
    break;
  }

  case XY_RPOLY:{
    // points dans un polygone convexe régulier

    if(xy->poly<3) FatalError(GGERR_INVALID_POLYGON_SIDES);
    /*
      Principe:

      L'Algorithme s'applique indépendemment à chacun des Q->n
      points. On considère le triangle défini par un seul côté du
      polygone régulier, d'angle ϴ=2𝜋/p où p=xy->poly. On l'oriente
      pour que l'axe des abscisses corresponde à la médiane de
      l'angle ϴ. Le côté du polygone est ainsi un segment vertical
      d'abscisse cos(ϴ/2) et de hauteur 2|sin(ϴ/2)|. On peut alors
      tirer un point M aléatoirement uniforme dans ce triangle, puis
      on tourne le point M d'un angle i*ϴ avec i aléatoire dans
      [0,p[.

      Pour tirer aléatoirement un point M dans un triangle (O,V1,V2)
      dont un coin (ici O) est l'origine on peut faire comme suggéré
      dans http://mathworld.wolfram.com/TrianglePointPicking.html.
      On choisit r1,r2 uniformes dans [0,1], puis on construit le
      point M=r1*V1+r2*V2. Ce point est aléatoire dans le
      parallélogramme définit par les 4 points (O,V1,V2,V1+V2).  Si
      M n'est pas dans le triangle, alors soit on recommence, soit
      on prend le symétrique tombant dans le triangle. Le nombre
      d'essais moyen est 2.

      Ici V1=(cos(ϴ/2),sin(ϴ/2)) et V2=(cos(ϴ/2),-sin(ϴ/2)). M est
      dans le triangle si x(M)<=X(V1)=X(V2)=cos(ϴ/2). Sinon, on
      change M en son symétrique par rapport au point (cos(ϴ/2),0).
    */
    double const t=M_2xPI/xy->poly; // t=ϴ=angle défini par un côté du polygone
    double const c=cos(t/2); // c=abscisse du côté vertical
    double const s=sin(t/2); // s=demi-hauteur du côté vertical
    double a,r,sx,sy;

    for(i=0;i<Q->n;++i){ // indépendemment pour chaque point
      a=RAND01_r(rng),r=RAND01_r(rng); // tire un point M uniformément dans le triangle
      sx=c*(a+r),sy=s*(a-r); // M=(sx,sy) dans le parallélogramme
      if(sx>c) sx=2*c-sx,sy=-sy; // prend le symétrique de M par rapport à (c,0)
      r=hypot(sx,sy); // (a,r)=coordonnées polaires de la rotation de M
      a=atan2(sy,sx)+t*randomu_r(rng,xy->poly); // a=angle avec rotation aléatoire
      xy->pos[i].x=r*cos(a);
      xy->pos[i].y=r*sin(a)*xy->ratio;
    }
    break;
  }

  case XY_CONVEX:{
    // points en position convexe, algorithme en n^2

    double sx,sy,tx,ty,mx,my,d,x,y,xa,ya,xb,yb,a1,b1,a2,b2,c2,h;
    int t,j,k,b=RANDbit_r(rng); // b=0 ou 1

    // on suppose que les points P(0) ... P(i-1) sont déjà en
    // positions convexes, l'intérieur contenant l'origine (0,0), on
    // souhaite placer un nouveau point Q=P(i)

    for(i=0;i<Q->n;++i){

      // calcule tx=angle aléatoire du nouveau point Q
      tx=M_2xPI*RAND01_r(rng);

      // pour i=0,1,2, tx est réduit à l'un des trois secteurs non
      // adjacents d'angle 𝜋/3 (les 3 cônes positifs ou négatifs des
      // 6 secteurs d'angle 𝜋/3) de sorte que l'origine sera
      // forcément à l'intérieur du triangle (b=bit aléatoire). On
      // pourrait penser à recentrer les points selon leur
      // barycentre, mais cela produit des erreurs car les points
      // peuvent maintenant être en dehors du cercle de rayon 1.
      if(i<3) tx=(2*i+b)*M_2xPI/6 + fmod(tx,M_2xPI/6);

      //DEBUG(printf("tx=%.02lf %03.0lf\n",tx,360*tx/M_2xPI););

      // cherche k dans [0,i] tq P(k-1) < Q < P(k). Si Q est le plus
      // grand des points, alors k=i. Si c'est le plus petit, k=0.
      // On fait une recherche linéaire, bien qu'on pourrait la
      // faire en log(i)

      for(k=0;k<i;k++){ // P(k)=(xy->pos[k].x,xy->pos[k].y)
        ty=angle(xy->pos[k].x,xy->pos[k].y);
        if(ty==tx) tx=nextafter(tx,7); // évite les angles égaux. NB: tx < 2𝜋 < 7
        if(tx<ty) break;
      }
      //DEBUG(PRINT(k););

      // S=[sx,sy[ segment d'angle tx où l'on cherche Q
      // D1=droite contenant Q passant par (0,0) contenant S
      // D1: a1*x - b1*y = 0

      a1=sin(tx);
      b1=cos(tx);

      // M=(mx,my)=point maximum pour Q selon la direction D1. De
      // manière générale, M est sur l'ellipse de demi-hauteur
      // xy->ratio, la demi-longueur valant 1. L'équation paramétrique
      // donne le rayon r(t) en fonction de l'angle t qui est: r(t)
      // = b/sqrt(1-e*cos(t)^2) où a=demi-longueur=1, b=demi-hauteur
      // et e=1-(b/a)^2. Si xy->ratio=1, alors r(t)=1.

      d=xy->ratio/sqrt(1-(1-xy->ratio*xy->ratio)*b1*b1); // d=r(tx)
      //DEBUG(PRINT(d););
      mx=d*b1;
      my=d*a1;

      // S = [sx,sy[
      sx=nextafter(0,1); // borne inf de S
      sy=hypot(mx,my);   // borne sup de S

      // on réduit S en fonction des trois droites définies par les
      // 4 points successifs P(k-2), P(k-1), P(k), P(k+1)
      if(i>2){ // rien à faire si i=0,1 ou 2

        /*
          Il est possible d'avoir P(k-2)=P(k+1) lorsque i=3. Pour
          les trois droites successives [P(k-2),P(k-1)],
          [P(k-1),P(k)] et enfin [P(k),P(k+1)], on va calculer leur
          droite D2, puis l'intersection entre D1 et D2. On calcule
          ensuite une nouvelle borne pour sx,sy.
        */

        j=(k-2+i)%i; // au départ A=P(k-2) et B=P(k-1).
        for(t=-1;t<=1;t++){ // on répète trois fois: t=-1,0,+1
          xa=xy->pos[j].x,ya=xy->pos[j].y; // point A=(xa,ya)
          j=(j+1)%i; // point suivant
          xb=xy->pos[j].x,yb=xy->pos[j].y; // point B=(xb,yb)
          // droite D2 passant par A et B
          //  D2: a2*x - b2*y = c2
          a2=yb-ya;
          b2=xb-xa;
          c2=det(xa,ya,xb,yb);
          // (x,y)=intersection de D1 et D2
          //  D1: a1*x - b1*y = 0
          //  D2: a2*x - b2*y = c2
          d=det(a1,a2,b1,b2);
          if(d==0) continue; // droite suivante si pas d'intersection
          x=-det(b1,b2,0,c2)/d;
          y=-det(a1,a2,0,c2)/d;
          // D1 est en fait une demi-droite. Est-ce que (x,y)
          // appartient à cette demi-droite ? c'est-à-dire est-ce
          // que les vecteurs (b1,a1) et (x,y) sont dans le même
          // sens ou opposé ?  même sens <=> (b1*x>0)&&(a1*y>0)
          if((b1*x>0)&&(a1*y>0)){ // si même sens, on modifie sx ou sy
            //DEBUG(printf("sx=%lf sy=%lf -> ",sx,sy););
            h=hypot(x,y);
            if(t) sy=min(sy,h); // t=-1 ou +1
            else sx=max(sx,h);  // t=0
            //DEBUG(printf("sx=%lf sy=%lf h=%lf t=%d\n",sx,sy,h,t););
          }
        }
        // ici sx<sy sinon les points ne sont pas en position convexe
        //DEBUG(if(sx>sy) printf("problème: sx>sy\n"););
      }

      // insère le point Q entre P(k-1) et P(k) en décalant
      // [P(k)...P(i-1)] vers [P(k+1)...P(i)]
      for(t=i;t>k;t--) xy->pos[t].x=xy->pos[t-1].x,xy->pos[t].y=xy->pos[t-1].y;

      // calcule, en fonction de tx et S=[sx,sy[, le nouveau point Q
      // qui devient P(k). On met sqrt() pour être plus proche d'une
      // distribution uniforme sur un disque (donc plus souvent
      // proche du bord du cercle que du centre)
      sx += (sy-sx)*sqrt(RAND01_r(rng)); // sx=point aléatoire dans S=[sx,sy[
      if(sx==0) sx=nextafter(0,1); // on force sx!=0 pour avoir P(k)≠(0,0)
      xy->pos[k].x=sx*cos(tx);
      xy->pos[k].y=sx*sin(tx);

      /*DEBUG(
        PRINT(i);
        for(t=0;t<=i;t++)
          printf("point %d: %+.02lf %+.02lf \t%+.02lf %03.lf\n",
                  t,xy->pos[t].x,xy->pos[t].y,angle(xy->pos[t].x,xy->pos[t].y),
                  360*angle(xy->pos[t].x,xy->pos[t].y)/M_2xPI);printf("\n");
      );*/
    }
    break;
  }

  case XY_CONVEX2:{
    // points en position convexe v2, algorithme en n*log(n)

    /*
      Principe:

      On part de points aléatoires dans [0,1[², puis on calcule
      (pour les points finaux) la différence entre deux points
      consécutifs. La somme des n différences est nulle. On trie ces
      points selon l'angle, puis on dessine de proche en proche les
      points de l'enveloppe convexe (avec chaque fois un angle
      croissant donc).
    */

    for(i=0;i<Q->n;++i) xy->pos[i].x=RAND01_r(rng),xy->pos[i].y=RAND01_r(rng); // points aléatoires
    if(Q->n>0){ // NB: il faut Q->n>0
      double const x0=xy->pos[0].x, y0=xy->pos[0].y; // sauvegarde le 1er point
      for(i=0;i<Q->n-1;++i) xy->pos[i].x-=xy->pos[i+1].x,xy->pos[i].y-=xy->pos[i+1].y; // différences
      xy->pos[i].x -= x0,xy->pos[i].y -= y0;
      QSORT(xy->pos,Q->n,fcmp_angle); // trie les angles
      for(i=1;i<Q->n;++i) xy->pos[i].x += xy->pos[i-1].x,xy->pos[i].y += xy->pos[i-1].y; // dessin
    }
    break;
  }

  case XY_TREE: {
    // points pour afficher agréablement l'arbre donné par Q->xy->G

    if (Q->xy->G->n != Q->n) {
      FatalError(GGERR_INVALID_PARAMETER);
    } else if (Q->xy->vertex >= Q->n) {
      FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
    } else if (Q->xy->vertex < 0) {
      FatalError(GGERR_NEGATIVE_ID, Q->xy->vertex);
    }

    NALLOC0(bits_t, marks, bitnslots(Q->n));
    TreeXY(Q->xy, Q->xy->vertex, marks, 0., 0);
    for (int i = 0; i < Q->n; ++i) {
      if (!bit(marks, i)) {
        FatalError(GGERR_NOT_CONNECTED_GRAPH, Q->xy->vertex);
      }
    }
    free(marks);
    break;
  }

  }// fin du switch(xy->type)


  /*************************************
    2. Application des options
  *************************************/

  double sx,sy;

  if(xy->noise.r>0) // "noise" doit être avant "box"
    for(i=0;i<Q->n;++i){
      sx=M_2xPI*RAND01_r(rng); // angle aléatoire
      sy=xy->noise.r*pow(RAND01_r(rng),xy->noise.p); // longueur aléatoire
      xy->pos[i].x += sy*cos(sx); // décale x
      xy->pos[i].y += sy*sin(sx); // décale y
    }

  if(xy->customBox){ // "box" doit être après "noise"
    rectangle bbox=BoundingBox(Q->n,xy->pos); // calcule les BB
    if(Q->n<2) sx=sy=0;
    else{
      sx=(xy->bbox.xMax-xy->bbox.xMin)/(bbox.xMax-bbox.xMin);
      sy=(xy->bbox.yMax-xy->bbox.yMin)/(bbox.yMax-bbox.yMin);
    }
    for(i=0;i<Q->n;++i){
      xy->pos[i].x=sx*(xy->pos[i].x-bbox.xMin)+xy->bbox.xMin;
      xy->pos[i].y=sy*(xy->pos[i].y-bbox.yMin)+xy->bbox.yMin;
    } // ici les BB sont obsolètes
  }

  if(xy->round<DBL_DIG){ // arrondit éventuellement les coordonnées
    sx=pow(10,xy->round);
    for(i=0;i<Q->n;++i){
      xy->pos[i].x=rint(xy->pos[i].x*sx)/sx;
      xy->pos[i].y=rint(xy->pos[i].y*sx)/sx;
    }
  }

  if(xy->unique){ // élimine les doubles, en triant les points
    NALLOC(point,P,Q->n);
    memcpy(P,xy->pos,Q->n*sizeof(*P));
    QSORT(P,Q->n,fcmp_point); // trie les points
    point p=P[0]; p.x -= 1.0; // ici le point p <> du 1er élément
    int k;
    for(i=k=0;i<Q->n;i++,k++) // k=nombre de points uniques
      if(fcmp_point(P+i,&p)){ // copie que si différent de l'élément p
        p=P[i];
        xy->pos[k].x=p.x;
        xy->pos[k].y=p.y;
      }
    free(P);
    if(k<Q->n){
      Q->n=k;
      REALLOC(xy->pos,Q->n);
    }
  }

  // on (re)calcule les BB
  xy->bbox=BoundingBox(Q->n,xy->pos);
}
