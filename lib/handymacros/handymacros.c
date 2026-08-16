#include "handymacros.h"


CFUNC extern inline void * hm_malloc_dfl(size_t nb_elems, size_t elem_size);
CFUNC extern inline void * hm_calloc_dfl(size_t nb_elems, size_t elem_size);
CFUNC extern inline void * hm_realloc_dfl(void * buf, size_t nb_elems, size_t elem_size);

void * (* hm_malloc)(size_t nb_elems, size_t elem_size) = &hm_malloc_dfl;
void * (* hm_calloc)(size_t nb_elems, size_t elem_size) = &hm_calloc_dfl;
void * (* hm_realloc)(void * buf, size_t nb_elems, size_t elem_size) = &hm_realloc_dfl;


CFUNC extern inline void swap_blocks(void * val1, void * val2, size_t size);


CFUNC extern inline long index_of_as_ptr(void const * value, void const * array, size_t value_size, size_t nb_elems);

CFUNC extern inline long index_in_str_array(char const * str, char const * const array[], size_t nb_elems);


CFUNC bool has_prefix(char const * str, char const * prefix)
{
   while (*str != '\0' && *prefix != '\0' && *str == *prefix) {
      ++str;
      ++prefix;
   }
   return *prefix == '\0';
}

CFUNC extern inline bool has_suffix(char const * str, char const * suffix);

CFUNC extern inline char * hm_strdup(char const * str);


DefComparator(int, i)
DefComparator(long, l)
DefComparator(float, ff)
DefComparator(double, f)
DefComparator(long double, fl)
DefComparator(size_t, z)

DefMinMax(int, i)
DefMinMax(long, l)
DefMinMax(size_t, z)


static void msort_merge(void * src, void * dest, size_t len, size_t item_size, comparator_t cmp)
{
   size_t const half_len = len / 2;
   size_t index1 = 0, index2 = half_len;
   for (size_t index = 0; index < len; ++index) {
      if (index2 >= len ||
            (index1 < half_len && cmp((hm_byte *)src + index1 * item_size, (hm_byte *)src + index2 * item_size) <= 0)) {
         memcpy((hm_byte *)dest + index * item_size, (hm_byte *)src + index1 * item_size, item_size);
         ++index1;
      } else {
         memcpy((hm_byte *)dest + index * item_size, (hm_byte *)src + index2 * item_size, item_size);
         ++index2;
      }
   }
}

static void msort_rec(void * array, void * buf, size_t len, size_t item_size, comparator_t cmp)
{
   if (len >= 3) {
      size_t const half_len = len / 2;
      msort_rec(buf, array, half_len, item_size, cmp);
      msort_rec((hm_byte *)buf + half_len * item_size, (hm_byte *)array + half_len * item_size, len - half_len, item_size, cmp);
   }
   msort_merge(buf, array, len, item_size, cmp);
}

CFUNC void msort(void * array, void * buf, size_t len, size_t item_size, comparator_t cmp)
{
   memcpy(buf, array, len * item_size);
   msort_rec(array, buf, len, item_size, cmp);
}


/*--- Containers ---*/

CFUNC void * _array_of_list(void * list, size_t item_size, size_t offset)
{
   size_t len = list_len(list);
   hm_byte (* array)[len][item_size] = hm_malloc(1, sizeof_dims(hm_byte, [len][item_size]));
   List(hm_byte) list_alias = list;
   for (size_t value_num = 0; value_num < len; ++value_num) {
      memcpy(array[value_num], (hm_byte const *)list_alias + offset, item_size);
      list_alias = list_alias->next;
   }
   return array;
}

CFUNC extern inline void _slice_realloc(Slice(void) * slice_addr, size_t nb_elems, size_t item_size);
CFUNC extern inline void _slice_assign(Slice(void) * slice_addr, Slice(void) * other_slice, size_t item_size);

CFUNC extern inline void _slice_memset(Slice(void) * slice, int val, size_t item_size);

CFUNC extern inline void _slice_qsort(Slice(void) * slice, size_t item_size, int (* comparator)(void const *, void const *));
CFUNC extern inline void * _slice_bsearch(void const * value, Slice(void) * slice, size_t item_size,
      int (* comparator)(void const *, void const *));


CFUNC void _dynarr_grow(DynArr(void) * dynarr_addr, size_t item_size)
{
   if (dynarr_addr->len > dynarr_addr->capac) {
      dynarr_addr->capac = zmax(dynarr_addr->len, (dynarr_addr->capac + 1) * 3 / 2);
      dynarr_addr->data = hm_realloc(dynarr_addr->data, dynarr_addr->capac, item_size);
   }
}

CFUNC extern inline void _dynarr_shrink(DynArr(void) * dynarr_addr, size_t item_size);

CFUNC extern inline void _dynarr_push(DynArr(void) * dynarr_addr, void const * values, size_t nb_vals, size_t item_size);

CFUNC void _dynarr_pop(DynArr(void) * dynarr_addr, size_t item_size)
{
   --dynarr_addr->len;
   if (dynarr_addr->len < dynarr_addr->capac / 2) {
      dynarr_addr->capac = dynarr_addr->capac * 2 / 3;
      dynarr_addr->data = hm_realloc(dynarr_addr->data, dynarr_addr->capac, item_size);
   }
}


CFUNC void _deque_realloc(Deque(void) * deque_addr, size_t old_neg_capac, size_t old_pos_capac,
      size_t new_neg_capac, size_t new_pos_capac, size_t item_size)
{
   void * buf = hm_malloc(new_neg_capac + new_pos_capac, item_size);
   memcpy((hm_byte *)buf + new_neg_capac * item_size, (hm_byte *)deque_addr->buf + old_neg_capac * item_size,
      zmin(new_pos_capac, old_pos_capac) * item_size);
   free(deque_addr->buf);
   deque_addr->capac = new_neg_capac + new_pos_capac;
   deque_addr->data = (hm_byte *)buf + new_neg_capac * item_size;
   deque_addr->buf = buf;
}

CFUNC void _deque_grow_after(Deque(void) * deque_addr, size_t item_size)
{
   size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
      pos_capac = deque_addr->capac - neg_capac;
   if (deque_addr->len > pos_capac) {
      size_t new_pos_capac = zmax(deque_addr->len, (deque_addr->capac + 1) * 3 / 2 - neg_capac);
      _deque_realloc(deque_addr, neg_capac, pos_capac, neg_capac, new_pos_capac, item_size);
   }
}
CFUNC void _deque_grow_before(Deque(void) * deque_addr, size_t item_size)
{
   if ((hm_byte *)deque_addr->data == (hm_byte *)deque_addr->buf) {
      size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
         pos_capac = deque_addr->capac - neg_capac,
         new_neg_capac = (deque_addr->capac + 1) * 3 / 2 - pos_capac;
      _deque_realloc(deque_addr, neg_capac, pos_capac, new_neg_capac, pos_capac, item_size);
   }
}

CFUNC void _deque_shrink(Deque(void) * deque_addr, size_t item_size)
{
   deque_addr->capac = deque_addr->len;
   deque_addr->data = memdup(deque_addr->data, sizeof(hm_byte[deque_addr->capac][item_size]));
   free(deque_addr->buf);
   deque_addr->buf = deque_addr->data;
}

CFUNC extern inline void _deque_push(Deque(void) * deque_addr, void const * values, size_t nb_vals, size_t item_size);

CFUNC void _deque_pop(Deque(void) * deque_addr, size_t item_size)
{
   --deque_addr->len;
   size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
      pos_capac = deque_addr->capac - neg_capac;
   if (deque_addr->len * 2 < pos_capac) {
      size_t new_neg_capac = zmin(neg_capac, deque_addr->len / 2), new_pos_capac = pos_capac * 2 / 3;
      _deque_realloc(deque_addr, neg_capac, pos_capac, new_neg_capac, new_pos_capac, item_size);
   }
}

CFUNC void _deque_shift(Deque(void) * deque_addr, size_t item_size)
{
   --deque_addr->len;
   size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
      pos_capac = deque_addr->capac - neg_capac;
   if (deque_addr->len < neg_capac + 1) {
      size_t new_neg_capac = neg_capac / 3, new_pos_capac = zmin(pos_capac, deque_addr->len * 3 / 2);
      _deque_realloc(deque_addr, neg_capac, pos_capac, new_neg_capac, new_pos_capac, item_size);
   }
   deque_addr->data = (hm_byte *)deque_addr->data + item_size;
}

CFUNC extern inline void _deque_unshift(Deque(void) * deque_addr, void const * value, size_t item_size);


CFUNC void * _list_of_array(void const * array, size_t nb_elems, size_t item_size, size_t offset, size_t elem_size)
{
   List(hm_byte) list, * cur = &list;
   for (size_t value_num = 0; value_num < nb_elems; ++value_num) {
      *cur = (List(hm_byte))hm_malloc(1, elem_size);
      memcpy((hm_byte *)*cur + offset, (hm_byte const *)array + value_num * item_size, item_size);
      cur = &(*cur)->next;
   }
   *cur = nullptr;
   return list;
}

CFUNC extern inline void * _list_of_slice(Slice(void) slice, size_t item_size, size_t offset, size_t elem_size);

CFUNC extern inline void * * _list_cons(void const * item, size_t item_size, void * list_addr, size_t offset, size_t elem_size);

CFUNC extern inline void * * _list_decons(void * list_addr);

CFUNC void * * _list_cat(void * list1_addr, void * list2)
{
   List(hm_byte) * list1 = list1_addr;
   while (*list1 != nullptr) {
      list1 = &(*list1)->next;
   }
   *list1 = (List(hm_byte))list2;
   return (void * *)list1_addr;
}

CFUNC void list_free(void * list)
{
   List(hm_byte) list_alias = list;
   while (list_alias != nullptr) {
      List(hm_byte) next = list_alias->next;
      free(list_alias);
      list_alias = next;
   }
}

CFUNC size_t list_len(void * list)
{
   size_t len = 0;
   for (List(hm_byte) list_alias = list; list_alias != nullptr; list_alias = list_alias->next) {
      ++len;
   }
   return len;
}

CFUNC size_t list_len_bounded(void * list, size_t limit)
{
   List(hm_byte) list_alias = list;
   size_t len = 0;
   while (list_alias != nullptr && len < limit) {
      ++len;
      list_alias = list_alias->next;
   }
   return len;
}


CFUNC void * _dict_get(void * data, size_t nb_elems, char const * key, size_t item_size, size_t offset)
{
   hm_byte * elem = data;
   for (size_t pos = 0; pos < nb_elems; ++pos) {
      if (strcmp(key, *(char const * *)elem) == 0) {
         return elem + offset;
      }
      elem += item_size;
   }
   return nullptr;
}

CFUNC void _dict_set(DynArr(void) * dict, char const * key, void * value, size_t item_size, size_t offset, size_t value_size)
{
   hm_byte * elem = _dict_get(dict->data, dict->len, key, item_size, offset);
   if (elem != nullptr) {
      memcpy(elem + offset, value, value_size);
   } else {
      hm_byte item[item_size];
      memcpy(item, &key, sizeof(key));
      memcpy(item + offset, value, value_size);
      _dynarr_push(dict, item, 1, item_size);
   }
}
