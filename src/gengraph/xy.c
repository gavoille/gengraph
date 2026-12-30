#include "xy.h"
#include "query.h"
#include "comput/misc.h"
#include "comput/sort.h"
#include "comput/math.h"
#include "syntax/func_def.h"


typedef void (* const cmd_func_t)(query * Q, query_xy_command * xyCmd);


query_xy * new_query_xy(query * Q)
{
  NALLOCO(query_xy, xy, {
    .dim = 2,
    .xyMain.type = XY_UNIF,
    .norm = NORM_L2, .normLp = 2., .normPoly = 3,
    .round = DBL_DIG, // DBL_DIG (=15) est considérée comme valeur impossible pour round et signifie aucun arrondi
    .ratio = 1.,
  });
  if (Q->n >= 0 && Q->param.QLen >= 1 && Q->n == Q->param.Q[0]->n && Q->param.Q[0]->xy != NULL) {
    xy->xyMain.type = XY_INHERIT;
    xy->xyMain.param.iLen = 1;
    ALLOC(xy->xyMain.param.i, 1);
    xy->xyMain.param.i[0] = 0;
  }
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
  xy2->xyPre = (DynArr(query_xy_command)){ .len = xy->xyPre.len };
  dynarr_grow(&xy2->xyPre);
  for (size_t i = 0; i < xy2->xyPre.len; ++i) {
    xy2->xyPre.data[i] = clone_query_xy_command(&xy->xyPre.data[i]);
  }
  xy2->xyPost = (DynArr(query_xy_command)){ .len = xy->xyPost.len };
  dynarr_grow(&xy2->xyPost);
  for (size_t i = 0; i < xy2->xyPost.len; ++i) {
    xy2->xyPost.data[i] = clone_query_xy_command(&xy->xyPost.data[i]);
  }
  return xy2;
}

void free_query_xy(query_xy * xy)
{
  if (xy == NULL) return;
  free(xy->pos);
  free_query_xy_command(&xy->xyMain);
  for_slice_ref (query_xy_command, cmd, xy->xyPre) {
    free_query_xy_command(cmd);
  }
  free(xy->xyPre.data);
  for_slice_ref (query_xy_command, cmd, xy->xyPost) {
    free_query_xy_command(cmd);
  }
  free(xy->xyPost.data);
  free(xy);
}

query_xy_command clone_query_xy_command(query_xy_command const * xyCmd)
/*
  Clone les données d'une commande de positionnement, en allouant sur la
  pile.
*/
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
  return xyCmd2;
}

void free_query_xy_command(query_xy_command * xyCmd)
{
  free(xyCmd->param.i);
  free(xyCmd->param.d);
  for (size_t i = 0; i < xyCmd->param.sLen; ++i) {
    free(xyCmd->param.s[i]);
  }
  free(xyCmd->param.s);
  free_query(xyCmd->param.Q);
}


static rectangle BoundingBox(int n, point const pos[n], int dim)
{
  rectangle bbox = {};
  if (n <= 0) {
    return bbox;
  }
  for (int d = 0; d < dim; ++d) {
    bbox.posMin[d] = bbox.posMax[d] = pos[0].pos[d];
  }
  for (int i = 1; i < n; ++i) {
    for (int d = 0; d < dim; ++d) {
      bbox.posMin[d] = min(bbox.posMin[d], pos[i].pos[d]);
      bbox.posMax[d] = max(bbox.posMax[d], pos[i].pos[d]);
    }
  }
  return bbox;
}


static void XY_Unif(query * Q, query_xy_command * xyCmd)
/*
  Disposition uniforme dans [0,1[ × [0,Q->xy->ratio[. Éventuellement, il
  y a une troisième dimension dans [0,1[.
*/
{
  (void)xyCmd;
  pcg32_random_t * rng = &Q->auxRng; // générateur de nombres aléatoires pour xy
  for (int i = 0; i < Q->n; ++i) {
    Q->xy->pos[i].x = RAND01_r(rng);
    Q->xy->pos[i].y = Q->xy->ratio * RAND01_r(rng);
    if (Q->xy->dim >= 3) {
      Q->xy->pos[i].z = RAND01_r(rng);
    }
  }
}


static void XY_Load(query * Q, query_xy_command * xyCmd)
/* Disposition selon des coordonnées écrites dans un fichier. */
{
  HM_IStream * is = OpenIFile(xyCmd->param.s[0], NULL, xyCmd->param.i[0] == 1);
  char c;
  while (hm_scanf(is, " //%*[^\n]%c", &c) > 0); // saute les commentaires
  int n, i;
  i = hm_scanf(is, "%d", &n);
  if (i <= 0 || n < 0) {
    n = 0;
  }
  if (n > Q->n) {
    n = Q->n;
  }
  for (i = 0; i < n && !hm_eof(is); ++i) {
    while (hm_scanf(is, " //%*[^\n]%c", &c) > 0);
    if (Q->xy->dim == 3) {
      if (hm_scanf(is, "%lf %lf %lf", &Q->xy->pos[i].x, &Q->xy->pos[i].y, &Q->xy->pos[i].z) < 3) {
        break;
      }
    } else {
      if (hm_scanf(is, "%lf %lf", &Q->xy->pos[i].x, &Q->xy->pos[i].y) < 2) {
        break;
      }
    }
  }
  for (; i < Q->n; ++i) {
    Q->xy->pos[i] = make_point(-1., -1., -1.);
  }
  hm_i_close(is);
}


static void XY_Seed(query * Q, query_xy_command * xyCmd)
/*
  Disposition selon une loi en puissance autour des graines choisies
  dans [0,1].
*/
{
  pcg32_random_t * rng = &Q->auxRng;
  int const nbSeeds = xyCmd->param.i[0];
  double const power = xyCmd->param.d[0];
  NALLOC(point, pos, nbSeeds);
  double sx = 0., sy = 0.; // calcule (sx,sy), le barycentre des nbSeeds graines
  for (int i = 0; i < nbSeeds; ++i) {
    pos[i].x = RAND01_r(rng);
    pos[i].y = RAND01_r(rng) * Q->xy->ratio;
    sx += pos[i].x;
    sy += pos[i].y;
  }
  sx = sx / nbSeeds - .5;
  sy = sy / nbSeeds - Q->xy->ratio / 2.;
  for (int i = 0; i < nbSeeds; ++i){ // centre par rapport au barycentre
    pos[i].x -= sx; // enlève le barycentre puis décale de 0.5
    pos[i].y -= sy;
  }
  // on génère les points autour des graines
  double const r = sqrt(log(nbSeeds + 1) / nbSeeds); // rayon r
  // le +1 est important car aberrant pour nbSeeds=1
  for (int i = 0; i < Q->n; ++i) {
    int k = randomu_r(rng, nbSeeds); // on choisit la graine numéro k au hasard
    sx = GG_2xPI * RAND01_r(rng); // angle aléatoire
    sy = r * pow(RAND01_r(rng), power); // longueur aléatoire
    Q->xy->pos[i].x = pos[k].x + sy * cos(sx);
    Q->xy->pos[i].y = pos[k].y + sy * sin(sx) * Q->xy->ratio;
  }
  free(pos);
}


static void XY_Perm(query * Q, query_xy_command * xyCmd)
/* Disposition selon une permutation de [0, Q->n[. */
{
  (void)xyCmd;
  Q->xy->round = 0;
  NALLOC(int, P, Q->n);
  for (int i = 0; i < Q->n; ++i) {
    Q->xy->pos[i].x = P[i] = i; // initialise aussi P[i]
  }
  Permute(P, Q->n); // modifie P[i]
  for (int i = 0; i < Q->n; ++i) {
    Q->xy->pos[i].y = P[i];
  }
  free(P);
}


static void XY_Mesh(query * Q, query_xy_command * xyCmd)
/*
  Disposition sur un filet en remplissant les bords successifs, donc
  selon un L à partir du point (0,0).
*/
{
  (void)xyCmd;
  Q->xy->round = 0;
  int x = 0, y = 0;
  for (int i = 0; i < Q->n; ++i) {
    // ajoute le point actuel (x,y)
    Q->xy->pos[i].x = x;
    Q->xy->pos[i].y = y;
    // calcule le prochain point
    if (y == 0) y = x + 1, x = 0; // on commence un nouveau bord
    else if (x < y) ++x; // on continue sur la même ligne
    else --y;    // on prend le virage
  }
}

static void XY_MeshX(query * Q, query_xy_command * xyCmd)
/*
  Disposition sur un filet de largeur width (et de hauteur
  indéterminée).
*/
{
  Q->xy->round = 0;
  int const width = xyCmd->param.i[0];
  for (int i = 0; i < Q->n; ++i) {
    Q->xy->pos[i].x = i % width;
    Q->xy->pos[i].y = (int)(i / width); // conversion sans effet pour éviter un avertissement
  }
}

static void XY_MeshY(query * Q, query_xy_command * xyCmd)
/*
  Disposition sur un filet de hauteur width (et de largeur
  indéterminée).
*/
{
  Q->xy->round = 0;
  int const width = xyCmd->param.i[0];
  for (int i = 0; i < Q->n; ++i) {
    Q->xy->pos[i].x = (int)(i / width); // conversion sans effet pour éviter un avertissement
    Q->xy->pos[i].y = i % width;
  }
}


static void XY_Grid(query * Q, query_xy_command * xyCmd)
/* Disposition sur une grille multidimensionnelle. */
{
  int const nDims = xyCmd->param.i[0];
  int const * dims = xyCmd->param.i + 1;

  // vecteurs de décalage pour les dimensions supplémentaires (k >= 3),
  // choisis pour être linéairement indépendants et éviter toute superposition
  double const shifts[][3] = {
    {  .3,  .1,  .0 },  // k = 3
    { -.1,  .3,  .1 },  // k = 4
    {  .2, -.2,  .3 },  // k = 5
    { -.3, -.1,  .2 },  // k = 6
    {  .1, -.3, -.1 },  // k = 7
    { -.2,  .2, -.3 },  // k = 8
    // … à compléter jusqu'à DIMAX si nécessaire
  };

  for (int i = 0; i < Q->n; ++i) {
    int remaining = i;
    point p = {};
    for (int k = 0; k < nDims; ++k) {
      int b = dims[k];
      int coord = remaining % b;
      remaining /= b;
      if (k < Q->xy->dim) {
        p.pos[k] = coord;
      } else if (k - Q->xy->dim < (int)array_len(shifts)) {
        // ajoute un décalage proportionnel à la coordonnée
        for (int d = 0; d < Q->xy->dim; ++d) {
          p.pos[d] += coord * shifts[k - Q->xy->dim][d];
        }
      } else {
        // on ignore les dimensions supplémentaires (elles seront
        // projetées orthogonalement, avec superpositions éventuelles)
        break;
      }
    }
    Q->xy->pos[i] = p;
  }
}


static void XY_HexaX(query * Q, query_xy_command * xyCmd)
/*
  Disposition sur une grille d'hexagones, width par ligne (hauteur
  adaptée).
*/
{
  Q->xy->round = 0;
  int const width = xyCmd->param.i[0];
  int i = 0, j = 0; // j : ligne en cours
  while (i < Q->n) {
    int y = width * 2 + (j == 0 ? 1 : 2), // nombre de points sur la ligne
      x = i + y >= Q->n && j % 2 == 0 ? 1 : 0; // première abscisse sur la ligne
    int k = 0;
    while (k < y && i < Q->n) {
      Q->xy->pos[i].x = x + k;
      Q->xy->pos[i].y = j * 2 + ((x + k + j) % 2 == 0 ? 1 : 0);
      ++i;
      ++k;
    }
    ++j;
  }
}

static void XY_HexaY(query * Q, query_xy_command * xyCmd)
/*
  Disposition sur une grille d'hexagones, width par colonne (largeur
  adaptée).
*/
{
  Q->xy->round = 0;
  int const width = xyCmd->param.i[0];
  int i = 0, j = 0; // j : colonne en cours
  while (i < Q->n) {
    int y = width * 2 + (j == 0 ? 1 : 2), // nombre de points sur la colonne
      x = i + y >= Q->n && j % 2 == 0 ? 1 : 0; // première abscisse sur la colonne
    int k = 0;
    while (k < y && i < Q->n) {
      Q->xy->pos[i].x = j * 2 + ((x + k + j) % 2 == 0? 1 : 0);
      Q->xy->pos[i].y = x + k;
      ++i;
      ++k;
    }
    ++j;
  }
}


static void XY_BricksX(query * Q, query_xy_command * xyCmd)
/*
  Disposition sur un mur de briques de largeur width (et de hauteur
  adaptée), fonctionne bien avec les hexagones.
*/
{
  Q->xy->round = 0;
  int const width = xyCmd->param.i[0];
  int i = 0, j = 0; // j : ligne en cours
  while (i < Q->n) {
    int y = width * 2 + (j == 0 ? 1 : 2), // nombre de points sur la ligne
      x = i + y >= Q->n && j % 2 == 0 ? 1 : 0; // première abscisse sur la ligne
    int k = 0;
    while (k < y && i < Q->n) {
      Q->xy->pos[i].x = x + k;
      Q->xy->pos[i].y = j;
      ++i;
      ++k;
    }
    ++j;
  }
}

static void XY_BricksY(query * Q, query_xy_command * xyCmd)
/*
  Disposition sur un mur de briques de hauteur width (et de largeur
  adaptée), fonctionne bien avec les hexagones.
*/
{
  Q->xy->round = 0;
  int const width = xyCmd->param.i[0];
  int i = 0, j = 0; // j : colonne en cours
  while (i < Q->n) {
    int x = width * 2 + (j == 0 ? 1 : 2), // nombre de points sur la colonne
      y = i + x >= Q->n && j % 2 == 0 ? 1 : 0; // première ordonnée sur la colonne
    int k = 0;
    while (k < x && i < Q->n) {
      Q->xy->pos[i].x = j;
      Q->xy->pos[i].y = y + k;
      ++i;
      ++k;
    }
    ++j;
  }
}


static void XY_Cycle(query * Q, query_xy_command * xyCmd)
/* Disposition sur un cercle de rayon 1 et de centre (0,0). */
{
  (void)xyCmd;
  double const a = GG_2xPI / Q->n;
  double t = 0.;
  for(int i = 0; i < Q->n; ++i) {
    Q->xy->pos[i].x = cos(t);
    Q->xy->pos[i].y = sin(t) * Q->xy->ratio;
    t += a;
  }
}


static void XY_CircleDiskHyper(query * Q, query_xy_command * xyCmd)
/*
  Points sur un cercle, dans un disque (star-shaped polygon), ou dans un
  disque hyperbolique, de centre (0,0) et rayon <= 1.

  Attention ! Pour générer des points aléatoires uniformes sur un disque
  unité, il faut faire : a=GG_2xPI*RAND01(), r=sqrt(RAND01()), puis
  (x,y)=(r*cos(a),r*sin(a)). Si on utilise seulement r=RAND01() (sans le
  sqrt) alors les points se retrouvent plus concentrés au centre du
  disque : http://mathworld.wolfram.com/DiskPointPicking.html
*/
{
  pcg32_random_t * rng = &Q->auxRng;
  NALLOCZ(double, A, Q->n, GG_2xPI * RAND01_r(rng)); // Q->n angles aléatoires de [0,2𝜋[
  QSORT(A, Q->n, fcmp_double); // trie les angles (ne tient pas compte de xy->round...)
  for (int i = 0; i < Q->n; ++i){ // transforme coordonnées polaires en cartésiennes
    double r;
    switch (xyCmd->type) {
    case XY_CIRCLE: r = 1.; break;
    case XY_DISK:   r = sqrt(RAND01_r(rng)); break;
    case XY_HYPER:  r = exp(-RAND01_r(rng) * xyCmd->param.d[0]); break;
    default:        r = RAND01_r(rng);
    }
    Q->xy->pos[i].x = r * cos(A[i]);
    Q->xy->pos[i].y = r * sin(A[i]) * Q->xy->ratio;
  }
  free(A);
}


static void XY_Polygon(query * Q, query_xy_command * xyCmd)
/*
  Disposition dans un polygone convexe régulier.

  Principe :

  L'algorithme s'applique indépendamment à chacun des Q->n points. On
  considère le triangle défini par un seul côté du polygone régulier,
  d'angle ϴ=2𝜋/p où p=xy->poly. On l'oriente pour que l'axe des
  abscisses corresponde à la médiane de l'angle ϴ. Le côté du polygone
  est ainsi un segment vertical d'abscisse cos(ϴ/2) et de hauteur
  2|sin(ϴ/2)|. On peut alors tirer un point M aléatoirement uniforme
  dans ce triangle, puis on tourne le point M d'un angle i*ϴ avec i
  aléatoire dans [0,p[.

  Pour tirer aléatoirement un point M dans un triangle (O,V1,V2) dont un
  coin (ici O) est l'origine on peut faire comme suggéré dans
  http://mathworld.wolfram.com/TrianglePointPicking.html. On choisit
  r1,r2 uniformes dans [0,1], puis on construit le point M=r1*V1+r2*V2.
  Ce point est aléatoire dans le parallélogramme définit par les 4
  points (O,V1,V2,V1+V2). Si M n'est pas dans le triangle, alors soit on
  recommence, soit on prend le symétrique tombant dans le triangle. Le
  nombre d'essais moyen est 2.

  Ici V1=(cos(ϴ/2),sin(ϴ/2)) et V2=(cos(ϴ/2),-sin(ϴ/2)). M est dans le
  triangle si x(M)<=X(V1)=X(V2)=cos(ϴ/2). Sinon, on change M en son
  symétrique par rapport au point (cos(ϴ/2),0).
*/
{
  pcg32_random_t * rng = &Q->auxRng;
  int poly = xyCmd->param.i[0];
  double const t = GG_2xPI / poly, // t=ϴ=angle défini par un côté du polygone
    c = cos(t / 2.), // c=abscisse du côté vertical
    s = sin(t / 2.); // s=demi-hauteur du côté vertical
  for (int i = 0; i < Q->n; ++i){ // indépendamment pour chaque point
    double a = RAND01_r(rng), // tire un point M uniformément dans le triangle
      r = RAND01_r(rng),
      sx = c * (a + r), // M=(sx,sy) dans le parallélogramme
      sy = s * (a - r);
    if (sx > c) {
      sx = 2 * c - sx; // prend le symétrique de M par rapport à (c,0)
      sy = -sy;
    }
    r = hypot(sx, sy); // (a,r)=coordonnées polaires de la rotation de M
    a = atan2(sy, sx) + t * randomu_r(rng, poly); // a=angle avec rotation aléatoire
    Q->xy->pos[i].x = r * cos(a);
    Q->xy->pos[i].y = r * sin(a) * Q->xy->ratio;
  }
}

static void XY_Surface(query * Q, query_xy_command * xyCmd)
/* Copie la surface dans Q->xy->surface, et appelle XY_Polygon(). */
{
  Q->xy->surface.size = xyCmd->param.i[0];
  hm_memcpy(Q->xy->surface.sig, xyCmd->param.i + 1, Q->xy->surface.size);

  query_xy_command xyPoly = { .type = XY_POLYGON, .param.iLen = 1 };
  ALLOC(xyPoly.param.i, 1);
  xyPoly.param.i[0] = 2 * Q->xy->surface.size;
  XY_Polygon(Q, &xyPoly);
  free(xyPoly.param.i);
}


static void XY_Convex(query * Q, query_xy_command * xyCmd)
/* Disposition en position convexe, algorithme en n². */
{
  (void)xyCmd;
  pcg32_random_t * rng = &Q->auxRng;
  point * pos = Q->xy->pos;
  double const ratio = Q->xy->ratio;

  double sx,sy,tx,ty,mx,my,d,x,y,xa,ya,xb,yb,a1,b1,a2,b2,c2,h;
  int t,j,k,b=RANDbit_r(rng); // b=0 ou 1

  // on suppose que les points P(0) ... P(i-1) sont déjà en
  // positions convexes, l'intérieur contenant l'origine (0,0), on
  // souhaite placer un nouveau point Q=P(i)

  for(int i=0;i<Q->n;++i){

    // calcule tx=angle aléatoire du nouveau point Q
    tx=GG_2xPI*RAND01_r(rng);

    // pour i=0,1,2, tx est réduit à l'un des trois secteurs non
    // adjacents d'angle 𝜋/3 (les 3 cônes positifs ou négatifs des
    // 6 secteurs d'angle 𝜋/3) de sorte que l'origine sera
    // forcément à l'intérieur du triangle (b=bit aléatoire). On
    // pourrait penser à recentrer les points selon leur
    // barycentre, mais cela produit des erreurs car les points
    // peuvent maintenant être en dehors du cercle de rayon 1.
    if(i<3) tx=(2*i+b)*GG_2xPI/6 + fmod(tx,GG_2xPI/6);

    // cherche k dans [0,i] tq P(k-1) < Q < P(k). Si Q est le plus
    // grand des points, alors k=i. Si c'est le plus petit, k=0.
    // On fait une recherche linéaire, bien qu'on pourrait la
    // faire en log(i)

    for(k=0;k<i;k++){ // P(k)=(pos[k].x,pos[k].y)
      ty=angle(pos[k].x,pos[k].y);
      if(ty==tx) tx=nextafter(tx,7); // évite les angles égaux. NB: tx < 2𝜋 < 7
      if(tx<ty) break;
    }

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

    d=ratio/sqrt(1-(1-ratio*ratio)*b1*b1); // d=r(tx)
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
        xa=pos[j].x,ya=pos[j].y; // point A=(xa,ya)
        j=(j+1)%i; // point suivant
        xb=pos[j].x,yb=pos[j].y; // point B=(xb,yb)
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
          h=hypot(x,y);
          if(t) sy=min(sy,h); // t=-1 ou +1
          else sx=max(sx,h);  // t=0
        }
      }
      // ici sx<sy sinon les points ne sont pas en position convexe
    }

    // insère le point Q entre P(k-1) et P(k) en décalant
    // [P(k)...P(i-1)] vers [P(k+1)...P(i)]
    for(t=i;t>k;t--) pos[t].x=pos[t-1].x,pos[t].y=pos[t-1].y;

    // calcule, en fonction de tx et S=[sx,sy[, le nouveau point Q
    // qui devient P(k). On met sqrt() pour être plus proche d'une
    // distribution uniforme sur un disque (donc plus souvent
    // proche du bord du cercle que du centre)
    sx += (sy-sx)*sqrt(RAND01_r(rng)); // sx=point aléatoire dans S=[sx,sy[
    if(sx==0) sx=nextafter(0,1); // on force sx!=0 pour avoir P(k)≠(0,0)
    pos[k].x=sx*cos(tx);
    pos[k].y=sx*sin(tx);
  }
}


static void XY_Convex2(query * Q, query_xy_command * xyCmd)
/*
  Disposition en position convexe v2, algorithme en n*log(n).

  Principe :

  On part de points aléatoires dans [0,1[², puis on calcule (pour les
  points finaux) la différence entre deux points consécutifs. La somme
  des n différences est nulle. On trie ces points selon l'angle, puis on
  dessine de proche en proche les points de l'enveloppe convexe (avec
  chaque fois un angle croissant donc).
*/
{
  (void)xyCmd;
  pcg32_random_t * rng = &Q->auxRng;
  point * pos = Q->xy->pos;
  for(int i=0;i<Q->n;++i) pos[i].x=RAND01_r(rng),pos[i].y=RAND01_r(rng); // points aléatoires
  if(Q->n>0){ // NB : il faut Q->n>0
    double const x0=pos[0].x, y0=pos[0].y; // sauvegarde le 1er point
    int i;
    for(i=0;i<Q->n-1;++i) pos[i].x-=pos[i+1].x,pos[i].y-=pos[i+1].y; // différences
    pos[i].x -= x0,pos[i].y -= y0;
    QSORT(pos,Q->n,fcmp_angle); // trie les angles
    for(i=1;i<Q->n;++i) pos[i].x += pos[i-1].x,pos[i].y += pos[i-1].y; // dessin
  }
}


static void XY_Ball(query * Q, query_xy_command * xyCmd)
/* Disposition aléatoire dans la boule unité. */
{
  (void)xyCmd;
  pcg32_random_t * rng = &Q->auxRng;
  for (int i = 0; i < Q->n; ++i) {
    double theta = GG_2xPI * RAND01_r(rng);
    double phi = acos(2. * RAND01_r(rng) - 1.);
    double r = pow(RAND01_r(rng), 1. / 3.); // pour uniforme dans la boule
    Q->xy->pos[i].x = r * sin(phi) * cos(theta);
    Q->xy->pos[i].y = r * sin(phi) * sin(theta);
    Q->xy->pos[i].z = r * cos(phi);
  }
}


static double XY_Tree_rec(point * pos, graph const * G, int vertex, int direction, bits_t marks[], double startPos, int depth)
/*
  Parcourt en profondeur le graphe G, en partant du sommet vertex et en
  sautant les sommets marqués dans le tableau marks, afin de positionner
  les sommets sur un arbre, sur lequel chaque nœud est au milieu de ses
  enfants sur l'axe des abscisses (ou des ordonnées si direction<>0),
  entre startPos et endPos. depth est utilisé pour déterminer l'autre
  coordonnée du sommet.
*/
{
  if (bit(marks, vertex)) { // sommet déjà marqué
    return startPos;
  }
  bit_on(marks, vertex);
  double endPos = startPos - 1.;
  for (int a = 0; a < G->d[vertex]; ++a) {
    int j = G->L[vertex][a];
    if (bit(marks, j)) continue;
    endPos = XY_Tree_rec(pos, G, j, direction, marks, endPos + 1., depth + 1);
  }
  if (endPos < startPos) endPos = startPos;
  pos[vertex] = direction == 0 ?
      make_point((startPos + endPos) / 2., depth) :
      make_point(depth, (startPos + endPos) / 2.);
  return endPos;
}

static void XY_Tree(query * Q, query_xy_command * xyCmd)
/* Disposition selon un parcours en profondeur. */
{
  graph * G = GenQueryGraph(xyCmd->param.Q);
  int vertex = xyCmd->param.i[0], direction = xyCmd->param.i[1];
  if (G->n != Q->n) {
    FatalError(GGERR_INVALID_PARAMETER);
  } else if (vertex >= Q->n) {
    FatalError(GGERR_VERTEX_NAME_OR_ID_TOO_BIG);
  }

  NALLOC0(bits_t, marks, bitnslots(Q->n));
  XY_Tree_rec(Q->xy->pos, G, vertex, direction, marks, 0., 0);
  for (int i = 0; i < Q->n; ++i) {
    if (!bit(marks, i)) {
      FatalError(GGERR_NOT_CONNECTED_GRAPH, vertex);
    }
  }
  free(marks);
  free_graph(G);
}


static void XY_Func_generic(query * Q, query_xy_command * xyCmd, int nDims)
/* Calcule les coordonnées selon 2 ou 3 fonctions (selon nDims). */
{
  // récupère les arbres syntaxiques
  FDExpression fExprs[nDims];
  for (int i = 0; i < nDims; ++i) {
    char const * fStr = xyCmd->param.s[i];
    Slice(FDLexUnit) fxUnits = FDLexify(fStr);
    FDLexReader reader = { .funcDef = fStr, .units = fxUnits, .graphClass = "-xy func" };
    FDExpression * expr = SyntacticTreeOfExpression(&reader);
    fExprs[i] = *expr;
    free(expr);
    free(fxUnits.data);
  }

  // exécute les fonctions
  pcg32_random_t * rng = &Q->auxRng;
  Slice(FDVarAssign) vars = slice_on_values(FDVarAssign, { "v" }, { "r1" }, { "r2" }, { "n", .value = MakeFDNumberFromInt(Q->n) });
  for (int i = 0; i < Q->n; ++i) {
    vars.data[0].value = MakeFDNumberFromInt(i);
    vars.data[1].value.f = RAND01_r(rng);
    vars.data[2].value.f = RAND01_r(rng);
    for (int j = 0; j < nDims; ++j) {
      FDFuncEval eval = { xyCmd->param.s[j], .vars = vars, .graphClass = "-xy func" };
      Q->xy->pos[i].pos[j] = FDEvalExpression(eval, fExprs[j], 0, 0).value.f;
    }
  }

  for_array (FDExpression, expr, fExprs) {
    FreeFDExpression(expr);
  }
}

static void XY_Func(query * Q, query_xy_command * xyCmd)
/* Calcule les coordonnées selon 2 fonctions. */
{ XY_Func_generic(Q, xyCmd, 2); }

static void XY_Func3(query * Q, query_xy_command * xyCmd)
/* Calcule les coordonnées selon 2 fonctions. */
{ XY_Func_generic(Q, xyCmd, 3); }


static void XY_Inherit(query * Q, query_xy_command * xyCmd)
/* Disposition héritée d'une sous-requête. */
{
  query * subQ = Q->param.Q[xyCmd->param.i[0]];
  QueryInit(subQ);
  if (subQ->xy == NULL || subQ->n < Q->n) {
    FatalError(GGERR_INVALID_PARAMETER);
  }
  hm_memcpy(Q->xy->pos, subQ->xy->pos, Q->n);
}


static void XYPre_Ratio(query * Q, query_xy_command * xyCmd)
/* Modifie le ratio. */
{ Q->xy->ratio = xyCmd->param.d[0]; }


static void XYPre_Dim(query * Q, query_xy_command * xyCmd)
/* Modifie le nombre de dimensions. */
{ Q->xy->dim = xyCmd->param.i[0]; }


static void XYPost_Box_generic(query * Q, query_xy_command * xyCmd, int nDims)
/*
  Décale les points dans une boîte englobante sur 2 ou 3 dimensions
  (selon nDims).
*/
{
  Q->xy->customBox = true;
  double const * dims = xyCmd->param.d;
  if (Q->n <= 0) {
    return;
  } else if (Q->n == 1) {
    Q->xy->pos[0] = nDims == 2 ? make_point(dims[0] / 2., dims[1] / 2.) :
      make_point(dims[0] / 2., dims[1] / 2., dims[2] / 2.);
    return;
  }
  rectangle bbox = BoundingBox(Q->n, Q->xy->pos, nDims); // calcule la boîte englobante initiale
  double scale[XY_DIM_MAX];
  for (int d = 0; d < nDims; ++d) {
    scale[d] = dims[d] / (bbox.posMax[d] - bbox.posMin[d]);
  }
  for (int i = 0; i < Q->n; ++i) {
    for (int d = 0; d < nDims; ++d) {
      Q->xy->pos[i].pos[d] = scale[d] * (Q->xy->pos[i].pos[d] - bbox.posMin[d]) + Q->xy->bbox.posMin[d];
    }
  }
}

static void XYPost_Box(query * Q, query_xy_command * xyCmd)
/* Décale les points dans une boîte englobante sur 2 dimensions. */
{ XYPost_Box_generic(Q, xyCmd, 2); }

static void XYPost_Box3(query * Q, query_xy_command * xyCmd)
/* Décale les points dans une boîte englobante sur 3 dimensions. */
{ XYPost_Box_generic(Q, xyCmd, 3); }


static void XYPost_Round(query * Q, query_xy_command * xyCmd)
/*
  Affecte la précision round (pour déterminer plus tard le nombre de
  chiffres après la virgule à afficher), et arrondit les positions.
*/
{
  Q->xy->round = xyCmd->param.i[0];
  if (Q->xy->round < DBL_DIG) {
    double sx = pow(10., Q->xy->round);
    for (int i = 0; i < Q->n; ++i) {
      Q->xy->pos[i].x = rint(Q->xy->pos[i].x * sx) / sx;
      Q->xy->pos[i].y = rint(Q->xy->pos[i].y * sx) / sx;
    }
  }
}


static void XYPost_Noise(query * Q, query_xy_command * xyCmd)
/*
  Ajoute du bruit par décalage selon un angle et une longueur
  aléatoires.
*/
{
  pcg32_random_t * rng = &Q->auxRng;
  double const r = xyCmd->param.d[0],
    p = xyCmd->param.d[1];
  for (int i = 0; i < Q->n; ++i) {
    if (Q->xy->dim >= 3) {
      double theta = GG_2xPI * RAND01_r(rng);
      double phi = acos(2. * RAND01_r(rng) - 1.);
      double len = r * pow(RAND01_r(rng), p);
      Q->xy->pos[i].x += len * sin(phi) * cos(theta);
      Q->xy->pos[i].y += len * sin(phi) * sin(theta);
      Q->xy->pos[i].z += len * cos(phi);
    } else {
      double angle = GG_2xPI * RAND01_r(rng), // angle aléatoire
        len = r * pow(RAND01_r(rng), p); // longueur aléatoire
      Q->xy->pos[i].x += len * cos(angle);
      Q->xy->pos[i].y += len * sin(angle);
    }
  }
}


static bool HasDuplicatePoints(int n, point const pos[n], point buf[n])
/*
  Renvoie vrai ssi pos contient au moins une position en double. Les
  points sont copiés dans buf et triés.
*/
{
  hm_memcpy(buf, pos, n);
  QSORT(buf, n, fcmp_point);
  for (int i = 1; i < n; ++i) {
    if (fcmp_point(&pos[i - 1], &pos[i]) == 0) {
      return true;
    }
  }
  return false;
}

static void XYPost_Unique(query * Q, query_xy_command * xyCmd)
/* Regénère les points tant qu'il y a des doublons. */
{
  (void)xyCmd;
  int const t = xyCmd->param.i[0]; // nombre maximum d'essais de regénération
  int nbTries = 0;
  NALLOC(point, buf, Q->n);
  while (HasDuplicatePoints(Q->n, Q->xy->pos, buf)) {
    if (nbTries >= t) {
      FatalError(GGERR_OPTION_APPLICATION_FAILED, "-xy-post unique", t, Q->gName);
    }
    ++nbTries;

    // on ne réexécute pas pre, mais on réexécute main et post jusqu'à la commande actuelle
    extern cmd_func_t XY_CMD_FUNCS[], XY_POST_CMD_FUNCS[];
    XY_CMD_FUNCS[Q->xy->xyMain.type](Q, &Q->xy->xyMain);
    for_slice_ref (query_xy_command, xyCmd2, Q->xy->xyPost) {
      if (xyCmd2 == xyCmd) {
        break;
      }
      XY_POST_CMD_FUNCS[xyCmd2->type](Q, xyCmd2);
    }
  }
  free(buf);
}


static void XYPost_ApplyF_generic(query * Q, query_xy_command * xyCmd, int nDims)
/* Applique 2 ou 3 (selon nDims) fonctions aux coordonnées. */
{
  // récupère les arbres syntaxiques
  FDExpression fExprs[nDims];
  for (int i = 0; i < nDims; ++i) {
    char const * fStr = xyCmd->param.s[i];
    Slice(FDLexUnit) fxUnits = FDLexify(fStr);
    FDLexReader reader = { .funcDef = fStr, .units = fxUnits, .graphClass = "-xy-post apply-f" };
    FDExpression * expr = SyntacticTreeOfExpression(&reader);
    fExprs[i] = *expr;
    free(expr);
    free(fxUnits.data);
  }

  // applique les fonctions
  rectangle bbox = BoundingBox(Q->n, Q->xy->pos, XY_DIM_MAX);
  Slice(FDVarAssign) vars = slice_on_values(FDVarAssign,
    { "x" }, { "y" }, { "z" },
    { "bx", .value.f = bbox.xMin }, { "by", .value.f = bbox.yMin }, { "bz", .value.f = bbox.zMin },
    { "bx2", .value.f = bbox.xMax }, { "by2", .value.f = bbox.yMax }, { "bz2", .value.f = bbox.zMax },
    { "bw", .value.f = bbox.xMax - bbox.xMin },
    { "bh", .value.f = bbox.yMax - bbox.yMin },
    { "bd", .value.f = bbox.zMax - bbox.yMax },
    { "n", .value = MakeFDNumberFromInt(Q->n) },
  );
  for (int i = 0; i < Q->n; ++i) {
    for (int j = 0; j < XY_DIM_MAX; ++j) {
      vars.data[j].value.f = Q->xy->pos[i].pos[j];
    }
    for (int j = 0; j < nDims; ++j) {
      FDFuncEval eval = { xyCmd->param.s[j], .vars = vars, .graphClass = "-xy-post apply-f" };
      Q->xy->pos[i].pos[j] = FDEvalExpression(eval, fExprs[j], 0, 0).value.f;
    }
  }

  for_array (FDExpression, expr, fExprs) {
    FreeFDExpression(expr);
  }
}

static void XYPost_ApplyF(query * Q, query_xy_command * xyCmd)
/* Applique une fonction aux coordonnées. */
{ XYPost_ApplyF_generic(Q, xyCmd, 2); }

static void XYPost_ApplyF3(query * Q, query_xy_command * xyCmd)
/* Applique une fonction aux coordonnées. */
{ XYPost_ApplyF_generic(Q, xyCmd, 3); }


cmd_func_t XY_CMD_FUNCS[] = {
  [XY_UNIF] = XY_Unif,
  [XY_LOAD] = XY_Load,    
  [XY_SEED] = XY_Seed,
  [XY_PERM] = XY_Perm,
  [XY_MESH] = XY_Mesh,
  [XY_MESH_X] = XY_MeshX,
  [XY_MESH_Y] = XY_MeshY,
  [XY_GRID] = XY_Grid,
  [XY_HYPERCUBE] = XY_Grid,
  [XY_HEXA_X] = XY_HexaX,
  [XY_HEXA_Y] = XY_HexaY,
  [XY_BRICKS_X] = XY_BricksX,
  [XY_BRICKS_Y] = XY_BricksY,
  [XY_CYCLE] = XY_Cycle,
  [XY_CIRCLE] = XY_CircleDiskHyper,
  [XY_DISK] = XY_CircleDiskHyper,
  [XY_HYPER] = XY_CircleDiskHyper,
  [XY_POLYGON] = XY_Polygon,
  [XY_SURFACE] = XY_Surface,
  [XY_CONVEX] = XY_Convex,
  [XY_CONVEX2] = XY_Convex2,
  [XY_BALL] = XY_Ball,
  [XY_TREE] = XY_Tree,
  [XY_FUNC] = XY_Func,
  [XY_FUNC3] = XY_Func3,
  [XY_INHERIT] = XY_Inherit,
};

cmd_func_t XY_PRE_CMD_FUNCS[] = {
  [XY_PRE_RATIO] = XYPre_Ratio,
  [XY_PRE_DIM] = XYPre_Dim,
};

cmd_func_t XY_POST_CMD_FUNCS[] = {
  [XY_POST_BOX] = XYPost_Box,
  [XY_POST_BOX3] = XYPost_Box3,
  [XY_POST_ROUND] = XYPost_Round,
  [XY_POST_NOISE] = XYPost_Noise,
  [XY_POST_UNIQUE] = XYPost_Unique,
  [XY_POST_APPLY_F] = XYPost_ApplyF,
  [XY_POST_APPLY_F3] = XYPost_ApplyF3,
};


void InitXY(query* Q)
/*
  Initialise le tableau Q->xy->pos suivant les options éventuelles de
  -xy. Aussi, la boîte englobante est écrite dans xy->bbox
  (BoundingBox).

  Il y a trois étapes :
    1. Application des commandes de xy->xyPre (xy->pos pas encore
       initialisé)
    2. Génération des points dans xy->pos selon xy->xyMain
    3. Application des commandes de xy->xyPost (peuvent modifier les
       positions)
*/
{
  if (Q->xy == NULL) {
    Q->xy = new_query_xy(Q); // par défaut, on aura Q->xy->xyMain.type=XY_UNIF ou XY_INHERIT
  }

  if (Q->xy->xyMain.type != XY_USER) {
    for_slice_ref (query_xy_command, xyCmd, Q->xy->xyPre) {
      XY_PRE_CMD_FUNCS[xyCmd->type](Q, xyCmd); // également effectué dans UserXY(Q)
    }

    REALLOC(Q->xy->pos, Q->n); // réallocation car il se peut que InitXY(Q) soit appelée plusieurs fois
    hm_memset(Q->xy->pos, 0, Q->n); // mise à zéro (surtout pour la coordonnée z)
    XY_CMD_FUNCS[Q->xy->xyMain.type](Q, &Q->xy->xyMain);
  }

  for_slice_ref (query_xy_command, xyCmd, Q->xy->xyPost) {
    XY_POST_CMD_FUNCS[xyCmd->type](Q, xyCmd);
  }

  // on (re)calcule la boîte englobante
  Q->xy->bbox = BoundingBox(Q->n, Q->xy->pos, Q->xy->dim);
}


void UserXY(query * Q)
/*
  Fonction à appeler pour initialiser Q->xy lorsque les coordonnées des
  points vont être définies par le graphe. Schéma à suivre :

    UserXY(Q);
    ... // écriture des points dans Q->xy->pos
    InitXY(Q); // fin de l'initialisation des points
*/
{
  if (Q->xy == NULL) {
    Q->xy = new_query_xy(Q);
  } else {
    free_query_xy_command(&Q->xy->xyMain);
    Q->xy->xyMain = (query_xy_command){};
  }

  ALLOC0(Q->xy->pos, Q->n);
  Q->xy->xyMain.type = XY_USER;

  for_slice_ref (query_xy_command, xyCmd, Q->xy->xyPre) {
    XY_PRE_CMD_FUNCS[xyCmd->type](Q, xyCmd); // à faire avant la génération des points
  }
}
