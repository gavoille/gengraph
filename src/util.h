#ifndef GENGRAPH_UTIL_H
#define GENGRAPH_UTIL_H


#include "common.h"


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


cstring DateHeure(void);


bool has_prefix(cstring str, cstring prefix); // dans manual_parsing.c

int _StrPosIn(cstring str, int nbStrs, cstring const strs[nbStrs]);
#define StrPosIn(str, ...) _StrPosIn(str, ARRAY_SIZE((cstring[])__VA_ARGS__), (cstring[])__VA_ARGS__)


int* Dyck(int* R, int n, int k, int code);


#endif
