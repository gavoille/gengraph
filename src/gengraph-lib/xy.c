#include "xy.h"
#include "util/misc.h"
#include "util/sort.h"
#include "util/math.h"
#include <gengraph-format-lib/format.h>
#include <gengraph-cli/settings.h>


#define C32 32
/* Coefficient par lequel sont multipliées les coordonnées des points
   dans le cas des graphes géométriques et le format DOT. Plus la
   valeur est élevée, plus les sommets paraissent petits et les arêtes
   fines et longues */


double PosAspect(query const* Q)
/*
  Donne le coefficient par lequel les positions Q->pos vont
  être multipliées pour le format dot pour permettre une taille de
  sommets raisonnable par rapport à la longueur des arêtes. On tient
  compte de Q->n et de SETT.boxX et SETT.boxY.
*/
{
  double w=C32*sqrt(Q->n); // la largeur est en sqrt(n)
  if((SETT.boxX>0)&&(SETT.boxY>0)) w /= fmin(SETT.boxX,SETT.boxY);
  if(SETT.label>0) w *= 3; // augmente l'aspect si besoin des SETT.LABELs (et SETT.pos)
  return w;
}


void BoundingBox(query const* Q)
/*
  Calcule SETT.xMin,SETT.yMin,SETT.xMax,SETT.yMax du tableau Q->pos. Il faut
  que Q->n > 0 et Q->pos <> NULL.
*/
{
  SETT.xMin=SETT.xMax=Q->pos[0].x;
  SETT.yMin=SETT.yMax=Q->pos[0].y;
  for(int i=1;i<Q->n;i++){
    SETT.xMin=fmin(SETT.xMin,Q->pos[i].x);
    SETT.yMin=fmin(SETT.yMin,Q->pos[i].y);
    SETT.xMax=fmax(SETT.xMax,Q->pos[i].x);
    SETT.yMax=fmax(SETT.yMax,Q->pos[i].y);
  }
}


int LoadXY(query* Q, cstring file)
/*
  Remplit le tableau Q->pos à partir d'un fichier
  (file), et renvoie le nombre de points lus. Le programme peut être
  amené à lire un point de trop (et des coordonnées vides) si le "n"
  du fichier est > aux nombres de points qu'il contient réellement et
  que le fichier contient un retour de ligne finale.
*/
{
  FILE *f=stdin;
  int n,i;

  if(!streq(file,"-")) f=fopen(file,"r"); // ouvre en lecture
  if(f==NULL) FatalError(GGERR_CANNOT_ACCESS_FILE,file);
  i=fscanf(f,"%d",&n); // lit n
  if((n<0)||(i<0)) n=0;
  ALLOC(Q->pos,n);
  for(i=0;(i<n)&&(!feof(f));i++){
    if(fscanf(f,"//%*[^\n]\n")>0) continue;
    fscanf(f,"%lf %lf",&Q->pos[i].x,&Q->pos[i].y);
  }
  fclose(f);
  return i; // i=minimum entre n et le nb de valeurs lues
}


int InitXY(query* Q)
/*
  Initialise le tableau Q->pos suivant les options
  éventuelles de -xy. Les variables suivantes, en plus de Q->pos,
  peuvent être mises à jour: Q->n, SETT.xMin,SETT.xMax,SETT.yMin,SETT.yMax
  (BoundingBox), VIEW.vSizeStd, VIEW.vSizeXY. La fonction renvoie 0 pour
  indiquer que tout s'est bien passé.

  Il y a deux étapes:
   1. génération des points Q->pos selon SETT.XYtype
   2. application des options: SETT.XYunique, ...
*/
{
  int i;

  /*************************************
    1. Initialise Q->pos
  *************************************/

  for(;;){ // pour pouvoir faire un break;

    if(SETT.XYtype==XY_USER) break; // coordonnées définies par l'utilisateur
    if(SETT.XYtype==XY_FILE){ // charge à partir d'un fichier et met à jour Q->n
      LoadXY(Q,SETT.fileXY);
      break;
    }
    if(SETT.XYratio<=0) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
    if(Q->n<0) Q->n=0;
    ALLOC(Q->pos,Q->n);
    // ici Q->pos existe

    switch(SETT.XYtype){ // type de génération des points


    case XY_UNIF:
      // uniforme dans [0,1[ x [0,SETT.XYratio[

      for(i=0;i<Q->n;i++){
        Q->pos[i].x=RAND01();
        Q->pos[i].y=SETT.XYratio*RAND01();
      }
      break;


    case XY_PLAW:{
      // loi puissance autour des graines choisies dans [0,1[

      if(SETT.XYseedk<=0) FatalError(GGERR_INVALID_PARAMETER); // paramètre incorrect
      ALLOC(SETT.xSeed,SETT.XYseedk);
      ALLOC(SETT.ySeed,SETT.XYseedk);
      double sx=0,sy=0; // calcule (sx,sy), le barycentre des SETT.XYseedk graines
      for(i=0;i<SETT.XYseedk;i++){
        SETT.xSeed[i]=RAND01();         sx+=SETT.xSeed[i];
        SETT.ySeed[i]=RAND01()*SETT.XYratio; sy+=SETT.ySeed[i];
      }
      sx /= SETT.XYseedk; sy /= SETT.XYseedk;
      sx -= 0.5; sy -= SETT.XYratio/2;
      for(i=0;i<SETT.XYseedk;i++){ // centre par rapport au barycentre
        SETT.xSeed[i] -= sx; // enlève le barycentre puis décale de 0.5
        SETT.ySeed[i] -= sy;
      }
      // on génère les points autour des graines
      double const r=sqrt(log(SETT.XYseedk+1)/SETT.XYseedk); // rayon r
      // le +1 est important car abérant pour SETT.XYseedk=1
      int k;
      for(i=0;i<Q->n;i++){
        k=randomu(SETT.XYseedk);    // on choisit la graine numéro k au hasard
        sx=M_2xPI*RAND01();  // angle aléatoire
        sy=r*pow(RAND01(),SETT.XYpower); // longueur aléatoire
        Q->pos[i].x=SETT.xSeed[k]+sy*cos(sx);
        Q->pos[i].y=SETT.ySeed[k]+sy*sin(sx)*SETT.XYratio;
      }
      break;
    }

    case XY_PERM:{
      // permutation de [0,Q->n[

      NALLOC(int,P,Q->n);
      for(i=0;i<Q->n;i++) Q->pos[i].x=(double)(P[i]=i); // initialise aussi P[i]
      Permute(P,Q->n); // modifie P[i]
      for(i=0;i<Q->n;i++) Q->pos[i].y=(double)P[i];
      free(P);
      break;
    }


    case XY_MESH:
      // grille de paramètre SETT.Xmesh x SETT.Ymesh

      if((SETT.Xmesh<=0)||(SETT.Ymesh<=0)) FatalError(GGERR_INVALID_PARAMETER);
      for(i=0;i<Q->n;i++) Q->pos[i].x=(double)(i%SETT.Xmesh),Q->pos[i].y=(double)(i/SETT.Xmesh);
      break;


    case XY_CYCLE:{
      // cycle de rayon 1 et de centre (0,0)

      double t=0;
      double const a=M_2xPI/Q->n;
      for(i=0;i<Q->n;i++){
        Q->pos[i].x=cos(t);
        Q->pos[i].y=sin(t)*SETT.XYratio;
        t += a;
      }
      break;
    }


    case XY_CIRCLE:
    case XY_DISK:
    case XY_HYPER:{
      /* points sur un cercle, dans un disque (star-shaped polygon),
         ou un disque hyperbolique de centre (0,0) et rayon <= 1 */

      /*
        Attention ! pour générer des points aléatoires uniformes sur
        un disque unité, il faut faire: a=M_2xPI*RAND01(),
        r=sqrt(RAND01()), puis (x,y)=(r*cos(a),r*sin(a)). Si on utilise
        seulement r=RAND01() (sans le sqrt) alors les points se
        retrouvent plus concentrés au centre du disque:
        http://mathworld.wolfram.com/DiskPointPicking.html
      */
      NALLOCZ(double,A,Q->n,M_2xPI*RAND01()); // Q->n angles aléatoires de [0,2𝜋[
      QSORT(A,Q->n,fcmp_double); // trie les angles (ne tient pas compte de SETT.round ...)
      double r;
      for(i=0;i<Q->n;i++){ // transforme coordonnées polaires en cartésiennes
        switch(SETT.XYtype){
        case XY_CIRCLE: r=1; break;
        case XY_DISK:   r=sqrt(RAND01()); break;
        case XY_HYPER:  r=exp(-RAND01()*SETT.XYpower); break;
        default:        r=RAND01();
        }
        Q->pos[i].x=r*cos(A[i]);
        Q->pos[i].y=r*sin(A[i])*SETT.XYratio;
      }
      free(A);
      break;
    }

    case XY_RPOLY:{
      // points dans un polygone convexe régulier

      if(SETT.XYpoly<3) FatalError(GGERR_INVALID_POLYGON_SIDES);
      /*
        Principe:

        L'Algorithme s'applique indépendemment à chacun des Q->n
        points. On considère le triangle défini par un seul côté du
        polygone régulier, d'angle ϴ=2𝜋/p où p=SETT.XYpoly. On l'oriente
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
      double const t=M_2xPI/SETT.XYpoly; // t=ϴ=angle défini par un côté du polygone
      double const c=cos(t/2); // c=abscisse du côté vertical
      double const s=sin(t/2); // s=demi-hauteur du côté vertical
      double a,r,sx,sy;

      for(i=0;i<Q->n;i++){ // indépendemment pour chaque point
        a=RAND01(),r=RAND01(); // tire un point M uniformément dans le triangle
        sx=c*(a+r),sy=s*(a-r); // M=(sx,sy) dans le parallélogramme
        if(sx>c) sx=2*c-sx,sy=-sy; // prend le symétrique de M par rapport à (c,0)
        r=hypot(sx,sy); // (a,r)=coordonnées polaires de la rotation de M
        a=atan2(sy,sx)+t*randomu(SETT.XYpoly); // a=angle avec rotation aléatoire
        Q->pos[i].x=r*cos(a);
        Q->pos[i].y=r*sin(a)*SETT.XYratio;
      }
      break;
    }


    case XY_CONVEX:{
      // points en position convexe, algorithme en n^2

      double sx,sy,tx,ty,mx,my,d,x,y,xa,ya,xb,yb,a1,b1,a2,b2,c2,h;
      int t,j,k,b=RANDbit(); // b=0 ou 1

      // on suppose que les points P(0) ... P(i-1) sont déjà en
      // position convexes, l'intérieur contenant l'origine (0,0), on
      // souhaite placer un nouveau point Q=P(i)

      for(i=0;i<Q->n;i++){

        // calcule tx=angle aléatoire du nouveau point Q
        tx=M_2xPI*RAND01();

        // pour i=0,1,2, tx est réduit à l'un des trois secteurs non
        // adjacents d'angle 𝜋/3 (les 3 cônes positifs ou négatifs des
        // 6 secteurs d'angle 𝜋/3) de sorte que l'origine sera
        // forcément à l'intérieur du triangle (b=bit aléatoire). On
        // pourrait penser à recentrer les points selon leur
        // barycentre, mais cela produit des erreurs car les points
        // peuvent maintenant être en dehors du cercle de rayon 1.
        if(i<3) tx=(2*i+b)*M_2xPI/6 + fmod(tx,M_2xPI/6);

        DEBUG(printf("tx=%.02lf %03.0lf\n",tx,360*tx/M_2xPI););

        // cherche k dans [0,i] tq P(k-1) < Q < P(k). Si Q est le plus
        // grand des points, alors k=i. Si c'est le plus petit, k=0.
        // On fait une recherche linéaire, bien qu'on pourrait la
        // faire en log(i)

        for(k=0;k<i;k++){ // P(k)=(Q->pos[k].x,Q->pos[k].y)
          ty=angle(Q->pos[k].x,Q->pos[k].y);
          if(ty==tx) tx=nextafter(tx,7); // évite les angles égaux. NB: tx < 2𝜋 < 7
          if(tx<ty) break;
        }
        DEBUG(PRINT(k););

        // S=[sx,sy[ segment d'angle tx où l'on cherche Q
        // D1=droite contenant Q passant par (0,0) contenant S
        // D1: a1*x - b1*y = 0

        a1=sin(tx);
        b1=cos(tx);

        // M=(mx,my)=point maximum pour Q selon la direction D1. De
        // manière générale, M est sur l'ellipse de demi-hauteur
        // SETT.XYratio, la demi-longueur valant 1. L'équation paramétrique
        // donne le rayon r(t) en fonction de l'angle t qui est: r(t)
        // = b/sqrt(1-e*cos(t)^2) où a=demi-longueur=1, b=demi-hauteur
        // et e=1-(b/a)^2. Si SETT.XYratio=1, alors r(t)=1.

        d=SETT.XYratio/sqrt(1-(1-SETT.XYratio*SETT.XYratio)*b1*b1); // d=r(tx)
        DEBUG(PRINT(d););
        mx=d*b1;
        my=d*a1;

        // S = [sx,sy[
        sx=nextafter(0,1); // borne inf de S
        sy=hypot(mx,my);   // borne sup de S

        // on réfuit S en fonction des trois droites définies par les
        // 4 points successifs P(k-2), P(k-1), P(k), P(k+1)
        if(i>2){ // rien à faire si i=0,1 ou 2

          /* Il est possible d'avoir P(k-2)=P(k+1) lorsque i=3. Pour
             les trois droites successives [P(k-2),P(k-1)],
             [P(k-1),P(k)] et enfin [P(k),P(k+1)], on va calculer leur
             droite D2, puis l'intersection entre D1 et D2. On calcule
             ensuite une nouvelle borne pour sx,sy. */

          j=(k-2+i)%i; // au départ A=P(k-2) et B=P(k-1).
          for(t=-1;t<=1;t++){ // on répète trois fois: t=-1,0,+1
            xa=Q->pos[j].x,ya=Q->pos[j].y; // point A=(xa,ya)
            j=(j+1)%i; // point suivant
            xb=Q->pos[j].x,yb=Q->pos[j].y; // point B=(xb,yb)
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
              DEBUG(printf("sx=%lf sy=%lf -> ",sx,sy););
              h=hypot(x,y);
              if(t) sy=fmin(sy,h); // t=-1 ou +1
              else sx=fmax(sx,h);  // t=0
              DEBUG(printf("sx=%lf sy=%lf h=%lf t=%d\n",sx,sy,h,t););
            }
          }
          // ici sx<sy sinon les points ne sont pas en position convexe
          DEBUG(if(sx>sy) printf("problème: sx>sy\n"););
        }

        // insère le point Q entre P(k-1) et P(k) en décalant
        // [P(k)...P(i-1)] vers [P(k+1)...P(i)]
        for(t=i;t>k;t--) Q->pos[t].x=Q->pos[t-1].x,Q->pos[t].y=Q->pos[t-1].y;

        // calcule, en fonction de tx et S=[sx,sy[, le nouveau point Q
        // qui devient P(k). On met sqrt() pour être plus proche d'une
        // distribution uniforme sur un disque (donc plus souvent
        // proche du bord du cercle que du centre)
        sx += (sy-sx)*sqrt(RAND01()); // sx=point aléatoire dans S=[sx,sy[
        if(sx==0) sx=nextafter(0,1); // on force sx!=0 pour avoir P(k)≠(0,0)
        Q->pos[k].x=sx*cos(tx);
        Q->pos[k].y=sx*sin(tx);

        DEBUG(
              PRINT(i);
              for(t=0;t<=i;t++)
                printf("point %d: %+.02lf %+.02lf \t%+.02lf %03.lf\n",
                       t,Q->pos[t].x,Q->pos[t].y,angle(Q->pos[t].x,Q->pos[t].y),
                       360*angle(Q->pos[t].x,Q->pos[t].y)/M_2xPI);printf("\n");
              );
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

      for(i=0;i<Q->n;i++) Q->pos[i].x=RAND01(),Q->pos[i].y=RAND01(); // points aléatoires
      if(Q->n>0){ // NB: il faut Q->n>0
        double const x0=Q->pos[0].x, y0=Q->pos[0].y; // sauvegarde le 1er point
        for(i=0;i<Q->n-1;i++) Q->pos[i].x-=Q->pos[i+1].x,Q->pos[i].y-=Q->pos[i+1].y; // différences
        Q->pos[i].x -= x0,Q->pos[i].y -= y0;
        QSORT(Q->pos,Q->n,fcmp_angle); // trie les angles
        for(i=1;i<Q->n;i++) Q->pos[i].x += Q->pos[i-1].x,Q->pos[i].y += Q->pos[i-1].y; // dessin
        }
      break;
    }

    }// fin du switch(SETT.XYtype)
    break; // pour ne pas boucler
  } // fin du for(;;)


  /*************************************
    2. Application des options
  *************************************/

  if(Q->pos==NULL) FatalError(GGERR_NO_COORDINATES_IN_GRAPH);
  double sx,sy;

  if(SETT.XYnoiser>0) // "noise" doit être avant "box"
    for(i=0;i<Q->n;i++){
      sx=M_2xPI*RAND01(); // angle aléatoire
      sy=SETT.XYnoiser*pow(RAND01(),SETT.XYnoisep); // longueur aléatoire
      Q->pos[i].x += sy*cos(sx); // décale x
      Q->pos[i].y += sy*sin(sx); // décale y
    }

  if((SETT.boxX>0)&&(SETT.boxY>0)){ // "box" doit être après "noise"
    BoundingBox(Q); // calcule les BB
    if(Q->n<2) sx=sy=0;
    else{
      sx=SETT.boxX/(SETT.xMax-SETT.xMin);
      sy=SETT.boxY/(SETT.yMax-SETT.yMin);
    }
    for(i=0;i<Q->n;i++){
      Q->pos[i].x=sx*(Q->pos[i].x-SETT.xMin);
      Q->pos[i].y=sy*(Q->pos[i].y-SETT.yMin);
    } // ici les BB sont obsolètes
  }

  if(SETT.round<DBL_DIG){ // arrondit éventuellement les coordonnées
    sx=pow(10,SETT.round);
    for(i=0;i<Q->n;i++){
      Q->pos[i].x=rint(Q->pos[i].x*sx)/sx;
      Q->pos[i].y=rint(Q->pos[i].y*sx)/sx;
    }
  }

  if(SETT.XYunique){ // élimine les doubles, en triant les points
    NALLOC(point,P,Q->n);
    for(i=0;i<Q->n;i++) P[i].x=Q->pos[i].x,P[i].y=Q->pos[i].y;
    QSORT(P,Q->n,fcmp_point); // trie les points
    point p=P[0]; p.x -= 1.0; // ici le point p <> du 1er élément
    int k;
    for(i=k=0;i<Q->n;i++,k++) // k=nombre de points uniques
      if(fcmp_point(P+i,&p)){ // copie que si différent de l'élément p
        p=P[i];
        Q->pos[k].x=p.x;
        Q->pos[k].y=p.y;
      }
    free(P);
    if(k<Q->n){
      Q->n=k;
      REALLOC(Q->pos,Q->n);
    }
  }

  // on (re)calcule les BB
  BoundingBox(Q);

  // mise à jour de la taille des sommets
  VIEW.vSizeStd *= SETT.XYvsize;
  VIEW.vSizeXY  *= SETT.XYvsize;

  return 0; // sortie normale
}
