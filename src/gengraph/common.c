#include "common.h"


extern inline double our_fmin(double x, double y);
extern inline double our_fmax(double x, double y);


extern inline void * MallocChecked(size_t nMemb, size_t membSz);
extern inline void * CallocChecked(size_t nMemb, size_t membSz);
extern inline void * ReallocChecked(void * buf, size_t nMemb, size_t membSz);

void * Malloc2Checked(size_t dim1, size_t dim2, size_t membSz, size_t align)
/*
  Utilisé par ALLOC2(). Alloue une matrice carrée déclarée ainsi :
    type * * buf;

  Si dim1*sizeof(*buf) n'est pas un multiple d'align (qui doit valoir
  alignof(typeof(**buf))), on décale la première adresse *buf pour
  qu'elle soit correctement alignée (sur un système 64 bits, ce n'est
  normalement utile que pour le type long double ; sur 32 bits, c'est
  utile pour double et int64_t).

  On vérifie aussi si les calculs ne causent pas de dépassement sur
  les entiers (ce que calloc() fait tout seul, mais pas realloc()).
*/
{
  if (dim1 == 0 || dim2 == 0 || membSz == 0) return NULL;
  size_t const over = (dim1 * sizeof(void *)) % align,
    pad = over != 0 ? align - over : 0;
  if ((INTPTR_MAX - pad) / dim1 < sizeof(void *) || INTPTR_MAX / dim2 < membSz) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  size_t const beg = dim1 * sizeof(void *) + pad,
    rowSz = dim2 * membSz;
  if ((INTPTR_MAX - beg) / dim1 < rowSz) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  void * * buf = malloc(beg + dim1 * rowSz);
  if (buf == NULL) FatalError(GGERR_NOT_ENOUGH_MEMORY);
  char * ptr = (char *)buf + beg;
  for (size_t i = 0; i < dim1; ++i) {
    buf[i] = ptr;
    ptr += rowSz;
  }
  return buf;
}

void Free2(void * * buf, size_t dim1)
/* Utilisé par FREE2(). */
{
  if (buf != NULL) {
    for (size_t i = 0; i < dim1; ++i) free(buf[i]);
    free(buf);
  }
}


char * StrDup(char const * str)
/* strdup utilisant nos fonctions d'allocation et gérant le cas NULL. */
{
  if (str == NULL) {
    return NULL;
  }
  size_t size = strlen(str) + 1;
  NALLOC(char, copy, size);
  hm_memcpy(copy, str, size);
  return copy;
}


void InitLibraries(void)
/*
  Configure les fonctions d'allocation de HandyMacros et les flux
  standards.
*/
{
  hm_malloc = MallocChecked;
  hm_calloc = CallocChecked;
  hm_realloc = ReallocChecked;

  hm_init_std_streams();
}
