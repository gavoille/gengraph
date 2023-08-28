#include "selectors.h"


enum {
  SEL_EQ,    // =x
  SEL_LT,    // <x
  SEL_GT,    // >x
  SEL_LE,    // <=x
  SEL_GE,    // >=x
  SEL_RANGE, // x-y
  SEL_CONGR, // %x=y
  SEL_POWER, // x^
};

typedef struct {
  int type;
  int vals[2]; // x et y
} intsel_comp_t;

struct intsel {
  int nb;
  intsel_comp_t comp[]; // composants
};


intsel_t * new_intsel(cstring desc)
/* Construit le sélecteur d'entiers à partir de sa description textuelle. */
{
  if (streq(desc, "+")) {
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
    cstring compDesc = desc + pos;
    int const compLen = compNum + 1 == sel->nb ? strlen(compDesc) : strchr(compDesc, ',') - compDesc;
    int subPos;
    bool noMatch = false;
    #define TEST(format, type_, vals, ...) \
      else if (sscanf(compDesc, " " format " %n", va_args(vals), &subPos) == ARRAY_SIZE((int *[]){ va_args(vals) }) && \
          subPos == compLen) { \
        comp->type = SEL_##type_; \
        __VA_ARGS__ \
      }
    #define TEST1(format, type, ...) TEST(format, type, (&vals[0]), __VA_ARGS__)
    #define TEST2(format, type, ...) TEST(format, type, (&vals[0], &vals[1]), __VA_ARGS__)
    if (false);
    TEST1("%d", EQ)
    TEST1("=%d", EQ)
    TEST1("<%d", LT)
    TEST1(">%d", GT)
    TEST1("<=%d", LE)
    TEST1(">=%d", GE)
    TEST2("%d -%d", RANGE)
    TEST2("%%%d=%d", CONGR, { if (vals[0] != 0) vals[1] = (vals[1] % vals[0] + vals[0]) % vals[0]; })
    TEST1("%%%d", CONGR, { vals[1] = 0; })
    TEST1("%d^", POWER)
    else noMatch = true;
    if (noMatch || (comp->type == SEL_CONGR && vals[0] == 0)) {
      char compDesc2[compLen + 1];
      sprintf(compDesc2, "%.*s", compLen, compDesc);
      FatalError(GGERR_INVALID_INTSEL_COMP, compNum + 1, compDesc2);
    }
    #undef TEST
    #undef TEST1
    #undef TEST2
    pos += subPos + 1;
  }
  return sel;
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
    case SEL_POWER: {
      int const base = vals[0], limit = INT_MAX / base;
      int power = 1;
      while (power < nb && power <= limit) power *= base;
      if (nb == power) return true;
    } break;
    #undef MATCH
    }
  }
  return false;
}


void IntSelWriteDesc(intsel_t const * sel, string buf)
/* Écrit dans buf la description textuelle de sel (inverse de new_intsel()). */
{
  if (sel == NULL) {
    strcpy(buf, "+");
  } else {
    for (int compNum = 0; compNum < sel->nb; ++compNum) {
      if (compNum > 0) {
        buf += sprintf(buf, ",");
      }
      intsel_comp_t const * comp = &sel->comp[compNum];
      int const * vals = comp->vals;
      switch (comp->type) {
      #define CASE(type, format) case SEL_##type: buf += sprintf(buf, format, vals[0], vals[1]); break;
      CASE(EQ, "=%d")
      CASE(LT, "<%d")
      CASE(GT, ">%d")
      CASE(LE, "<=%d")
      CASE(GE, ">=%d")
      CASE(RANGE, "%d-%d")
      CASE(CONGR, vals[1] == 0 ? "%%%d" : "%%%d=%d")
      CASE(POWER, "%d^")
      #undef CASE
      }
    }
  }
}
