/* ReUnix project code; not part of original Research Unix V7.
 * ReUnix X11 display server (/usr/bin/Xorg): a C11 implementation of the X11
 * wire protocol over /dev/fb0, /dev/mouse and /dev/kbd with AF_UNIX transport
 * (/tmp/X11-X0), core atoms/properties, selections and cut buffers, and the
 * SHAPE, RANDR and RENDER extension subsets. */

#include "x11_internal.h"

/* ---------- atoms ---------- */

struct x11_atom_entry {
    uint32_t id;
    char name[32];
};

static struct x11_atom_entry atoms[X11_MAX_ATOMS];
static int atom_count = 0;
static int atoms_initialised = 0;

static const char *const predefined_atom_names[] = {
    "PRIMARY", "SECONDARY", "ARC", "ATOM", "BITMAP", "CARDINAL", "COLORMAP",
    "CURSOR", "CUT_BUFFER0", "CUT_BUFFER1", "CUT_BUFFER2", "CUT_BUFFER3",
    "CUT_BUFFER4", "CUT_BUFFER5", "CUT_BUFFER6", "CUT_BUFFER7", "DRAWABLE",
    "FONT", "INTEGER", "PIXMAP", "POINT", "RECTANGLE", "RESOURCE_MANAGER",
    "RGB_COLOR_MAP", "RGB_BEST_MAP", "RGB_BLUE_MAP", "RGB_DEFAULT_MAP",
    "RGB_GRAY_MAP", "RGB_GREEN_MAP", "RGB_RED_MAP", "STRING", "VISUALID",
    "WINDOW", "WM_COMMAND", "WM_HINTS", "WM_CLIENT_MACHINE", "WM_ICON_NAME",
    "WM_ICON_SIZE", "WM_NAME", "WM_NORMAL_HINTS", "WM_SIZE_HINTS",
    "WM_ZOOM_HINTS", "MIN_SPACE", "NORM_SPACE", "MAX_SPACE", "END_SPACE",
    "SUPERSCRIPT_X", "SUPERSCRIPT_Y", "SUBSCRIPT_X", "SUBSCRIPT_Y",
    "UNDERLINE_POSITION", "UNDERLINE_THICKNESS", "STRIKEOUT_ASCENT",
    "STRIKEOUT_DESCENT", "ITALIC_ANGLE", "X_HEIGHT", "QUAD_WIDTH", "WEIGHT",
    "POINT_SIZE", "RESOLUTION", "COPYRIGHT", "NOTICE"
};

static void atoms_init(void)
{
    int i;
    if (atoms_initialised)
        return;
    atoms_initialised = 1;
    atom_count = 0;
    for (i = 0; i < (int)(sizeof(predefined_atom_names) / sizeof(predefined_atom_names[0])); i++) {
        atoms[atom_count].id = (uint32_t)(i + 1);
        strncpy(atoms[atom_count].name, predefined_atom_names[i], sizeof(atoms[atom_count].name) - 1U);
        atoms[atom_count].name[sizeof(atoms[atom_count].name) - 1U] = '\0';
        atom_count++;
    }
}

uint32_t x11_atom_intern(const char *name, int only_if_exists)
{
    int i;
    char clean[32];
    size_t n;
    if (name == NULL)
        return 0U;
    atoms_init();
    for (i = 0; i < atom_count; i++) {
        if (strcmp(atoms[i].name, name) == 0)
            return atoms[i].id;
    }
    if (only_if_exists)
        return 0U;
    if (atom_count >= X11_MAX_ATOMS)
        return 0U;
    n = strlen(name);
    if (n >= sizeof(clean))
        n = sizeof(clean) - 1U;
    memcpy(clean, name, n);
    clean[n] = '\0';
    atoms[atom_count].id = (uint32_t)(62 + atom_count - (int)(sizeof(predefined_atom_names) / sizeof(predefined_atom_names[0])) + 1);
    strncpy(atoms[atom_count].name, clean, sizeof(atoms[atom_count].name) - 1U);
    atoms[atom_count].name[sizeof(atoms[atom_count].name) - 1U] = '\0';
    atom_count++;
    return atoms[atom_count - 1].id;
}

const char *x11_atom_name(uint32_t atom)
{
    int i;
    atoms_init();
    for (i = 0; i < atom_count; i++) {
        if (atoms[i].id == atom)
            return atoms[i].name;
    }
    return NULL;
}

/* ---------- reply plumbing ---------- */

static void server_sock_send_all(int fd, const void *buf, uint32_t len)
{
    const uint8_t *p = (const uint8_t *)buf;
    uint32_t off = 0;
    while (off < len) {
        struct v7_sock_req req;
        int n;
        memset(&req, 0, sizeof(req));
        req.op = V7_SOCKOP_SEND;
        req.a0 = fd;
        req.a1 = (int32_t)(len - off);
        req.buf = (void *)(p + off);
        n = v7_socketcall(&req);
        if (n <= 0)
            return;
        off += (uint32_t)n;
    }
}

static void emit_to_client(int client, const uint8_t ev[32])
{
    uint8_t out[32];
    if (client < 0 || client >= X11_MAX_CLIENTS || !x11_clients[client].used)
        return;
    memcpy(out, ev, 32);
    xw_put16(out + 2, (uint16_t)x11_clients[client].seq);
    server_sock_send_all(x11_clients[client].fd, out, 32U);
}

void x11_send_reply_raw(int client, const uint8_t *buf)
{
    uint8_t out[32];
    if (client < 0 || client >= X11_MAX_CLIENTS || !x11_clients[client].used)
        return;
    memcpy(out, buf, 32);
    xw_put16(out + 2, (uint16_t)x11_clients[client].seq);
    server_sock_send_all(x11_clients[client].fd, out, 32U);
}

void x11_send_reply(int client, const uint8_t *buf, uint32_t len)
{
    uint8_t tmp[4096];
    uint32_t i;
    if (client < 0 || client >= X11_MAX_CLIENTS || !x11_clients[client].used)
        return;
    if (len > sizeof(tmp)) {
        /* Large replies are written in two parts to avoid a big stack copy. */
        uint8_t hdr[32];
        memcpy(hdr, buf, 32);
        xw_put16(hdr + 2, (uint16_t)x11_clients[client].seq);
        server_sock_send_all(x11_clients[client].fd, hdr, 32U);
        server_sock_send_all(x11_clients[client].fd, buf + 32, len - 32U);
        return;
    }
    for (i = 0; i < len; i++)
        tmp[i] = buf[i];
    if (len >= 4U)
        xw_put16(tmp + 2, (uint16_t)x11_clients[client].seq);
    server_sock_send_all(x11_clients[client].fd, tmp, len);
}

/* ---------- properties ---------- */

struct x11_prop *x11_find_prop(uint32_t win_id, uint32_t atom)
{
    struct x11_window *w = x11_window_at(win_id);
    int i;
    if (w == NULL || atom == 0U)
        return NULL;
    for (i = 0; i < X11_MAX_PROPS; i++) {
        if (w->props[i].used && w->props[i].atom == atom)
            return &w->props[i];
    }
    return NULL;
}

static void property_notify(uint32_t win_id, uint32_t atom, int deleted)
{
    uint8_t ev[32];
    memset(ev, 0, sizeof(ev));
    ev[0] = X11_EV_PROPERTY_NOTIFY;
    xw_put32(ev + 4, win_id);
    xw_put32(ev + 8, atom);
    xw_put32(ev + 12, x11_time_now * 1000U);
    ev[16] = deleted ? 1U : 0U;
    x11_emit_event(win_id, ev, X11_MASK_PROPERTY_CHANGE);
}

int x11_set_property(uint32_t win_id, uint32_t atom, uint32_t type, uint8_t format,
                     uint32_t nbytes, const uint8_t *data, int mode, int notify)
{
    struct x11_window *w = x11_window_at(win_id);
    struct x11_prop *p;
    int i;
    uint8_t *copy;

    if (w == NULL || atom == 0U)
        return -1;
    if (format != 8U && format != 16U && format != 32U)
        return -1;
    if (nbytes == 0U) {
        int r = x11_delete_property(win_id, atom, notify);
        return r;
    }
    p = x11_find_prop(win_id, atom);
    if (p == NULL) {
        for (i = 0; i < X11_MAX_PROPS; i++) {
            if (!w->props[i].used) {
                p = &w->props[i];
                break;
            }
        }
        if (p == NULL)
            return -1;
        p->used = 1;
        p->atom = atom;
        p->type = type;
        p->format = format;
        p->nbytes = 0U;
        p->data = NULL;
    }
    copy = (uint8_t *)malloc(nbytes);
    if (copy == NULL)
        return -1;
    memcpy(copy, data, nbytes);
    if (mode == 0 || p->data == NULL) {
        if (p->data != NULL)
            free(p->data);
        p->data = copy;
        p->nbytes = nbytes;
        p->type = type;
        p->format = format;
    } else if (mode == 1) { /* Prepend */
        uint8_t *jo = (uint8_t *)malloc(nbytes + p->nbytes);
        if (jo == NULL) { free(copy); return -1; }
        memcpy(jo, copy, nbytes);
        memcpy(jo + nbytes, p->data, p->nbytes);
        free(copy);
        free(p->data);
        p->data = jo;
        p->nbytes += nbytes;
    } else { /* Append */
        uint8_t *jo = (uint8_t *)malloc(nbytes + p->nbytes);
        if (jo == NULL) { free(copy); return -1; }
        memcpy(jo, p->data, p->nbytes);
        memcpy(jo + p->nbytes, copy, nbytes);
        free(copy);
        free(p->data);
        p->data = jo;
        p->nbytes += nbytes;
    }
    if (notify)
        property_notify(win_id, atom, 0);
    return 0;
}

int x11_delete_property(uint32_t win_id, uint32_t atom, int notify)
{
    struct x11_prop *p = x11_find_prop(win_id, atom);
    if (p == NULL)
        return 0;
    if (p->data != NULL)
        free(p->data);
    p->data = NULL;
    p->used = 0;
    if (notify)
        property_notify(win_id, atom, 1);
    return 0;
}

uint32_t x11_window_title(struct x11_window *w, char *buf, uint32_t cap)
{
    struct x11_prop *p;
    uint32_t n, i, o = 0;
    if (cap == 0U)
        return 0U;
    if (w == NULL) {
        strncpy(buf, "ReUnix", cap - 1U);
        buf[cap - 1U] = '\0';
        return (uint32_t)strlen(buf);
    }
    p = x11_find_prop(w->id, 39U); /* WM_NAME */
    if (p == NULL || p->format != 8U || p->data == NULL)
        p = x11_find_prop(w->id, x11_atom_intern("_NET_WM_NAME", 1));
    if (p != NULL && p->format == 8U && p->data != NULL) {
        n = p->nbytes;
        for (i = 0; i < n && o + 1U < cap; i++) {
            uint8_t ch = p->data[i];
            if (ch == '\0')
                break;
            if (ch < 32U || ch > 126U)
                ch = ' ';
            buf[o++] = (char)ch;
        }
    }
    if (o == 0U) {
        strncpy(buf, "Window", cap - 1U);
        buf[cap - 1U] = '\0';
        return (uint32_t)strlen(buf);
    }
    buf[o] = '\0';
    return o;
}

/* ---------- selections ---------- */

static struct x11_selection *selection_slot(uint32_t selection, int create)
{
    int i;
    for (i = 0; i < X11_MAX_SELECTIONS; i++) {
        if (x11_selections[i].used && x11_selections[i].selection == selection)
            return &x11_selections[i];
    }
    if (!create)
        return NULL;
    for (i = 0; i < X11_MAX_SELECTIONS; i++) {
        if (!x11_selections[i].used) {
            x11_selections[i].used = 1;
            x11_selections[i].selection = selection;
            x11_selections[i].owner = 0U;
            x11_selections[i].owner_client = -1;
            return &x11_selections[i];
        }
    }
    return NULL;
}

void x11_selection_set_owner(uint32_t selection, uint32_t owner)
{
    struct x11_selection *s = selection_slot(selection, 1);
    int new_client = -1;
    struct x11_window *ow;
    if (s == NULL)
        return;
    ow = x11_window_at(owner);
    if (ow != NULL)
        new_client = ow->client;
    if (s->owner != 0U && s->owner != owner && s->owner_client >= 0) {
        uint8_t ev[32];
        memset(ev, 0, sizeof(ev));
        ev[0] = X11_EV_SELECTION_CLEAR;
        xw_put32(ev + 4, x11_time_now * 1000U);
        xw_put32(ev + 8, s->owner);
        xw_put32(ev + 12, selection);
        emit_to_client(s->owner_client, ev);
    }
    s->owner = owner;
    s->owner_client = new_client;
}

uint32_t x11_selection_owner(uint32_t selection)
{
    struct x11_selection *s = selection_slot(selection, 0);
    return s != NULL ? s->owner : 0U;
}

static void emit_selection_notify(uint32_t requestor, uint32_t selection,
                                  uint32_t target, uint32_t property)
{
    struct x11_window *rw = x11_window_at(requestor);
    uint8_t ev[32];
    if (rw == NULL || rw->client < 0)
        return;
    memset(ev, 0, sizeof(ev));
    ev[0] = X11_EV_SELECTION_NOTIFY;
    xw_put32(ev + 4, x11_time_now * 1000U);
    xw_put32(ev + 8, requestor);
    xw_put32(ev + 12, selection);
    xw_put32(ev + 16, target);
    xw_put32(ev + 20, property);
    emit_to_client(rw->client, ev);
}

void x11_selection_convert(uint32_t requestor, uint32_t selection, uint32_t target,
                           uint32_t property, uint32_t time)
{
    struct x11_selection *s = selection_slot(selection, 0);
    struct x11_window *ow;
    (void)time;

    if (s != NULL && s->owner != 0U) {
        ow = x11_window_at(s->owner);
        if (ow != NULL && ow->client >= 0) {
            uint8_t ev[32];
            memset(ev, 0, sizeof(ev));
            ev[0] = X11_EV_SELECTION_REQUEST;
            xw_put32(ev + 4, x11_time_now * 1000U);
            xw_put32(ev + 8, s->owner);
            xw_put32(ev + 12, requestor);
            xw_put32(ev + 16, selection);
            xw_put32(ev + 20, target);
            xw_put32(ev + 24, property);
            emit_to_client(ow->client, ev);
            return;
        }
    }
    /* No owner: server-side cut-buffer convenience (ICCCM cut buffers). */
    {
        struct x11_prop *rp = x11_find_prop(X11_ROOT_WINDOW, selection);
        if (rp != NULL && rp->data != NULL && property != 0U) {
            x11_set_property(requestor, property, rp->type, rp->format,
                             rp->nbytes, rp->data, 0, 0);
            emit_selection_notify(requestor, selection, target, property);
            return;
        }
    }
    emit_selection_notify(requestor, selection, target, 0U);
}

/* ---------- client lifecycle ---------- */

static void send_setup_failure(int client, const char *reason)
{
    uint8_t buf[256];
    uint32_t rl = (uint32_t)strlen(reason);
    uint32_t total = 8U + xw_pad4(rl);
    memset(buf, 0, sizeof(buf));
    buf[0] = 0;
    buf[1] = (uint8_t)rl;
    xw_put16(buf + 2, (uint16_t)(11U));
    xw_put16(buf + 4, 0U);
    xw_put16(buf + 6, (uint16_t)((total - 8U) / 4U));
    memcpy(buf + 8, reason, rl);
    server_sock_send_all(x11_clients[client].fd, buf, total);
}

static void send_setup_success(int client)
{
    uint8_t buf[512];
    uint32_t off = 40U;
    uint32_t vendor_len = (uint32_t)strlen(X11_VENDOR);
    uint32_t mm_w = (x11_screen_width * 25U) / 96U;
    uint32_t mm_h = (x11_screen_height * 25U) / 96U;

    memset(buf, 0, sizeof(buf));
    buf[0] = 1U;
    buf[1] = 0U;
    xw_put16(buf + 2, X11_PROTO_MAJOR);
    xw_put16(buf + 4, X11_PROTO_MINOR);
    xw_put32(buf + 8, X11_RELEASE);
    xw_put32(buf + 12, x11_clients[client].resource_base);
    xw_put32(buf + 16, x11_clients[client].resource_mask);
    xw_put32(buf + 20, 0U);
    xw_put16(buf + 24, (uint16_t)vendor_len);
    xw_put16(buf + 26, (uint16_t)(X11_MAX_REQUEST_BYTES / 4U));
    buf[28] = 1U;  /* screens */
    buf[29] = 1U;  /* pixmap formats */
    buf[30] = 0U;  /* image byte order: LSB first */
    buf[31] = 32U; /* bitmap scanline unit */
    buf[32] = 32U; /* bitmap scanline pad */
    buf[33] = 8U;  /* min keycode */
    buf[34] = 255U;/* max keycode */
    buf[35] = 0U;

    memcpy(buf + off, X11_VENDOR, vendor_len);
    off += xw_pad4(vendor_len);

    /* pixmap format: depth, bpp, scanline pad + 5 pad */
    buf[off + 0] = 24U;
    buf[off + 1] = 32U;
    buf[off + 2] = 32U;
    off += 8U;

    /* screen */
    xw_put32(buf + off + 0, X11_ROOT_WINDOW);
    xw_put32(buf + off + 4, X11_DEFAULT_COLORMAP);
    xw_put32(buf + off + 8, 0x00ffffffU);
    xw_put32(buf + off + 12, 0x00000000U);
    xw_put32(buf + off + 16, 0U);
    xw_put16(buf + off + 20, (uint16_t)x11_screen_width);
    xw_put16(buf + off + 22, (uint16_t)x11_screen_height);
    xw_put16(buf + off + 24, (uint16_t)mm_w);
    xw_put16(buf + off + 26, (uint16_t)mm_h);
    xw_put16(buf + off + 28, 1U);
    xw_put16(buf + off + 30, 1U);
    xw_put32(buf + off + 32, X11_ROOT_VISUAL);
    buf[off + 36] = 0U;  /* backing stores */
    buf[off + 37] = 0U;  /* save unders */
    buf[off + 38] = 24U; /* root depth */
    buf[off + 39] = 1U;  /* number of allowed depths */
    buf[off + 40] = 24U; /* depth */
    buf[off + 41] = 0U;
    xw_put16(buf + off + 42, 1U); /* visuals */
    xw_put32(buf + off + 44, 0U);
    xw_put32(buf + off + 48, X11_ROOT_VISUAL);
    buf[off + 52] = 4U;  /* TrueColor */
    buf[off + 53] = 8U;  /* bits per rgb */
    xw_put16(buf + off + 54, 256U);
    xw_put32(buf + off + 56, 0x00ff0000U);
    xw_put32(buf + off + 60, 0x0000ff00U);
    xw_put32(buf + off + 64, 0x000000ffU);
    xw_put32(buf + off + 68, 0U);
    off += 72U;

    xw_put16(buf + 6, (uint16_t)((off - 40U) / 4U));
    server_sock_send_all(x11_clients[client].fd, buf, off);
}

void x11_drop_client(int client)
{
    int i;
    if (client < 0 || client >= X11_MAX_CLIENTS || !x11_clients[client].used)
        return;
    x11_destroy_client_resources(client);
    if (x11_clients[client].fd >= 0)
        v7_close(x11_clients[client].fd);
    if (x11_clients[client].inbuf != NULL)
        free(x11_clients[client].inbuf);
    memset(&x11_clients[client], 0, sizeof(x11_clients[client]));
    x11_clients[client].fd = -1;
    (void)i;
}

static int find_or_alloc_pixmap(uint32_t id, int client)
{
    int i;
    for (i = 0; i < X11_MAX_PIXMAPS; i++) {
        if (x11_pixmaps[i].used && x11_pixmaps[i].id == id)
            return -1;
    }
    for (i = 0; i < X11_MAX_PIXMAPS; i++) {
        if (!x11_pixmaps[i].used) {
            (void)client;
            return i;
        }
    }
    return -1;
}

static int find_or_alloc_gc(uint32_t id, int client)
{
    int i;
    for (i = 0; i < X11_MAX_GCS; i++) {
        if (x11_gcs[i].used && x11_gcs[i].id == id)
            return -1;
    }
    for (i = 0; i < X11_MAX_GCS; i++) {
        if (!x11_gcs[i].used) {
            (void)client;
            return i;
        }
    }
    return -1;
}

/* ---------- drawing helpers ---------- */

static void gc_apply_defaults(struct x11_gc *gc)
{
    gc->foreground = 0xff000000U;
    gc->background = 0xffffffffU;
    gc->plane_mask = 0xffffffffU;
    gc->function = 3U; /* GXcopy */
    gc->font = 0U;
    gc->line_width = 1;
}

static void gc_parse_values(struct x11_gc *gc, uint32_t mask, const uint8_t *v)
{
    uint32_t off = 0;
#define GET32(field) do { gc->field = xw_u32(v + off); off += 4; } while (0)
    if (mask & X11_GC_FUNCTION) GET32(function);
    if (mask & X11_GC_PLANE_MASK) GET32(plane_mask);
    if (mask & X11_GC_FOREGROUND) GET32(foreground);
    if (mask & X11_GC_BACKGROUND) GET32(background);
    if (mask & X11_GC_LINE_WIDTH) GET32(line_width);
    if (mask & X11_GC_LINE_STYLE) off += 4;
    if (mask & X11_GC_CAP_STYLE) off += 4;
    if (mask & X11_GC_JOIN_STYLE) off += 4;
    if (mask & X11_GC_FILL_STYLE) off += 4;
    if (mask & X11_GC_FILL_RULE) off += 4;
    if (mask & X11_GC_TILE) off += 4;
    if (mask & X11_GC_STIPPLE) off += 4;
    if (mask & X11_GC_TILE_STIPPLE_X) off += 4;
    if (mask & X11_GC_TILE_STIPPLE_Y) off += 4;
    if (mask & X11_GC_FONT) GET32(font);
    if (mask & X11_GC_SUBWINDOW_MODE) off += 4;
    if (mask & X11_GC_GRAPHICS_EXPOSURES) off += 4;
    if (mask & X11_GC_CLIP_X) off += 4;
    if (mask & X11_GC_CLIP_Y) off += 4;
    if (mask & X11_GC_CLIP_MASK) off += 4;
    if (mask & X11_GC_DASH_OFFSET) off += 4;
    if (mask & X11_GC_DASHES) off += 4;
    if (mask & X11_GC_ARC_MODE) off += 4;
#undef GET32
}


/* ---------- extension handlers ---------- */

static void shape_get_rects_list(struct x11_window *w, uint8_t kind,
                                 struct x11_rect *out, int *count)
{
    int i;
    *count = 0;
    if (w == NULL)
        return;
    if (kind == X11_SHAPE_BOUNDING) {
        for (i = 0; i < w->n_shape_bounding; i++)
            out[(*count)++] = w->shape_bounding[i];
    } else if (kind == X11_SHAPE_CLIP) {
        for (i = 0; i < w->n_shape_clip; i++)
            out[(*count)++] = w->shape_clip[i];
    } else if (kind == X11_SHAPE_INPUT) {
        for (i = 0; i < w->n_shape_input; i++)
            out[(*count)++] = w->shape_input[i];
    }
}

static void shape_store_rects(struct x11_window *w, uint8_t kind, uint8_t op,
                              struct x11_rect *rects, int n)
{
    struct x11_rect *dst;
    int *dst_n;
    int i;
    if (w == NULL)
        return;
    if (kind == X11_SHAPE_BOUNDING) {
        dst = w->shape_bounding;
        dst_n = &w->n_shape_bounding;
    } else if (kind == X11_SHAPE_CLIP) {
        dst = w->shape_clip;
        dst_n = &w->n_shape_clip;
    } else {
        dst = w->shape_input;
        dst_n = &w->n_shape_input;
    }
    if (op == X11_SHAPE_SET) {
        *dst_n = 0;
        for (i = 0; i < n && *dst_n < X11_MAX_SHAPE_RECTS; i++)
            dst[(*dst_n)++] = rects[i];
    } else if (op == X11_SHAPE_UNION) {
        for (i = 0; i < n && *dst_n < X11_MAX_SHAPE_RECTS; i++)
            dst[(*dst_n)++] = rects[i];
    } else if (op == X11_SHAPE_INTERSECT) {
        for (i = 0; i < n && i < *dst_n; i++)
            dst[i] = rects[i];
        *dst_n = n < *dst_n ? n : *dst_n;
    } else if (op == X11_SHAPE_SUBTRACT) {
        *dst_n = 0;
    } else { /* invert */
        *dst_n = 0;
    }
}

static void handle_shape_req(int c, const uint8_t *req, uint32_t len)
{
    uint8_t minor = req[1];
    uint8_t rep[64];
    (void)len;

    memset(rep, 0, sizeof(rep));
    rep[0] = 1;
    if (minor == X11_SHAPE_QUERY_VERSION) {
        xw_put16(rep + 8, 1U);
        xw_put16(rep + 10, 1U);
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_SHAPE_RECTANGLES) {
        uint8_t op = req[4];
        uint8_t kind = req[5];
        struct x11_window *w = x11_window_at(xw_u32(req + 8));
        int16_t xo = xw_i16(req + 12);
        int16_t yo = xw_i16(req + 14);
        int count = (int)((len - 16U) / 8U);
        struct x11_rect rects[X11_MAX_SHAPE_RECTS];
        int i, n = 0;
        for (i = 0; i < count && n < X11_MAX_SHAPE_RECTS; i++) {
            rects[n].x = (int16_t)(xw_i16(req + 16U + (uint32_t)i * 8U) + xo);
            rects[n].y = (int16_t)(xw_i16(req + 18U + (uint32_t)i * 8U) + yo);
            rects[n].w = xw_u16(req + 20U + (uint32_t)i * 8U);
            rects[n].h = xw_u16(req + 22U + (uint32_t)i * 8U);
            n++;
        }
        shape_store_rects(w, kind, op, rects, n);
        return;
    }
    if (minor == X11_SHAPE_MASK) {
        uint8_t op = req[4];
        uint8_t kind = req[5];
        struct x11_window *w = x11_window_at(xw_u32(req + 8));
        int16_t xo = xw_i16(req + 12);
        int16_t yo = xw_i16(req + 14);
        uint32_t src_id = xw_u32(req + 20);
        struct x11_pixmap *pm = x11_pixmap_at(src_id);
        struct x11_rect rects[X11_MAX_SHAPE_RECTS];
        int n = 0;
        if (pm != NULL && pm->pixels != NULL) {
            uint32_t py, px;
            int minx = 0, miny = 0, maxx = -1, maxy = -1;
            for (py = 0; py < pm->h; py++) {
                for (px = 0; px < pm->w; px++) {
                    if (pm->pixels[py * pm->w + px] & 0x00ffffffU) {
                        if (maxx < 0) { minx = (int)px; miny = (int)py; }
                        if ((int)px < minx) minx = (int)px;
                        if ((int)py < miny) miny = (int)py;
                        if ((int)px > maxx) maxx = (int)px;
                        if ((int)py > maxy) maxy = (int)py;
                    }
                }
            }
            if (maxx >= 0) {
                rects[0].x = (int16_t)(minx + xo);
                rects[0].y = (int16_t)(miny + yo);
                rects[0].w = (uint16_t)(maxx - minx + 1);
                rects[0].h = (uint16_t)(maxy - miny + 1);
                n = 1;
            }
        }
        shape_store_rects(w, kind, op, rects, n);
        return;
    }
    if (minor == X11_SHAPE_COMBINE) {
        uint8_t op = req[4];
        uint8_t kind = req[5];
        uint8_t src_kind = req[6];
        struct x11_window *w = x11_window_at(xw_u32(req + 8));
        struct x11_window *src = x11_window_at(xw_u32(req + 20));
        struct x11_rect srcrects[X11_MAX_SHAPE_RECTS];
        int n = 0;
        shape_get_rects_list(src, src_kind, srcrects, &n);
        shape_store_rects(w, kind, op, srcrects, n);
        return;
    }
    if (minor == X11_SHAPE_OFFSET) {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        uint8_t kind = req[5];
        int16_t xo = xw_i16(req + 8);
        int16_t yo = xw_i16(req + 10);
        int i;
        if (w != NULL) {
            struct x11_rect *r = (kind == X11_SHAPE_CLIP) ? w->shape_clip : w->shape_bounding;
            int n = (kind == X11_SHAPE_CLIP) ? w->n_shape_clip : w->n_shape_bounding;
            for (i = 0; i < n; i++) {
                r[i].x = (int16_t)(r[i].x + xo);
                r[i].y = (int16_t)(r[i].y + yo);
            }
        }
        return;
    }
    if (minor == X11_SHAPE_QUERY_EXTENTS) {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        int i;
        int bx0 = 0, by0 = 0, bx1 = -1, by1 = -1;
        if (w != NULL && w->n_shape_bounding > 0) {
            rep[8] = 1;
            for (i = 0; i < w->n_shape_bounding; i++) {
                int x0 = w->shape_bounding[i].x, y0 = w->shape_bounding[i].y;
                int x1 = x0 + w->shape_bounding[i].w, y1 = y0 + w->shape_bounding[i].h;
                if (bx1 < 0) { bx0 = x0; by0 = y0; bx1 = x1; by1 = y1; }
                if (x0 < bx0) bx0 = x0;
                if (y0 < by0) by0 = y0;
                if (x1 > bx1) bx1 = x1;
                if (y1 > by1) by1 = y1;
            }
            xw_put16(rep + 12, (uint16_t)(int16_t)bx0);
            xw_put16(rep + 14, (uint16_t)(int16_t)by0);
            xw_put16(rep + 16, (uint16_t)(bx1 - bx0));
            xw_put16(rep + 18, (uint16_t)(by1 - by0));
        }
        if (w != NULL && w->n_shape_clip > 0) {
            rep[9] = 1;
            xw_put16(rep + 20, (uint16_t)w->shape_clip[0].x);
            xw_put16(rep + 22, (uint16_t)w->shape_clip[0].y);
            xw_put16(rep + 24, w->shape_clip[0].w);
            xw_put16(rep + 26, w->shape_clip[0].h);
        }
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_SHAPE_SELECT_INPUT) {
        rep[1] = 1;
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_SHAPE_INPUT_SELECTED) {
        rep[1] = 0;
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_SHAPE_GET_RECTANGLES) {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        uint8_t kind = req[8];
        struct x11_rect rects[X11_MAX_SHAPE_RECTS];
        int n = 0, i;
        uint8_t out[64 + X11_MAX_SHAPE_RECTS * 8];
        shape_get_rects_list(w, kind, rects, &n);
        memset(out, 0, sizeof(out));
        out[0] = 1;
        xw_put32(out + 8, (uint32_t)n);
        xw_put32(out + 4, (uint32_t)n * 2U);
        for (i = 0; i < n; i++) {
            xw_put16(out + 32U + (uint32_t)i * 8U + 0, (uint16_t)rects[i].x);
            xw_put16(out + 32U + (uint32_t)i * 8U + 2, (uint16_t)rects[i].y);
            xw_put16(out + 32U + (uint32_t)i * 8U + 4, rects[i].w);
            xw_put16(out + 32U + (uint32_t)i * 8U + 6, rects[i].h);
        }
        x11_send_reply(c, out, 32U + (uint32_t)n * 8U);
        return;
    }
}

static const struct { uint16_t w, h; uint32_t id; const char *name; } randr_modes[] = {
    { 640U, 480U, 0x00000100U, "640x480" },
    { 800U, 600U, 0x00000101U, "800x600" },
    { 1024U, 768U, 0x00000102U, "1024x768" },
    { 1280U, 720U, 0x00000103U, "1280x720" },
};
#define RANDR_MODE_COUNT 4

static int randr_current_mode_index(void)
{
    int i;
    for (i = 0; i < RANDR_MODE_COUNT; i++) {
        if (randr_modes[i].w == x11_screen_width && randr_modes[i].h == x11_screen_height)
            return i;
    }
    return 3;
}

static void randr_set_mode_index(int idx)
{
    int i, j;
    if (idx < 0 || idx >= RANDR_MODE_COUNT)
        return;
    if (x11_fb_set_mode(randr_modes[idx].w, randr_modes[idx].h) < 0)
        return;
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        struct x11_window *w = &x11_windows[i];
        if (!w->used)
            continue;
        if (w->is_root) {
            w->w = (uint16_t)x11_screen_width;
            w->h = (uint16_t)x11_screen_height;
        } else if (!w->is_frame && w->mapped) {
            x11_send_configure_notify(w);
        }
    }
    (void)j;
}

static void handle_randr_req(int c, const uint8_t *req, uint32_t len)
{
    uint8_t minor = req[1];
    uint8_t rep[160];
    (void)len;

    memset(rep, 0, sizeof(rep));
    rep[0] = 1;
    if (minor == X11_RANDR_QUERY_VERSION) {
        xw_put32(rep + 8, 1U);
        xw_put32(rep + 12, 2U);
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_RANDR_GET_SCREEN_INFO) {
        uint32_t root = xw_u32(req + 4);
        uint32_t sizes_bytes = RANDR_MODE_COUNT * 8U;
        uint32_t rates_bytes = 4U;
        uint32_t extra = sizes_bytes + rates_bytes;
        int i, cur = randr_current_mode_index();
        xw_put32(rep + 8, root);
        xw_put32(rep + 12, x11_time_now);
        xw_put32(rep + 16, x11_time_now);
        xw_put16(rep + 20, (uint16_t)RANDR_MODE_COUNT);
        xw_put16(rep + 22, (uint16_t)cur);
        xw_put16(rep + 24, 1U); /* normal rotation */
        xw_put16(rep + 26, 60U);
        xw_put16(rep + 28, 1U);
        xw_put32(rep + 4, extra / 4U);
        rep[1] = 0x0fU; /* all rotations supported */
        for (i = 0; i < RANDR_MODE_COUNT; i++) {
            xw_put16(rep + 32 + (uint32_t)i * 8U + 0, randr_modes[i].w);
            xw_put16(rep + 32 + (uint32_t)i * 8U + 2, randr_modes[i].h);
            xw_put16(rep + 32 + (uint32_t)i * 8U + 4, (uint16_t)((randr_modes[i].w * 25U) / 96U));
            xw_put16(rep + 32 + (uint32_t)i * 8U + 6, (uint16_t)((randr_modes[i].h * 25U) / 96U));
        }
        xw_put16(rep + 32 + sizes_bytes, 60U);
        xw_put16(rep + 32 + sizes_bytes + 2, 0U);
        x11_send_reply(c, rep, 32U + extra);
        return;
    }
    if (minor == X11_RANDR_SET_SCREEN_CONFIG) {
        int size_id = (int)xw_u16(req + 16);
        int status = 0;
        if (size_id < 0 || size_id >= RANDR_MODE_COUNT) {
            status = 2; /* RRBadMatch */
            rep[1] = 2;
        } else {
            randr_set_mode_index(size_id);
            rep[1] = 0;
            xw_put32(rep + 8, x11_time_now);
            xw_put32(rep + 12, x11_time_now);
            xw_put32(rep + 16, X11_ROOT_WINDOW);
            xw_put16(rep + 20, 0U);
        }
        (void)status;
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_RANDR_SELECT_INPUT) {
        return;
    }
    if (minor == X11_RANDR_GET_SCREEN_SIZE_RANGE) {
        xw_put16(rep + 8, 640U);
        xw_put16(rep + 10, 480U);
        xw_put16(rep + 12, 1280U);
        xw_put16(rep + 14, 720U);
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_RANDR_GET_CRTC_INFO) {
        int cur = randr_current_mode_index();
        rep[1] = 0;
        xw_put32(rep + 8, x11_time_now);
        xw_put16(rep + 12, 0U);
        xw_put16(rep + 14, 0U);
        xw_put16(rep + 16, (uint16_t)x11_screen_width);
        xw_put16(rep + 18, (uint16_t)x11_screen_height);
        xw_put32(rep + 20, randr_modes[cur].id);
        xw_put16(rep + 24, 1U);
        xw_put16(rep + 26, 1U);
        xw_put16(rep + 28, 0U);
        xw_put16(rep + 30, 0U);
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_RANDR_SET_CRTC_CONFIG) {
        uint32_t mode = xw_u32(req + 20);
        int i, found = -1;
        for (i = 0; i < RANDR_MODE_COUNT; i++) {
            if (randr_modes[i].id == mode)
                found = i;
        }
        if (found < 0) {
            rep[1] = 2;
        } else {
            randr_set_mode_index(found);
            rep[1] = 0;
            xw_put32(rep + 8, x11_time_now);
        }
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_RANDR_GET_SCREEN_RESOURCES || minor == X11_RANDR_GET_SCREEN_RESOURCES_CURRENT) {
        uint32_t crtc = 0x000000c1U;
        uint32_t output = 0x000000c2U;
        uint32_t names_off = 0, i;
        uint8_t out[400];
        uint32_t off = 32U;
        memset(out, 0, sizeof(out));
        out[0] = 1;
        xw_put32(out + 8, x11_time_now);
        xw_put32(out + 12, x11_time_now);
        xw_put16(out + 16, 1U); /* crtcs */
        xw_put16(out + 18, 1U); /* outputs */
        xw_put16(out + 20, (uint16_t)RANDR_MODE_COUNT);
        xw_put32(out + off, crtc); off += 4;
        xw_put32(out + off, output); off += 4;
        for (i = 0; i < RANDR_MODE_COUNT; i++) {
            uint32_t nm = (uint32_t)strlen(randr_modes[i].name);
            memset(out + off, 0, 32);
            xw_put32(out + off + 0, randr_modes[i].id);
            xw_put16(out + off + 4, randr_modes[i].w);
            xw_put16(out + off + 6, randr_modes[i].h);
            xw_put32(out + off + 8, 65000U);
            xw_put16(out + off + 12, randr_modes[i].w + 8U);
            xw_put16(out + off + 14, randr_modes[i].w + 16U);
            xw_put16(out + off + 16, randr_modes[i].w + 32U);
            xw_put16(out + off + 18, 0U);
            xw_put16(out + off + 20, randr_modes[i].h + 1U);
            xw_put16(out + off + 22, randr_modes[i].h + 2U);
            xw_put16(out + off + 24, randr_modes[i].h + 8U);
            xw_put16(out + off + 26, (uint16_t)nm);
            xw_put32(out + off + 28, 0x00000002U); /* preferred */
            off += 32;
        }
        for (i = 0; i < RANDR_MODE_COUNT; i++) {
            uint32_t nm = (uint32_t)strlen(randr_modes[i].name);
            memcpy(out + off, randr_modes[i].name, nm);
            off += xw_pad4(nm);
        }
        names_off = off - (32U + 8U + RANDR_MODE_COUNT * 32U);
        xw_put16(out + 22, (uint16_t)names_off);
        xw_put32(out + 4, (off - 32U) / 4U);
        x11_send_reply(c, out, off);
        return;
    }
}

/* ---------- RENDER subset ---------- */

struct x11_render_picture {
    int used;
    uint32_t id;
    int client;
    uint32_t drawable;
    int solid;
    uint32_t color;
    uint16_t alpha;
};

static struct x11_render_picture rpics[16];

static struct x11_render_picture *rpic_at(uint32_t id)
{
    int i;
    for (i = 0; i < 16; i++) {
        if (rpics[i].used && rpics[i].id == id)
            return &rpics[i];
    }
    return NULL;
}

static void handle_render_req(int c, const uint8_t *req, uint32_t len)
{
    uint8_t minor = req[1];
    uint8_t rep[256];
    (void)len;

    memset(rep, 0, sizeof(rep));
    rep[0] = 1;
    if (minor == X11_RENDER_QUERY_VERSION) {
        xw_put32(rep + 8, 0U);
        xw_put32(rep + 12, 11U);
        x11_send_reply_raw(c, rep);
        return;
    }
    if (minor == X11_RENDER_QUERY_PICT_FORMATS) {
        uint32_t off = 32U;
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        xw_put32(rep + 8, 1U);  /* numFormats */
        xw_put32(rep + 12, 1U); /* numScreens */
        xw_put32(rep + 16, 1U); /* numDepths */
        xw_put32(rep + 20, 1U); /* numVisuals */
        xw_put32(rep + 24, 0U); /* numSubpixel */
        /* PictFormat ARGB32 id=1, Direct, depth 32 */
        xw_put32(rep + off + 0, 1U);
        rep[off + 4] = 1U;
        rep[off + 5] = 32U;
        xw_put16(rep + off + 6, 0U);
        xw_put16(rep + off + 8, 16U);
        xw_put16(rep + off + 10, 0xffU);
        xw_put16(rep + off + 12, 8U);
        xw_put16(rep + off + 14, 0xffU);
        xw_put16(rep + off + 16, 0U);
        xw_put16(rep + off + 18, 0xffU);
        xw_put16(rep + off + 20, 24U);
        xw_put16(rep + off + 22, 0xffU);
        xw_put32(rep + off + 24, 0U);
        off += 28U;
        /* PictScreen: nDepth=1, fallback=0 */
        xw_put32(rep + off + 0, 1U);
        xw_put32(rep + off + 4, 0U);
        off += 8U;
        /* PictDepth: depth=24, nPictVisuals=1 */
        rep[off] = 24U;
        xw_put16(rep + off + 2, 1U);
        xw_put32(rep + off + 4, 0U);
        off += 8U;
        /* PictVisual: root visual + format id 1 */
        xw_put32(rep + off + 0, X11_ROOT_VISUAL);
        xw_put32(rep + off + 4, 1U);
        off += 8U;
        xw_put32(rep + 4, (off - 32U) / 4U);
        x11_send_reply(c, rep, off);
        return;
    }
    if (minor == X11_RENDER_CREATE_PICTURE) {
        int i;
        struct x11_render_picture *p = NULL;
        uint32_t pid = xw_u32(req + 4);
        for (i = 0; i < 16; i++) {
            if (!rpics[i].used) { p = &rpics[i]; break; }
        }
        if (p != NULL) {
            memset(p, 0, sizeof(*p));
            p->used = 1;
            p->id = pid;
            p->client = c;
            p->drawable = xw_u32(req + 8);
            p->solid = 0;
            p->alpha = 0xffffU;
        }
        return;
    }
    if (minor == X11_RENDER_FREE_PICTURE) {
        struct x11_render_picture *p = rpic_at(xw_u32(req + 4));
        if (p != NULL)
            p->used = 0;
        return;
    }
    if (minor == 33) { /* CreateSolidFill (0.10) */
        int i;
        struct x11_render_picture *p = NULL;
        uint32_t pid = xw_u32(req + 4);
        uint16_t red = xw_u16(req + 8), green = xw_u16(req + 10);
        uint16_t blue = xw_u16(req + 12), alpha = xw_u16(req + 14);
        for (i = 0; i < 16; i++) {
            if (!rpics[i].used) { p = &rpics[i]; break; }
        }
        if (p != NULL) {
            memset(p, 0, sizeof(*p));
            p->used = 1;
            p->id = pid;
            p->client = c;
            p->solid = 1;
            p->color = 0xff000000U | ((uint32_t)(red >> 8) << 16) |
                       ((uint32_t)(green >> 8) << 8) | (uint32_t)(blue >> 8);
            p->alpha = alpha;
        }
        return;
    }
    if (minor == X11_RENDER_COMPOSITE) {
        uint32_t src_id = xw_u32(req + 8);
        uint32_t mask_id = xw_u32(req + 12);
        uint32_t dst_id = xw_u32(req + 16);
        int16_t xsrc = xw_i16(req + 20), ysrc = xw_i16(req + 22);
        int16_t xdst = xw_i16(req + 28), ydst = xw_i16(req + 30);
        uint16_t w = xw_u16(req + 32), h = xw_u16(req + 34);
        struct x11_render_picture *src = rpic_at(src_id);
        struct x11_render_picture *dst = rpic_at(dst_id);
        struct x11_render_picture *mask = mask_id ? rpic_at(mask_id) : NULL;
        uint32_t dw = 0, dh = 0;
        uint8_t dd = 0;
        uint32_t *dp;
        uint32_t sw = 0, sh = 0;
        uint8_t sd = 0;
        uint32_t *sp = NULL;
        uint32_t *mp = NULL;
        uint32_t mw = 0, mh = 0;
        uint8_t md = 0;
        int x, y;

        if (dst == NULL)
            return;
        dp = x11_drawable_pixels(dst->drawable, &dw, &dh, &dd);
        if (dp == NULL)
            return;
        if (src != NULL && !src->solid)
            sp = x11_drawable_pixels(src->drawable, &sw, &sh, &sd);
        if (mask != NULL && !mask->solid)
            mp = x11_drawable_pixels(mask->drawable, &mw, &mh, &md);
        for (y = 0; y < (int)h; y++) {
            for (x = 0; x < (int)w; x++) {
                int dx = xdst + x, dy = ydst + y;
                uint32_t scolor;
                uint32_t a = 0xffffU;
                if (dx < 0 || dy < 0 || dx >= (int)dw || dy >= (int)dh)
                    continue;
                if (src == NULL)
                    continue;
                if (src->solid) {
                    scolor = src->color;
                    a = src->alpha;
                } else {
                    int sx = xsrc + x, sy = ysrc + y;
                    if (sp == NULL || sx < 0 || sy < 0 || sx >= (int)sw || sy >= (int)sh)
                        continue;
                    scolor = sp[(uint32_t)sy * sw + (uint32_t)sx] | 0xff000000U;
                }
                if (mask != NULL) {
                    if (mask->solid) {
                        a = (uint32_t)(((uint64_t)a * mask->alpha) / 65535U);
                    } else if (mp != NULL) {
                        int mx = xsrc + x, my = ysrc + y;
                        if (mx < 0 || my < 0 || mx >= (int)mw || my >= (int)mh)
                            continue;
                        {
                            uint32_t mc = mp[(uint32_t)my * mw + (uint32_t)mx];
                            uint32_t ma = (mc >> 24) & 0xffU;
                            a = (uint32_t)(((uint64_t)a * ma) / 255U);
                        }
                    }
                }
                {
                    uint32_t dc = dp[(uint32_t)dy * dw + (uint32_t)dx];
                    uint32_t r = (((scolor >> 16) & 0xffU) * a + ((dc >> 16) & 0xffU) * (65535U - a)) / 65535U;
                    uint32_t g = (((scolor >> 8) & 0xffU) * a + ((dc >> 8) & 0xffU) * (65535U - a)) / 65535U;
                    uint32_t b = ((scolor & 0xffU) * a + (dc & 0xffU) * (65535U - a)) / 65535U;
                    dp[(uint32_t)dy * dw + (uint32_t)dx] = 0xff000000U | (r << 16) | (g << 8) | b;
                }
            }
        }
        return;
    }
    if (minor == X11_RENDER_FILL_RECTANGLES) {
        uint32_t dst_id = xw_u32(req + 8);
        uint16_t red = xw_u16(req + 12), green = xw_u16(req + 14);
        uint16_t blue = xw_u16(req + 16), alpha = xw_u16(req + 18);
        struct x11_render_picture *dst = rpic_at(dst_id);
        uint32_t dw = 0, dh = 0, w = 0, h = 0;
        uint8_t dd = 0;
        uint32_t *dp;
        uint32_t color = 0xff000000U | ((uint32_t)(red >> 8) << 16) |
                         ((uint32_t)(green >> 8) << 8) | (uint32_t)(blue >> 8);
        int i, n = (int)((len - 20U) / 8U);
        if (dst == NULL)
            return;
        dp = x11_drawable_pixels(dst->drawable, &dw, &dh, &dd);
        if (dp == NULL)
            return;
        for (i = 0; i < n; i++) {
            int rx = xw_i16(req + 20U + (uint32_t)i * 8U);
            int ry = xw_i16(req + 22U + (uint32_t)i * 8U);
            int rw = xw_u16(req + 24U + (uint32_t)i * 8U);
            int rh = xw_u16(req + 26U + (uint32_t)i * 8U);
            if (alpha == 0xffffU) {
                x11_fill_rect_px(dp, dw, dh, rx, ry, rw, rh, color);
            } else {
                int x, y;
                for (y = ry; y < ry + rh; y++) {
                    for (x = rx; x < rx + rw; x++) {
                        if (x < 0 || y < 0 || x >= (int)dw || y >= (int)dh)
                            continue;
                        {
                            uint32_t dc = dp[(uint32_t)y * dw + (uint32_t)x];
                            uint32_t r = (((color >> 16) & 0xffU) * alpha + ((dc >> 16) & 0xffU) * (65535U - alpha)) / 65535U;
                            uint32_t g = (((color >> 8) & 0xffU) * alpha + ((dc >> 8) & 0xffU) * (65535U - alpha)) / 65535U;
                            uint32_t b = ((color & 0xffU) * alpha + (dc & 0xffU) * (65535U - alpha)) / 65535U;
                            dp[(uint32_t)y * dw + (uint32_t)x] = 0xff000000U | (r << 16) | (g << 8) | b;
                        }
                    }
                }
            }
        }
        (void)w; (void)h;
        return;
    }
}

/* ---------- request dispatch ---------- */

static void handle_draw_request(int c, const uint8_t *req, uint32_t len)
{
    uint8_t op = req[0];
    struct x11_window *w;
    struct x11_gc *gc;
    uint32_t drawable;
    uint32_t gw = 0, gh = 0;
    uint8_t gd = 0;
    uint32_t *dp;
    uint32_t fg;

    if (op == X11_OP_CLEAR_AREA) {
        uint16_t x, y, ww, hh;
        w = x11_window_at(xw_u32(req + 4));
        if (w == NULL || w->pixels == NULL)
            return;
        x = xw_u16(req + 8);
        y = xw_u16(req + 10);
        ww = xw_u16(req + 12);
        hh = xw_u16(req + 14);
        if (ww == 0U) ww = (uint16_t)(w->w - x);
        if (hh == 0U) hh = (uint16_t)(w->h - y);
        x11_fill_rect_px(w->pixels, w->w, w->h, x, y, ww, hh, w->bg_pixel);
        if (req[1]) {
            uint8_t ev[32];
            memset(ev, 0, sizeof(ev));
            ev[0] = X11_EV_EXPOSE;
            xw_put32(ev + 4, w->id);
            xw_put16(ev + 8, x);
            xw_put16(ev + 10, y);
            xw_put16(ev + 12, ww);
            xw_put16(ev + 14, hh);
            x11_emit_event(w->id, ev, X11_MASK_EXPOSURE);
        }
        return;
    }
    if (op == X11_OP_COPY_AREA) {
        uint32_t src_id = xw_u32(req + 4);
        uint32_t dst_id = xw_u32(req + 8);
        int sx = xw_i16(req + 16), sy = xw_i16(req + 18);
        int dx = xw_i16(req + 20), dy = xw_i16(req + 22);
        int cw = xw_u16(req + 24), ch = xw_u16(req + 26);
        uint32_t dw = 0, dh = 0, sw = 0, sh = 0;
        uint8_t td;
        uint32_t *sp = x11_drawable_pixels(src_id, &sw, &sh, &td);
        uint32_t *tp = x11_drawable_pixels(dst_id, &dw, &dh, &td);
        int x, y;
        if (sp == NULL || tp == NULL)
            return;
        for (y = 0; y < ch; y++) {
            int ty = dy + y, fy = sy + y;
            if (ty < 0 || fy < 0 || ty >= (int)dh || fy >= (int)sh)
                continue;
            for (x = 0; x < cw; x++) {
                int tx = dx + x, fx = sx + x;
                if (tx < 0 || fx < 0 || tx >= (int)dw || fx >= (int)sw)
                    continue;
                tp[(uint32_t)ty * dw + (uint32_t)tx] = sp[(uint32_t)fy * sw + (uint32_t)fx];
            }
        }
        return;
    }
    if (op == X11_OP_PUT_IMAGE) {
        uint8_t format = req[1];
        uint16_t iw, ih;
        int16_t dx, dy;
        uint32_t off;
        int y, x;
        drawable = xw_u32(req + 4);
        dp = x11_drawable_pixels(drawable, &gw, &gh, &gd);
        if (dp == NULL)
            return;
        iw = xw_u16(req + 12);
        ih = xw_u16(req + 14);
        dx = xw_i16(req + 16);
        dy = xw_i16(req + 18);
        off = 24U;
        for (y = 0; y < (int)ih; y++) {
            for (x = 0; x < (int)iw; x++) {
                int tx = dx + x, ty = dy + y;
                uint32_t color = 0xff000000U;
                if (format == 2U) { /* ZPixmap */
                    if (off + 4U > len)
                        break;
                    color = xw_u32(req + off);
                    off += 4U;
                } else {
                    uint32_t rowbytes = (uint32_t)((iw + 31) / 32 * 4);
                    uint32_t byte_off = (uint32_t)y * rowbytes + (uint32_t)(x / 8);
                    if (24U + byte_off >= len)
                        break;
                    if (req[24U + byte_off] & (0x80U >> (x % 8)))
                        color |= 0x00ffffffU;
                }
                if (tx < 0 || ty < 0 || tx >= (int)gw || ty >= (int)gh)
                    continue;
                dp[(uint32_t)ty * gw + (uint32_t)tx] = color;
            }
        }
        return;
    }
    if (op == X11_OP_GET_IMAGE) {
        uint8_t format = req[1];
        uint16_t iw = xw_u16(req + 12), ih = xw_u16(req + 14);
        int16_t x0 = xw_i16(req + 8), y0 = xw_i16(req + 10);
        uint32_t total, off = 32U, x, y;
        uint8_t out[32 + 65536];
        drawable = xw_u32(req + 4);
        dp = x11_drawable_pixels(drawable, &gw, &gh, &gd);
        if (dp == NULL || (uint32_t)iw * ih > 16384U)
            return;
        memset(out, 0, sizeof(out));
        out[0] = 1;
        out[1] = gd;
        xw_put32(out + 8, X11_ROOT_VISUAL);
        total = (uint32_t)iw * (uint32_t)ih * 4U;
        xw_put32(out + 4, total / 4U);
        for (y = 0; y < ih; y++) {
            for (x = 0; x < iw; x++) {
                int tx = x0 + (int)x, ty = y0 + (int)y;
                uint32_t color = 0xff000000U;
                if (tx >= 0 && ty >= 0 && tx < (int)gw && ty < (int)gh)
                    color = dp[(uint32_t)ty * gw + (uint32_t)tx];
                if (off + 4U <= sizeof(out)) {
                    xw_put32(out + off, color);
                    off += 4U;
                }
            }
        }
        (void)format;
        x11_send_reply(c, out, 32U + total);
        return;
    }
    if (op == X11_OP_IMAGE_TEXT8) {
        uint32_t slen = req[1];
        int16_t x, y;
        drawable = xw_u32(req + 4);
        dp = x11_drawable_pixels(drawable, &gw, &gh, &gd);
        if (dp == NULL)
            return;
        gc = x11_gc_at(xw_u32(req + 8));
        fg = gc ? gc->foreground : 0xff000000U;
        x = xw_i16(req + 12);
        y = xw_i16(req + 14);
        if (slen > 255U) slen = 255U;
        if (16U + slen > len) slen = len - 16U;
        x11_text_px(dp, gw, gh, x, y, (const char *)(req + 16), slen, fg | 0xff000000U);
        return;
    }
    if (op == X11_OP_POLY_TEXT8) {
        int16_t x = xw_i16(req + 12), y = xw_i16(req + 14);
        uint32_t off = 16U;
        drawable = xw_u32(req + 4);
        dp = x11_drawable_pixels(drawable, &gw, &gh, &gd);
        if (dp == NULL)
            return;
        gc = x11_gc_at(xw_u32(req + 8));
        fg = gc ? gc->foreground : 0xff000000U;
        while (off < len) {
            uint8_t n = req[off++];
            if (n == 255U) {
                if (off + 4U > len) break;
                off += 4U;
                continue;
            }
            if (off + n > len) break;
            x11_text_px(dp, gw, gh, x, y, (const char *)(req + off), n, fg | 0xff000000U);
            x += (int)n * 6;
            off += n;
            off = xw_pad4(off);
        }
        return;
    }
    if (op == X11_OP_POLY_POINT || op == X11_OP_POLY_LINE || op == X11_OP_POLY_SEGMENT ||
        op == X11_OP_POLY_RECTANGLE || op == X11_OP_POLY_FILL_RECTANGLE) {
        drawable = xw_u32(req + 4);
        dp = x11_drawable_pixels(drawable, &gw, &gh, &gd);
        if (dp == NULL)
            return;
        gc = x11_gc_at(xw_u32(req + 8));
        fg = (gc ? gc->foreground : 0xff000000U) | 0xff000000U;
        if (op == X11_OP_POLY_POINT || op == X11_OP_POLY_LINE) {
            int n = (int)((len - 12U) / 4U);
            int i;
            int16_t px = 0, py = 0;
            for (i = 0; i < n; i++) {
                int16_t x = xw_i16(req + 12U + (uint32_t)i * 4U);
                int16_t y = xw_i16(req + 14U + (uint32_t)i * 4U);
                if (op == X11_OP_POLY_POINT)
                    x11_fill_rect_px(dp, gw, gh, x, y, 1, 1, fg);
                else if (i > 0)
                    x11_line_px(dp, gw, gh, px, py, x, y, fg);
                px = x;
                py = y;
            }
        } else if (op == X11_OP_POLY_SEGMENT) {
            int n = (int)((len - 12U) / 8U);
            int i;
            for (i = 0; i < n; i++) {
                x11_line_px(dp, gw, gh,
                            xw_i16(req + 12U + (uint32_t)i * 8U),
                            xw_i16(req + 14U + (uint32_t)i * 8U),
                            xw_i16(req + 16U + (uint32_t)i * 8U),
                            xw_i16(req + 18U + (uint32_t)i * 8U), fg);
            }
        } else {
            int n = (int)((len - 12U) / 8U);
            int i;
            for (i = 0; i < n; i++) {
                int16_t rx = xw_i16(req + 12U + (uint32_t)i * 8U);
                int16_t ry = xw_i16(req + 14U + (uint32_t)i * 8U);
                uint16_t rw = xw_u16(req + 16U + (uint32_t)i * 8U);
                uint16_t rh = xw_u16(req + 18U + (uint32_t)i * 8U);
                if (op == X11_OP_POLY_FILL_RECTANGLE) {
                    x11_fill_rect_px(dp, gw, gh, rx, ry, rw, rh, fg);
                } else {
                    x11_line_px(dp, gw, gh, rx, ry, rx + rw - 1, ry, fg);
                    x11_line_px(dp, gw, gh, rx, ry + rh - 1, rx + rw - 1, ry + rh - 1, fg);
                    x11_line_px(dp, gw, gh, rx, ry, rx, ry + rh - 1, fg);
                    x11_line_px(dp, gw, gh, rx + rw - 1, ry, rx + rw - 1, ry + rh - 1, fg);
                }
            }
        }
        return;
    }
    (void)c;
}

static void handle_request(int c, const uint8_t *req, uint32_t len)
{
    uint8_t op = req[0];
    uint32_t seq;

    x11_clients[c].seq++;
    seq = x11_clients[c].seq;

    switch (op) {
    case X11_OP_CREATE_WINDOW: {
        struct x11_window *w;
        if (len < 32U)
            break;
        w = x11_create_window(c, xw_u32(req + 4), xw_u32(req + 8),
                              xw_i16(req + 12), xw_i16(req + 14),
                              xw_u16(req + 16), xw_u16(req + 18),
                              xw_u16(req + 20), req[1], xw_u16(req + 22),
                              xw_u32(req + 24), xw_u32(req + 28), req + 32);
        if (w == NULL)
            x11_send_error(c, X11_ERR_ALLOC, (uint16_t)seq, xw_u32(req + 4), op, 0);
        break;
    }
    case X11_OP_CHANGE_WINDOW_ATTRS: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        if (w == NULL)
            x11_send_error(c, X11_ERR_WINDOW, (uint16_t)seq, xw_u32(req + 4), op, 0);
        else
            x11_apply_window_attrs(w, xw_u32(req + 8), req + 12);
        break;
    }
    case X11_OP_GET_WINDOW_ATTRS: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        uint8_t rep[44];
        if (w == NULL) {
            x11_send_error(c, X11_ERR_WINDOW, (uint16_t)seq, xw_u32(req + 4), op, 0);
            break;
        }
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 0;
        xw_put32(rep + 4, 3U);
        xw_put32(rep + 8, X11_ROOT_VISUAL);
        xw_put16(rep + 12, w->class ? w->class : 1U);
        xw_put32(rep + 16, 0xffffffffU);
        rep[24] = 0;
        rep[25] = 1;
        rep[26] = w->mapped ? 2U : 0U;
        rep[27] = w->override_redirect ? 1U : 0U;
        xw_put32(rep + 28, w->colormap ? w->colormap : X11_DEFAULT_COLORMAP);
        xw_put32(rep + 32, w->all_event_mask);
        xw_put32(rep + 36, w->event_mask);
        xw_put16(rep + 40, (uint16_t)w->do_not_propagate);
        x11_send_reply(c, rep, 44U);
        break;
    }
    case X11_OP_DESTROY_WINDOW:
        x11_destroy_window(xw_u32(req + 4), 1);
        break;
    case X11_OP_DESTROY_SUBWINDOWS: {
        uint32_t parent = xw_u32(req + 4);
        int i;
        for (i = 0; i < X11_MAX_WINDOWS; i++) {
            if (x11_windows[i].used && x11_windows[i].parent == parent)
                x11_destroy_window(x11_windows[i].id, 1);
        }
        break;
    }
    case X11_OP_CHANGE_SAVE_SET:
        break;
    case X11_OP_REPARENT_WINDOW: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        uint32_t np = xw_u32(req + 8);
        if (w != NULL && np != 0U && x11_window_at(np) != NULL && w->frame_id == 0U) {
            w->parent = np;
            w->x = xw_i16(req + 12);
            w->y = xw_i16(req + 14);
            x11_send_configure_notify(w);
        }
        break;
    }
    case X11_OP_MAP_WINDOW: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        if (w != NULL)
            x11_map_window(w);
        break;
    }
    case X11_OP_MAP_SUBWINDOWS: {
        uint32_t parent = xw_u32(req + 4);
        int i;
        for (i = 0; i < X11_MAX_WINDOWS; i++) {
            if (x11_windows[i].used && x11_windows[i].parent == parent)
                x11_map_window(&x11_windows[i]);
        }
        break;
    }
    case X11_OP_UNMAP_WINDOW: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        if (w != NULL)
            x11_unmap_window(w);
        break;
    }
    case X11_OP_UNMAP_SUBWINDOWS: {
        uint32_t parent = xw_u32(req + 4);
        int i;
        for (i = 0; i < X11_MAX_WINDOWS; i++) {
            if (x11_windows[i].used && x11_windows[i].parent == parent)
                x11_unmap_window(&x11_windows[i]);
        }
        break;
    }
    case X11_OP_CONFIGURE_WINDOW: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        if (w != NULL)
            x11_configure_window(w, xw_u16(req + 8), req + 12);
        break;
    }
    case X11_OP_CIRCULATE_WINDOW: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        if (w != NULL)
            x11_raise_window(w);
        break;
    }
    case X11_OP_GET_GEOMETRY: {
        uint32_t d = xw_u32(req + 4);
        struct x11_window *w = x11_window_at(d);
        struct x11_pixmap *pm = x11_pixmap_at(d);
        uint8_t rep[32];
        if (w == NULL && pm == NULL) {
            x11_send_error(c, X11_ERR_DRAWABLE, (uint16_t)seq, d, op, 0);
            break;
        }
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = w != NULL ? w->depth : pm->depth;
        xw_put32(rep + 8, X11_ROOT_WINDOW);
        if (w != NULL) {
            xw_put16(rep + 12, (uint16_t)w->x);
            xw_put16(rep + 14, (uint16_t)w->y);
            xw_put16(rep + 16, w->w);
            xw_put16(rep + 18, w->h);
            xw_put16(rep + 20, w->bw);
        } else {
            xw_put16(rep + 12, 0U);
            xw_put16(rep + 14, 0U);
            xw_put16(rep + 16, pm->w);
            xw_put16(rep + 18, pm->h);
            xw_put16(rep + 20, 0U);
        }
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_QUERY_TREE: {
        uint32_t win_id = xw_u32(req + 4);
        struct x11_window *w = x11_window_at(win_id);
        uint8_t rep[32 + X11_MAX_WINDOWS * 4];
        int i, n = 0, off = 32;
        if (w == NULL) {
            x11_send_error(c, X11_ERR_WINDOW, (uint16_t)seq, win_id, op, 0);
            break;
        }
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        xw_put32(rep + 8, X11_ROOT_WINDOW);
        xw_put32(rep + 12, w->parent);
        for (i = 0; i < X11_MAX_WINDOWS; i++) {
            if (x11_windows[i].used && x11_windows[i].parent == win_id) {
                xw_put32(rep + off, x11_windows[i].id);
                off += 4;
                n++;
            }
        }
        xw_put16(rep + 16, (uint16_t)n);
        xw_put32(rep + 4, (uint32_t)n);
        x11_send_reply(c, rep, (uint32_t)off);
        break;
    }
    case X11_OP_INTERN_ATOM: {
        uint32_t n = xw_u16(req + 4);
        char name[64];
        uint32_t alen;
        uint8_t rep[32];
        if (n >= sizeof(name))
            n = sizeof(name) - 1U;
        if (8U + n > len)
            n = len > 8U ? len - 8U : 0U;
        memcpy(name, req + 8, n);
        name[n] = '\0';
        alen = x11_atom_intern(name, req[1] != 0U);
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        xw_put32(rep + 8, alen);
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_GET_ATOM_NAME: {
        const char *nm = x11_atom_name(xw_u32(req + 4));
        uint8_t rep[32 + 64];
        uint32_t n;
        if (nm == NULL) {
            x11_send_error(c, X11_ERR_ATOM, (uint16_t)seq, xw_u32(req + 4), op, 0);
            break;
        }
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        n = (uint32_t)strlen(nm);
        xw_put16(rep + 8, (uint16_t)n);
        memcpy(rep + 32, nm, n);
        xw_put32(rep + 4, xw_pad4(n) / 4U);
        x11_send_reply(c, rep, 32U + xw_pad4(n));
        break;
    }
    case X11_OP_CHANGE_PROPERTY: {
        uint8_t mode = req[1];
        uint32_t win_id = xw_u32(req + 4);
        uint32_t prop = xw_u32(req + 8);
        uint32_t type = xw_u32(req + 12);
        uint8_t format = req[16];
        uint32_t nitems = xw_u32(req + 20);
        uint32_t nbytes = nitems * (format / 8U);
        if (24U + nbytes > len)
            nbytes = len > 24U ? len - 24U : 0U;
        if (x11_set_property(win_id, prop, type, format, nbytes, req + 24, mode, 1) < 0)
            x11_send_error(c, X11_ERR_WINDOW, (uint16_t)seq, win_id, op, 0);
        break;
    }
    case X11_OP_DELETE_PROPERTY:
        x11_delete_property(xw_u32(req + 4), xw_u32(req + 8), 1);
        break;
    case X11_OP_GET_PROPERTY: {
        uint8_t del = req[1];
        uint32_t win_id = xw_u32(req + 4);
        uint32_t prop = xw_u32(req + 8);
        uint32_t req_type = xw_u32(req + 12);
        uint32_t long_off = xw_u32(req + 16);
        uint32_t long_len = xw_u32(req + 20);
        struct x11_prop *p = x11_find_prop(win_id, prop);
        uint8_t rep[32 + 512];
        uint32_t total, copy_bytes, off;
        if (p == NULL || (req_type != 0U && p->type != req_type)) {
            memset(rep, 0, sizeof(rep));
            rep[0] = 1;
            xw_put32(rep + 8, req_type != 0U ? req_type : 0U);
            x11_send_reply_raw(c, rep);
            if (del && p != NULL)
                x11_delete_property(win_id, prop, 1);
            break;
        }
        total = p->nbytes;
        off = long_off * 4U;
        if (off > total)
            off = total;
        copy_bytes = total - off;
        if (long_len != 0U && copy_bytes > long_len * 4U)
            copy_bytes = long_len * 4U;
        if (copy_bytes > 512U)
            copy_bytes = 512U;
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = p->format;
        xw_put32(rep + 8, p->type);
        xw_put32(rep + 12, total - off - copy_bytes);
        xw_put32(rep + 16, copy_bytes / (p->format / 8U));
        if (copy_bytes > 0U && p->data != NULL)
            memcpy(rep + 32, p->data + off, copy_bytes);
        xw_put32(rep + 4, xw_pad4(copy_bytes) / 4U);
        x11_send_reply(c, rep, 32U + xw_pad4(copy_bytes));
        if (del)
            x11_delete_property(win_id, prop, 1);
        break;
    }
    case X11_OP_LIST_PROPERTIES: {
        uint32_t win_id = xw_u32(req + 4);
        struct x11_window *w = x11_window_at(win_id);
        uint8_t rep[32 + X11_MAX_PROPS * 4];
        int i, n = 0, off = 32;
        if (w == NULL) {
            x11_send_error(c, X11_ERR_WINDOW, (uint16_t)seq, win_id, op, 0);
            break;
        }
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        for (i = 0; i < X11_MAX_PROPS; i++) {
            if (w->props[i].used) {
                xw_put32(rep + off, w->props[i].atom);
                off += 4;
                n++;
            }
        }
        xw_put32(rep + 4, (uint32_t)n);
        x11_send_reply(c, rep, (uint32_t)off);
        break;
    }
    case X11_OP_SET_SELECTION_OWNER:
        x11_selection_set_owner(xw_u32(req + 8), xw_u32(req + 4));
        break;
    case X11_OP_GET_SELECTION_OWNER: {
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        xw_put32(rep + 8, x11_selection_owner(xw_u32(req + 4)));
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_CONVERT_SELECTION:
        x11_selection_convert(xw_u32(req + 4), xw_u32(req + 8), xw_u32(req + 12),
                              xw_u32(req + 16), xw_u32(req + 20));
        break;
    case X11_OP_SEND_EVENT: {
        uint32_t dest = xw_u32(req + 4);
        uint32_t mask = xw_u32(req + 8);
        const uint8_t *ev = req + 12;
        if (len >= 44U) {
            if (dest == 1U) { /* PointerRoot */
                dest = x11_focus_window;
            }
            if (dest == X11_ROOT_WINDOW) {
                int i;
                for (i = 0; i < X11_MAX_CLIENTS; i++) {
                    if (x11_clients[i].used)
                        emit_to_client(i, ev);
                }
            } else {
                struct x11_window *w = x11_window_at(dest);
                if (w != NULL && w->client >= 0) {
                    if (mask == 0U || (w->event_mask & mask) != 0U)
                        emit_to_client(w->client, ev);
                }
            }
        }
        break;
    }
    case X11_OP_GRAB_POINTER: {
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 0;
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_UNGRAB_POINTER:
    case X11_OP_GRAB_BUTTON:
    case X11_OP_UNGRAB_BUTTON:
    case X11_OP_CHANGE_ACTIVE_GRAB:
    case X11_OP_UNGRAB_KEYBOARD:
    case X11_OP_GRAB_KEY:
    case X11_OP_UNGRAB_KEY:
    case X11_OP_ALLOW_EVENTS:
    case X11_OP_GRAB_SERVER:
    case X11_OP_UNGRAB_SERVER:
    case X11_OP_NO_OPERATION:
    case X11_OP_BELL:
    case X11_OP_OPEN_FONT:
    case X11_OP_CLOSE_FONT:
    case X11_OP_FREE_COLORMAP:
    case X11_OP_FREE_COLORS:
        break;
    case X11_OP_GRAB_KEYBOARD: {
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 0;
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_QUERY_POINTER: {
        struct x11_window *w = x11_window_at(xw_u32(req + 4));
        uint8_t rep[32];
        int ax = 0, ay = 0;
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 1;
        xw_put32(rep + 8, X11_ROOT_WINDOW);
        xw_put16(rep + 16, (uint16_t)(int16_t)x11_pointer_x);
        xw_put16(rep + 18, (uint16_t)(int16_t)x11_pointer_y);
        if (w != NULL) {
            x11_window_abs_xy(w, &ax, &ay);
            xw_put16(rep + 20, (uint16_t)(int16_t)(x11_pointer_x - ax));
            xw_put16(rep + 22, (uint16_t)(int16_t)(x11_pointer_y - ay));
        }
        xw_put16(rep + 24, (uint16_t)(x11_buttons & 7U));
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_GET_MOTION_EVENTS: {
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_TRANSLATE_COORDS: {
        struct x11_window *src = x11_window_at(xw_u32(req + 4));
        struct x11_window *dst = x11_window_at(xw_u32(req + 8));
        int sx = xw_i16(req + 12), sy = xw_i16(req + 14);
        int sax = 0, say = 0, dax = 0, day = 0;
        uint8_t rep[32];
        if (src != NULL) x11_window_abs_xy(src, &sax, &say);
        if (dst != NULL) x11_window_abs_xy(dst, &dax, &day);
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 1;
        xw_put16(rep + 12, (uint16_t)(int16_t)(sax + sx - dax));
        xw_put16(rep + 14, (uint16_t)(int16_t)(say + sy - day));
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_WARP_POINTER: {
        uint32_t dest = xw_u32(req + 4);
        struct x11_window *w = x11_window_at(dest);
        int ax = 0, ay = 0;
        int px = xw_i16(req + 20), py = xw_i16(req + 22);
        if (w != NULL) {
            x11_window_abs_xy(w, &ax, &ay);
            px += ax;
            py += ay;
        } else {
            px = xw_i16(req + 24);
            py = xw_i16(req + 26);
        }
        if (px < 0) px = 0;
        if (py < 0) py = 0;
        if (px >= (int)x11_screen_width) px = (int)x11_screen_width - 1;
        if (py >= (int)x11_screen_height) py = (int)x11_screen_height - 1;
        x11_pointer_x = px;
        x11_pointer_y = py;
        break;
    }
    case X11_OP_SET_INPUT_FOCUS: {
        uint32_t fw = xw_u32(req + 4);
        if (fw == 0U || fw == 1U)
            x11_focus_set(0U, 1);
        else if (x11_window_at(fw) != NULL)
            x11_focus_set(fw, 1);
        break;
    }
    case X11_OP_GET_INPUT_FOCUS: {
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 0;
        xw_put32(rep + 8, x11_focus_window);
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_QUERY_KEYMAP: {
        uint8_t rep[40];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        xw_put32(rep + 4, 2U);
        x11_send_reply(c, rep, 40U);
        break;
    }
    case X11_OP_CREATE_PIXMAP: {
        uint32_t pid = xw_u32(req + 4);
        uint16_t pw = xw_u16(req + 12), ph = xw_u16(req + 14);
        int slot = find_or_alloc_pixmap(pid, c);
        int mm = 0;
        if (slot < 0) {
            x11_send_error(c, X11_ERR_ALLOC, (uint16_t)seq, pid, op, 0);
            break;
        }
        memset(&x11_pixmaps[slot], 0, sizeof(x11_pixmaps[slot]));
        x11_pixmaps[slot].used = 1;
        x11_pixmaps[slot].id = pid;
        x11_pixmaps[slot].client = c;
        x11_pixmaps[slot].w = pw;
        x11_pixmaps[slot].h = ph;
        x11_pixmaps[slot].depth = req[1] ? req[1] : 24U;
        x11_pixmaps[slot].pixels = x11_alloc_pixels(pw, ph, &mm);
        x11_pixmaps[slot].pixels_mmapped = mm;
        break;
    }
    case X11_OP_FREE_PIXMAP: {
        struct x11_pixmap *pm = x11_pixmap_at(xw_u32(req + 4));
        if (pm != NULL) {
            if (pm->pixels != NULL)
                x11_free_pixels(pm->pixels, pm->w, pm->h, pm->pixels_mmapped);
            pm->used = 0;
        }
        break;
    }
    case X11_OP_CREATE_GC: {
        uint32_t gid = xw_u32(req + 4);
        int slot = find_or_alloc_gc(gid, c);
        if (slot < 0) {
            x11_send_error(c, X11_ERR_ALLOC, (uint16_t)seq, gid, op, 0);
            break;
        }
        memset(&x11_gcs[slot], 0, sizeof(x11_gcs[slot]));
        x11_gcs[slot].used = 1;
        x11_gcs[slot].id = gid;
        x11_gcs[slot].client = c;
        gc_apply_defaults(&x11_gcs[slot]);
        gc_parse_values(&x11_gcs[slot], xw_u32(req + 12), req + 16);
        break;
    }
    case X11_OP_CHANGE_GC: {
        struct x11_gc *g = x11_gc_at(xw_u32(req + 4));
        if (g != NULL)
            gc_parse_values(g, xw_u32(req + 8), req + 12);
        break;
    }
    case X11_OP_COPY_GC: {
        struct x11_gc *src = x11_gc_at(xw_u32(req + 4));
        struct x11_gc *dst = x11_gc_at(xw_u32(req + 8));
        if (src != NULL && dst != NULL)
            gc_parse_values(dst, xw_u32(req + 12), req + 16);
        break;
    }
    case X11_OP_SET_DASHES:
    case X11_OP_SET_CLIP_RECTANGLES:
        break;
    case X11_OP_FREE_GC: {
        struct x11_gc *g = x11_gc_at(xw_u32(req + 4));
        if (g != NULL)
            g->used = 0;
        break;
    }
    case X11_OP_ALLOC_COLOR: {
        uint16_t r = xw_u16(req + 8), g = xw_u16(req + 10), b = xw_u16(req + 12);
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        xw_put16(rep + 8, r);
        xw_put16(rep + 10, g);
        xw_put16(rep + 12, b);
        xw_put32(rep + 16, 0xff000000U | ((uint32_t)(r >> 8) << 16) |
                            ((uint32_t)(g >> 8) << 8) | (uint32_t)(b >> 8));
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_ALLOC_NAMED_COLOR:
    case X11_OP_LOOKUP_COLOR: {
        uint32_t n = xw_u16(req + 8);
        char name[32];
        uint16_t r = 0, g = 0, b = 0;
        uint8_t rep[32];
        if (n >= sizeof(name)) n = sizeof(name) - 1U;
        if (12U + n > len) n = len > 12U ? len - 12U : 0U;
        memcpy(name, req + 12, n);
        name[n] = '\0';
        if (name[0] == '#' && n >= 4U) {
            unsigned int hex = 0;
            uint32_t i;
            for (i = 1U; i < n && i < 7U; i++) {
                char ch = name[i];
                unsigned int d = 0;
                if (ch >= '0' && ch <= '9') d = (unsigned int)(ch - '0');
                else if (ch >= 'a' && ch <= 'f') d = (unsigned int)(ch - 'a' + 10);
                else if (ch >= 'A' && ch <= 'F') d = (unsigned int)(ch - 'A' + 10);
                hex = hex * 16U + d;
            }
            if (n >= 7U && n == 7U) {
                r = (uint16_t)(((hex >> 16) & 0xffU) * 257U);
                g = (uint16_t)(((hex >> 8) & 0xffU) * 257U);
                b = (uint16_t)((hex & 0xffU) * 257U);
            } else {
                r = (uint16_t)(((hex >> 8) & 0xfU) * 4369U);
                g = (uint16_t)(((hex >> 4) & 0xfU) * 4369U);
                b = (uint16_t)((hex & 0xfU) * 4369U);
            }
        } else if (strcmp(name, "white") == 0) {
            r = g = b = 0xffffU;
        } else if (strcmp(name, "black") == 0) {
            r = g = b = 0;
        } else if (strcmp(name, "red") == 0) {
            r = 0xffffU;
        } else if (strcmp(name, "green") == 0) {
            g = 0xffffU;
        } else if (strcmp(name, "blue") == 0) {
            b = 0xffffU;
        }
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        xw_put16(rep + 8, r);
        xw_put16(rep + 10, g);
        xw_put16(rep + 12, b);
        xw_put16(rep + 16, r);
        xw_put16(rep + 18, g);
        xw_put16(rep + 20, b);
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_QUERY_EXTENSION: {
        uint32_t n = xw_u16(req + 4);
        char name[32];
        uint8_t rep[32];
        uint8_t present = 0, major = 0, ev = 0, err = 0;
        if (n >= sizeof(name)) n = sizeof(name) - 1U;
        if (8U + n > len) n = len > 8U ? len - 8U : 0U;
        memcpy(name, req + 8, n);
        name[n] = '\0';
        if (strcmp(name, "SHAPE") == 0) {
            present = 1; major = X11_EXT_SHAPE_OPCODE;
            ev = X11_EXT_SHAPE_EVENT_BASE; err = X11_EXT_SHAPE_ERROR_BASE;
        } else if (strcmp(name, "RANDR") == 0) {
            present = 1; major = X11_EXT_RANDR_OPCODE;
            ev = X11_EXT_RANDR_EVENT_BASE; err = X11_EXT_RANDR_ERROR_BASE;
        } else if (strcmp(name, "RENDER") == 0) {
            present = 1; major = X11_EXT_RENDER_OPCODE;
            ev = X11_EXT_RENDER_EVENT_BASE; err = X11_EXT_RENDER_ERROR_BASE;
        }
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = present;
        rep[8] = major;
        rep[9] = ev;
        rep[10] = err;
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_LIST_EXTENSIONS: {
        static const char *const exts[] = { "SHAPE", "RANDR", "RENDER" };
        uint8_t rep[64];
        uint32_t off = 32U;
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 3U;
        {
            uint32_t i;
            for (i = 0; i < 3U; i++) {
                uint32_t n = (uint32_t)strlen(exts[i]);
                rep[off++] = (uint8_t)n;
                memcpy(rep + off, exts[i], n);
                off += xw_pad4(n);
            }
        }
        xw_put32(rep + 4, (off - 32U) / 4U);
        x11_send_reply(c, rep, off);
        break;
    }
    case X11_OP_SET_CLOSE_DOWN_MODE:
        break;
    case X11_OP_KILL_CLIENT:
        break;
    case X11_OP_SET_POINTER_MAP: {
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 0;
        x11_send_reply_raw(c, rep);
        break;
    }
    case X11_OP_GET_POINTER_MAP: {
        uint8_t rep[32 + 4];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 3;
        rep[32] = 1;
        rep[33] = 2;
        rep[34] = 3;
        xw_put32(rep + 4, 1U);
        x11_send_reply(c, rep, 36U);
        break;
    }
    case X11_OP_SET_MODIFIER_MAP: {
        uint8_t rep[32];
        memset(rep, 0, sizeof(rep));
        rep[0] = 1;
        rep[1] = 0;
        x11_send_reply_raw(c, rep);
        break;
    }
    default:
        if (op == X11_EXT_SHAPE_OPCODE) {
            handle_shape_req(c, req, len);
        } else if (op == X11_EXT_RANDR_OPCODE) {
            handle_randr_req(c, req, len);
        } else if (op == X11_EXT_RENDER_OPCODE) {
            handle_render_req(c, req, len);
        } else if (op >= X11_OP_CLEAR_AREA && op <= X11_OP_POLY_TEXT16) {
            handle_draw_request(c, req, len);
        } else {
            x11_send_error(c, X11_ERR_REQUEST, (uint16_t)seq, len, op, 0);
        }
        break;
    }
}

/* ---------- connection buffer handling ---------- */

static void client_consume(int c, uint32_t n)
{
    struct x11_client *cl = &x11_clients[c];
    if (n >= cl->inlen) {
        cl->inlen = 0;
        return;
    }
    memmove(cl->inbuf, cl->inbuf + n, cl->inlen - n);
    cl->inlen -= n;
}

static int client_append(int c, const uint8_t *data, uint32_t n)
{
    struct x11_client *cl = &x11_clients[c];
    if (cl->inlen + n > cl->incap) {
        uint32_t ncap = cl->incap ? cl->incap : 8192U;
        uint8_t *nb;
        while (ncap < cl->inlen + n)
            ncap *= 2U;
        if (ncap > 262144U)
            return -1;
        nb = (uint8_t *)realloc(cl->inbuf, ncap);
        if (nb == NULL)
            return -1;
        cl->inbuf = nb;
        cl->incap = ncap;
    }
    memcpy(cl->inbuf + cl->inlen, data, n);
    cl->inlen += n;
    return 0;
}

static void process_client_buffer(int c)
{
    struct x11_client *cl = &x11_clients[c];
    for (;;) {
        if (!cl->setup_done) {
            uint32_t nlen, dlen, total, i;
            uint8_t order;
            if (cl->inlen < 12U)
                return;
            order = cl->inbuf[0];
            if (order != 0x6cU && order != 0x42U) {
                x11_drop_client(c);
                return;
            }
            if (order == 0x42U) {
                send_setup_failure(c, "Big-endian clients are not supported");
                x11_drop_client(c);
                return;
            }
            nlen = xw_u16(cl->inbuf + 6);
            dlen = xw_u16(cl->inbuf + 8);
            total = 12U + xw_pad4(nlen) + xw_pad4(dlen);
            if (cl->inlen < total)
                return;
            cl->setup_done = 1;
            cl->seq = 0;
            for (i = 0; i < 12U + total; i++)
                ; /* no-op to keep loop structure clear */
            client_consume(c, total);
            send_setup_success(c);
            continue;
        }
        if (cl->inlen < 4U)
            return;
        {
            uint32_t rlen = (uint32_t)xw_u16(cl->inbuf + 2) * 4U;
            if (rlen < 4U || rlen > 262144U) {
                x11_drop_client(c);
                return;
            }
            if (cl->inlen < rlen)
                return;
            handle_request(c, cl->inbuf, rlen);
            client_consume(c, rlen);
        }
    }
}

static void client_readable(int c)
{
    uint8_t tmp[2048];
    for (;;) {
        struct v7_sock_req req;
        int n;
        memset(&req, 0, sizeof(req));
        req.op = V7_SOCKOP_RECV;
        req.a0 = x11_clients[c].fd;
        req.a1 = (int32_t)sizeof(tmp);
        req.buf = tmp;
        n = v7_socketcall(&req);
        if (n <= 0) {
            if (x11_clients[c].inlen > 0U)
                process_client_buffer(c);
            x11_drop_client(c);
            return;
        }
        if (client_append(c, tmp, (uint32_t)n) < 0) {
            x11_drop_client(c);
            return;
        }
        process_client_buffer(c);
        if (!x11_clients[c].used)
            return;
        process_client_buffer(c);
        if (n < (int)sizeof(tmp))
            break;
    }
}

/* ---------- main ---------- */

static void init_root_window(void)
{
    int i;
    for (i = 0; i < X11_MAX_WINDOWS; i++) {
        if (!x11_windows[i].used) {
            struct x11_window *r = &x11_windows[i];
            memset(r, 0, sizeof(*r));
            r->used = 1;
            r->id = X11_ROOT_WINDOW;
            r->client = -1;
            r->is_root = 1;
            r->parent = 0U;
            r->w = (uint16_t)x11_screen_width;
            r->h = (uint16_t)x11_screen_height;
            r->depth = 24U;
            r->mapped = 1;
            r->workspace = 1;
            r->z = 0;
            return;
        }
    }
}

int x11_server_main(void)
{
    int srv_fd;
    uint32_t sreq_out;
    int i;

    atoms_init();
    for (i = 0; i < X11_MAX_CLIENTS; i++) {
        memset(&x11_clients[i], 0, sizeof(x11_clients[i]));
        x11_clients[i].fd = -1;
    }
    if (x11_fb_init() < 0)
        return 1;
    init_root_window();
    x11_time_now = x11_now_sec();

    v7_unlink(X11_SOCK_PATH);
    {
        struct v7_sock_req sreq;
        memset(&sreq, 0, sizeof(sreq));
        sreq.op = V7_SOCKOP_SOCKET;
        sreq.a0 = V7_AF_UNIX;
        sreq.a1 = V7_SOCK_STREAM;
        srv_fd = v7_socketcall(&sreq);
        if (srv_fd < 0) {
            printf("FAIL Xorg: socket failed\n");
            return 1;
        }
        memset(&sreq, 0, sizeof(sreq));
        sreq.op = V7_SOCKOP_BIND;
        sreq.a0 = srv_fd;
        strncpy(sreq.path, X11_SOCK_PATH, sizeof(sreq.path) - 1U);
        if (v7_socketcall(&sreq) < 0) {
            printf("FAIL Xorg: bind failed\n");
            return 1;
        }
        memset(&sreq, 0, sizeof(sreq));
        sreq.op = V7_SOCKOP_LISTEN;
        sreq.a0 = srv_fd;
        sreq.a1 = 8;
        if (v7_socketcall(&sreq) < 0) {
            printf("FAIL Xorg: listen failed\n");
            return 1;
        }
    }
    (void)sreq_out;
    x11_render_all();
    printf("REUNIX_XORG_READY %ux%ux32\n", x11_screen_width, x11_screen_height);
    printf("REUNIX_X11_SERVER X11 %u.%u extensions SHAPE=1.1 RANDR=1.2 RENDER=0.11\n",
           X11_PROTO_MAJOR, X11_PROTO_MINOR);
    fflush(stdout);

    for (;;) {
        struct v7_pollfd pfds[X11_MAX_CLIENTS + 1];
        int map_idx[X11_MAX_CLIENTS + 1];
        uint32_t nfds = 0;
        int dirty = 0;

        pfds[nfds].fd = srv_fd;
        pfds[nfds].events = V7_POLLIN;
        pfds[nfds].revents = 0;
        map_idx[nfds++] = -1;
        for (i = 0; i < X11_MAX_CLIENTS; i++) {
            if (x11_clients[i].used) {
                pfds[nfds].fd = x11_clients[i].fd;
                pfds[nfds].events = V7_POLLIN;
                pfds[nfds].revents = 0;
                map_idx[nfds++] = i;
            }
        }
        if (v7_poll(pfds, nfds, 40) > 0) {
            if (pfds[0].revents & V7_POLLIN) {
                struct v7_sock_req areq;
                int cfd;
                memset(&areq, 0, sizeof(areq));
                areq.op = V7_SOCKOP_ACCEPT;
                areq.a0 = srv_fd;
                cfd = v7_socketcall(&areq);
                if (cfd >= 0) {
                    int placed = 0;
                    for (i = 0; i < X11_MAX_CLIENTS; i++) {
                        if (!x11_clients[i].used) {
                            memset(&x11_clients[i], 0, sizeof(x11_clients[i]));
                            x11_clients[i].used = 1;
                            x11_clients[i].fd = cfd;
                            x11_clients[i].resource_base = 0x10000000U + (uint32_t)i * 0x00200000U;
                            x11_clients[i].resource_mask = X11_ID_MASK;
                            placed = 1;
                            break;
                        }
                    }
                    if (!placed)
                        v7_close(cfd);
                    dirty = 1;
                }
            }
            for (i = 1; i < (int)nfds; i++) {
                if (pfds[i].revents & (V7_POLLIN | V7_POLLHUP | V7_POLLERR)) {
                    int c = map_idx[i];
                    if (x11_clients[c].used) {
                        client_readable(c);
                        dirty = 1;
                    }
                }
            }
        }
        {
            uint32_t before = x11_time_now;
            x11_input_poll();
            if (x11_time_now != before)
                dirty = 1;
        }
        /* Redraw whenever input changed or the cursor/window state may have
         * changed; client draw requests always set dirty above. */
        if (dirty)
            x11_render_all();
        else if (x11_pointer_x >= 0)
            x11_render_all();
    }
    return 0;
}
