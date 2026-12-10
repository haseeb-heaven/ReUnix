/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GLIB_H
#define _TRUEUNIX_GLIB_H

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

typedef int            gboolean;
typedef char           gchar;
typedef unsigned char  guchar;
typedef int            gint;
typedef unsigned int   guint;
typedef int32_t        gint32;
typedef uint32_t       guint32;
typedef size_t         gsize;
typedef int32_t        gssize;
typedef void          *gpointer;
typedef const void    *gconstpointer;
typedef uint32_t       gunichar;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef struct _GList GList;
struct _GList {
    gpointer data;
    GList *next;
    GList *prev;
};

typedef struct _GString {
    gchar *str;
    gsize len;
    gsize allocated_len;
} GString;

typedef struct _GError {
    guint32 domain;
    gint code;
    gchar *message;
} GError;

typedef struct _GMainContext GMainContext;
typedef struct _GMainLoop GMainLoop;
typedef gboolean (*GSourceFunc)(gpointer user_data);

gpointer g_malloc(gsize n_bytes);
gpointer g_malloc0(gsize n_bytes);
gpointer g_realloc(gpointer mem, gsize n_bytes);
void g_free(gpointer mem);

gchar *g_strdup(const gchar *str);
gchar *g_strndup(const gchar *str, gsize n);

GString *g_string_new(const gchar *init);
GString *g_string_sized_new(gsize dfl_size);
GString *g_string_append(GString *string, const gchar *val);
GString *g_string_append_c(GString *string, gchar c);
GString *g_string_append_len(GString *string, const gchar *val, gssize len);
GString *g_string_append_printf(GString *string, const gchar *format, ...);
GString *g_string_assign(GString *string, const gchar *rval);
gchar *g_string_free(GString *string, gboolean free_segment);

GList *g_list_append(GList *list, gpointer data);
guint g_list_length(GList *list);
void g_list_free(GList *list);

GError *g_error_new_literal(guint32 domain, gint code, const gchar *message);
void g_error_free(GError *error);

GMainContext *g_main_context_default(void);
GMainLoop *g_main_loop_new(GMainContext *context, gboolean is_running);
void g_main_loop_run(GMainLoop *loop);
void g_main_loop_quit(GMainLoop *loop);
void g_main_loop_unref(GMainLoop *loop);

guint g_timeout_add(guint interval_ms, GSourceFunc function, gpointer data);
guint g_idle_add(GSourceFunc function, gpointer data);

/* ---- extended True Unix GLib subset ---- */

#ifdef __cplusplus
#define G_BEGIN_DECLS extern "C" {
#define G_END_DECLS }
#else
#define G_BEGIN_DECLS
#define G_END_DECLS
#endif

typedef long           glong;
typedef unsigned long  gulong;
typedef short          gshort;
typedef unsigned short gushort;
typedef double         gdouble;
typedef float          gfloat;
typedef int8_t         gint8;
typedef uint8_t        guint8;
typedef int16_t        gint16;
typedef uint16_t       guint16;
typedef int64_t        gint64;
typedef uint64_t       guint64;

typedef void (*GDestroyNotify)(gpointer data);
typedef void (*GFunc)(gpointer data, gpointer user_data);
typedef void (*GHFunc)(gpointer key, gpointer value, gpointer user_data);
typedef guint (*GHashFunc)(gconstpointer key);
typedef gboolean (*GEqualFunc)(gconstpointer a, gconstpointer b);
typedef gint (*GCompareFunc)(gconstpointer a, gconstpointer b);
typedef gint (*GCompareDataFunc)(gconstpointer a, gconstpointer b, gpointer user_data);

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef G_N_ELEMENTS
#define G_N_ELEMENTS(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

#define g_new(struct_type, n_structs) \
    ((struct_type *)g_malloc(sizeof(struct_type) * (gsize)(n_structs)))
#define g_new0(struct_type, n_structs) \
    ((struct_type *)g_malloc0(sizeof(struct_type) * (gsize)(n_structs)))
#define g_renew(struct_type, mem, n_structs) \
    ((struct_type *)g_realloc((mem), sizeof(struct_type) * (gsize)(n_structs)))
#define g_assert(expr) do { if (!(expr)) g_assertion_failed(#expr); } while (0)
#define g_assert_not_reached() g_assertion_failed("reached unreachable code")
#define g_return_if_fail(expr) do { if (!(expr)) return; } while (0)
#define g_return_val_if_fail(expr, val) do { if (!(expr)) return (val); } while (0)
#define g_clear_pointer(pp, destroy) \
    do { if (*(pp) != NULL) { destroy(*(pp)); *(pp) = NULL; } } while (0)
#define g_clear_object(pp) g_clear_pointer((pp), g_object_unref)
#define g_steal_pointer(pp) ((pp) ? (*(pp) = NULL, *(pp)) : NULL)
#define g_autofree __attribute__((cleanup(g_autofree_cleanup)))
#define g_autoptr(Type) Type *__attribute__((cleanup(g_autoptr_cleanup_##Type)))

void g_assertion_failed(const gchar *expr);
void g_autofree_cleanup(gchar **p);
#define G_DEFINE_AUTOPTR_CLEANUP_FUNC(TypeName, func) \
    static inline void g_autoptr_cleanup_##TypeName(TypeName **p) \
    { if (*p != NULL) { func(*p); *p = NULL; } }

G_DEFINE_AUTOPTR_CLEANUP_FUNC(GError, g_error_free)

/* ---- GList / GSList ---- */

GList *g_list_prepend(GList *list, gpointer data);
GList *g_list_last(GList *list);
GList *g_list_copy(GList *list);
GList *g_list_reverse(GList *list);
GList *g_list_remove(GList *list, gconstpointer data);
GList *g_list_delete_link(GList *list, GList *link_);
GList *g_list_find_custom(GList *list, gconstpointer data, GCompareFunc func);
void g_list_free_full(GList *list, GDestroyNotify free_func);
#define g_list_next(list) ((list) ? (list)->next : NULL)

typedef struct _GSList GSList;
struct _GSList {
    gpointer data;
    GSList *next;
};
GSList *g_slist_append(GSList *list, gpointer data);
GSList *g_slist_prepend(GSList *list, gpointer data);
GSList *g_slist_reverse(GSList *list);
GSList *g_slist_remove(GSList *list, gconstpointer data);
guint g_slist_length(GSList *list);
void g_slist_free(GSList *list);
void g_slist_free_full(GSList *list, GDestroyNotify free_func);

/* ---- GPtrArray ---- */

typedef struct _GPtrArray {
    gpointer *pdata;
    guint len;
    guint capacity;
    GDestroyNotify element_free_func;
} GPtrArray;

GPtrArray *g_ptr_array_new(void);
GPtrArray *g_ptr_array_new_with_free_func(GDestroyNotify element_free_func);
void g_ptr_array_add(GPtrArray *array, gpointer data);
gboolean g_ptr_array_remove(GPtrArray *array, gpointer data);
gpointer g_ptr_array_free(GPtrArray *array, gboolean free_seg);

/* ---- GArray ---- */

typedef struct _GArray {
    gchar *data;
    guint len;
    guint elem_size;
} GArray;

GArray *g_array_new(gboolean zero_terminated, gboolean clear, guint element_size);
GArray *g_array_append_vals(GArray *array, gconstpointer data, guint len);
GArray *g_array_set_size(GArray *array, guint length);
gchar *g_array_free(GArray *array, gboolean free_segment);
#define g_array_append_val(a, v) g_array_append_vals((a), &(v), 1)
#define g_array_index(a, t, i) (((t *)((a)->data))[(i)])

/* ---- GQueue ---- */

typedef struct _GQueue {
    GList *head;
    GList *tail;
    guint length;
} GQueue;

GQueue *g_queue_new(void);
void g_queue_push_tail(GQueue *queue, gpointer data);
gpointer g_queue_pop_tail(GQueue *queue);
gpointer g_queue_peek_nth(GQueue *queue, guint n);
guint g_queue_get_length(GQueue *queue);
void g_queue_free(GQueue *queue);
void g_queue_free_full(GQueue *queue, GDestroyNotify free_func);

/* ---- GHashTable ---- */

typedef struct _GHashTable GHashTable;

GHashTable *g_hash_table_new(GHashFunc hash_func, GEqualFunc key_equal_func);
GHashTable *g_hash_table_new_full(GHashFunc hash_func, GEqualFunc key_equal_func,
                                  GDestroyNotify key_destroy_func,
                                  GDestroyNotify value_destroy_func);
gpointer g_hash_table_lookup(GHashTable *hash_table, gconstpointer key);
gboolean g_hash_table_contains(GHashTable *hash_table, gconstpointer key);
void g_hash_table_insert(GHashTable *hash_table, gpointer key, gpointer value);
void g_hash_table_replace(GHashTable *hash_table, gpointer key, gpointer value);
gboolean g_hash_table_remove(GHashTable *hash_table, gconstpointer key);
void g_hash_table_foreach(GHashTable *hash_table, GHFunc func, gpointer user_data);
GList *g_hash_table_get_keys(GHashTable *hash_table);
void g_hash_table_destroy(GHashTable *hash_table);
guint g_str_hash(gconstpointer v);
gboolean g_str_equal(gconstpointer v1, gconstpointer v2);
guint g_direct_hash(gconstpointer v);
gboolean g_direct_equal(gconstpointer v1, gconstpointer v2);

/* ---- GVariant ---- */

typedef struct _GVariant GVariant;

GVariant *g_variant_new_string(const gchar *string);
GVariant *g_variant_new_int32(gint32 value);
GVariant *g_variant_new_uint32(guint32 value);
GVariant *g_variant_new_boolean(gboolean value);
GVariant *g_variant_ref(GVariant *value);
void g_variant_unref(GVariant *value);
const gchar *g_variant_get_type_string(GVariant *value);
const gchar *g_variant_get_string(GVariant *value, gsize *length);
gchar *g_variant_dup_string(GVariant *value, gsize *length);
gint32 g_variant_get_int32(GVariant *value);
guint32 g_variant_get_uint32(GVariant *value);
gboolean g_variant_get_boolean(GVariant *value);

/* ---- string utilities ---- */

gsize g_strlcpy(gchar *dest, const gchar *src, gsize dest_size);
gsize g_strlcat(gchar *dest, const gchar *src, gsize dest_size);
gchar *g_strdup_printf(const gchar *format, ...);
gchar *g_strdup_vprintf(const gchar *format, va_list args);
gchar *g_strconcat(const gchar *string1, ...);
gchar *g_strjoin(const gchar *separator, ...);
gchar *g_strjoinv(const gchar *separator, gchar **str_array);
gchar **g_strsplit(const gchar *string, const gchar *delimiter, gint max_tokens);
void g_strfreev(gchar **str_array);
guint g_strv_length(gchar **str_array);
gint g_strcmp0(const gchar *str1, const gchar *str2);
gboolean g_str_has_prefix(const gchar *str, const gchar *prefix);
gboolean g_str_has_suffix(const gchar *str, const gchar *suffix);
gchar *g_strstrip(gchar *string);
gchar *g_strchomp(gchar *string);
gint g_ascii_isdigit(gchar c);
gint g_ascii_isalnum(gchar c);
gint g_ascii_islower(gchar c);
gint g_ascii_isspace(gchar c);
gint g_ascii_tolower(gchar c);
gint g_ascii_toupper(gchar c);
gint g_ascii_strcasecmp(const gchar *s1, const gchar *s2);
gint g_ascii_strncasecmp(const gchar *s1, const gchar *s2, gsize n);
gint64 g_ascii_strtoll(const gchar *nptr, gchar **endptr, guint base);
gdouble g_ascii_strtod(const gchar *nptr, gchar **endptr);
gint g_snprintf(gchar *string, gulong n, const gchar *format, ...);
gint g_vsnprintf(gchar *string, gulong n, const gchar *format, va_list args);

/* ---- paths / environment / time ---- */

gchar *g_build_filename(const gchar *first_element, ...);
gchar *g_path_get_basename(const gchar *file_name);
gchar *g_path_get_dirname(const gchar *file_name);
gboolean g_path_is_absolute(const gchar *file_name);
const gchar *g_getenv(const gchar *variable);
const gchar *g_get_home_dir(void);
const gchar *g_get_user_cache_dir(void);
const gchar *g_get_user_config_dir(void);
const gchar *g_get_user_data_dir(void);
const gchar *g_get_user_runtime_dir(void);
const gchar *const *g_get_system_data_dirs(void);
const gchar *const *g_get_language_names(void);
const gchar *g_get_application_name(void);
void g_set_application_name(const gchar *name);
const gchar *g_get_prgname(void);
void g_get_current_time(void *timeval);
gint64 g_get_real_time(void);

/* ---- memory / misc ---- */

gpointer g_memdup(gconstpointer mem, guint byte_size);
gpointer g_memdup2(gconstpointer mem, gsize byte_size);
gpointer g_realloc_n(gpointer mem, gsize n_blocks, gsize n_block_bytes);
gpointer g_slice_alloc(gsize block_size);
gpointer g_slice_alloc0(gsize block_size);
void g_slice_free1(gsize block_size, gpointer mem_ptr);
#define g_slice_new0(type) ((type *)g_slice_alloc0(sizeof(type)))
#define g_slice_free(type, mem) g_slice_free1(sizeof(type), (mem))
guint g_random_int_range(guint begin, guint end);
const gchar *g_intern_static_string(const gchar *string);
guint32 g_quark_from_static_string(const gchar *string);
gboolean g_once(gboolean *already_called, gpointer data);
#define g_atomic_int_inc(atomic) (++(*(atomic)))
#define g_atomic_int_dec_and_test(atomic) (--(*(atomic)) == 0)

/* ---- errors ---- */

void g_set_error(GError **err, guint32 domain, gint code, const gchar *format, ...);
void g_set_error_literal(GError **err, guint32 domain, gint code, const gchar *message);
gboolean g_error_matches(const GError *error, guint32 domain, gint code);
void g_propagate_error(GError **dest, GError *src);

/* ---- utf8 / charset ---- */

gboolean g_utf8_validate(const gchar *str, gssize max_len, const gchar **end);
gunichar g_utf8_get_char(const gchar *p);
gchar *g_utf8_offset_to_pointer(const gchar *str, glong offset);
gint g_unichar_to_utf8(gunichar c, gchar *outbuf);
gunichar g_unichar_totitle(gunichar c);
gchar *g_convert(const gchar *str, gssize len, const gchar *to_codeset,
                 const gchar *from_codeset, gsize *bytes_read, gsize *bytes_written,
                 GError **error);
void *g_iconv_open(const gchar *to_codeset, const gchar *from_codeset);
gsize g_iconv(void *converter, gchar **inbuf, gsize *inbytes_left,
              gchar **outbuf, gsize *outbytes_left);
gint g_iconv_close(void *converter);
gchar *g_filename_from_utf8(const gchar *utf8string, gssize len, gsize *bytes_read,
                           gsize *bytes_written, GError **error);
gchar *g_filename_to_uri(const gchar *filename, const gchar *hostname, GError **error);
gchar *g_filename_from_uri(const gchar *uri, gchar **hostname, GError **error);
gchar **g_uri_list_extract_uris(const gchar *uri_list);

/* ---- shell / spawn / file ---- */

gboolean g_shell_parse_argv(const gchar *command_line, gint *argcp, gchar ***argvp, GError **error);
gboolean g_spawn_command_line_async(const gchar *command_line, GError **error);
gboolean g_spawn_async(const gchar *working_directory, gchar **argv, gchar **envp,
                       gint flags, void *child_setup, gpointer user_data,
                       gint *child_pid, GError **error);
gboolean g_spawn_sync(const gchar *working_directory, gchar **argv, gchar **envp,
                      gint flags, void *child_setup, gpointer user_data,
                      gchar **standard_output, gchar **standard_error,
                      gint *wait_status, GError **error);
gboolean g_file_get_contents(const gchar *filename, gchar **contents,
                             gsize *length, GError **error);
gboolean g_file_set_contents(const gchar *filename, const gchar *contents,
                             gssize length, GError **error);
gboolean g_file_test(const gchar *filename, gint test);
gchar *g_find_program_in_path(const gchar *program);
gint g_mkstemp(gchar *tmpl);
gint g_mkdir_with_parents(const gchar *pathname, gint mode);

/* ---- mutex (single-threaded True Unix subset) ---- */

typedef struct { int locked; } GMutex;
void g_mutex_init(GMutex *mutex);
void g_mutex_clear(GMutex *mutex);
void g_mutex_lock(GMutex *mutex);
void g_mutex_unlock(GMutex *mutex);

#endif
