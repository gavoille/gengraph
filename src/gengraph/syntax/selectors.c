#include "selectors.h"


// Bidouille pour prendre soit seulement le premier argument soit les deux en fonction de nb,
// en écrivant KEEP##nb(a, b)
#define KEEP1(a, ...) a
#define KEEP2(a, b, ...) a, b


enum {
  SEL_EQ,    // =x
  SEL_LT,    // <x
  SEL_GT,    // >x
  SEL_LE,    // <=x
  SEL_GE,    // >=x
  SEL_RANGE, // x-y
  SEL_CONGR, // %x=y
};

typedef struct {
  int type;
  int vals[2]; // x et y
} intsel_comp_t;

struct intsel {
  int nb;
  intsel_comp_t comp[]; // composants
};


intsel_t * new_intsel(char const * desc)
/* Construit le sélecteur d'entiers à partir de sa description textuelle. */
{
  if (strcmp(desc, "t") == 0) {
    NALLOCO(intsel_t, sel, { .nb = -1 });
    sel->nb = -1;
    return sel;
  } else if (desc[0] == '\0') {
    NALLOCO(intsel_t, sel, {});
    return sel;
  }
  int nb = 1;
  for (int pos = 0; desc[pos] != '\0'; ++pos) {
    if (desc[pos] == ',') {
      ++nb;
    }
  }
  intsel_t * sel = ReallocChecked(NULL, 1, sizeof(*sel) + nb * sizeof(*sel->comp));
  sel->nb = nb;
  int pos = 0;
  for (int compNum = 0; compNum < sel->nb; ++compNum) {
    intsel_comp_t * comp = &sel->comp[compNum];
    int * vals = comp->vals;
    char const * compDesc = desc + pos;
    int const compLen = compNum + 1 == sel->nb ? (int const)strlen(compDesc) : strchr(compDesc, ',') - compDesc;
    int subPos;
    bool noMatch = false;
    #define TEST(format, nbVals, type_, ...) \
      else if (sscanf(compDesc, " " format " %n", KEEP##nbVals(&vals[0], &vals[1]), &subPos) == nbVals && \
          subPos == compLen) { \
        comp->type = SEL_##type_; \
        __VA_ARGS__ \
      }
    if (false);
    TEST("%d", 1, EQ)
    TEST("=%d", 1, EQ)
    TEST("<%d", 1, LT)
    TEST(">%d", 1, GT)
    TEST("<=%d", 1, LE)
    TEST(">=%d", 1, GE)
    TEST("%d -%d", 2, RANGE)
    TEST("%%%d=%d", 2, CONGR, { if (vals[0] != 0) vals[1] = (vals[1] % vals[0] + vals[0]) % vals[0]; })
    TEST("%%%d", 1, CONGR, { vals[1] = 0; })
    else noMatch = true;
    if (noMatch || (comp->type == SEL_CONGR && vals[0] == 0)) {
      char compDesc2[compLen + 1];
      sprintf(compDesc2, "%.*s", compLen, compDesc);
      FatalError(GGERR_INVALID_INTSEL_COMP, compNum + 1, compDesc2);
    }
    #undef TEST
    pos += subPos + 1;
  }
  return sel;
}

intsel_t * clone_intsel(intsel_t * sel)
{
  size_t size = sizeof(*sel) + sel->nb * sizeof(*sel->comp);
  intsel_t * sel2 = ReallocChecked(NULL, 1, size);
  memcpy(sel2, sel, size);
  return sel2;
}

void free_intsel(intsel_t * sel)
{ free(sel); }


bool IntSelMatch(intsel_t const * sel, int nb)
/* Indique si nb est dans sel. */
{
  if (sel->nb < 0) {
    return true;
  }
  for (int compNum = 0; compNum < sel->nb; ++compNum) {
    intsel_comp_t const * comp = &sel->comp[compNum];
    int const * vals = comp->vals;
    switch (comp->type) {
    #define MATCH(type, test) case SEL_##type: if (test) { return true; } break;
    MATCH(EQ, nb == vals[0])
    MATCH(LT, nb < vals[0])
    MATCH(GT, nb > vals[0])
    MATCH(LE, nb <= vals[0])
    MATCH(GE, nb >= vals[0])
    MATCH(RANGE, vals[0] <= nb && nb <= vals[1])
    MATCH(CONGR, nb % vals[0] == vals[1])
    #undef MATCH
    }
  }
  return false;
}


fixed_str IntSelDesc(intsel_t const * sel)
/* Renvoie description textuelle de sel (inverse de new_intsel()). */
{
  if (sel == NULL || sel->nb < 0) {
    return (fixed_str){ "t" };
  }
  fixed_str buf;
  char * str = buf.s;
  for (int compNum = 0; compNum < sel->nb; ++compNum) {
    if (compNum > 0) {
      str += sprintf(str, ",");
    }
    intsel_comp_t const * comp = &sel->comp[compNum];
    int const * vals = comp->vals;
    switch (comp->type) {
    #define CASE(type, format, nbVals) case SEL_##type: str += sprintf(str, format, KEEP##nbVals(vals[0], vals[1])); break;
    CASE(EQ, "=%d", 1)
    CASE(LT, "<%d", 1)
    CASE(GT, ">%d", 1)
    CASE(LE, "<=%d", 1)
    CASE(GE, ">=%d", 1)
    CASE(RANGE, "%d-%d", 2)
    CASE(CONGR, vals[1] == 0 ? "%%%d" : "%%%d=%d", 2)
    #undef CASE
    }
  }
  return buf;
}
