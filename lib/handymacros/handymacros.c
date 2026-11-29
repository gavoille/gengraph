#include "handymacros.h"


extern inline void * hm_malloc_dfl(size_t nb_elems, size_t elem_size);
extern inline void * hm_calloc_dfl(size_t nb_elems, size_t elem_size);
extern inline void * hm_realloc_dfl(void * buf, size_t nb_elems, size_t elem_size);

void * (* hm_malloc)(size_t nb_elems, size_t elem_size) = &hm_malloc_dfl;
void * (* hm_calloc)(size_t nb_elems, size_t elem_size) = &hm_calloc_dfl;
void * (* hm_realloc)(void * buf, size_t nb_elems, size_t elem_size) = &hm_realloc_dfl;
void (* hm_free)(void * ptr) = &free;


extern inline void swap_blocks(void * val1, void * val2, size_t size);


extern inline long index_of_as_ptr(void const * value, void const * array, size_t value_size, size_t nb_elems);

extern inline long index_in_str_array(char const * str, char const * const array[], size_t nb_elems);


bool has_prefix(char const * str, char const * prefix)
{
   while (*str != '\0' && *prefix != '\0' && *str == *prefix) {
      ++str;
      ++prefix;
   }
   return *prefix == '\0';
}

extern inline bool has_suffix(char const * str, char const * suffix);

extern inline char * hm_strdup(char const * str);

char * hm_avsprintf(char const * format, va_list va)
{
   va_list va2;
   va_copy(va2, va);
   int len = vsnprintf(nullptr, 0, format, va);
   char * result = hm_malloc(len + 1, sizeof(*result));
   vsprintf(result, format, va2);
   va_end(va2);
   return result;
}

char * hm_asprintf(char const * format, ...)
{
   va_list va;
   va_start(va, format);
   char * result = hm_avsprintf(format, va);
   va_end(va);
   return result;
}


DefComparator(int, i)
DefComparator(long, l)
DefComparator(float, ff)
DefComparator(double, f)
DefComparator(long double, fl)
DefComparator(size_t, z)

DefMinMax(int, i)
DefMinMax(long, l)
DefMinMax(size_t, z)


static void msort_merge(void * src, void * dest, size_t len, size_t item_size, comparator_t * cmp)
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

static void msort_rec(void * array, void * buf, size_t len, size_t item_size, comparator_t * cmp)
{
   if (len >= 3) {
      size_t const half_len = len / 2;
      msort_rec(buf, array, half_len, item_size, cmp);
      msort_rec((hm_byte *)buf + half_len * item_size, (hm_byte *)array + half_len * item_size, len - half_len, item_size, cmp);
   }
   msort_merge(buf, array, len, item_size, cmp);
}

void msort(void * array, void * buf, size_t len, size_t item_size, comparator_t * cmp)
{
   memcpy(buf, array, len * item_size);
   msort_rec(array, buf, len, item_size, cmp);
}

static void msort_r_merge(void * src, void * dest, size_t len, size_t item_size,
   int (* cmp)(void const * ptr1, void const * ptr2, void * arg), void * arg)
{
   size_t const half_len = len / 2;
   size_t index1 = 0, index2 = half_len;
   for (size_t index = 0; index < len; ++index) {
      if (index2 >= len ||
            (index1 < half_len && cmp((hm_byte *)src + index1 * item_size, (hm_byte *)src + index2 * item_size, arg) <= 0)) {
         memcpy((hm_byte *)dest + index * item_size, (hm_byte *)src + index1 * item_size, item_size);
         ++index1;
      } else {
         memcpy((hm_byte *)dest + index * item_size, (hm_byte *)src + index2 * item_size, item_size);
         ++index2;
      }
   }
}

static void msort_r_rec(void * array, void * buf, size_t len, size_t item_size,
   int (* cmp)(void const * ptr1, void const * ptr2, void * arg), void * arg)
{
   if (len >= 3) {
      size_t const half_len = len / 2;
      msort_r_rec(buf, array, half_len, item_size, cmp, arg);
      msort_r_rec((hm_byte *)buf + half_len * item_size, (hm_byte *)array + half_len * item_size,
         len - half_len, item_size, cmp, arg);
   }
   msort_r_merge(buf, array, len, item_size, cmp, arg);
}

void msort_r(void * array, void * buf, size_t len, size_t item_size,
   int (* cmp)(void const * ptr1, void const * ptr2, void * arg), void * arg)
{
   memcpy(buf, array, len * item_size);
   msort_r_rec(array, buf, len, item_size, cmp, arg);
}


/*--- File interface ---*/

DeclareDynArr(char);


typedef struct {
   char const * data;
   char * freeable;
   size_t len, pos;
   bool reached_eof;
   int * scanf_len;
} ISStringData;

static void hm_i_string_close(void * stream)
{
   ISStringData * str = stream;
   hm_free(str->freeable);
   hm_free(str);
}

static int hm_string_vscanf(void * stream, char const * format, va_list va)
{
   ISStringData * str = stream;
   *str->scanf_len = 0;
   int nb_read = vsscanf(str->data + str->pos, format, va);
   str->pos += *str->scanf_len;
   if (nb_read <= 0 && str->pos == str->len) {
      str->reached_eof = true;
   }
   return nb_read;
}

static size_t hm_string_read(void * stream, void * buf, size_t size)
{
   ISStringData * str = stream;
   if (str->pos + size > str->len) {
      size = str->len - str->pos;
      str->reached_eof = true;
   }
   memcpy(buf, str->data + str->pos, size);
   str->pos += size;
   return size;
}

static long hm_i_string_tell(void * stream)
{
   ISStringData * str = stream;
   return str->pos;
}

static bool hm_i_string_seek(void * stream, long offset, int whence)
{
   ISStringData * str = stream;
   long new_pos;
   if (whence == SEEK_SET) {
      new_pos = offset;
   } else if (whence == SEEK_CUR) {
      new_pos = str->pos + offset;
   } else if (whence == SEEK_END) {
      new_pos = str->len + offset;
   } else {
      return false;
   }
   str->pos = lmin(lmax(0, new_pos), str->len);
   str->reached_eof = false;
   return true;
}

static bool hm_string_eof(void * stream)
{
   ISStringData * str = stream;
   return str->reached_eof;
}

static HM_IStreamInterface hm_i_string_interface = {
   hm_i_string_close,
   hm_string_vscanf,
   hm_string_read,
   hm_i_string_tell,
   hm_i_string_seek,
   hm_string_eof,
};


static void hm_file_close(void * stream)
{ fclose(stream); }

static int hm_file_vscanf(void * stream, char const * format, va_list va)
{ return vfscanf(stream, format, va); }

static size_t hm_file_read(void * stream, void * buf, size_t size)
{ return fread(buf, 1, size, stream); }

static long hm_file_tell(void * stream)
{ return ftell(stream); }

static bool hm_file_seek(void * stream, long offset, int whence)
{ return fseek(stream, offset, whence) == 0; }

static bool hm_file_eof(void * stream)
{ return feof((FILE *)stream) != 0; } // Explicit conversion required for MSYS/Cygwin

static HM_IStreamInterface hm_i_file_interface = {
   hm_file_close,
   hm_file_vscanf,
   hm_file_read,
   hm_file_tell,
   hm_file_seek,
   hm_file_eof,
};


HM_IStream * hm_open_i_string(char const * data, bool copy)
{
   ISStringData * str;
   if (copy) {
      size_t nb_elems = strlen(data);
      char * freeable = hm_memdup(data, nb_elems + 1);
      str = allocT(ISStringData, (ISStringData){ freeable, freeable, nb_elems });
   } else {
      str = allocT(ISStringData, (ISStringData){ data, nullptr, strlen(data) });
   }
   HM_IStream * result = allocT(HM_IStream, (HM_IStream){ &hm_i_string_interface, str });
   str->scanf_len = &result->scanf_len;
   return result;
}

HM_IStream * hm_open_i_file(char const * path, bool text_mode)
{
   FILE * file = fopen(path, text_mode ? "r" : "rb");
   if (file == nullptr) {
      return nullptr;
   }
   HM_IStream * result = allocT(HM_IStream, (HM_IStream){ &hm_i_file_interface, file });
   return result;
}

HM_IStream * hm_use_i_file(FILE * file)
{
   HM_IStream * result = allocT(HM_IStream, (HM_IStream){ &hm_i_file_interface, file });
   return result;
}

void hm_i_close(HM_IStream * is)
{
   if (is->stream != stdin) {
      is->interface->close(is->stream);
   }
   hm_free(is);
}

FILE * hm_get_i_file(HM_IStream * is)
{ return is->interface == &hm_i_file_interface ? is->stream : NULL; }

int hm_scanf_(HM_IStream * is, char const * format, ...)
{
   va_list va;
   va_start(va, format);
   int nb_read = is->interface->vscanf(is->stream, format, va);
   va_end(va);
   return nb_read;
}

int hm_scanff_(HM_IStream * is, char const * format, ...)
{
   va_list va;
   va_start(va, format);
   char * format2 = hm_avsprintf(format, va);
   int nb_read = is->interface->vscanf(is->stream, format2, va);
   hm_free(format2);
   va_end(va);
   return nb_read;
}

size_t hm_read(HM_IStream * is, void * buf, size_t size)
{ return is->interface->read(is->stream, buf, size); }

bool hm_gets(HM_IStream * input, size_t buf_len, char buf[])
{
   size_t pos = 0;
   while (pos + 1 < buf_len && hm_read(input, &buf[pos], sizeof(buf[pos])) == sizeof(buf[pos])) {
      if (buf[pos] == '\n') {
         ++pos;
         break;
      }
      ++pos;
   }
   buf[pos] = '\0';
   return pos > 0;
}

char * hm_getline(HM_IStream * input)
{
   DynArr(char) line = { 0 };
   char crt;
   while (hm_read(input, &crt, sizeof(crt)) == sizeof(crt)) {
      dynarr_pushT(char, &line, crt);
      if (crt == '\n') {
         break;
      }
   }
   if (line.len == 0) {
      return nullptr;
   }
   dynarr_shrink(&line);
   return line.data;
}

long hm_i_tell(HM_IStream * is)
{ return is->interface->tell(is->stream); }

bool hm_i_seek(HM_IStream * is, long offset, int whence)
{ return is->interface->seek(is->stream, offset, whence); }

bool hm_eof(HM_IStream * is)
{ return is->interface->eof(is->stream); }


typedef struct {
   DynArr(char) data;
   size_t pos;
} OSStringData;

static void hm_o_string_close(void * stream)
{
   OSStringData * str = stream;
   hm_free(str->data.data);
   hm_free(str);
}

static int hm_string_vprintf(void * stream, char const * format, va_list va)
{
   OSStringData * str = stream;
   va_list va2;
   va_copy(va2, va);
   int len = vsnprintf(nullptr, 0, format, va);
   if (str->data.len < str->pos + len + 1) {
      str->data.len = str->pos + len + 1;
      dynarr_grow(&str->data);
   }
   str->pos += vsprintf(str->data.data + str->pos, format, va2);
   va_end(va2);
   return len;
}

static size_t hm_string_write(void * stream, void const * data, size_t size)
{
   OSStringData * str = stream;
   if (str->data.len < str->pos + size) {
      str->data.len = str->pos + size;
      dynarr_grow(&str->data);
   }
   memcpy(str->data.data + str->pos, data, size);
   str->pos += size;
   return size;
}

static long hm_o_string_tell(void * stream)
{
   OSStringData * str = stream;
   return str->pos;
}

static bool hm_o_string_seek(void * stream, long offset, int whence)
{
   OSStringData * str = stream;
   long new_pos;
   if (whence == SEEK_SET) {
      new_pos = offset;
   } else if (whence == SEEK_CUR) {
      new_pos = str->pos + offset;
   } else if (whence == SEEK_END) {
      new_pos = str->data.len + offset;
   } else {
      return false;
   }
   str->pos = lmin(lmax(0, new_pos), str->data.len);
   return true;
}

static bool hm_string_flush(void * stream)
{
   (void)stream;
   return true;
}

static HM_OStreamInterface hm_o_string_interface = {
   hm_o_string_close,
   hm_string_vprintf,
   hm_string_write,
   hm_o_string_tell,
   hm_o_string_seek,
   hm_string_flush,
};


static int hm_file_vprintf(void * stream, char const * format, va_list va)
{ return vfprintf(stream, format, va); }

static size_t hm_file_write(void * stream, void const * data, size_t size)
{ return fwrite(data, 1, size, stream); }

static bool hm_file_flush(void * stream)
{ return fflush(stream) == 0; }

static HM_OStreamInterface hm_o_file_interface = {
   hm_file_close,
   hm_file_vprintf,
   hm_file_write,
   hm_file_tell,
   hm_file_seek,
   hm_file_flush,
};


HM_OStream * hm_open_o_string(void)
{
   OSStringData * str = allocT(OSStringData, (OSStringData){ { 0 } });
   HM_OStream * result = allocT(HM_OStream, (HM_OStream){ &hm_o_string_interface, str });
   return result;
}

HM_OStream * hm_open_o_file(char const * path, bool text_mode, bool append)
{
   FILE * file = fopen(path, append ? (text_mode ? "a" : "ab") : (text_mode ? "w" : "wb"));
   if (file == nullptr) {
      return nullptr;
   }
   HM_OStream * result = allocT(HM_OStream, (HM_OStream){ &hm_o_file_interface, file });
   return result;
}

HM_OStream * hm_use_o_file(FILE * file)
{
   HM_OStream * result = allocT(HM_OStream, (HM_OStream){ &hm_o_file_interface, file });
   return result;
}

void hm_o_close(HM_OStream * os)
{
   if (os->stream != stdout && os->stream != stderr) {
      os->interface->close(os->stream);
   }
   hm_free(os);
}

char * hm_o_close_string(HM_OStream * os)
{
   OSStringData * str = os->stream;
   char * result = str->data.data;
   hm_free(str);
   return result;
}

char * hm_get_o_string(HM_OStream * os)
{
   OSStringData * str = os->stream;
   if (str->data.len == 0) {
      return NULL;
   }
   return hm_memdup(str->data.data, str->data.len);
}

FILE * hm_get_o_file(HM_OStream * os)
{ return os->interface == &hm_o_file_interface ? os->stream : NULL; }

int hm_printf(HM_OStream * os, char const * format, ...)
{
   va_list va;
   va_start(va, format);
   int len = os->interface->vprintf(os->stream, format, va);
   va_end(va);
   return len;
}

int hm_vprintf(HM_OStream * os, char const * format, va_list va)
{ return os->interface->vprintf(os->stream, format, va); }

size_t hm_write(HM_OStream * os, void const * data, size_t size)
{ return os->interface->write(os->stream, data, size); }

long hm_o_tell(HM_OStream * os)
{ return os->interface->tell(os->stream); }

bool hm_o_seek(HM_OStream * os, long offset, int whence)
{ return os->interface->seek(os->stream, offset, whence); }

bool hm_flush(HM_OStream * os)
{ return os->interface->flush(os->stream); }


static HM_IStream hm_stdin_data = { &hm_i_file_interface };
static HM_OStream hm_stdout_data = { &hm_o_file_interface }, hm_stderr_data = { &hm_o_file_interface };
HM_IStream * hm_stdin = &hm_stdin_data;
HM_OStream * hm_stdout = &hm_stdout_data, * hm_stderr = &hm_stderr_data;

void hm_init_std_streams(void)
{
   hm_stdin_data.stream = stdin;
   hm_stdout_data.stream = stdout;
   hm_stderr_data.stream = stderr;
}


/*--- Containers ---*/

void * array_of_list_(void * list, size_t item_size, size_t offset)
{
   size_t len = list_len(list);
   hm_byte (* array)[len][item_size] = hm_malloc(1, sizeof_dims(hm_byte, [len][item_size]));
   List(hm_byte) list_alias = list;
   for (size_t value_num = 0; value_num < len; ++value_num) {
      memcpy((*array)[value_num], (hm_byte const *)list_alias + offset, item_size);
      list_alias = list_alias->next;
   }
   return array;
}

extern inline void slice_realloc_(Slice(void) * slice_addr, size_t nb_elems, size_t item_size);
extern inline void slice_assign_(Slice(void) * slice_addr, Slice(void) * other_slice, size_t item_size);

extern inline void slice_memset_(Slice(void) * slice, int val, size_t item_size);

extern inline void slice_qsort_(Slice(void) * slice, size_t item_size, int (* comparator)(void const *, void const *));
extern inline void * slice_bsearch_(void const * value, Slice(void) * slice, size_t item_size,
      int (* comparator)(void const *, void const *));


void dynarr_grow_(DynArr(void) * dynarr_addr, size_t item_size)
{
   if (dynarr_addr->len > dynarr_addr->capac) {
      dynarr_addr->capac = zmax(dynarr_addr->len, (dynarr_addr->capac + 1) * 3 / 2);
      dynarr_addr->data = hm_realloc(dynarr_addr->data, dynarr_addr->capac, item_size);
   }
}

extern inline void dynarr_shrink_(DynArr(void) * dynarr_addr, size_t item_size);

extern inline void dynarr_push_(DynArr(void) * dynarr_addr, void const * values, size_t nb_vals, size_t item_size);

void dynarr_pop_(DynArr(void) * dynarr_addr, size_t item_size)
{
   --dynarr_addr->len;
   if (dynarr_addr->len < dynarr_addr->capac / 2) {
      dynarr_addr->capac = dynarr_addr->capac * 2 / 3;
      dynarr_addr->data = hm_realloc(dynarr_addr->data, dynarr_addr->capac, item_size);
   }
}


void deque_realloc_(Deque(void) * deque_addr, size_t old_neg_capac, size_t old_pos_capac,
      size_t new_neg_capac, size_t new_pos_capac, size_t item_size)
{
   void * buf = hm_malloc(new_neg_capac + new_pos_capac, item_size);
   memcpy((hm_byte *)buf + new_neg_capac * item_size, (hm_byte *)deque_addr->buf + old_neg_capac * item_size,
      zmin(new_pos_capac, old_pos_capac) * item_size);
   hm_free(deque_addr->buf);
   deque_addr->capac = new_neg_capac + new_pos_capac;
   deque_addr->data = (hm_byte *)buf + new_neg_capac * item_size;
   deque_addr->buf = buf;
}

void deque_grow_after_(Deque(void) * deque_addr, size_t item_size)
{
   size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
      pos_capac = deque_addr->capac - neg_capac;
   if (deque_addr->len > pos_capac) {
      size_t new_pos_capac = zmax(deque_addr->len, (deque_addr->capac + 1) * 3 / 2 - neg_capac);
      deque_realloc_(deque_addr, neg_capac, pos_capac, neg_capac, new_pos_capac, item_size);
   }
}
void deque_grow_before_(Deque(void) * deque_addr, size_t item_size)
{
   if ((hm_byte *)deque_addr->data == (hm_byte *)deque_addr->buf) {
      size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
         pos_capac = deque_addr->capac - neg_capac,
         new_neg_capac = (deque_addr->capac + 1) * 3 / 2 - pos_capac;
      deque_realloc_(deque_addr, neg_capac, pos_capac, new_neg_capac, pos_capac, item_size);
   }
}

void deque_shrink_(Deque(void) * deque_addr, size_t item_size)
{
   deque_addr->capac = deque_addr->len;
   deque_addr->data = memdup(deque_addr->data, sizeof(hm_byte[deque_addr->capac][item_size]));
   hm_free(deque_addr->buf);
   deque_addr->buf = deque_addr->data;
}

extern inline void deque_push_(Deque(void) * deque_addr, void const * values, size_t nb_vals, size_t item_size);

void deque_pop_(Deque(void) * deque_addr, size_t item_size)
{
   --deque_addr->len;
   size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
      pos_capac = deque_addr->capac - neg_capac;
   if (deque_addr->len * 2 < pos_capac) {
      size_t new_neg_capac = zmin(neg_capac, deque_addr->len / 2), new_pos_capac = pos_capac * 2 / 3;
      deque_realloc_(deque_addr, neg_capac, pos_capac, new_neg_capac, new_pos_capac, item_size);
   }
}

void deque_shift_(Deque(void) * deque_addr, size_t item_size)
{
   --deque_addr->len;
   size_t neg_capac = ((hm_byte *)deque_addr->data - (hm_byte *)deque_addr->buf) / item_size,
      pos_capac = deque_addr->capac - neg_capac;
   if (deque_addr->len < neg_capac + 1) {
      size_t new_neg_capac = neg_capac / 3, new_pos_capac = zmin(pos_capac, deque_addr->len * 3 / 2);
      deque_realloc_(deque_addr, neg_capac, pos_capac, new_neg_capac, new_pos_capac, item_size);
   }
   deque_addr->data = (hm_byte *)deque_addr->data + item_size;
}

extern inline void deque_unshift_(Deque(void) * deque_addr, void const * value, size_t item_size);


void * list_of_array_(void const * array, size_t nb_elems, size_t item_size, size_t offset, size_t elem_size)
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

extern inline void * list_of_slice_(Slice(void) slice, size_t item_size, size_t offset, size_t elem_size);

extern inline void * * list_cons_(void const * item, size_t item_size, void * list_addr, size_t offset, size_t elem_size);

extern inline void * * list_decons_(void * list_addr);

void * list_cat_(void * list1_addr, void * list2)
{
   List(hm_byte) * list1 = list1_addr;
   while (*list1 != nullptr) {
      list1 = &(*list1)->next;
   }
   *list1 = (List(hm_byte))list2;
   return list1_addr;
}

void list_free(void * list)
{
   List(hm_byte) list_alias = list;
   while (list_alias != nullptr) {
      List(hm_byte) next = list_alias->next;
      hm_free(list_alias);
      list_alias = next;
   }
}

size_t list_len(void * list)
{
   size_t len = 0;
   for (List(hm_byte) list_alias = list; list_alias != nullptr; list_alias = list_alias->next) {
      ++len;
   }
   return len;
}

size_t list_len_bounded(void * list, size_t limit)
{
   List(hm_byte) list_alias = list;
   size_t len = 0;
   while (list_alias != nullptr && len < limit) {
      ++len;
      list_alias = list_alias->next;
   }
   return len;
}

void * list_rev_(void * list, size_t item_size, size_t offset, size_t elem_size)
{
   List(hm_byte) list_alias = list, result = nullptr;
   for_list_ref (hm_byte, elem, &list_alias) {
      list_cons_(elem, item_size, &result, offset, elem_size);
   }
   return result;
}


void * dict_get_(void * data, size_t nb_elems, char const * key, size_t item_size, size_t offset)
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

void dict_set_(DynArr(void) * dict, char const * key, void * value, size_t item_size, size_t offset, size_t value_size)
{
   hm_byte * elem = dict_get_(dict->data, dict->len, key, item_size, offset);
   if (elem != nullptr) {
      memcpy(elem + offset, value, value_size);
   } else {
      hm_byte item[item_size];
      memcpy(item, &key, sizeof(key));
      memcpy(item + offset, value, value_size);
      dynarr_push_(dict, item, 1, item_size);
   }
}
