/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GLIB_OBJECT_H
#define _TRUEUNIX_GLIB_OBJECT_H

#include <glib.h>

G_BEGIN_DECLS

typedef gsize GType;
typedef struct _GClosure GClosure;
typedef void (*GClosureNotify)(gpointer data, GClosure *closure);

#define G_TYPE_NONE     ((GType)0)
#define G_TYPE_OBJECT   ((GType)1)
#define G_TYPE_INT      ((GType)2)
#define G_TYPE_UINT     ((GType)3)
#define G_TYPE_BOOLEAN  ((GType)4)
#define G_TYPE_STRING   ((GType)5)
#define G_TYPE_POINTER  ((GType)6)
#define G_TYPE_BOXED    ((GType)7)
#define G_TYPE_DOUBLE   ((GType)8)
#define G_TYPE_ENUM     ((GType)9)

typedef struct _GObject      GObject;
typedef struct _GObjectClass GObjectClass;
typedef struct _GValue       GValue;
typedef struct _GParamSpec   GParamSpec;
struct _GObjectConstructParam;

struct _GObject {
    GType g_type;
    guint ref_count;
};

struct _GParamSpec {
    const gchar *name;
    GType value_type;
    guint flags;
    union {
        const gchar *s;
        gint i;
        guint u;
        gboolean b;
        gpointer p;
    } dflt;
};

struct _GObjectClass {
    GType g_type;
    GObject *(*constructor)(GType type, guint n_params, struct _GObjectConstructParam *params);
    void (*finalize)(GObject *object);
    void (*dispose)(GObject *object);
    GParamSpec **properties;
    guint n_properties;
    void (*set_property)(GObject *object, guint property_id, const GValue *value, GParamSpec *pspec);
    void (*get_property)(GObject *object, guint property_id, GValue *value, GParamSpec *pspec);
};

typedef struct _GObjectConstructParam {
    GParamSpec *pspec;
    GValue *value;
} GObjectConstructParam;

struct _GValue {
    GType g_type;
    union {
        gint v_int;
        guint v_uint;
        gboolean v_bool;
        gdouble v_double;
        gpointer v_pointer;
    } data;
};

typedef struct _GTypeInfo {
    gsize instance_size;
    gsize class_size;
    gsize private_size;
    void (*class_init)(gpointer klass);
    void (*instance_init)(gpointer instance);
} GTypeInfo;

typedef struct _GTypeInterface {
    GType g_type;
    GType g_instance_type;
} GTypeInterface;

/* object identity */
GType g_object_get_type(void);
#define G_OBJECT(o)          ((GObject *)(o))
#define G_OBJECT_CLASS(k)    ((GObjectClass *)(k))
#define G_IS_OBJECT(o)       ((o) != NULL && G_OBJECT(o)->g_type != G_TYPE_NONE)
#define G_TYPE_CHECK_INSTANCE_CAST(o, t, T)    ((T *)(o))
#define G_TYPE_CHECK_CLASS_CAST(k, t, T)       ((T *)(k))
#define G_TYPE_INSTANCE_CHECK_TYPE(o, t)       ((o) != NULL && G_OBJECT(o)->g_type == (t))
#define G_TYPE_CLASS_CHECK_CLASS_TYPE(k, t)    ((k) != NULL && G_OBJECT_CLASS(k)->g_type == (t))
#define G_TYPE_CHECK_INSTANCE_TYPE(o, t)       ((o) != NULL)
#define G_TYPE_CHECK_CLASS_TYPE(k, t)          ((k) != NULL)
#define G_TYPE_FROM_INSTANCE(o) G_OBJECT(o)->g_type
#define G_TYPE_FROM_CLASS(k)   G_OBJECT_CLASS(k)->g_type
#define G_OBJECT_CLASS_TYPE(k) (G_OBJECT_CLASS(k)->g_type)
#define G_OBJECT_GET_CLASS(o)  g_type_class_ref(G_TYPE_FROM_INSTANCE(o))
#define G_OBJECT_WARN_INVALID_PROPERTY_ID(object, property_id, pspec) \
    do { (void)(object); (void)(property_id); (void)(pspec); } while (0)

#define G_MAXINT  2147483647
#define G_MININT  (-2147483647 - 1)
#define G_MAXUINT 4294967295U
#define G_MAXLONG 2147483647L
#define G_MINLONG (-2147483647L - 1)

#define G_PARAM_READABLE       1U
#define G_PARAM_WRITABLE       2U
#define G_PARAM_READWRITE      (G_PARAM_READABLE | G_PARAM_WRITABLE)
#define G_PARAM_CONSTRUCT      4U
#define G_PARAM_CONSTRUCT_ONLY 8U
#define G_PARAM_LAX_VALIDATION 16U
#define G_PARAM_DEPRECATED     32U
#define G_PARAM_STATIC_STRINGS 16U
#define G_PARAM_STATIC_NAME    G_PARAM_STATIC_STRINGS
#define G_PARAM_STATIC_NICK    G_PARAM_STATIC_STRINGS
#define G_PARAM_STATIC_BLURB   G_PARAM_STATIC_STRINGS

void g_cclosure_marshal_VOID__OBJECT(void);
void g_cclosure_marshal_VOID__VOID(void);

#define G_DECLARE_FINAL_TYPE(ModuleObjName, module_obj_name, MODULE, OBJ_NAME, ParentName) \
    typedef struct _##ModuleObjName ModuleObjName; \
    typedef struct _##ModuleObjName##Class ModuleObjName##Class; \
    typedef struct _##ModuleObjName##Private ModuleObjName##Private; \
    GType module_obj_name##_get_type(void); \
    static inline ModuleObjName *MODULE##_##OBJ_NAME(gpointer ptr) \
    { return ((ModuleObjName *)(ptr)); } \
    static inline gboolean MODULE##_IS_##OBJ_NAME(gpointer ptr) \
    { return ptr != NULL; } \
    G_DEFINE_AUTOPTR_CLEANUP_FUNC(ModuleObjName, g_object_unref)

#define G_DECLARE_DERIVABLE_TYPE(ModuleObjName, module_obj_name, MODULE, OBJ_NAME, ParentName) \
    G_DECLARE_FINAL_TYPE(ModuleObjName, module_obj_name, MODULE, OBJ_NAME, ParentName)

gpointer g_object_ref(gpointer object);
void g_object_unref(gpointer object);
gpointer g_object_new(GType type, const gchar *first_property_name, ...);
gpointer g_object_new_valist(GType type, const gchar *first_property_name, va_list var_args);
void g_object_get(gpointer object, const gchar *first_property_name, ...);
void g_object_set(gpointer object, const gchar *first_property_name, ...);
void g_object_notify(GObject *object, const gchar *property_name);
void g_object_freeze_notify(GObject *object);
void g_object_thaw_notify(GObject *object);
gpointer g_object_get_data(GObject *object, const gchar *key);
void g_object_set_data(GObject *object, const gchar *key, gpointer data);
void g_object_set_data_full(GObject *object, const gchar *key, gpointer data,
                            GDestroyNotify destroy);

/* type registration */
GType g_type_register_static(GType parent_type, const gchar *type_name,
                             const GTypeInfo *info, guint flags);
gpointer g_type_class_ref(GType type);
gpointer g_type_class_peek_parent(gpointer klass);
gboolean g_type_is_a(GType type, GType is_a_type);

/* properties */
GParamSpec *g_param_spec_string(const gchar *name, const gchar *nick,
                                const gchar *blurb, const gchar *default_value,
                                guint flags);
GParamSpec *g_param_spec_int(const gchar *name, const gchar *nick,
                             const gchar *blurb, gint min, gint max,
                             gint default_value, guint flags);
GParamSpec *g_param_spec_uint(const gchar *name, const gchar *nick,
                              const gchar *blurb, guint min, guint max,
                              guint default_value, guint flags);
GParamSpec *g_param_spec_boolean(const gchar *name, const gchar *nick,
                                 const gchar *blurb, gboolean default_value,
                                 guint flags);
GParamSpec *g_param_spec_object(const gchar *name, const gchar *nick,
                                const gchar *blurb, GType object_type,
                                guint flags);
GParamSpec *g_param_spec_boxed(const gchar *name, const gchar *nick,
                               const gchar *blurb, GType boxed_type,
                               guint flags);
void g_object_class_install_property(GObjectClass *oclass, guint property_id,
                                     GParamSpec *pspec);

#define G_PARAM_READABLE  1U
#define G_PARAM_WRITABLE  2U

/* values */
GValue *g_value_init(GValue *value, GType g_type);
void g_value_unset(GValue *value);
void g_value_set_string(GValue *value, const gchar *v);
void g_value_set_int(GValue *value, gint v);
void g_value_set_uint(GValue *value, guint v);
void g_value_set_boolean(GValue *value, gboolean v);
void g_value_set_object(GValue *value, gpointer v);
void g_value_set_boxed(GValue *value, gpointer v);
const gchar *g_value_get_string(const GValue *value);
gint g_value_get_int(const GValue *value);
guint g_value_get_uint(const GValue *value);
gboolean g_value_get_boolean(const GValue *value);
gpointer g_value_get_object(const GValue *value);
gpointer g_value_get_boxed(const GValue *value);
gpointer g_value_dup_object(const GValue *value);

/* signals */
typedef void (*GCallback)(void);
#define G_CALLBACK(f) ((GCallback)(f))
#define G_SIGNAL_RUN_FIRST 1U
#define G_SIGNAL_RUN_LAST  2U
#define G_SIGNAL_NO_RECURSE 4U
#define G_SIGNAL_NO_HOOKS   8U
#define G_SIGNAL_ACTION     16U
#define G_STRUCT_OFFSET(struct_type, member) ((gsize)__builtin_offsetof(struct_type, member))
guint g_signal_new(const gchar *signal_name, GType itype, guint signal_flags,
                   guint class_offset, gpointer accumulator, gpointer accu_data,
                   gpointer c_marshaller, GType return_type, guint n_params, ...);
gulong g_signal_connect(gpointer instance, const gchar *detailed_signal,
                       GCallback c_handler, gpointer data);
gulong g_signal_connect_data(gpointer instance, const gchar *detailed_signal,
                            GCallback c_handler, gpointer data,
                            GClosureNotify destroy_data, guint connect_flags);
void g_signal_emit(gpointer instance, guint signal_id, guint detail, ...);
void g_signal_emit_by_name(gpointer instance, const gchar *detailed_signal, ...);
void g_signal_handlers_disconnect_by_func(gpointer instance, gpointer func, gpointer data);
void g_signal_handlers_disconnect_by_data(gpointer instance, gpointer data);
void g_signal_handler_disconnect(gpointer instance, gulong handler_id);
void g_signal_handlers_disconnect_all(gpointer instance);

/* type definition macros */
GType g_boxed_type_register_static(const gchar *name, gpointer boxed_copy, gpointer boxed_free);

#define G_DEFINE_TYPE(TN, t_n, T_PN) \
    static gpointer t_n##_parent_class = NULL; \
    static void t_n##_init(TN *self); \
    static void t_n##_class_init(TN##Class *klass); \
    static void t_n##_instance_init_wrapper(gpointer self) { t_n##_init((TN *)self); } \
    static void t_n##_class_init_wrapper(gpointer klass) { \
        t_n##_parent_class = g_type_class_ref(T_PN); \
        t_n##_class_init((TN##Class *)klass); \
    } \
    GType t_n##_get_type(void) { \
        static GType type = 0; \
        if (type == 0) { \
            static const GTypeInfo info = { \
                sizeof(TN), sizeof(TN##Class), 0, \
                t_n##_class_init_wrapper, t_n##_instance_init_wrapper \
            }; \
            type = g_type_register_static(T_PN, #TN, &info, 0); \
        } \
        return type; \
    }

#define G_DEFINE_TYPE_WITH_PRIVATE(TN, t_n, T_PN) \
    static gpointer t_n##_parent_class = NULL; \
    static void t_n##_init(TN *self); \
    static void t_n##_class_init(TN##Class *klass); \
    static TN##Private *t_n##_get_instance_private(TN *self) { \
        return (TN##Private *)((gchar *)self + sizeof(TN)); \
    } \
    static void t_n##_instance_init_wrapper(gpointer self) { t_n##_init((TN *)self); } \
    static void t_n##_class_init_wrapper(gpointer klass) { \
        t_n##_parent_class = g_type_class_ref(T_PN); \
        t_n##_class_init((TN##Class *)klass); \
    } \
    GType t_n##_get_type(void) { \
        static GType type = 0; \
        if (type == 0) { \
            static const GTypeInfo info = { \
                sizeof(TN), sizeof(TN##Class), sizeof(TN##Private), \
                t_n##_class_init_wrapper, t_n##_instance_init_wrapper \
            }; \
            type = g_type_register_static(T_PN, #TN, &info, 0); \
        } \
        return type; \
    }

#define G_DEFINE_TYPE_WITH_CODE(TN, t_n, T_PN, ...) \
    static gpointer t_n##_parent_class = NULL; \
    static void t_n##_init(TN *self); \
    static void t_n##_class_init(TN##Class *klass); \
    static void t_n##_instance_init_wrapper(gpointer self) { t_n##_init((TN *)self); } \
    static void t_n##_class_init_wrapper(gpointer klass) { \
        t_n##_parent_class = g_type_class_ref(T_PN); \
        t_n##_class_init((TN##Class *)klass); \
    } \
    static inline gpointer t_n##_get_instance_private(TN *self) \
    { \
        gpointer priv = g_object_get_data((GObject *)self, "priv-" #TN); \
        if (priv == NULL) { \
            priv = g_malloc0(512); \
            g_object_set_data((GObject *)self, "priv-" #TN, priv); \
        } \
        return priv; \
    } \
    GType t_n##_get_type(void) { \
        static GType type = 0; \
        if (type == 0) { \
            static const GTypeInfo info = { \
                sizeof(TN), sizeof(TN##Class), 0, \
                t_n##_class_init_wrapper, t_n##_instance_init_wrapper \
            }; \
            type = g_type_register_static(T_PN, #TN, &info, 0); \
        } \
        return type; \
    } \
    __VA_ARGS__

#define G_ADD_PRIVATE(TypeName) \
    typedef int TypeName##_private_fits_check[sizeof(TypeName##Private) <= 512 ? 1 : -1];

#define G_IMPLEMENT_INTERFACE(TYPE, iface_init) \
    static inline void g_iface_init_dummy_##iface_init(void) \
    { if (0) { iface_init((gpointer)0); } }

#define G_DEFINE_BOXED_TYPE(TypeName, type_name, copy_func, free_func) \
    GType type_name##_get_type(void) { \
        static GType type = 0; \
        if (type == 0) \
            type = g_boxed_type_register_static(#TypeName, (gpointer)copy_func, \
                                                (gpointer)free_func); \
        return type; \
    }

#define G_DEFINE_QUARK(QN, q_n) \
    GQuark q_n##_quark(void) { \
        static GQuark quark = 0; \
        if (quark == 0) quark = g_quark_from_static_string(#QN); \
        return quark; \
    }

G_END_DECLS

#endif
