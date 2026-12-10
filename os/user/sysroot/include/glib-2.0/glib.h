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
typedef guint32        GQuark;
typedef gint           GPid;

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
typedef void (*GFreeFunc)(gpointer data);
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
#ifndef CLAMP
#define CLAMP(x, low, high) (((x) > (high)) ? (high) : (((x) < (low)) ? (low) : (x)))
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
#define GINT_TO_POINTER(i) ((gpointer)(gssize)(i))
#define GPOINTER_TO_INT(p) ((gint)(gssize)(p))
#define GUINT_TO_POINTER(u) ((gpointer)(gsize)(u))
#define GPOINTER_TO_UINT(p) ((guint)(gsize)(p))

typedef gchar **GStrv;
#define g_autofree __attribute__((cleanup(g_autofree_cleanup)))
#define g_auto(Type) Type __attribute__((cleanup(g_auto_cleanup_##Type)))
#define G_DEFINE_AUTO_CLEANUP_FUNC(TypeName, func) \
    static inline void g_auto_cleanup_##TypeName(TypeName *p) \
    { if (*p != NULL) { func(*p); *p = NULL; } }
#define G_DEFINE_AUTO_CLEANUP_CLEAR_FUNC(TypeName, func) \
    static inline void g_auto_cleanup_##TypeName(TypeName *p) \
    { func(p); }
#define g_autoptr(Type) Type *__attribute__((cleanup(g_autoptr_cleanup_##Type)))

#define G_GNUC_CONST   __attribute__((const))
#define G_GNUC_PRINTF(fmt_idx, arg_idx) __attribute__((format(printf, fmt_idx, arg_idx)))
#define G_GNUC_UNUSED  __attribute__((unused))
#define G_GNUC_NULL_TERMINATED

#define G_GINT64_FORMAT  "%lld"
#define G_GUINT64_FORMAT "%llu"
#define G_GSIZE_FORMAT   "%u"
#define G_GSSIZE_FORMAT  "%d"

typedef gpointer GIConv;

#define G_LIKELY(expr)   (expr)
#define G_UNLIKELY(expr) (expr)

#define G_SEEK_SET 0
#define G_SEEK_CUR 1
#define G_SEEK_END 2

#define G_USEC_PER_SEC 1000000

#define G_FILE_TEST_IS_REGULAR    1
#define G_FILE_TEST_IS_DIR        2
#define G_FILE_TEST_IS_EXECUTABLE 4
#define G_FILE_TEST_EXISTS        8

typedef gpointer (*GThreadFunc)(gpointer data);
typedef struct _GOnce {
    volatile gint status;
    gpointer retval;
} GOnce;
#define G_ONCE_INIT { 0, NULL }
gpointer g_once(GOnce *once, GThreadFunc func, gpointer arg);

void g_warning(const gchar *format, ...);
void g_debug(const gchar *format, ...);
void g_print(const gchar *format, ...);

#define g_alloca(size) __builtin_alloca(size)

#define G_SPAWN_LEAVE_DESCRIPTORS_OPEN  (1 << 0)
#define G_SPAWN_DO_NOT_REAP_CHILD       (1 << 1)
#define G_SPAWN_SEARCH_PATH            (1 << 2)
#define G_SPAWN_STDOUT_TO_DEV_NULL      (1 << 3)
#define G_SPAWN_STDERR_TO_DEV_NULL      (1 << 4)
#define G_SPAWN_CHILD_INHERITS_STDIN    (1 << 5)
#define G_SPAWN_FILE_AND_ARGV_ZERO      (1 << 6)
#define G_SPAWN_SEARCH_PATH_FROM_ENVP   (1 << 7)

guint g_child_watch_add(GPid pid, void (*function)(GPid pid, gint status, gpointer data), gpointer data);
gchar **g_listenv(void);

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
typedef gboolean (*GHRFunc)(gpointer key, gpointer value, gpointer user_data);
guint g_hash_table_foreach_remove(GHashTable *hash_table, GHRFunc func, gpointer user_data);

typedef struct _GHashTableIter {
    GHashTable *table;
    guint bucket;
    struct g_hash_node *node;
} GHashTableIter;

void g_hash_table_iter_init(GHashTableIter *iter, GHashTable *hash_table);
gboolean g_hash_table_iter_next(GHashTableIter *iter, gpointer *key, gpointer *value);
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
G_DEFINE_AUTO_CLEANUP_FUNC(GStrv, g_strfreev)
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

typedef struct _GTimeVal {
    glong tv_sec;
    glong tv_usec;
} GTimeVal;

#define GLIB_CHECK_VERSION(major, minor, micro) \
    ((major) < 2 || ((major) == 2 && (minor) <= 74))

gboolean g_source_remove(guint tag);
guint g_timeout_add_full(gint priority, guint interval, GSourceFunc function,
                         gpointer data, GDestroyNotify notify);
guint g_timeout_add_seconds(guint interval, GSourceFunc function, gpointer data);

typedef struct _GSource GSource;
GSource *g_timeout_source_new(guint interval);
void g_source_set_callback(GSource *source, GSourceFunc func, gpointer data, GDestroyNotify notify);
guint g_source_attach(GSource *source, GMainContext *context);
void g_source_unref(GSource *source);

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

#define G_LOCK_DEFINE(name)        GMutex g__lock_##name = { 0 }
#define G_LOCK_DEFINE_STATIC(name) static GMutex g__lock_##name = { 0 }
#define G_LOCK(name)              g_mutex_lock(&g__lock_##name)
#define G_UNLOCK(name)            g_mutex_unlock(&g__lock_##name)
#define G_LOCK_NAME(name)         g__lock_##name

gdouble g_strtod(const gchar *nptr, gchar **endptr);

/* ---- GKeyFile ---- */

typedef struct _GKeyFile GKeyFile;

GKeyFile *g_key_file_new(void);
void g_key_file_free(GKeyFile *key_file);
gboolean g_key_file_load_from_file(GKeyFile *key_file, const gchar *file, gint flags, GError **error);
gboolean g_key_file_has_group(GKeyFile *key_file, const gchar *group_name);
gboolean g_key_file_has_key(GKeyFile *key_file, const gchar *group_name, const gchar *key, GError **error);
gchar *g_key_file_get_string(GKeyFile *key_file, const gchar *group_name, const gchar *key, GError **error);
gchar *g_key_file_get_value(GKeyFile *key_file, const gchar *group_name, const gchar *key, GError **error);
gchar **g_key_file_get_string_list(GKeyFile *key_file, const gchar *group_name, const gchar *key, gsize *length, GError **error);
gchar **g_key_file_get_groups(GKeyFile *key_file, gsize *length);
gchar **g_key_file_get_keys(GKeyFile *key_file, const gchar *group_name, gsize *length, GError **error);
void g_key_file_set_string(GKeyFile *key_file, const gchar *group_name, const gchar *key, const gchar *string);
void g_key_file_set_string_list(GKeyFile *key_file, const gchar *group_name, const gchar *key, const gchar *const list[], gsize length);
#define G_KEY_FILE_NONE 0

/* ---- GDir ---- */

typedef struct _GDir GDir;

GDir *g_dir_open(const gchar *path, guint flags, GError **error);
const gchar *g_dir_read_name(GDir *dir);
void g_dir_close(GDir *dir);

/* ---- GChecksum ---- */

typedef struct _GChecksum GChecksum;

#define G_CHECKSUM_MD5    0
#define G_CHECKSUM_SHA1   1
#define G_CHECKSUM_SHA256 2

GChecksum *g_checksum_new(gint checksum_type);
void g_checksum_update(GChecksum *checksum, const guchar *data, gssize length);
const gchar *g_checksum_get_string(GChecksum *checksum);
void g_checksum_get_digest(GChecksum *checksum, guint8 *buffer, gsize *digest_len);
void g_checksum_free(GChecksum *checksum);
gchar *g_compute_checksum_for_data(gint checksum_type, const guchar *data, gsize length);

/* ---- regex ---- */

typedef struct _GRegex GRegex;
typedef struct _GMatchInfo GMatchInfo;

GRegex *g_regex_new(const gchar *pattern, guint compile_options, guint match_options, GError **error);
void g_regex_unref(GRegex *regex);
gboolean g_regex_match(GRegex *regex, const gchar *string, guint match_options, GMatchInfo **match_info);
gboolean g_match_info_matches(const GMatchInfo *match_info);
gboolean g_match_info_is_partial_match(const GMatchInfo *match_info);
gchar *g_match_info_fetch_named(const GMatchInfo *match_info, const gchar *name);
void g_match_info_free(GMatchInfo *match_info);

/* ---- markup ---- */

typedef struct _GMarkupParseContext GMarkupParseContext;

typedef enum {
    G_MARKUP_ERROR_INVALID_CONTENT = 0,
    G_MARKUP_ERROR_PARSE,
    G_MARKUP_ERROR_UNKNOWN_ELEMENT,
    G_MARKUP_ERROR_UNKNOWN_ATTRIBUTE,
    G_MARKUP_ERROR_MISSING_ATTRIBUTE
} GMarkupError;

#define G_MARKUP_ERROR g_markup_error_quark()
GQuark g_markup_error_quark(void);

typedef struct _GMarkupParser {
    void (*start_element)(GMarkupParseContext *context, const gchar *element_name,
                          const gchar **attribute_names, const gchar **attribute_values,
                          gpointer user_data, GError **error);
    void (*end_element)(GMarkupParseContext *context, const gchar *element_name,
                        gpointer user_data, GError **error);
    void (*text)(GMarkupParseContext *context, const gchar *text, gsize text_len,
                 gpointer user_data, GError **error);
    void (*passthrough)(GMarkupParseContext *context, const gchar *passthrough_text,
                        gsize text_len, gpointer user_data, GError **error);
    void (*error)(GMarkupParseContext *context, GError *error, gpointer user_data);
} GMarkupParser;

GMarkupParseContext *g_markup_parse_context_new(const GMarkupParser *parser, guint flags,
                                                gpointer user_data,
                                                GDestroyNotify user_data_dnotify);
gboolean g_markup_parse_context_parse(GMarkupParseContext *context, const gchar *text,
                                     gssize text_len, GError **error);
gboolean g_markup_parse_context_end_parse(GMarkupParseContext *context, GError **error);
void g_markup_parse_context_free(GMarkupParseContext *context);
G_DEFINE_AUTOPTR_CLEANUP_FUNC(GMarkupParseContext, g_markup_parse_context_free)

#endif
