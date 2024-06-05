#ifndef GENGRAPH_UTIL_MISC_H
#define GENGRAPH_UTIL_MISC_H


#include "../common.h"

#include <pcg_variants.h>

#if __STDC_VERSION__ >= 202311L
  #include <stdbit.h>
#endif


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


#define RAND()       pcg32_random()
#define RAND01()     ((double)pcg32_random() / UINT32_MAX) // réel aléatoire dans [0, 1]
#define RAND64()     ((uint64_t)pcg32_random() << 32 | pcg32_random()) // entier aléatoire sur 64 bits
#define RANDbit()    (pcg32_random() & 1) // bit aléatoire

// les mêmes, réentrantes
#define RAND_r(rng)       pcg32_random_r(rng)
#define RAND01_r(rng)     ((double)pcg32_random_r(rng) / UINT32_MAX)
#define RAND64_r(rng)     ((uint64_t)pcg32_random_r(rng) << 32 | pcg32_random_r(rng))
#define RANDbit_r(rng)    (pcg32_random_r(rng) & 1)


inline uint64_t randomu_r(pcg32_random_t * rng, uint64_t k)
/*
  Renvoie un entier aléatoire uniforme dans [0,k[ où k peut être sur
  64 bits. La solution "RAND()%k" possède un biais (sauf si k est
  une puissance de deux). Le code est inspiré de l'implémentation
  des fonctions PCG Random bounded.

  L'idée est de choisir un nombre aléatoire uniforme r dans un
  intervalle de longueur multiple de k puis de renvoyer r%k, ce qui
  est uniforme. On choisit donc un intervalle de la bonne longueur
  avec [m,2^64[ où m=(2^64)%k. Pour choisir r uniformément dans
  [m,2^64[ on tire r dans [0,2^64[ grâce à un double RAND(), RAND64(),
  jusqu'à obtenir r>=m. On remarque que si n>=k, alors n%k<n/2, et
  bien sûr n%k<k. Donc m<2^63 et il y a un peu moins d'une chance sur
  2 d'avoir r<m. Donc en moyenne il y a un seul rejet.

  Bien sûr, si k est une puissance de deux constante assez petite,
  alors RAND64()&(k-1) fonctionne aussi. Par exemple RAND()&3 est
  comme randomu(4). La fonction étant inline, le compilateur devrait
  l'optimiser par lui-même, en supprimant éventuellement les if et le
  while.
*/
{
  if (k <= 1) return 0;
  uint64_t const m = -k % k;
  uint64_t r; // m < min(k,n/2) < 2^64
  do {
    r = rng == NULL ? RAND64() : RAND64_r(rng); // r = RAND() uniforme sur 64 bits
  } while (r < m);
  return r % k;
}

inline uint64_t randomu(uint64_t k)
/* inline devrait permettre la simplification du ternaire ci-dessus. */
{ return randomu_r(NULL, k); }


inline void RandomChangePos(pcg32_random_t * rng, uint64_t seed, uint64_t oldPos, uint64_t newPos)
/*
  pcg32_advance_r(rng, newPos - oldPos) prend plus de temps avec un delta
  négatif, car c'est pour lui un très grand nombre positif. Afin d'accélérer
  un peu les choses, on préfère repartir depuis l'initialisation si le delta
  est négatif.
*/
{
  if (oldPos == newPos) {
  } else if (oldPos < newPos) {
    pcg32_advance_r(rng, newPos - oldPos);
  } else {
    pcg32_srandom_r(rng, 0, seed);
    pcg32_advance_r(rng, newPos);
  }
}


inline void _PermuteR(pcg32_random_t * rng, void * T, int n, int sz)
/*
  Permute aléatoirement les n premiers éléments de T. En mettant la fonction
  en ligne (inline), le compilateur devrait optimiser les memcpy().
*/
{
  char swapper[sz];
  for (int i = 0; i < n; ++i) {
    int j = i + (rng == NULL ? randomu(n - i) : randomu_r(rng, n - i));
    memcpy(swapper, (char *)T + i * sz, sz);
    memcpy((char *)T + i * sz, (char *)T + j * sz, sz);
    memcpy((char *)T + j * sz, swapper, sz);
  }
}
#define Permute(T, n) _PermuteR(NULL, T, n, sizeof(*(T)))
#define PermuteR(rng, T, n) _PermuteR(rng, T, n, sizeof(*(T)))


inline int lg(unsigned long n)
/*
  Renvoie le plus petit entier k tel que n < 2^k. Autrement dit k est
  tel que 2^{k-1} <= n < 2^k. D'où :
                                            n  │ 0 1 2 3 4 5 6 7 8 9 ...
    lg(n) := ceil(log2(n + 1))            ─────┼─────────────────────────
    (ou 1 + floor(log2(n)) si n ≠ 0)      lg(n)│ 0 1 2 2 3 3 3 3 4 4 ...

  Lorsque n>0, c'est aussi le nombre de bits dans l'écriture binaire
  de n (std::bit_width en C++20), et c'est également un de plus que la
  position du bit de poids fort.

  NB : on peut calculer lg(lg(...(lg(n))...)) sans erreur, car lg(n)≥0
  est défini pour tout entier n≥0. La fonction peut être implémentée
  comme ceci :

     int k = 0;
     while (n > 0) n >>= 1, ++k;
     return k;

  La fonction est standardisée dans C++20 et C23. Sous certains systèmes
  (notamment BSD et Darwin), il y a la fonction fls() (find last set). Il
  y a aussi l'extension GNU __builtin_clz() (count leading zeros).
*/
{
#if __STDC_VERSION__ >= 202311L
  return stdc_first_leading_zeroul(n);
#elif defined BSD || (defined(__APPLE__) && defined(__MACH__))
  return flsl(n);
#else
  return n == 0 ? 0 : sizeof(unsigned long) * CHAR_BIT - __builtin_clzl(n);
#endif
}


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


cstring CurDateTimeStr(void);


// codes pour Dyck()
enum {
  DYCK_BINOM,
  DYCK_WALK,
  DYCK_WORD,
  DYCK_TREE,
  DYCK_KTREE,
};

int* Dyck(pcg32_random_t *rng, int* R, int n, int k, int code);


#endif
