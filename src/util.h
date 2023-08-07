#ifndef GENGRAPH_UTIL_H
#define GENGRAPH_UTIL_H


#include "common.h"


// constante 2𝜋, souvent utilisée (à ne pas confondre avec M_2_PI qui vaut 2/𝜋)
#define M_2xPI 6.28318530717958647692528676655900576839


/*
  Pris de https://c-faq.com/misc/bitsets.html pour la manipulation de bits
  dans un tableau d'entiers.
*/
#define BITMASK(b) ((bits_t)1 << ((b) % BITS_PER_SLOT))
#define BITSLOT(b) ((b) / BITS_PER_SLOT)
#define BITSET(arr, b) ((void)((arr)[BITSLOT(b)] |= BITMASK(b)))
#define BITCLEAR(arr, b) ((void)((arr)[BITSLOT(b)] &= ~BITMASK(b)))
#define BITSETTO(arr, b, val) (val ? BITSET(arr, b) : BITCLEAR(arr, b))
#define BITTEST(arr, b) (((arr)[BITSLOT(b)] & BITMASK(b)) != 0)
#define BITNSLOTS(nb) (((nb) + (BITS_PER_SLOT - 1)) / BITS_PER_SLOT)

/*
  Par défaut, on utilise des cases de uint32_t et tous les bits du type.
  Cela peut être outrepassé localement avec typedef, et/ou #undef et #define.
*/
typedef uint32_t bits_t;
#define BITS_PER_SLOT (sizeof(bits_t) * CHAR_BIT)


#define RAND01()     ((double)random() / RAND_MAX) // réel aléatoire dans [0 ; 1]
#define RAND62()     (random() * ((int64_t)RAND_MAX + 1) + random()) // entier aléatoire sur 62 bits
#define RANDbit()    (random() & 1) // bit aléatoire


// codes pour Dyck()
enum {
  DYCK_BINOM,
  DYCK_WALK,
  DYCK_WORD,
  DYCK_TREE,
  DYCK_KTREE,
};


inline int64_t randomu(int64_t k)
/*
  Renvoie un entier aléatoire uniforme dans [0,k[ où k peut être sur
  62 bits. La solution "random()%k" possède un biais (sauf si k est
  une puissance de deux) et n'est que sur 31 bits. La fonction
  arc4random_uniform() évite le biais et est sur 32 bits mais ne permet
  pas d'initialiser le générateur comme avec srandom(). Le code est
  inspiré de l'implémentation open-source de arc4random_uniform().

  L'idée est de choisir un nombre aléatoire uniforme r dans un
  intervalle de longueur multiple de k puis de renvoyer r%k, ce qui
  est uniforme. On choisit donc un intervalle de la bonne longueur
  avec [m,2^62[ où m=(2^62)%k. Pour choisir r uniformément dans
  [m,2^62[ on tire r dans [0,2^62[ grâce à un double random(), RAND62(),
  jusqu'à obtenir r>=m. On remarque que si n>=k, alors n%k<n/2, et
  bien sûr n%k<k. Donc m<2^61 et il y a un peu moins d'une chance sur
  2 d'avoir r<m. Donc en moyenne il y a un seul rejet.

  Bien sûr, si k est une puissance de deux constante assez petite,
  alors RAND62()&(k-1) fonctionne aussi. Par exemple random()&3 est
  comme randomu(4). La fonction étant inline, le compilateur devrait
  l'optimiser par lui-même, en supprimant éventuellement les if et le
  while.
*/
{
  int64_t const twoPow62 = (int64_t)1 << 62; // 2^62 = 18446744071562067968 ou 0x4000000000000000
  if (k <= 1) return 0;
  else if (k > twoPow62) return RAND62();
  int64_t const m = twoPow62 % k;
  int64_t r; // m < min(k,n/2) < 2^62
  do r = RAND62(); while (r < m); // r = random() uniforme sur 62 bits
  return r % k;
}


inline int lg(unsigned long n)
/*
  Renvoie le plus petit entier k tel que n < 2^k. Autrement dit k est
  tel que 2^{k-1} <= n < 2^k. D'où:

             / 1+floor(log2(n)) si n>0      n  │ 0 1 2 3 4 5 6 7 8 9 ...
   lg(n) := {                             ─────┼─────────────────────────
             \ 0 sinon (n=0)              lg(n)│ 0 1 2 2 3 3 3 3 4 4 ...

  Lorsque n>0, c'est aussi le nombre de bits dans l'écriture binaire
  de n, et c'est également un de plus que la position du bit de poids
  fort.

  NB: on peut calculer lg(lg(...(lg(n))...)) sans erreur, car lg(n)≥0
  est défini pour tout entier n≥0. Il s'agit aussi de la fonction
  fls(n) (ou flsl() ou flsll()) que l'on peut implémenter comme ceci:

       int k=0;
       while(n>0) n>>=1, k++;
       return k;

  On peut aussi utiliser __builtin_clzl(n) qui
  compte le nombre de zéros à gauche (Count Leading Zeros) pour un
  unsigned long n. Mais cela donne 63 pour n=0 (au lieu de 64).
*/
{
#if defined(__APPLE__) && defined(__MACH__) // Apple OSX and iOS (Darwin)
  return flsl(n);
#else
  return n == 0 ? 0 : sizeof(unsigned long) * CHAR_BIT - __builtin_clzll(n);
#endif
}


inline void _Permute(void * T, int n, int sz)
/*
  Permute aléatoirement les n premiers éléments de T.
  En mettant la fonction en ligne (inline), le compilateur
  devrait optimiser les memcpy().
*/
{
  char swapper[sz];
  for (int i = 0; i < n; ++i) {
    int j = i + randomu(n - i);
    memcpy(swapper, (char *)T + i * sz, sz);
    memcpy((char *)T + i * sz, (char *)T + j * sz, sz);
    memcpy((char *)T + j * sz, swapper, sz);
  }
}
#define Permute(T, n) _Permute(T, n, sizeof(*(T)))


/*
  Renvoie l'entier ceil(x/y) lorsque x,y sont entiers et y<>0.
  Marche même pour les entiers négatifs.
*/
inline int iceil(int x, int y) { return x/y + (((x<0)^(y>0))&&(x%y)); }


inline double angle(double x, double y)
/*
  Renvoie l'angle de [0,2𝜋[ en radians du point de coordonnées
  cartésiennes (x,y) par rapport à l'axe des abscisses (1,0).
  atan2(y, x) donne un angle dans ]-𝜋,+𝜋]
*/
{ return fmod(atan2(y, x) + M_2xPI, M_2xPI); }

inline double det(double a1, double a2, double b1, double b2)
/*
  Renvoie le déterminant de deux vecteurs colonnes A=(a1,a2) et
  B=(b1,b2). Il vaut 0 si les vecteurs A et B sont colinéaires. Le
  signe de det(A,B) est celui de sin(A,B), le sinus de l'angle entre
  (OA) et (OB), O=(0,0) étant l'origine. Dit autrement, si det(A,B)>0
  alors le point B est au-dessus de la droite (OA), si det(A,B)<0 il
  est en dessous, et si det(A,B)=0, alors il est sur la droite (OA).
*/
{ return a1 * b2 - a2 * b1; }

/*
  Rappels de géométrie 2D :
  (voir aussi distgone() et rlt())

  1. Équation cartésienne d'une droite

     D = { (x,y) : a*x + b*y = c }
         avec (a,b) != (0,0)
         mais a=0 ou b=0 possible

  2. Équation cartésienne d'une droite D passant par deux points
     A=(xa,ya) et B=(xb,yb)

     D: (yb-ya)*x - (xb-xa)*y = xa*yb - ya*xb = det(A,B)

  3. Intersection de deux droites cartésiennes
     D1: a1*x - b1*y = c1
     D2: a2*x - b2*y = c2

     Soient les vecteurs colonnes: A=(a1,a2), B=(b1,b2), C=(c1,c2)
     Si det(A,B)=det(A,C)=0, alors les droites sont confondues
     Si det(A,B)=0 et det(A,C)<>0, alors il n'y a pas d'intersection
     Si det(A,B)<>0, alors il y a une seule intersection (x0,y0):
     x0 = -det(B,C)/det(A,B) et y0 = -det(A,C)/det(A,B)

     Ex1: 2x - (-4)y = 20   det(A,B)=-16+28  =  12
          7x - (-8)y = 52   det(B,C)=-208+160= -48
                            det(A,C)=104-140 = -36
          x0=-det(B,C)/det(A,B)=48/12=4
          y0=-det(A,C)/det(A,B)=36/12=3

     Ex2: 7x - (-5)y = 11   det(A,B)=-21+5 = -16
          1x - (-3)y =  5   det(B,C)=-25+33=   8
                            det(A,C)=35-11 =  24
          x0=-det(B,C)/det(A,B)=-8/-16=1/2
          y0=-det(A,C)/det(A,B)=-24/-16=3/2

  4. det(X,-Y) = -det(X,Y)
     det(Y,X) = -det(X,Y)
*/


int UF_Find(int x, int* parent);

inline void UF_Union(int x, int y, int* parent, int* height)
/* Routine UNION pour UNION-FIND, avec l'heuristique du "rang". */
{
  if(height[x]>height[y]) parent[y]=x;
  else{
    parent[x]=y;
    if(height[x]==height[y]) height[y]++;
  }
}


int pgcd(int a, int b);


/* Outils pour les tris et la recherche dichotomique */

typedef int (*fcmp_t)(void const* P, void const* Q);
typedef int (*fcmp_int_t)(int const* P, int const* Q);

/*
  Remarques sur la technique à utiliser :
  - `return p - q;` est proscrit car peut provoquer un dépassement de capacité.
    Dans le cas des flottants, (int)(p - q) serait pire puisque ne gère pas
    les cas où |p - q| < 1.
  - `return (p>q) - (q<p);` marche toujours, mais est sémantiquement peu agréable
    (les comparaisons, qui devraient être vues comme des valeurs booléennes,
    sont utilisées comme des valeurs arithmétiques).
  - `return p<q ? -1 : p>q ? 1 : 0;` s'avère être la solution la plus efficace,
    du moins sur les processeurs modernes. Il y a une instruction processeur
    qui permet de faire une affectation sous condition, donc aucun saut.
    Les autres solutions telles que p==q ? 0 : p<q ? -1 : 1 sont légèrement
    moins efficaces (similaires à (p>q) - (q<p)).

  Pour offrir une syntaxe concise générique, on a deux fonctions inline.
  Elles acceptent une valeur par défaut pour le cas d'égalité, ce qui permet
  d'imbriquer des appels, pour des comparaisons sur plusieurs paramètres.
  En l'absence d'optimisations, cela conduirait au calcul de la valeur par défaut
  même si elle n'est pas finalement utilisée — on y échappe grâce aux
  optimisations. Deux macros permettent d'omettre le troisième paramètre si c'est
  simplement zéro — cette technique un peu biscornue est également sans
  conséquence grâce aux optimisations.
*/
inline int _intcmp(int p, int q, int dfl)
{ return p < q ? -1 : p > q ? 1 : dfl; }
#define intcmp(p, q, ...) _intcmp(p, q, (int[1]){ __VA_ARGS__ }[0])

inline int _dblcmp(double p, double q, int dfl)
{ return p < q ? -1 : p > q ? 1 : dfl; }
#define dblcmp(p, q, ...) _dblcmp(p, q, (int[1]){ __VA_ARGS__ }[0])

int fcmp_int(int const *P, int const *Q);
int fcmp_int_inv(int const *P, int const *Q);
int fcmp_double(double const *P, double const *Q);
int fcmp_angle(double const *P, double const *Q);

fcmp_int_t fcmp_tabint(int const *T);
fcmp_int_t fcmp_tabinteq(int const *T);

void qsort2(void* T1, int w1, void* T2, int w2, int n, fcmp_t fcmp);

// Appel de qsort, qsort2 et bsearch avec la bonne taille d'élément
#define QSORT(T, n, f) qsort(T,n,sizeof(*(T)),(fcmp_t)(f))
#define QSORT2(T1, T2, n, f) qsort2(T1,sizeof(*(T1)),T2,sizeof(*(T2)),n,(fcmp_t)(f))
#define BSEARCH(v, T, n, f) bsearch(v,T,n,sizeof(*(v)),(fcmp_t)(f))


int* power_law_seq(int n, double t, int *T);


cstring DateHeure(void);


bool has_prefix(cstring str, cstring prefix); // dans manual_parsing.c

int _StrPosIn(cstring str, int nbStrs, cstring const strs[nbStrs]);
#define StrPosIn(str, ...) _StrPosIn(str, ARRAY_SIZE((cstring[])__VA_ARGS__), (cstring[])__VA_ARGS__)


int* Dyck(int* R, int n, int k, int code);


#endif
