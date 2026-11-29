#ifndef HANDYMACROS_H
#define HANDYMACROS_H


#include <stddef.h>
#if defined __STDC_VERSION__ && __STDC_VERSION__ <= 201710L
   #include <stdbool.h>
#endif
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdalign.h>
#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <assert.h>

#if defined __unix__ || (defined __APPLE__ && defined __MACH__)
   #include <unistd.h>
#endif


#ifndef __cplusplus
   #define ARRAY(type, ...) (type[])__VA_ARGS__
   #define LVAL_ARRAY(type, ...) (type[])__VA_ARGS__
   #define COMP_LIT(type, ...) (type)__VA_ARGS__
   #define CFUNC
   #define sizeof_dims(type, dims) sizeof(type dims)
   #if defined __STDC_VERSION__ && __STDC_VERSION__ >= 202311L
      #define opt_cast(...) (typeof(__VA_ARGS__))
   #else
      #define opt_cast(...)
      #define nullptr ((void *)NULL)
   #endif
   #if (!defined __STDC_VERSION__) || __STDC_VERSION__ <= 201710L
      #undef true
      #undef false
      #define true ((bool)1)
      #define false ((bool)0)
   #endif

#else
   #include <vector>

   #define ARRAY(type, ...) std::initializer_list<type>(__VA_ARGS__).begin()
   #define LVAL_ARRAY(type, ...) std::vector<type>(__VA_ARGS__).data()
   #define COMP_LIT(type, ...) __VA_ARGS__
   #define CFUNC extern "C"
   struct SizeofDims {
      size_t size;
      SizeofDims constexpr operator[](size_t size) {
         return SizeofDims{ this->size * size };
      }
   };
   #define sizeof_dims(type, dims) ((SizeofDims{ sizeof(type) } dims).size)
   #define typeof(...) std::decay<decltype(__VA_ARGS__)>::type
   #define opt_cast(...) (std::decay<decltype(__VA_ARGS__)>::type)
#endif


#ifdef NDEBUG
   #define assert_or_do(...) __VA_ARGS__
#else
   #define assert_or_do(...) assert(__VA_ARGS__)
#endif

#define block(...) do { __VA_ARGS__ } while (false)
#define hm_end }

#define just_va_args(...) __VA_ARGS__
#define va_args(args) just_va_args args

#define head_arg(arg, ...) arg
#define tail_args(arg, ...) __VA_ARGS__


typedef struct { char hm_byte; } hm_byte;
typedef long double long_double;
#if 0
   typedef struct {} nothing_t;
#else
   typedef hm_byte nothing_t;
#endif
#if !defined __STRICT_ANSI__ || (defined __STDC_VERSION__ && __STDC_VERSION__ >= 202311L) || defined __cplusplus
   #define HM_NOTHING_INIT {}
#else
   #define HM_NOTHING_INIT { 0 }
#endif

#define array_len(...) (sizeof(__VA_ARGS__) / sizeof(*(__VA_ARGS__)))
#define md_array_len(array, ref) (sizeof(array) / sizeof(ref(array)))
#ifndef __cplusplus
   #define lit_array_len(type, ...) (sizeof((type[])__VA_ARGS__) / sizeof(type))
#else
   #define lit_array_len(type, ...) std::initializer_list<type>(__VA_ARGS__).size()
#endif

#define lit_strlen(str) (sizeof(str) / sizeof(*(str)) - 1)

#define offsetof_inobj(obj, field) ((hm_byte *)&(obj).field - (hm_byte *)&(obj))
#define obj_of_field(addr, type, field) ((type *)((hm_byte *)(addr) - offsetof(type, field)))

#define Struct(StructName, ...) \
   typedef struct StructName StructName; \
   struct StructName __VA_ARGS__

#define call(obj, ...) obj.func(obj.data, ## __VA_ARGS__)

#define ArgsFor(name) ArgsFor_ ## name
#define RetTypeOf(name) RetTypeOf_ ## name
#define DeclArgs(ret_type, name, args) \
   Struct(ArgsFor(name), { nothing_t _nothing; va_args(args); }); \
   typedef ret_type RetTypeOf(name)
#define DefFunc(name) \
   CFUNC RetTypeOf(name) name ## _(ArgsFor(name) arg)
#define DeclFunc(ret_type, name, args) \
   DeclArgs(ret_type, name, args); \
   DefFunc(name)
#define call_func(name, user_vals) \
   name ## _((ArgsFor(name)){ HM_NOTHING_INIT, va_args(user_vals) })
#define call_func2(name, def_vals, user_vals) \
   name ## _((ArgsFor(name)){ HM_NOTHING_INIT, va_args(def_vals), ._nothing = HM_NOTHING_INIT, va_args(user_vals) })
#define func_addr(name) &name ## _


CFUNC inline void * hm_malloc_dfl(size_t nb_elems, size_t elem_size)
{
   if (nb_elems == 0 || elem_size == 0 || INTPTR_MAX / nb_elems < elem_size) {
      return nullptr;
   }
   return malloc(nb_elems * elem_size);
}
CFUNC inline void * hm_calloc_dfl(size_t nb_elems, size_t elem_size)
{
   if (nb_elems == 0 || elem_size == 0) {
      return nullptr;
   }
   return calloc(nb_elems, elem_size);
}
CFUNC inline void * hm_realloc_dfl(void * buf, size_t nb_elems, size_t elem_size)
{
   if (nb_elems == 0 || elem_size == 0 || INTPTR_MAX / nb_elems < elem_size) {
      free(buf);
      return nullptr;
   }
   buf = realloc(buf, nb_elems * elem_size);
   return buf;
}

extern void * (* hm_malloc)(size_t nb_elems, size_t elem_size);
extern void * (* hm_calloc)(size_t nb_elems, size_t elem_size);
extern void * (* hm_realloc)(void * buf, size_t nb_elems, size_t elem_size);
extern void (* hm_free)(void * ptr);

#define cnew(type, ...) (type *)hm_malloc(1, sizeof_dims(type, __VA_ARGS__))
#define alloc(...) \
   (typeof(__VA_ARGS__) *)memcpy(cnew(typeof(__VA_ARGS__)), ARRAY(typeof(__VA_ARGS__), { __VA_ARGS__ }), sizeof(__VA_ARGS__))
#define alloc_array(...) \
   (typeof(*(__VA_ARGS__)) *)memcpy(cnew(typeof(__VA_ARGS__)), __VA_ARGS__, sizeof(__VA_ARGS__))
#define allocT(type, ...) \
   (type *)memcpy(cnew(type, ), ARRAY(type, { __VA_ARGS__ }), sizeof(type))
#define alloc_arrayT(type, ...) \
   (type *)memcpy(hm_malloc(1, sizeof((type[])__VA_ARGS__)), ARRAY(type, __VA_ARGS__), sizeof((type[])__VA_ARGS__))

#define realloc_array(var_expr, ...) \
   (*var_expr = hm_realloc(*var_expr, sizeof_dims(hm_byte, __VA_ARGS__), sizeof(**(var_expr))))

#define hm_memset(array, value, nb_elems) \
   memset(array, value, nb_elems * sizeof(*(array)))
#define hm_memcpy(dest, src, nb_elems) \
   (opt_cast(&*(dest)) memcpy(dest, src, (nb_elems) * sizeof(*(dest))))
#define hm_memmove(dest, src, nb_elems) \
   (opt_cast(&*(dest)) memmove(dest, src, (nb_elems) * sizeof(*(dest))))
#define memdup(array, size) \
   memcpy(hm_malloc(size, 1), array, size)
#define hm_memdup(array, nb_elems) \
   memcpy(hm_malloc(nb_elems, sizeof(*(array))), array, (nb_elems) * sizeof(*(array)))


#ifndef __cplusplus
   CFUNC inline void swap_blocks(void * val1, void * val2, size_t size)
   {
      hm_byte tmp[size];
      memcpy(tmp, val1, size);
      memcpy(val1, val2, size);
      memcpy(val2, tmp, size);
   }
   #define swap(a, b) swap_blocks(a, b, sizeof(*(a)))
#else
   template <typename T>
   void swap(T * val1, T * val2)
   { std::swap(*val1, *val2); }
#endif

#define assign_if(var, cond, value) block({ if (*(var) cond) { *(var) = value; } })
#define assign_gt(var, value) block({ if (*(var) < (value)) { *(var) = value; } })
#define assign_lt(var, value) block({ if (*(var) > (value)) { *(var) = value; } })
#define order(a, b) block({ if (*(a) > *(b)) { swap(a, b); } })

#define take_if_present(array, index, dfl) \
  (0 <= (index) && (index) < (int)array_len(array) && (array)[index] != nullptr ? (array)[index] : (dfl))


#define hm_switch(expr) \
   { \
      typedef typeof(expr) _type; \
      struct { \
         _type val, tmp; \
      } _data = { expr };
#define hm_switchT(type, expr) \
   { \
      typedef type _type; \
      struct { \
         _type val, tmp; \
      } _data = { expr };
#define str_switch(expr) \
   { \
      typedef char const * _type; \
      struct { \
         _type val, tmp; \
         bool val_len_initialized; \
         size_t val_len, tmp_len; \
      } _data = { expr };
#define case_start if (false)
#define case_default else

#define case_eq(expr) \
   else if (_data.val == (expr))
#define case_neq(op_n_expr) \
   else if (_data.val op_n_expr)
#define case_between(expr_n_op1, op_n_expr2) \
   else if (expr_n_op1 _data.val && _data.val op_n_expr2)
#define case_one_of(...) \
   else if (index_of_as_ptr(&_data.val, ARRAY(_type, { __VA_ARGS__ }), \
         sizeof(_data.val), lit_array_len(_type, { __VA_ARGS__ })) >= 0)
#define case_struct(...) \
   else if (memcmp(&_data.val, (_data.tmp = COMP_LIT(_type, { __VA_ARGS__ }), &_data.tmp), sizeof(_data.val)) == 0)
#define case_struct_eq(expr) \
   else if (memcmp(&_data.val, ARRAY(_type, { expr }), sizeof(_data.val)) == 0)

#define case_str(expr) \
   else if (strcmp(_data.val, expr) == 0)
#define case_str_not(expr) \
   else if (strcmp(_data.val, expr) != 0)
#define case_str_one_of(...) \
   else if (str_is_among(_data.val, { __VA_ARGS__ }))
#define case_str_none_of(...) \
   else if (!str_is_among(_data.val, { __VA_ARGS__ }))
#define case_str_contains(expr) \
   else if (strstr(_data.val, expr) != nullptr)
#define case_str_prefix(expr) \
   else if (has_prefix(_data.val, expr))
#define case_str_suffix(expr) \
   else if ((_data.val_len_initialized ? 0 : (_data.val_len = strlen(_data.val)), _data.val_len_initialized = true), \
         _data.tmp = expr, _data.tmp_len = strlen(_data.tmp), \
         _data.tmp_len <= _data.val_len && strcmp(_data.val + _data.val_len - _data.tmp_len, _data.tmp) == 0)


#define for_range(type, var_name, init, cond, update) \
   for (type var_name = (init); var_name cond; var_name update)

#define for_size(type, var_name, array, nb_elems) \
   for (struct { type const * ptr; type const * end_ptr; bool finished; } _data = { array, _data.ptr + (nb_elems) }; \
         !_data.finished; _data.finished = true) \
      for (type var_name; _data.ptr != _data.end_ptr && (var_name = *_data.ptr, true); ++_data.ptr)
#define for_array(type, var_name, array) \
   for_size (type, var_name, array, array_len(array))

#ifndef __cplusplus
   #define for_values(type, var_name, ...) \
      for_size (type, var_name, ARRAY(type, __VA_ARGS__), lit_array_len(type, __VA_ARGS__))
#else
   #define for_values(type, var_name, ...) \
      for (type var_name: __VA_ARGS__)
#endif

#define for_size_ref(type, var_name, array, nb_elems) \
   for (type * var_name = array; var_name != nullptr; var_name = nullptr) \
      for (type const * _end_ptr = var_name + (nb_elems); var_name != _end_ptr; ++var_name)
#define for_array_ref(type, var_name, array) \
   for_size_ref (type, var_name, array, array_len(array))

#define for_array_ref_until(type, var_name, array, terminator) \
   for (type * var_name = array; *var_name != (terminator); ++var_name)
#define for_array_until(type, var_name, array, terminator) \
   for (type const * _ptr = array; _ptr != nullptr; _ptr = nullptr) \
      for (type var_name; (var_name = *_ptr) != (terminator); ++_ptr)

#define for_in(type, var_name, generator, terminator) \
   for (type var_name; (var_name = (generator)) != (terminator);)

#define for_slice_ref(type, var_name, slice) \
   for_size_ref (type, var_name, (slice).data, (slice).len)
#define for_slice(type, var_name, slice) \
   for_size (type, var_name, (slice).data, (slice).len)

#define for_list_ref(type, var_name, list_ptr) \
   for (List(type) * list_holder(var_name) = list_ptr, _next = *list_holder(var_name); _next != nullptr; _next = nullptr) \
      for (type * var_name; _next != nullptr && (var_name = &_next->item, _next = _next->next, true); \
         *list_holder(var_name) != _next ? (void)(list_holder(var_name) = &(*list_holder(var_name))->next) : (void)0)
#define for_list(type, var_name, list) \
   for (List(type) _item = list; _item != nullptr; _item = nullptr) \
      for (type var_name; _item != nullptr && (var_name = _item->item, true); _item = _item->next)


CFUNC inline long index_of_as_ptr(void const * value, void const * array, size_t value_size, size_t nb_elems)
{
   for (size_t value_num = 0; value_num < nb_elems; ++value_num) {
      if (memcmp(value, (hm_byte const *)array + value_num * value_size, value_size) == 0) {
         return (long)value_num;
      }
   }
   return -1;
}
#define index_of(type, value, ...) \
   index_of_as_ptr(ARRAY(type, { value }), ARRAY(type, __VA_ARGS__), sizeof(type), lit_array_len(type, __VA_ARGS__))
#define index_in_array(type, value, array, nb_elems) \
   indef_of_as_ptr(ARRAY(type, { value }), array, sizeof(type), nb_elems)
#define index_in_slice(type, value, slice) \
   indef_of_as_ptr(ARRAY(type, { value }), (slice).data, sizeof(type), (slice).len)
   
#define is_among(type, value, ...) (index_of(type, value, __VA_ARGS__) >= 0)

CFUNC inline long index_in_str_array(char const * str, char const * const array[], size_t nb_elems)
{
   for (size_t str_num = 0; str_num < nb_elems; ++str_num) {
      if (array[str_num] != nullptr && strcmp(str, array[str_num]) == 0) {
         return (long)str_num;
      }
   }
   return -1;
}
#define index_of_str(str, ...) \
   index_in_str_array(str, ARRAY(char const *, __VA_ARGS__), lit_array_len(char const *, __VA_ARGS__))
#define index_in_str_slice(str, slice) index_in_str_array(str, (slice).data, (slice).len)

#define str_is_among(str, ...) (index_of_str(str, __VA_ARGS__) >= 0)


CFUNC bool has_prefix(char const * str, char const * prefix);

CFUNC inline bool has_suffix(char const * str, char const * suffix)
{
   size_t str_len = strlen(str), suffix_len = strlen(suffix);
   return str_len >= suffix_len && strcmp(str + str_len - suffix_len, suffix) == 0;
}

CFUNC inline char * hm_strdup(char const * str)
{ return (char *)memdup(str, (strlen(str) + 1) * sizeof(*str)); }
#if !(defined __STDC_VERSION__ && __STDC_VERSION__ >= 202311L)
   #define strdup hm_strdup
#endif

CFUNC char * hm_avsprintf(char const * format, va_list va);
CFUNC char * hm_asprintf(char const * format, ...);


typedef int comparator_t(void const * ptr1, void const * ptr2);

#ifndef __cplusplus
   #define DeclComparator(type, suffix) \
      CFUNC inline int cmp_ ## suffix(void const * ptr1, void const * ptr2) \
      { \
         type val1 = *(type const *)ptr1; type val2 = *(type const *)ptr2; \
         return val1 < val2 ? -1 : val1 > val2 ? 1 : 0; \
      }
   #define DefComparator(type, suffix) \
      CFUNC extern inline comparator_t cmp_ ## suffix;

   DeclComparator(int, i)
   DeclComparator(long, l)
   DeclComparator(float, ff)
   DeclComparator(double, f)
   DeclComparator(long double, fl)
   DeclComparator(size_t, z)

   #define HM_DFL_COMPARATORS \
      int: cmp_i, long: cmp_l, float: cmp_ff, double: cmp_f, long double: cmp_fl, size_t: cmp_z
   #ifndef HM_COMPARATORS
      #define comparator_for(value) _Generic(value, HM_DFL_COMPARATORS)
   #else
      #define comparator_for(value) _Generic(value, HM_COMPARATORS, HM_DFL_COMPARATORS)
   #endif

#else
   template <typename T>
   int Comparator(void const * ptr1, void const * ptr2)
   {
      T const * value1 = (T const *)ptr1, * value2 = (T const *)ptr2;
      return *value1 < *value2 ? -1 : *value2 < *value1 ? 1 : 0;
   }

   #define comparator_for(value) (&Comparator<typeof(value)>)
#endif

#define DeclMinMax(type, prefix) \
   CFUNC inline type prefix ## min(type val1, type val2) \
   { return val1 < val2 ? val1 : val2; } \
   CFUNC inline type prefix ## max(type val1, type val2) \
   { return val1 > val2 ? val1 : val2; }
#define DefMinMax(type, prefix) \
   CFUNC extern inline type prefix ## min(type val1, type val2); \
   CFUNC extern inline type prefix ## max(type val1, type val2);

DeclMinMax(int, i)
DeclMinMax(long, l)
DeclMinMax(size_t, z)

#define hm_qsort(array) qsort(array, array_len(array), sizeof(*(array)), comparator_for(*(array)))
#define hm_bsearch(value, array) \
   (opt_cast(value) bsearch(value, array, array_len(array), sizeof(*(array)), comparator_for(*(array))))

CFUNC void msort(void * array, void * buf, size_t len, size_t item_size, comparator_t * cmp);
CFUNC void msort_r(void * array, void * buf, size_t len, size_t item_size,
   int (* cmp)(void const * ptr1, void const * ptr2, void * arg), void * arg);
#define hm_msort(array, buf) msort(array, buf, array_len(array), sizeof(*(array)), comparator_for(*(array)))


#define all_bits_on(array) memset(array, 0xFF, sizeof(array))
#define all_bits_off(array) memset(array, 0, sizeof(array))
#define all_zero(array) all_bits_off(array)

#define BITS_PER_SLOT (sizeof(bits_t) * CHAR_BIT)
typedef uint_fast8_t bits_t;

#define bitmask(i) ((bits_t)1 << ((i) % BITS_PER_SLOT))
#define bitslot(i) ((i) / BITS_PER_SLOT)
#define bit_on(arr, i) ((void)((arr)[bitslot(i)] |= bitmask(i)))
#define bit_off(arr, i) ((void)((arr)[bitslot(i)] &= ~bitmask(i)))
#define bit_to(arr, i, val) (val ? bit_on(arr, i) : bit_off(arr, i))
#define bit(arr, i) (((arr)[bitslot(i)] & bitmask(i)) != 0)
#define bitnslots(nb) (((nb) + BITS_PER_SLOT - 1) / BITS_PER_SLOT)


/*--- File interface ---*/

typedef struct HM_IStreamInterface {
   void (* close)(void * stream);
   int (* vscanf)(void * stream, char const * format, va_list va);
   size_t (* read)(void * stream, void * buf, size_t size);
   long (* tell)(void * stream);
   bool (* seek)(void * stream, long offset, int whence);
   bool (* eof)(void * stream);
} HM_IStreamInterface;

typedef struct HM_IStream {
   HM_IStreamInterface * interface;
   void * stream;
   int scanf_len;
} HM_IStream;

CFUNC HM_IStream * hm_open_i_string(char const * data, bool copy);
CFUNC HM_IStream * hm_open_i_file(char const * path, bool text_mode);
CFUNC HM_IStream * hm_use_i_file(FILE * file);
CFUNC void hm_i_close(HM_IStream * is);
CFUNC FILE * hm_get_i_file(HM_IStream * is);
CFUNC int hm_scanf_(HM_IStream * is, char const * format, ...);
#define hm_scanf(is, format, ...) hm_scanf_(is, format "%n", ## __VA_ARGS__, &is->scanf_len)
CFUNC int hm_scanff_(HM_IStream * is, char const * format, ...);
#define hm_scanff(is, format, ...) hm_scanff_(is, format "%%n", ## __VA_ARGS__, &is->scanf_len)
CFUNC size_t hm_read(HM_IStream * is, void * buf, size_t size);
CFUNC bool hm_gets(HM_IStream * input, size_t buf_len, char buf[]);
CFUNC char * hm_getline(HM_IStream * input);
CFUNC long hm_i_tell(HM_IStream * is);
CFUNC bool hm_i_seek(HM_IStream * is, long offset, int whence);
CFUNC bool hm_eof(HM_IStream * is);


typedef struct HM_OStreamInterface {
   void (* close)(void * stream);
   int (* vprintf)(void * stream, char const * format, va_list va);
   size_t (* write)(void * stream, void const * data, size_t size);
   long (* tell)(void * stream);
   bool (* seek)(void * stream, long offset, int whence);
   bool (* flush)(void * stream);
} HM_OStreamInterface;

typedef struct HM_OStream {
   HM_OStreamInterface * interface;
   void * stream;
} HM_OStream;

CFUNC HM_OStream * hm_open_o_string(void);
CFUNC HM_OStream * hm_open_o_file(char const * path, bool text_mode, bool append);
CFUNC HM_OStream * hm_use_o_file(FILE * file);
CFUNC void hm_o_close(HM_OStream * os);
CFUNC char * hm_o_close_string(HM_OStream * os);
CFUNC char * hm_get_o_string(HM_OStream * os);
CFUNC FILE * hm_get_o_file(HM_OStream * os);
CFUNC int hm_printf(HM_OStream * os, char const * format, ...);
CFUNC int hm_vprintf(HM_OStream * os, char const * format, va_list va);
CFUNC size_t hm_write(HM_OStream * os, void const * data, size_t size);
CFUNC long hm_o_tell(HM_OStream * os);
CFUNC bool hm_o_seek(HM_OStream * os, long offset, int whence);
CFUNC bool hm_flush(HM_OStream * os);


extern HM_IStream * hm_stdin;
extern HM_OStream * hm_stdout, * hm_stderr;

CFUNC void hm_init_std_streams(void);


/*--- Containers ---*/

#define DeclareSlice(type) \
   typedef struct Slice(type) { size_t len; type * data; } Slice(type)
#define Slice(type) Slice_ ## type

DeclareSlice(void);

#define slice_new(type, nb_elems) (Slice(type)){ nb_elems, cnew(type, [nb_elems]) }
#define slice_build(type, ...) \
   (Slice(type)){ lit_array_len(type, { __VA_ARGS__ }), \
      hm_memdup(ARRAY(type, { __VA_ARGS__ }), lit_array_len(type, { __VA_ARGS__ })) }
#define slice_dup(slice) (typeof(slice)){ (slice).len, hm_memdup((slice).data, (slice).len) }
#define slice_dupT(type, slice) (Slice(type)){ (slice).len, hm_memdup((slice).data, (slice).len) }

#define slice_on_array(type, array) COMP_LIT(Slice(type), { array_len(array), array })
#define slice_on_values(type, ...) \
   COMP_LIT(Slice(type), { lit_array_len(type, { __VA_ARGS__ }), LVAL_ARRAY(type, { __VA_ARGS__ }) })
#define slice_on(type, slice) COMP_LIT(Slice(type), { (slice).len, (slice).data })

CFUNC void * array_of_list_(void * list, size_t item_size, size_t offset);
#define slice_of_list(type, list) (Slice(type)){ list_len(list), array_of_list_(list, sizeof(type), list_item_offset(type)) }

CFUNC inline void slice_realloc_(Slice(void) * slice_addr, size_t nb_elems, size_t item_size)
{
   slice_addr->data = hm_realloc(slice_addr->data, sizeof_dims(hm_byte, [nb_elems]), item_size);
   slice_addr->len = nb_elems;
}
#define slice_realloc(slice_addr, nb_elems) slice_realloc_((Slice(void) *)(slice_addr), nb_elems, sizeof((slice_addr)->data))
CFUNC inline void slice_assign_(Slice(void) * slice_addr, Slice(void) * other_slice, size_t item_size)
{
   hm_free(slice_addr->data);
   slice_addr->len = other_slice->len;
   slice_addr->data = memdup(other_slice->data, sizeof_dims(hm_byte, [other_slice->len][item_size]));
}
#define slice_assign(slice_addr, other_slice) \
   slice_assign_((Slice(void) *)(slice_addr), (Slice(void) *)&other_slice, sizeof((slice_addr)->data))

CFUNC inline void slice_memset_(Slice(void) * slice, int val, size_t item_size)
{ memset(slice->data, val, slice->len * item_size); }
#define slice_all_bits_on(slice) slice_memset_((Slice(void) *)&slice, 0xFF, sizeof(*(slice).data))
#define slice_all_bits_off(slice) slice_memset_((Slice(void) *)&slice, 0, sizeof(*(slice).data))
#define slice_all_zero(slice) slice_all_bits_off(slice)

CFUNC inline void slice_qsort_(Slice(void) * slice, size_t item_size, int (* comparator)(void const *, void const *))
{ qsort(slice->data, slice->len, item_size, comparator); }
#define slice_qsort(slice) slice_qsort_((Slice(void) *)&slice, sizeof(*(slice).data), comparator_for(*(slice).data))
CFUNC inline void * slice_bsearch_(void const * value, Slice(void) * slice, size_t item_size,
      int (* comparator)(void const *, void const *))
{ return bsearch(value, slice->data, slice->len, item_size, comparator); }
#define slice_bsearch(value, slice) \
   (opt_cast(value) slice_bsearch_(value, (Slice(void) *)&slice, sizeof(*(slice).data), comparator_for(*(slice).data)))

CFUNC inline void _slice_msort(Slice(void) * slice, size_t item_size, int (* comparator)(void const *, void const *))
{
   hm_byte * buf = (hm_byte *)hm_malloc(slice->len, item_size);
   msort(slice->data, buf, slice->len, item_size, comparator);
   hm_free(buf);
}
#define slice_msort(slice) _slice_msort((Slice(void) *)&slice, sizeof(*(slice).data), comparator_for(*(slice).data))


#define DeclareDynArr(type) \
   typedef struct DynArr(type) { size_t len; type * data; size_t capac; } DynArr(type)
#define DynArr(type) DynArr_ ## type

DeclareDynArr(void);

#define dynarr_new(type, nb_elems) COMP_LIT(DynArr(type), { nb_elems, cnew(type, [nb_elems]), nb_elems })
#define dynarr_dup(dynarr) COMP_LIT(typeof(dynarr), { (dynarr).len, hm_memdup((dynarr).data, (dynarr).capac), (dynarr).capac })
#define dynarr_dupT(type, dynarr) COMP_LIT(DynArr(type), { (dynarr).len, hm_memdup((dynarr).data, (dynarr).capac), (dynarr).capac })

CFUNC void dynarr_grow_(DynArr(void) * dynarr_addr, size_t item_size);
#define dynarr_grow(dynarr_addr) dynarr_grow_((DynArr(void) *)(dynarr_addr), sizeof(*(dynarr_addr)->data))

CFUNC inline void dynarr_shrink_(DynArr(void) * dynarr_addr, size_t item_size)
{
   dynarr_addr->capac = dynarr_addr->len;
   dynarr_addr->data = hm_realloc(dynarr_addr->data, sizeof_dims(hm_byte, [dynarr_addr->capac]), item_size);
}
#define dynarr_shrink(dynarr_addr) dynarr_shrink_((DynArr(void) *)(dynarr_addr), sizeof(*(dynarr_addr)->data))

CFUNC inline void dynarr_push_(DynArr(void) * dynarr_addr, void const * values, size_t nb_vals, size_t item_size)
{
   dynarr_addr->len += nb_vals;
   dynarr_grow_(dynarr_addr, item_size);
   memcpy((hm_byte *)dynarr_addr->data + (dynarr_addr->len - nb_vals) * item_size, values, nb_vals * item_size);
}
#define dynarr_push(dynarr_addr, ...) \
   dynarr_push_((DynArr(void) *)(dynarr_addr), ARRAY(typeof(*(dynarr_addr)->data), { __VA_ARGS__ }), \
      lit_array_len(typeof(*(dynarr_addr)->data), { __VA_ARGS__ }), sizeof(*(dynarr_addr)->data))
#define dynarr_pushT(type, dynarr_addr, ...) \
   dynarr_push_((DynArr(void) *)(dynarr_addr), ARRAY(type, { __VA_ARGS__ }), lit_array_len(type, { __VA_ARGS__ }), sizeof(type))
#define dynarr_cat(dynarr_addr, slice) \
   dynarr_push_((DynArr(void) *)(dynarr_addr), (slice).data, (slice).len, sizeof(*(dynarr_addr)->data))

CFUNC void dynarr_pop_(DynArr(void) * dynarr_addr, size_t item_size);
#define dynarr_pop(dynarr_addr) dynarr_pop_((DynArr(void) *)(dynarr_addr), sizeof(*(dynarr_addr)->data))



#define DeclareDeque(type) \
   typedef struct Deque(type) { size_t len; type * data, * buf; size_t capac; } Deque(type)
#define Deque(type) Deque_ ## type

DeclareDeque(void);

CFUNC void deque_grow_after_(Deque(void) * deque_addr, size_t item_size);
#define deque_grow_after(deque_addr) deque_grow_after_((Deque(void) *)(deque_addr), sizeof(*(deque_addr)->data))
CFUNC void deque_grow_before_(Deque(void) * deque_addr, size_t item_size);
#define deque_grow_before(deque_addr) deque_grow_before_((Deque(void) *)(deque_addr), sizeof(*(deque_addr)->data))

CFUNC void deque_shrink_(Deque(void) * deque_addr, size_t item_size);
#define deque_shrink(deque_addr) deque_shrink_((Deque(void) *)(deque_addr), sizeof(*(deque_addr)->data))

CFUNC inline void deque_push_(Deque(void) * deque_addr, void const * values, size_t nb_vals, size_t item_size)
{
   deque_addr->len += nb_vals;
   deque_grow_after_(deque_addr, item_size);
   memcpy((hm_byte *)deque_addr->data + (deque_addr->len - nb_vals) * item_size, values, nb_vals * item_size);
}
#define deque_push(deque_addr, ...) \
   deque_push_((Deque(void) *)(deque_addr), ARRAY(typeof(*(deque_addr)->data), { __VA_ARGS__ }), \
      lit_array_len(typeof(*(deque_addr)->data), { __VA_ARGS__ }), sizeof(*(deque_addr)->data))
#define deque_pushT(type, deque_addr, ...) \
   deque_push_((Deque(void) *)(deque_addr), ARRAY(type, { __VA_ARGS__ }), \
      lit_array_len(type, { __VA_ARGS__ }), sizeof(*(deque_addr)->data))
#define deque_cat(deque_addr, slice) \
   deque_push_((Deque(void) *)(deque_addr), (slice).data, (slice).len, sizeof(*(deque_addr)->data))

CFUNC void deque_pop_(Deque(void) * deque_addr, size_t item_size);
#define deque_pop(deque_addr) deque_pop_((Deque(void) *)(deque_addr), sizeof(*(deque_addr)->data))

CFUNC void deque_shift_(Deque(void) * deque_addr, size_t item_size);
#define deque_shift(deque_addr) deque_shift_((Deque(void) *)(deque_addr), sizeof(*(deque_addr)->data))

CFUNC inline void deque_unshift_(Deque(void) * deque_addr, void const * value, size_t item_size)
{
   ++deque_addr->len;
   deque_grow_before_(deque_addr, item_size);
   deque_addr->data = (hm_byte *)deque_addr->data - item_size;
   memcpy((hm_byte *)deque_addr->data, value, item_size);
}
#define deque_unshift(deque_addr, value) \
   deque_unshift_((Deque(void) *)(deque_addr), ARRAY(typeof(*(deque_addr)->data), { value }), sizeof(*(deque_addr)->data))
#define deque_unshiftT(type, deque_addr, value) \
   deque_unshift_((Deque(void) *)(deque_addr), ARRAY(type, { value }), sizeof(*(deque_addr)->data))


#define DeclareList(type) \
   typedef struct List(type ## _) * List(type); \
   struct List(type ## _) { List(type) next; type item; }
#define List(type) List_ ## type

#define list_item_offset(type) offsetof(struct List(type ## _), item)
#define list_holder(var_name) _ ## var_name ## _holder

DeclareList(hm_byte);

CFUNC void * list_of_array_(void const * array, size_t nb_elems, size_t item_size, size_t offset, size_t elem_size);
#define list_of_values(type, ...) \
   ((List(type))list_of_array_(ARRAY(type, { __VA_ARGS__ }), lit_array_len(type, { __VA_ARGS__ }), sizeof(type), \
      list_item_offset(type), sizeof(struct List(type ## _))))
#define list_of_array(type, array) \
   ((List(type))list_of_array_(array, array_len(array), sizeof(type), list_item_offset(type), sizeof(struct List(type ## _))))
CFUNC inline void * list_of_slice_(Slice(void) slice, size_t item_size, size_t offset, size_t elem_size)
{ return list_of_array_(slice.data, slice.len, item_size, offset, elem_size); }
#define list_of_slice(type, slice) \
   ((List(type))list_of_array_(*(Slice(void))&slice, sizeof(type), list_item_offset(type), sizeof(struct List(type ## _))))

CFUNC inline void * * list_cons_(void const * item, size_t item_size, void * list_addr, size_t offset, size_t elem_size)
{
   List(hm_byte) prev = (List(hm_byte))hm_malloc(1, elem_size);
   hm_memcpy(&prev->next, list_addr, 1);
   *(void * *)list_addr = prev;
   List(hm_byte) list = (List(hm_byte))*(void * *)list_addr;
   memcpy((hm_byte *)list + offset, item, item_size);
   return (void * *)list_addr;
}
#define list_cons(value, list_addr) \
   ((typeof(list_addr))list_cons_(ARRAY(typeof((*(list_addr))->item), { value }), sizeof((*(list_addr))->item), list_addr, \
      offsetof(typeof(**(list_addr)), item), sizeof(**(list_addr))))
#define list_consT(type, value, list_addr) \
   ((List(type) *)list_cons_(ARRAY(type, { value }), sizeof(type), list_addr, list_item_offset(type), sizeof(**(list_addr))))

CFUNC inline void * * list_decons_(void * list_addr)
{
   void * prev = *(void * *)list_addr;
   *(void * *)list_addr = ((List(hm_byte))prev)->next;
   hm_free(prev);
   return (void * *)list_addr;
}
#define list_decons(list_addr) (opt_cast(list_addr) list_decons_(list_addr))
#define list_deconsT(type, list_addr) ((List(type) *)list_decons_(list_addr))

CFUNC void * list_cat_(void * list1_addr, void * list2);
#define list_cat(list1_addr, list2) (opt_cast(list1_addr) list_cat_(list1_addr, list2))
#define list_catT(type, list1_addr, list2) ((List(type) *)list_cat_(list1_addr, list2))
#define list_prepend(values, list_addr) \
   ((void)(*(list_addr) = *(typeof(list_addr))list_cat_( \
      LVAL_ARRAY(void *, { list_of_array_( \
         ARRAY(typeof((*(list_addr))->item), { va_args(values) }), \
         sizeof((*(list_addr))->item), lit_array_len(typeof((*(list_addr))->item), { va_args(values) }), \
         offsetof(typeof(**(list_addr)), item), sizeof(**(list_addr))) }), \
      *(list_addr))))
#define list_prependT(type, values, list_addr) \
   ((void)(*(list_addr) = *(List(type) *)list_cat_(LVAL_ARRAY(void *, { list_of_values(type, va_args(values)) }), *(list_addr))))

CFUNC void list_free(void * list);

CFUNC size_t list_len(void * list);
CFUNC size_t list_len_bounded(void * list, size_t limit);

CFUNC void * list_rev_(void * list, size_t item_size, size_t offset, size_t elem_size);
#define list_rev(list) (opt_cast(list) list_rev_(list, sizeof(list->item), offsetof_inobj(*list, item), sizeof(*list)))


#define DeclareDictEntry(type) \
   typedef struct DictEntry(type) { char const * key; type val; } DictEntry(type)
#define DictEntry(type) DictEntry_ ## type
#define Dict(type) Dict_ ## type

#define dict_new(type, nb_elems) slice_new(DictEntry(type), nb_elems)
#define dict_build(type, ...) slice_build(DictEntry(type), __VA_ARGS__)

CFUNC void * dict_get_(void * data, size_t nb_elems, char const * key, size_t item_size, size_t offset);
#define dict_get(dict, key) \
   (opt_cast(&(dict).data->val) dict_get_((dict).data, (dict).len, key, sizeof(*(dict).data), offsetof_inobj(*(dict).data, val)))

CFUNC void dict_set_(DynArr(void) * dict, char const * key, void * value, size_t item_size, size_t offset, size_t value_size);
#define dict_set(dict, key, value) \
   dict_set_((DynArr(void) *)dict, key, LVAL_ARRAY(typeof((dict)->data->val), { value }), \
      sizeof(*(dict)->data), offsetof_inobj(*(dict)->data, val), sizeof((dict)->data->val))
#define dict_setT(type, dict, key, value) \
   dict_set_((DynArr(void) *)dict, key, LVAL_ARRAY(type, { value }), \
      sizeof(*(dict)->data), offsetof_inobj(*(dict)->data, val), sizeof(type))


#endif
