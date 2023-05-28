#include "query.h"
#include "settings.h"
#include "util_graph.h"
#include "graph_output.h"


query *new_query(void)
{
  NALLOC(query,Q,1);

  Q->error=0; // par défaut tout est ok
  Q->i=Q->j=-1;
  Q->n=-1;
  Q->a=-1;
  Q->directed=0;
  Q->loop=0;
  Q->not=0;
  Q->k=0;

  Q->rep=NULL;
  Q->xpos=Q->ypos=NULL;
  Q->sparam=NULL;
  Q->wrap=NULL;
  Q->adj=NULL;
  Q->G=NULL;
  strclr(Q->name);

  ALLOC(Q->param,PARMAX);
  ALLOC(Q->dparam,PARMAX);

  return Q;
}


void free_query(query* Q)
{
  if(Q==NULL) return;
  free(Q->param);
  free(Q->dparam);
  free(Q->sparam);
  free_graph(Q->G);
  free(Q);
  return;
}


int InitXY(query* Q)
/*
  Initialise les tableaux Q->xpos et Q->ypos suivants les options
  éventuelles de -xy. Les variables suivantes, en plus de Q->xpos et
  Q->ypos, peuvent être mise à jour: Q->n, SETT.xMin,SETT.xMax,SETT.yMin,SETT.yMax
  (BoundingBox), VSIZESTD, VSIZEXY. La fonction renvoie 0 pour
  indiquer que tout c'est bien passé.

  Il y a deux étapes:
   1. génération des points Q->xpos,Q->ypos selon SETT.XYtype
   2. application des options: SETT.XYunique, ...
*/
{
  int i;

  /*************************************
    1. Initialise Q->xpos,Q->ypos
  *************************************/

  for(;;){ /* pour pouvoir faire un break; */

    if(SETT.XYtype==XY_USER) break; /* coordonnées définies par l'utilisateur */
    if(SETT.XYtype==XY_FILE){ /* charge à partir d'un fichier et met à jour Q->n */
      LoadXY(Q,SETT.fileXY);
      break;
    }
    if(SETT.XYratio<=0) FatalError(6); // paramètre incorrect
    if(Q->n<0) Q->n=0;
    ALLOC(Q->xpos,Q->n);
    ALLOC(Q->ypos,Q->n);
    /* ici Q->xpos,Q->ypos existent */

    switch(SETT.XYtype){ /* type de génération des points */


    case XY_UNIF:
      /* uniforme dans [0,1[ x [0,SETT.XYratio[ */

      for(i=0;i<Q->n;i++){
        Q->xpos[i]=RAND01;
        Q->ypos[i]=SETT.XYratio*RAND01;
      }
      break;


    case XY_PLAW:{
      /* loi puissance autour des graines choisies dans [0,1[ */

      if(SETT.XYseedk<=0) FatalError(6); // paramètre incorrect
      ALLOC(SETT.xSeed,SETT.XYseedk);
      ALLOC(SETT.ySeed,SETT.XYseedk);
      double sx=0,sy=0; /* calcule (sx,sy), le barycentre des SETT.XYseedk graines */
      for(i=0;i<SETT.XYseedk;i++){
        SETT.xSeed[i]=RAND01;         sx+=SETT.xSeed[i];
        SETT.ySeed[i]=RAND01*SETT.XYratio; sy+=SETT.ySeed[i];
      }
      sx /= SETT.XYseedk; sy /= SETT.XYseedk;
      sx -= 0.5; sy -= SETT.XYratio/2;
      for(i=0;i<SETT.XYseedk;i++){ /* centre par rapport au barycentre */
        SETT.xSeed[i] -= sx; /* enlève le barycentre puis décale de 0.5 */
        SETT.ySeed[i] -= sy;
      }
      /* on génère les points autour des graines */
      double const r=sqrt(log(SETT.XYseedk+1)/SETT.XYseedk); /* rayon r */
      /* le +1 est important car abérant pour SETT.XYseedk=1 */
      int k;
      for(i=0;i<Q->n;i++){
        k=randomu(SETT.XYseedk);    /* on choisit la graine numéro k au hasard */
        sx=M_2PI*RAND01;  /* angle aléatoire */
        sy=r*pow(RAND01,SETT.XYpower); /* longueur aléatoire */
        Q->xpos[i]=SETT.xSeed[k]+sy*cos(sx);
        Q->ypos[i]=SETT.ySeed[k]+sy*sin(sx)*SETT.XYratio;
      }
      break;
    }

    case XY_PERM:{
      /* permutation de [0,Q->n[ */

      NALLOC(int,P,Q->n);
      for(i=0;i<Q->n;i++) Q->xpos[i]=(double)(P[i]=i); // initialise aussi P[i]
      Permute(P,Q->n); // modifie P[i]
      for(i=0;i<Q->n;i++) Q->ypos[i]=(double)P[i];
      free(P);
      break;
    }


    case XY_MESH:
      /* grille de paramètre SETT.Xmesh x SETT.Ymesh */

      if((SETT.Xmesh<=0)||(SETT.Ymesh<=0)) FatalError(6);
      for(i=0;i<Q->n;i++) Q->xpos[i]=(double)(i%SETT.Xmesh),Q->ypos[i]=(double)(i/SETT.Xmesh);
      break;


    case XY_CYCLE:{
      /* cycle de rayon 1 et de centre (0,0) */

      double t=0;
      double const a=M_2PI/Q->n;
      for(i=0;i<Q->n;i++){
        Q->xpos[i]=cos(t);
        Q->ypos[i]=sin(t)*SETT.XYratio;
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
        un disque unité, il faut faire: a=M_2PI*RAND01,
        r=sqrt(RAND01), puis (x,y)=(r*cos(a),r*sin(a)). Si on utilise
        seulement r=RAND01 (sans le sqrt) alors les points se
        retrouvent plus concentrés au centre du disque:
        http://mathworld.wolfram.com/DiskPointPicking.html
      */
      NALLOCZ(double,A,Q->n,M_2PI*RAND01); // Q->n angles aléatoires de [0,2𝜋[
      QSORT(A,Q->n,fcmp_double); // trie les angles (ne tient pas compte de SETT.round ...)
      double r;
      for(i=0;i<Q->n;i++){ // transforme coordonnées polaires en cartésiennes
        switch(SETT.XYtype){
        case XY_CIRCLE: r=1; break;
        case XY_DISK:   r=sqrt(RAND01); break;
        case XY_HYPER:  r=exp(-RAND01*SETT.XYpower); break;
        default:        r=RAND01;
        }
        Q->xpos[i]=r*cos(A[i]);
        Q->ypos[i]=r*sin(A[i])*SETT.XYratio;
      }
      free(A);
      break;
    }

    case XY_RPOLY:{
      /* points dans un polygone convexe régulier */

      if(SETT.XYpoly<3) FatalError(42);
      /*
        Principe:

        L'Algorithme s'applique indépendemment à chacun des Q->n
        points. On considère le triangle défini par un seul coté du
        polygone régulier, d'angle ϴ=2𝜋/p où p=SETT.XYpoly. On l'oriente
        pour que l'axe des abscisses corresponde à la médiane de
        l'angle ϴ. Le coté du polygone est ainsi un segment vertical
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
      double const t=M_2PI/SETT.XYpoly; // t=ϴ=angle défini par un coté du polygone
      double const c=cos(t/2); // c=abscisse du coté vertical
      double const s=sin(t/2); // s=demi-hauteur du coté vertical
      double a,r,sx,sy;

      for(i=0;i<Q->n;i++){ // indépendemment pour chaque point
        a=RAND01,r=RAND01; // tire un point M uniformément dans le triangle
        sx=c*(a+r),sy=s*(a-r); // M=(sx,sy) dans le parallélogramme
        if(sx>c) sx=2*c-sx,sy=-sy; // prend le symétrique de M par rapport à (c,0)
        r=hypot(sx,sy); // (a,r)=coordonnées polaires de la rotation de M
        a=angle(sx,sy)+t*randomu(SETT.XYpoly); // a=angle avec rotation aléatoire
        Q->xpos[i]=r*cos(a);
        Q->ypos[i]=r*sin(a)*SETT.XYratio;
      }
      break;
    }


    case XY_CONVEX:{
      /* points en position convexe, algorithme en n^2 */

      double sx,sy,tx,ty,mx,my,d,x,y,xa,ya,xb,yb,a1,b1,a2,b2,c2,h;
      int t,j,k,b=RANDbit; // b=0 ou 1

      // on suppose que les points P(0) ... P(i-1) sont déjà en
      // position convexes, l'intérieur contenant l'origine (0,0), on
      // souhaite placer un nouveau point Q=P(i)

      for(i=0;i<Q->n;i++){

        // calcule tx=angle aléatoire du nouveau point Q
        tx=M_2PI*RAND01;

        // pour i=0,1,2, tx est réduit à l'un des trois secteurs non
        // adjacents d'angle 𝜋/3 (les 3 cônes positifs ou négatifs des
        // 6 secteurs d'angle 𝜋/3) de sorte que l'origine sera
        // forcément à l'intérieur du triangle (b=bit aléatoire). On
        // pourrait penser à recentrer les points selon leur
        // barycentre, mais cela produit des erreurs car les points
        // peuvent maintenant être en dehors du cercle de rayon 1.
        if(i<3) tx=(2*i+b)*M_2PI/6 + fmod(tx,M_2PI/6);

        DEBUG(printf("tx=%.02lf %03.0lf\n",tx,360*tx/M_2PI););

        // cherche k dans [0,i] tq P(k-1) < Q < P(k). Si Q est le plus
        // grand des points, alors k=i. Si c'est le plus petit, k=0.
        // On fait une recherche linéaire, bien qu'on pourrait la
        // faire en log(i)

        for(k=0;k<i;k++){ // P(k)=(Q->xpos[k],Q->ypos[k])
          ty=angle(Q->xpos[k],Q->ypos[k]);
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
            xa=Q->xpos[j],ya=Q->ypos[j]; // point A=(xa,ya)
            j=(j+1)%i; // point suivant
            xb=Q->xpos[j],yb=Q->ypos[j]; // point B=(xb,yb)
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
              if(t) sy=min(sy,h); // t=-1 ou +1
              else sx=max(sx,h);  // t=0
              DEBUG(printf("sx=%lf sy=%lf h=%lf t=%i\n",sx,sy,h,t););
            }
          }
          // ici sx<sy sinon les points ne sont pas en position convexe
          DEBUG(if(sx>sy) printf("problème: sx>sy\n"););
        }

        // insère le point Q entre P(k-1) et P(k) en décalant
        // [P(k)...P(i-1)] vers [P(k+1)...P(i)]
        for(t=i;t>k;t--) Q->xpos[t]=Q->xpos[t-1],Q->ypos[t]=Q->ypos[t-1];

        // calcule, en fonction de tx et S=[sx,sy[, le nouveau point Q
        // qui devient P(k). On met sqrt() pour être plus proche d'une
        // distribution uniforme sur un disque (donc plus souvent
        // proche du bord du cercle que du centre)
        sx += (sy-sx)*sqrt(RAND01); // sx=point aléatoire dans S=[sx,sy[
        if(sx==0) sx=nextafter(0,1); // on force sx!=0 pour avoir P(k)≠(0,0)
        Q->xpos[k]=sx*cos(tx);
        Q->ypos[k]=sx*sin(tx);

        DEBUG(
              PRINT(i);
              for(t=0;t<=i;t++)
                printf("point %i: %+.02lf %+.02lf \t%+.02lf %03.lf\n",
                       t,Q->xpos[t],Q->ypos[t],angle(Q->xpos[t],Q->ypos[t]),
                       360*angle(Q->xpos[t],Q->ypos[t])/M_2PI);printf("\n");
              );
      }
      break;
    }


    case XY_CONVEX2:{
      /* points en position convexe v2, algorithme en n*log(n) */

      /*
        Principe:

        On part de points aléatoires dans [0,1[², puis on calcule
        (pour les points finaux) la différence entre deux points
        consécutifs. La somme des n différences est nulle. On trie ces
        points selon l'angle, puis on dessine de proche en proche les
        points de l'enveloppe convexe (avec chaque fois un angle
        croissant donc).
      */

      for(i=0;i<Q->n;i++) Q->xpos[i]=RAND01,Q->ypos[i]=RAND01; /* points aléatoires */
      if(Q->n>0){ /* NB: il faut Q->n>0 */
        double const x0=Q->xpos[0], y0=Q->ypos[0]; // sauvegarde le 1er point
        for(i=0;i<Q->n-1;i++) Q->xpos[i]-=Q->xpos[i+1],Q->ypos[i]-=Q->ypos[i+1]; // différences
        Q->xpos[i] -= x0,Q->ypos[i] -= y0;
        QSORT2(Q->xpos,Q->ypos,Q->n,fcmp_angle); // trie les angles
        for(i=1;i<Q->n;i++) Q->xpos[i] += Q->xpos[i-1],Q->ypos[i] += Q->ypos[i-1]; // dessin
        }
      break;
    }

    }/* fin du switch(SETT.XYtype) */
    break; // pour ne pas boucler
  } /* fin du for(;;) */


  /*************************************
    2. Application des options
  *************************************/

  if((Q->xpos==NULL)||(Q->ypos==NULL)) FatalError(8);
  double sx,sy;

  if(SETT.XYnoiser>0) /* "noise" doit être avant "box" */
    for(i=0;i<Q->n;i++){
      sx=M_2PI*RAND01; /* angle aléatoire */
      sy=SETT.XYnoiser*pow(RAND01,SETT.XYnoisep); /* longueur aléatoire */
      Q->xpos[i] += sy*cos(sx); /* décale Q->xpos */
      Q->ypos[i] += sy*sin(sx); /* décale Q->ypos */
    }

  if((SETT.boxX>0)&&(SETT.boxY>0)){ /* "box" doit être après "noise" */
    BoundingBox(Q); /* calcule les BB */
    if(Q->n<2) sx=sy=0;
    else{
      sx=SETT.boxX/(SETT.xMax-SETT.xMin);
      sy=SETT.boxY/(SETT.yMax-SETT.yMin);
    }
    for(i=0;i<Q->n;i++){
      Q->xpos[i]=sx*(Q->xpos[i]-SETT.xMin);
      Q->ypos[i]=sy*(Q->ypos[i]-SETT.yMin);
    } // ici les BB sont obsolètes
  }

  if(SETT.round<DBL_DIG){ /* arrondit éventuellement les coordonnées */
    sx=pow(10,SETT.round);
    for(i=0;i<Q->n;i++){
      Q->xpos[i]=rint(Q->xpos[i]*sx)/sx;
      Q->ypos[i]=rint(Q->ypos[i]*sx)/sx;
    }
  }

  if(SETT.XYunique){ /* élimine les doubles, en triant les points */
    NALLOC(point,P,Q->n);
    for(i=0;i<Q->n;i++) P[i].x=Q->xpos[i],P[i].y=Q->ypos[i];
    QSORT(P,Q->n,fcmp_point); /* tri les points */
    point p=P[0]; p.x -= 1.0; /* ici le point p <> du 1er élément */
    int k;
    for(i=k=0;i<Q->n;i++,k++) /* k=nombre de points uniques */
      if(fcmp_point(P+i,&p)){ /* copie que si différent de l'élément p */
        p=P[i];
        Q->xpos[k]=p.x;
        Q->ypos[k]=p.y;
      }
    free(P);
    if(k<Q->n){
      Q->n=k;
      REALLOC(Q->xpos,Q->n);
      REALLOC(Q->ypos,Q->n);
    }
  }

  /* on (re)calcule les BB */
  BoundingBox(Q);

  /* mise à jour de la taille des sommets */
  VSIZESTD *= SETT.XYvsize;
  VSIZEXY  *= SETT.XYvsize;

  return 0; // sortie normale
}


int LoadXY(query* Q, cstring file)
/*
  Remplit les tableaux Q->xpos et Q->ypos à partir d'un fichier
  (file), et renvoie le nombre de points lues. Le programme peut être
  amené à lire un point de trop (et des coordonnées vides) si le "n"
  du fichier est > aux nombres de points qu'il contient réellement et
  que le fichier contient un retour de ligne finale.
*/
{
  FILE *f=stdin;
  int n,i;

  if(strcmp(file,"-")) f=fopen(file,"r"); /* ouvre en lecture */
  if(f==NULL) FatalError(7,file);
  i=fscanf(f,"%i",&n); /* lit n */
  if((n<0)||(i<0)) n=0;
  ALLOC(Q->xpos,n);
  ALLOC(Q->ypos,n);
  for(i=0;(i<n)&&(!feof(f));i++){
    if(fscanf(f,"//%*[^\n]\n")>0) continue;
    fscanf(f,"%lf %lf",Q->xpos+i,Q->ypos+i);
  }
  fclose(f);
  return i; /* i=minimum entre n et le nb de valeurs lues */
}


double PosAspect(query const* Q)
/*
  Donne le coefficient par lequel les positions Q->xpos/Q->ypos vont
  être multipliées pour le format dot pour permettre une taille de
  sommets raisonable par rapport à la longueur des arêtes. On tient
  compte de Q->n et de SETT.boxX et SETT.boxY.
*/
{
  double w=C32*sqrt(Q->n); /* la largeur est en sqrt(n) */
  if((SETT.boxX>0)&&(SETT.boxY>0)) w /= min(SETT.boxX,SETT.boxY);
  if(SETT.label>0) w *= 3; /* augmente l'aspect si besoin des SETT.LABELs (et SETT.pos) */
  return w;
}


void BoundingBox(query const* Q)
/*
  Calcule SETT.xMin,SETT.yMin,SETT.xMax,SETT.yMax des tableaux Q->xpos/Q->ypos. Il faut
  que Q->n > 0 et Q->xpos,Q->ypos <> NULL.
*/
{
  SETT.xMin=SETT.xMax=Q->xpos[0];
  SETT.yMin=SETT.yMax=Q->ypos[0];
  for(int i=1;i<Q->n;i++){
    SETT.xMin=min(SETT.xMin,Q->xpos[i]);
    SETT.yMin=min(SETT.yMin,Q->ypos[i]);
    SETT.xMax=max(SETT.xMax,Q->xpos[i]);
    SETT.yMax=max(SETT.yMax,Q->ypos[i]);
  }
}


void name_vector(string S, int const* R, int n, cstring sep, cstring par, int d, cstring f)
/*
  Écrit dans S le nom représenté par les n premiers entiers (chiffres)
  du tableau R. Les chiffres sont séparées par la chaîne "sep" (qui
  peut être vide pour signifier qu'il n'y a pas de séparation). Le mot
  est parenthésé par la chaîne "par" qui peut soit être vide soit
  avoir deux caractères: par[0]=parenthèse gauche (ouvrante),
  par[1]=parenthèse droite (fermante). Si d>0, les chiffres de R sont
  écrits dans le sens croissant des indices (vers la droite), sinon
  c'est dans le sens des indices décroissant (sens normal des
  nombres). La chaîne f indique le format d'affichage (avec printf) de
  l'entier R[i]. En général, il s'agit de "%i".

  Ex: R={3,6,1}, n=3, f="%i".
   si d=1, sep="," et par="{}" alors S="{3,6,1}"
   si d=1, sep="-" et par=""   alors S="3-6-1"
   si d=1, sep=""  et par=""   alors S="361"
   si d=0, sep=""  et par=""   alors S="163"
*/
{
  int i,b,c;
  int p=!strempty(par); /* p=0 ou 1=nombre de caractères écrits dans S */

  if(d>0) c=1,i=0,b=n;
  else c=-1,i=n-1,b=-1;

  /* parcourt R dans un sens ou l'autre */
  strclr(S); /* vide la chaîne S */
  while(i!=b){
    p+=sprintf(S+p,f,R[i]);
    CheckError(p>NAMEMAX,17);
    i += c;
    if(i!=b) p+=sprintf(S+p,"%s",sep);
  }

  /* met les parenthèses ? */
  if(!strempty(par)){
    S[0]=par[0];
    S[p]=par[1];
    S[p+1]='\0';
  }
}

void name_base(string S, int u, int b, int n, cstring sep, cstring par, int d)
/*
  Comme name_vector(...,n,sep,par,d,"%i") sauf que S est l'écriture de
  l'entier u écrit en base b. Si n<=0, alors on calcule n comme étant
  le nombre chiffres pour écrire u en base b. Autrement dit, u sera
  écrit dans ce cas sur un nombre variable de chiffres.

  Ex: u=361, b=10 et d=0.
   si n=3, sep="," et par="{}" alors S="{3,6,1}"
   si n=4, sep="-" et par=""   alors S="0-3-6-1"
   si n=4, sep=""  et par=""   alors S="0361"
   si n=0, sep=""  et par=""   alors S="361"
*/
{
  if(b<2) return;
  int R[NAMEMAX],i=0;
  do R[i++]=u%b, u/=b; while(u>0); // écrit au moins un chiffre
  if(n<=0) n=i; // n=i=nombre chiffres écrits dans R
  else for(;i<n;i++) R[i]=0; // sinon remplit le reste avec des 0
  name_vector(S,R,n,sep,par,d,"%i");
}
