/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/UAppsExtra.h"

#include <stdio.h>
#include <string.h>

#include "reunix/rtc_math.h"
#include "ude/ude_catalog.h"
#include "ude/ude_font.h"
#include "ude/ude_menu.h"
#include "ude/ude_platform.h"

#define EXTRA_MAX_FILES 48

static const ude_color extra_bg = {22, 30, 44};
static const ude_color extra_panel = {30, 42, 62};
static const ude_color extra_panel_hi = {38, 54, 80};
static const ude_color extra_border = {62, 86, 120};
static const ude_color extra_text = {228, 238, 248};
static const ude_color extra_muted = {142, 160, 182};
static const ude_color extra_accent = {56, 189, 248};
static const ude_color extra_accent_text = {12, 22, 34};
static const ude_color extra_good = {52, 211, 153};

static bool extra_point_in_rect(int x, int y, ude_rect rect)
{
    return x >= rect.x && y >= rect.y && x < rect.x + rect.width && y < rect.y + rect.height;
}

static void extra_button(ude_framebuffer *fb, ude_rect rect, const char *label, bool primary)
{
    ude_color fill = primary ? extra_accent : extra_panel_hi;
    ude_color text = primary ? extra_accent_text : extra_text;

    ude_fb_fill_rect(fb, rect, fill);
    ude_fb_draw_outline(fb, rect, 1, primary ? extra_accent : extra_border);
    ude_fb_draw_text(fb, rect.x + (rect.width - ude_font_text_width(label, 1)) / 2,
                     rect.y + (rect.height - ude_font_text_height(1)) / 2, label, text, 1, rect);
}

static void extra_draw_multiline(ude_framebuffer *fb, ude_rect area, const char *text,
                                 ude_color color, int max_lines)
{
    char line[128];
    int length = 0;
    int row = 0;

    if (text == NULL) {
        return;
    }
    for (const char *cursor = text; ; cursor++) {
        if (*cursor == '\n' || *cursor == '\0') {
            line[length] = '\0';
            if (row < max_lines) {
                ude_fb_draw_text(fb, area.x, area.y + row * 14, line, color, 1, area);
            }
            row++;
            length = 0;
            if (*cursor == '\0' || row >= max_lines) {
                break;
            }
        } else if (length < (int)sizeof(line) - 1) {
            line[length++] = *cursor;
        }
    }
}

static void extra_format_size(char *buffer, size_t capacity, uint32_t kib)
{
    if (kib >= 1024U) {
        snprintf(buffer, capacity, "%u.%u MiB", kib / 1024U, (kib % 1024U) * 10U / 1024U);
    } else {
        snprintf(buffer, capacity, "%u KiB", kib);
    }
}

static void extra_sanitize_path(const char *input, char *output, size_t capacity)
{
    size_t out = 0;

    if (output == NULL || capacity == 0) {
        return;
    }
    if (input == NULL) {
        output[0] = '\0';
        return;
    }
    for (size_t index = 0; input[index] != '\0'; index++) {
        char ch = input[index];

        if (out + 2 >= capacity) {
            break;
        }
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '.' || ch == '_' || ch == '-' || ch == '/') {
            output[out++] = ch;
        }
    }
    output[out] = '\0';
}

/* -------------------------------------------------------------------------
 * Archive manager: cpio + compress front-end
 * ------------------------------------------------------------------------- */

typedef struct archive_state {
    char directory[UDE_PATH_CAPACITY];
    ude_directory_entry entries[EXTRA_MAX_FILES];
    int count;
    int selected;
    char output[1024];
    char status[512];
} archive_state;

static archive_state archive_ctx;

static void archive_refresh(void)
{
    char error[UDE_ERROR_CAPACITY] = {0};
    int count;

    count = ude_platform_list_directory(archive_ctx.directory, archive_ctx.entries,
                                        EXTRA_MAX_FILES, error, sizeof(error));
    archive_ctx.count = count > 0 ? count : 0;
    if (archive_ctx.selected >= archive_ctx.count) {
        archive_ctx.selected = archive_ctx.count > 0 ? archive_ctx.count - 1 : 0;
    }
    if (count < 0) {
        snprintf(archive_ctx.status, sizeof(archive_ctx.status), "%s", error);
    } else {
        snprintf(archive_ctx.status, sizeof(archive_ctx.status), "%d items in %s",
                 archive_ctx.count, archive_ctx.directory);
    }
}

static void archive_run(const char *command, const char *status)
{
    char output[1024];

    output[0] = '\0';
    if (!ude_platform_run_command(command, output, sizeof(output))) {
        snprintf(archive_ctx.output, sizeof(archive_ctx.output), "Command failed");
        snprintf(archive_ctx.status, sizeof(archive_ctx.status), "Command failed");
        return;
    }
    snprintf(archive_ctx.output, sizeof(archive_ctx.output), "%s", output);
    snprintf(archive_ctx.status, sizeof(archive_ctx.status), "%s", status);
}

static int archive_button_count(void)
{
    return 6;
}

static ude_rect archive_button_rect(ude_rect area, int index)
{
    static const char *const labels[6] = {
        "Compress", "Uncompress", "Pack cpio", "List cpio", "Extract", "Refresh"
    };
    int width = (area.width - 16 - (archive_button_count() - 1) * 4) / archive_button_count();
    (void)labels;
    return ude_rect_make(area.x + 8 + index * (width + 4), area.y + area.height - 86, width, 22);
}

static void archive_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    archive_state *state = (archive_state *)context;
    char header[300];
    int list_top = area.y + 26;
    int list_height = area.height - 126;
    int rows = list_height / 16;
    int first = 0;

    (void)window;
    ude_fb_fill_rect(fb, area, extra_bg);
    snprintf(header, sizeof(header), "Archive manager - %s", state->directory);
    ude_fb_draw_text(fb, area.x + 8, area.y + 8, header, extra_text, 1, area);

    if (state->count == 0) {
        ude_fb_draw_text(fb, area.x + 12, list_top + 4,
                         "Directory is empty. Use Refresh.", extra_muted, 1, area);
    }
    if (state->selected >= first + rows) {
        first = state->selected - rows + 1;
    }
    for (int row = 0; row < rows && first + row < state->count; row++) {
        int index = first + row;
        ude_rect line = ude_rect_make(area.x + 6, list_top + row * 16, area.width - 12, 15);
        const ude_directory_entry *entry = &state->entries[index];
        if (index == state->selected) {
            ude_fb_fill_rect(fb, line, extra_panel_hi);
        }
        ude_fb_draw_text(fb, line.x + 4, line.y + 4, entry->name,
                         entry->is_directory ? extra_accent : extra_text, 1, line);
        {
            char size[24];
            snprintf(size, sizeof(size), "%u", (unsigned)entry->size);
            ude_fb_draw_text(fb, line.x + line.width - 70, line.y + 4, size, extra_muted, 1,
                             line);
        }
    }

    for (int index = 0; index < archive_button_count(); index++) {
        static const char *const labels[6] = {
            "Compress", "Uncompress", "Pack cpio", "List cpio", "Extract", "Refresh"
        };
        extra_button(fb, archive_button_rect(area, index), labels[index], index == 5);
    }

    {
        ude_rect pane = ude_rect_make(area.x + 8, area.y + area.height - 60, area.width - 16, 34);
        ude_fb_fill_rect(fb, pane, extra_panel);
        ude_fb_draw_outline(fb, pane, 1, extra_border);
        extra_draw_multiline(fb, ude_rect_make(pane.x + 4, pane.y + 3, pane.width - 8,
                                               pane.height - 4),
                             state->output[0] != '\0' ? state->output : state->status,
                             extra_muted, 2);
    }
    ude_fb_draw_text(fb, area.x + 8, area.y + area.height - 18, state->status, extra_muted, 1,
                     area);
}

static int archive_select_at(const archive_state *state, ude_rect area, int x, int y)
{
    int rows = (area.height - 126) / 16;
    int first = state->selected >= rows ? state->selected - rows + 1 : 0;

    for (int row = 0; row < rows && first + row < state->count; row++) {
        ude_rect line = ude_rect_make(area.x + 6, area.y + 26 + row * 16, area.width - 12, 15);

        if (extra_point_in_rect(x, y, line)) {
            return first + row;
        }
    }
    return -1;
}

static void archive_press_button(archive_state *state, int index)
{
    static const char *const statuses[5] = {
        "Compressed (file.Z written)",
        "Uncompressed (file.out written)",
        "Created archive.cpio",
        "Listed cpio archive",
        "Extracted to /tmp/ude-extract"
    };
    const char *name;
    char quoted[UDE_PATH_CAPACITY];
    char command[1536];
    const char *source = "archive.cpio";

    if (index == 5) {
        archive_refresh();
        return;
    }
    if (state->count == 0) {
        snprintf(state->status, sizeof(state->status), "Select a file first");
        return;
    }
    name = state->entries[state->selected].name;
    extra_sanitize_path(name, quoted, sizeof(quoted));
    if (index == 1) {
        size_t len = strlen(quoted);

        if (len <= 2 || strcmp(quoted + len - 2, ".Z") != 0) {
            snprintf(state->status, sizeof(state->status), "Select a .Z file");
            return;
        }
        quoted[len - 2] = '\0';
    }
    if (strstr(quoted, ".cpio") != NULL) {
        source = quoted;
    }
    switch (index) {
    case 0:
        snprintf(command, sizeof(command),
                 "cd '%s' && /bin/compress < '%s' > '%s.Z' && ls -l '%s.Z'",
                 state->directory, quoted, quoted, quoted);
        break;
    case 1:
        snprintf(command, sizeof(command),
                 "cd '%s' && /bin/compress -d < '%s.Z' > '%s.out' && ls -l '%s.out'",
                 state->directory, quoted, quoted, quoted);
        break;
    case 2:
        snprintf(command, sizeof(command),
                 "cd '%s' && /bin/ls | /bin/cpio -o > archive.cpio && ls -l archive.cpio",
                 state->directory);
        break;
    case 3:
        snprintf(command, sizeof(command), "cd '%s' && /bin/cpio -t < %s",
                 state->directory, source);
        break;
    default:
        snprintf(command, sizeof(command),
                 "mkdir /tmp/ude-extract; cd /tmp/ude-extract && /bin/cpio -i < %s/%s",
                 state->directory, source);
        break;
    }
    archive_run(command, statuses[index]);
}

static bool archive_event(ude_window *window, const ude_event *event, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    archive_state *state = (archive_state *)context;
    ude_rect area = ude_wm_window_content_area(window);
    int selected;

    if (event->type != UDE_EVENT_MOUSE_DOWN ||
        event->data.mouse.button != UDE_MOUSE_BUTTON_LEFT) {
        return false;
    }
    selected = archive_select_at(state, area, event->data.mouse.x, event->data.mouse.y);
    if (selected >= 0) {
        state->selected = selected;
        return true;
    }
    for (int index = 0; index < archive_button_count(); index++) {
        if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y,
                                 archive_button_rect(area, index))) {
            archive_press_button(state, index);
            return true;
        }
    }
    return true;
}

bool ude_app_open_archive(ude_window_manager *manager, const char *directory)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Archive");
    char error[UDE_ERROR_CAPACITY] = {0};
    ude_path_information info;

    memset(&archive_ctx, 0, sizeof(archive_ctx));
    snprintf(archive_ctx.directory, sizeof(archive_ctx.directory), "%s",
             directory != NULL && directory[0] != '\0' ? directory : "/");
    if (!ude_platform_get_path_information(archive_ctx.directory, &info, error, sizeof(error))) {
        snprintf(archive_ctx.directory, sizeof(archive_ctx.directory), "/");
    }
    archive_refresh();
    snprintf(archive_ctx.status, sizeof(archive_ctx.status),
             "cpio + compress ready - select an item");

    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &archive_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Archive", ude_rect_make(180, 100, 540, 350),
                                    UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = archive_draw;
    existing->handle_event = archive_event;
    existing->application_context = &archive_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * Screenshot tool
 * ------------------------------------------------------------------------- */

typedef struct screenshot_state {
    bool (*request)(void *);
    const char *(*status)(const void *);
    void *context;
    char local_status[128];
} screenshot_state;

static screenshot_state screenshot_ctx;

static void screenshot_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    const screenshot_state *state = (const screenshot_state *)context;
    const char *status = state->local_status;

    (void)window;
    if (state->status != NULL && state->context != NULL) {
        const char *current = state->status(state->context);
        if (current != NULL && current[0] != '\0') {
            status = current;
        }
    }
    ude_fb_fill_rect(fb, area, extra_bg);
    ude_fb_draw_text(fb, area.x + 12, area.y + 12, "Screenshot", extra_text, 1, area);
    ude_fb_draw_text(fb, area.x + 12, area.y + 36,
                     "Capture the full UDE framebuffer to a PPM file.", extra_muted, 1, area);
    extra_button(fb, ude_rect_make(area.x + 12, area.y + 62, 118, 30), "Capture", true);
    ude_fb_draw_text(fb, area.x + 12, area.y + 106, status, extra_good, 1, area);
    ude_fb_draw_text(fb, area.x + 12, area.y + 124,
                     "Open via Files or Viewer.", extra_muted, 1, area);
}

static bool screenshot_event(ude_window *window, const ude_event *event, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    screenshot_state *state = (screenshot_state *)context;
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect button = ude_rect_make(area.x + 12, area.y + 62, 118, 30);

    if (event->type == UDE_EVENT_MOUSE_DOWN &&
        event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT &&
        extra_point_in_rect(event->data.mouse.x, event->data.mouse.y, button)) {
        if (state->request != NULL && state->context != NULL && state->request(state->context)) {
            snprintf(state->local_status, sizeof(state->local_status), "Capturing...");
        } else {
            snprintf(state->local_status, sizeof(state->local_status), "Capture unavailable");
        }
        return true;
    }
    if (event->type == UDE_EVENT_KEY_DOWN &&
        (event->data.key.character == 'c' || event->data.key.character == 'C' ||
         event->data.key.keycode == UDE_KEY_ENTER)) {
        if (state->request != NULL && state->context != NULL && state->request(state->context)) {
            snprintf(state->local_status, sizeof(state->local_status), "Capturing...");
        }
        return true;
    }
    return false;
}

bool ude_app_open_screenshot(ude_window_manager *manager, bool (*request)(void *),
                             const char *(*status)(const void *), void *context)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Screenshot");

    memset(&screenshot_ctx, 0, sizeof(screenshot_ctx));
    screenshot_ctx.request = request;
    screenshot_ctx.status = status;
    screenshot_ctx.context = context;
    snprintf(screenshot_ctx.local_status, sizeof(screenshot_ctx.local_status),
             "Ready - press Capture");

    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &screenshot_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Screenshot",
                                    ude_rect_make(420, 190, 340, 170), UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = screenshot_draw;
    existing->handle_event = screenshot_event;
    existing->application_context = &screenshot_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * Disk usage analyzer
 * ------------------------------------------------------------------------- */

typedef struct du_entry {
    char name[64];
    uint32_t size;
} du_entry;

typedef struct diskusage_state {
    char directory[UDE_PATH_CAPACITY];
    ude_mount_info mounts[8];
    int mount_count;
    du_entry entries[12];
    int entry_count;
    uint32_t total_bytes;
    uint32_t largest;
} diskusage_state;

static diskusage_state diskusage_ctx;

static void extra_copy_bounded(char *destination, size_t capacity, const char *source)
{
    size_t index = 0;

    if (destination == NULL || capacity == 0 || source == NULL) {
        return;
    }
    while (index + 1 < capacity && source[index] != '\0') {
        destination[index] = source[index];
        index++;
    }
    destination[index] = '\0';
}

static void diskusage_refresh(void)
{
    char error[UDE_ERROR_CAPACITY] = {0};
    static ude_directory_entry listing[UDE_DIRECTORY_ENTRY_CAPACITY];
    int count;

    diskusage_ctx.mount_count = ude_platform_get_mounts(diskusage_ctx.mounts, 8);
    diskusage_ctx.entry_count = 0;
    diskusage_ctx.total_bytes = 0;
    diskusage_ctx.largest = 0;

    count = ude_platform_list_directory(diskusage_ctx.directory, listing,
                                        UDE_DIRECTORY_ENTRY_CAPACITY, error, sizeof(error));
    for (int index = 0; index < count && diskusage_ctx.entry_count < 12; index++) {
        if (!listing[index].is_regular) {
            continue;
        }
        {
            du_entry *entry = &diskusage_ctx.entries[diskusage_ctx.entry_count++];
            extra_copy_bounded(entry->name, sizeof(entry->name), listing[index].name);
            entry->size = listing[index].size;
            diskusage_ctx.total_bytes += listing[index].size;
            if (listing[index].size > diskusage_ctx.largest) {
                diskusage_ctx.largest = listing[index].size;
            }
        }
    }
    for (int left = 0; left < diskusage_ctx.entry_count; left++) {
        for (int right = left + 1; right < diskusage_ctx.entry_count; right++) {
            if (diskusage_ctx.entries[right].size > diskusage_ctx.entries[left].size) {
                du_entry swap = diskusage_ctx.entries[left];
                diskusage_ctx.entries[left] = diskusage_ctx.entries[right];
                diskusage_ctx.entries[right] = swap;
            }
        }
    }
}

static void diskusage_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    diskusage_state *state = (diskusage_state *)context;
    char line[400];
    int y = area.y + 10;

    (void)window;
    ude_fb_fill_rect(fb, area, extra_bg);
    ude_fb_draw_text(fb, area.x + 8, y, "Disk usage - mounted filesystems", extra_text, 1, area);
    y += 20;

    if (state->mount_count == 0) {
        ude_fb_draw_text(fb, area.x + 12, y, "No mount table available.", extra_muted, 1, area);
        y += 18;
    }
    for (int index = 0; index < state->mount_count && index < 4; index++) {
        const ude_mount_info *mount = &state->mounts[index];
        uint32_t total_kib = mount->total_blocks / 2U;
        uint32_t free_kib = mount->free_blocks / 2U;
        uint32_t used_kib = total_kib > free_kib ? total_kib - free_kib : 0U;
        int bar_width = area.width - 180;
        int filled = total_kib > 0U ? (int)((used_kib * 100U) / total_kib) * bar_width / 100 : 0;
        char total_text[24];
        char free_text[24];

        extra_format_size(total_text, sizeof(total_text), total_kib);
        extra_format_size(free_text, sizeof(free_text), free_kib);
        snprintf(line, sizeof(line), "%s on %s  %s total  %s free",
                 mount->device, mount->directory, total_text, free_text);
        ude_fb_draw_text(fb, area.x + 10, y, line, extra_text, 1, area);
        y += 14;
        ude_fb_fill_rect(fb, ude_rect_make(area.x + 10, y, bar_width, 10), extra_panel);
        if (filled > 0) {
            ude_fb_fill_rect(fb, ude_rect_make(area.x + 10, y, filled, 10), extra_accent);
        }
        ude_fb_draw_outline(fb, ude_rect_make(area.x + 10, y, bar_width, 10), 1, extra_border);
        y += 18;
    }

    y += 4;
    snprintf(line, sizeof(line), "Directory: %s  (%u bytes in %d files)",
             state->directory, (unsigned)state->total_bytes, state->entry_count);
    ude_fb_draw_text(fb, area.x + 8, y, line, extra_text, 1, area);
    y += 18;
    for (int index = 0; index < state->entry_count && index < 8 && y < area.y + area.height - 50;
         index++) {
        int bar_max = area.width - 190;
        int bar = state->largest > 0U
                      ? (int)((state->entries[index].size * (uint32_t)bar_max) /
                              state->largest)
                      : 0;
        snprintf(line, sizeof(line), "%s %u", state->entries[index].name,
                 (unsigned)state->entries[index].size);
        ude_fb_draw_text(fb, area.x + 10, y, line, extra_text, 1, area);
        ude_fb_fill_rect(fb, ude_rect_make(area.x + 180, y + 1, bar_max, 8), extra_panel);
        if (bar > 0) {
            ude_fb_fill_rect(fb, ude_rect_make(area.x + 180, y + 1, bar, 8), extra_good);
        }
        y += 16;
    }
    extra_button(fb, ude_rect_make(area.x + area.width - 92, area.y + area.height - 34, 84, 24),
                 "Refresh", true);
}

static bool diskusage_event(ude_window *window, const ude_event *event, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect button = ude_rect_make(area.x + area.width - 92, area.y + area.height - 34, 84, 24);

    (void)context;
    if (event->type == UDE_EVENT_MOUSE_DOWN &&
        event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT &&
        extra_point_in_rect(event->data.mouse.x, event->data.mouse.y, button)) {
        diskusage_refresh();
        return true;
    }
    return false;
}

bool ude_app_open_diskusage(ude_window_manager *manager, const char *directory)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Disk Usage");

    memset(&diskusage_ctx, 0, sizeof(diskusage_ctx));
    snprintf(diskusage_ctx.directory, sizeof(diskusage_ctx.directory), "%s",
             directory != NULL && directory[0] != '\0' ? directory : "/");
    diskusage_refresh();
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &diskusage_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Disk Usage",
                                    ude_rect_make(150, 100, 560, 360), UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = diskusage_draw;
    existing->handle_event = diskusage_event;
    existing->application_context = &diskusage_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * Package manager (upkg UI)
 * ------------------------------------------------------------------------- */

typedef struct package_entry {
    char name[24];
    char version[16];
    char path[80];
} package_entry;

typedef struct package_state {
    package_entry entries[16];
    int count;
    int selected;
    char output[1024];
    char status[128];
} package_state;

static package_state package_ctx;

static void package_add_field(int *entry, int field, const char *token)
{
    if (field == 0) {
        if (package_ctx.count >= 16) {
            *entry = -1;
            return;
        }
        *entry = package_ctx.count++;
        memset(&package_ctx.entries[*entry], 0, sizeof(package_ctx.entries[*entry]));
        snprintf(package_ctx.entries[*entry].name, sizeof(package_ctx.entries[*entry].name),
                 "%s", token);
        return;
    }
    if (*entry < 0) {
        return;
    }
    if (field == 1) {
        snprintf(package_ctx.entries[*entry].version,
                 sizeof(package_ctx.entries[*entry].version), "%s", token);
    } else if (field == 2) {
        snprintf(package_ctx.entries[*entry].path, sizeof(package_ctx.entries[*entry].path),
                 "%s", token);
    }
}

static void package_parse_list(const char *raw)
{
    int entry = -1;
    int field = 0;
    char token[96];
    int token_len = 0;

    for (const char *cursor = raw;; cursor++) {
        char ch = *cursor;

        if (ch != ' ' && ch != '\n' && ch != '\0') {
            if (token_len < (int)sizeof(token) - 1) {
                token[token_len++] = ch;
            }
            continue;
        }
        if (token_len > 0) {
            token[token_len] = '\0';
            package_add_field(&entry, field, token);
            token_len = 0;
            field = (ch == '\n') ? 0 : field + 1;
        } else if (ch == '\n') {
            field = 0;
        }
        if (ch == '\0') {
            break;
        }
    }
}

static void package_refresh(void)
{
    char raw[1024];

    package_ctx.count = 0;
    package_ctx.selected = 0;
    raw[0] = '\0';
    if (!ude_platform_run_command("/usr/bin/upkg list", raw, sizeof(raw))) {
        snprintf(package_ctx.status, sizeof(package_ctx.status),
                 "Unable to invoke /usr/bin/upkg");
        return;
    }
    package_parse_list(raw);
    if (package_ctx.count == 0) {
        snprintf(package_ctx.status, sizeof(package_ctx.status),
                 "No packages registered - use /usr/bin/upkg install");
    } else {
        snprintf(package_ctx.status, sizeof(package_ctx.status),
                 "%d package(s) in /etc/upkg.db", package_ctx.count);
    }
}

static void package_run(const char *command, const char *status)
{
    char output[1024];

    output[0] = '\0';
    if (!ude_platform_run_command(command, output, sizeof(output))) {
        snprintf(package_ctx.output, sizeof(package_ctx.output), "Command failed");
        return;
    }
    snprintf(package_ctx.output, sizeof(package_ctx.output), "%s", output);
    snprintf(package_ctx.status, sizeof(package_ctx.status), "%s", status);
}

static ude_rect package_button_rect(ude_rect area, int index)
{
    int width = (area.width - 16 - 3 * 4) / 3;
    return ude_rect_make(area.x + 8 + index * (width + 4), area.y + area.height - 52, width, 22);
}

static void package_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    static const char *const labels[3] = {"Refresh", "Verify", "Remove"};
    const package_state *state = (const package_state *)context;

    (void)window;
    ude_fb_fill_rect(fb, area, extra_bg);
    ude_fb_draw_text(fb, area.x + 8, area.y + 8, "Package Manager (upkg)", extra_text, 1, area);
    ude_fb_draw_text(fb, area.x + 8, area.y + 24,
                     "AT&T Unix offline packages  /etc/upkg.db  /etc/upkg.index (CRC32 seal)",
                     extra_muted, 1, area);
    for (int index = 0; index < state->count && index < 10; index++) {
        ude_rect row = ude_rect_make(area.x + 8, area.y + 44 + index * 18, area.width - 16, 17);
        char line[140];
        if (index == state->selected) {
            ude_fb_fill_rect(fb, row, extra_panel_hi);
        }
        snprintf(line, sizeof(line), "%s  %s  %s", state->entries[index].name,
                 state->entries[index].version, state->entries[index].path);
        ude_fb_draw_text(fb, row.x + 4, row.y + 5, line, extra_text, 1, row);
    }
    if (state->count == 0) {
        ude_fb_draw_text(fb, area.x + 12, area.y + 48,
                         "Registry is empty. Install with: upkg install <name> <ver> <file>",
                         extra_muted, 1, area);
    }
    for (int index = 0; index < 3; index++) {
        extra_button(fb, package_button_rect(area, index), labels[index], index == 0);
    }
    {
        ude_rect pane = ude_rect_make(area.x + 8, area.y + area.height - 128, area.width - 16, 68);
        ude_fb_fill_rect(fb, pane, extra_panel);
        ude_fb_draw_outline(fb, pane, 1, extra_border);
        extra_draw_multiline(fb, ude_rect_make(pane.x + 4, pane.y + 4, pane.width - 8,
                                               pane.height - 6),
                             state->output[0] != '\0' ? state->output : state->status,
                             extra_muted, 4);
    }
    ude_fb_draw_text(fb, area.x + 8, area.y + area.height - 16, state->status, extra_muted, 1,
                     area);
}

static bool package_event(ude_window *window, const ude_event *event, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    package_state *state = (package_state *)context;
    ude_rect area = ude_wm_window_content_area(window);
    char command[160];
    char name[32];

    if (event->type != UDE_EVENT_MOUSE_DOWN ||
        event->data.mouse.button != UDE_MOUSE_BUTTON_LEFT) {
        return false;
    }
    for (int index = 0; index < state->count && index < 10; index++) {
        ude_rect row = ude_rect_make(area.x + 8, area.y + 44 + index * 18, area.width - 16, 17);
        if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y, row)) {
            state->selected = index;
            return true;
        }
    }
    for (int index = 0; index < 3; index++) {
        if (!extra_point_in_rect(event->data.mouse.x, event->data.mouse.y,
                                 package_button_rect(area, index))) {
            continue;
        }
        if (index == 0) {
            package_refresh();
            return true;
        }
        if (state->count == 0) {
            snprintf(state->status, sizeof(state->status), "No package selected");
            return true;
        }
        name[0] = '\0';
        extra_sanitize_path(state->entries[state->selected].name, name, sizeof(name));
        if (name[0] == '\0') {
            snprintf(state->status, sizeof(state->status), "Invalid package name");
            return true;
        }
        if (index == 1) {
            snprintf(command, sizeof(command), "/usr/bin/upkg verify %s", name);
            package_run(command, index == 1 ? "Package verified" : "Package removed");
        } else {
            snprintf(command, sizeof(command), "/usr/bin/upkg remove %s", name);
            package_run(command, "Package removed");
            package_refresh();
        }
        return true;
    }
    return true;
}

bool ude_app_open_packages(ude_window_manager *manager)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Packages");

    memset(&package_ctx, 0, sizeof(package_ctx));
    package_refresh();
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &package_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Packages",
                                    ude_rect_make(170, 90, 520, 360), UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = package_draw;
    existing->handle_event = package_event;
    existing->application_context = &package_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * Menu editor
 * ------------------------------------------------------------------------- */

typedef struct menueditor_state {
    char status[96];
} menueditor_state;

static menueditor_state menueditor_ctx;

static ude_rect menueditor_row_rect(ude_rect area, int index)
{
    return ude_rect_make(area.x + 8, area.y + 36 + index * 19, area.width - 16, 18);
}

static void menueditor_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    const ude_app_catalog_entry *entries = ude_catalog_entries();
    int count = ude_catalog_count();
    const menueditor_state *state = (const menueditor_state *)context;

    (void)window;
    ude_fb_fill_rect(fb, area, extra_bg);
    ude_fb_draw_text(fb, area.x + 8, area.y + 8, "Menu editor - launcher entries", extra_text, 1,
                     area);
    ude_fb_draw_text(fb, area.x + 8, area.y + 23,
                     "Click to show or hide. Saved to /etc/ude-menu.conf", extra_muted, 1, area);
    for (int index = 0; index < count; index++) {
        ude_rect row = menueditor_row_rect(area, index);
        ude_rect box = ude_rect_make(row.x + 4, row.y + 3, 12, 12);
        bool enabled = ude_menu_is_enabled(entries[index].identifier);
        if (row.y + row.height > area.y + area.height - 42) {
            break;
        }
        ude_fb_fill_rect(fb, row, index % 2 == 0 ? extra_panel : extra_bg);
        ude_fb_fill_rect(fb, box, enabled ? extra_accent : extra_panel_hi);
        ude_fb_draw_outline(fb, box, 1, extra_border);
        if (enabled) {
            ude_fb_draw_text(fb, box.x + 4, box.y + 3, "x", extra_accent_text, 1, box);
        }
        ude_fb_draw_text(fb, row.x + 22, row.y + 5, entries[index].name,
                         enabled ? extra_text : extra_muted, 1, row);
        ude_fb_draw_text(fb, row.x + row.width - 70, row.y + 5, entries[index].category,
                         extra_muted, 1, row);
    }
    extra_button(fb, ude_rect_make(area.x + 8, area.y + area.height - 34, 70, 24), "Save", true);
    extra_button(fb, ude_rect_make(area.x + 84, area.y + area.height - 34, 70, 24), "Reset",
                 false);
    ude_fb_draw_text(fb, area.x + 164, area.y + area.height - 27, state->status, extra_muted, 1,
                     area);
}

static bool menueditor_event(ude_window *window, const ude_event *event, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    const ude_app_catalog_entry *entries = ude_catalog_entries();
    int count = ude_catalog_count();
    menueditor_state *state = (menueditor_state *)context;
    ude_rect area = ude_wm_window_content_area(window);

    if (event->type != UDE_EVENT_MOUSE_DOWN ||
        event->data.mouse.button != UDE_MOUSE_BUTTON_LEFT) {
        return false;
    }
    for (int index = 0; index < count; index++) {
        ude_rect row = menueditor_row_rect(area, index);
        if (row.y + row.height > area.y + area.height - 42) {
            break;
        }
        if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y, row)) {
            bool next = !ude_menu_is_enabled(entries[index].identifier);
            ude_menu_set_enabled(entries[index].identifier, next);
            if (ude_menu_save()) {
                snprintf(state->status, sizeof(state->status), "%s %s", entries[index].name,
                         next ? "shown" : "hidden");
            } else {
                snprintf(state->status, sizeof(state->status), "Unable to write menu config");
            }
            return true;
        }
    }
    if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y,
                            ude_rect_make(area.x + 8, area.y + area.height - 34, 70, 24))) {
        if (ude_menu_save()) {
            snprintf(state->status, sizeof(state->status), "Saved /etc/ude-menu.conf");
        }
        return true;
    }
    if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y,
                            ude_rect_make(area.x + 84, area.y + area.height - 34, 70, 24))) {
        ude_menu_reset();
        if (ude_menu_save()) {
            snprintf(state->status, sizeof(state->status), "Reset - all entries shown");
        }
        return true;
    }
    return true;
}

bool ude_app_open_menueditor(ude_window_manager *manager)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Menu Editor");

    memset(&menueditor_ctx, 0, sizeof(menueditor_ctx));
    snprintf(menueditor_ctx.status, sizeof(menueditor_ctx.status), "Click entries to toggle");
    (void)ude_menu_load();
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &menueditor_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Menu Editor",
                                    ude_rect_make(230, 70, 470, 430), UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = menueditor_draw;
    existing->handle_event = menueditor_event;
    existing->application_context = &menueditor_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * Clock + stopwatch
 * ------------------------------------------------------------------------- */

typedef struct clock_state {
    bool stopwatch_running;
    uint64_t stopwatch_start_ms;
    uint64_t stopwatch_elapsed_ms;
} clock_state;

static clock_state clock_ctx;
static bool *clock_24h_flag = NULL;

static ude_rect clock_button_rect(ude_rect area, int index)
{
    int width = (area.width - 16 - 2 * 4) / 3;
    return ude_rect_make(area.x + 8 + index * (width + 4), area.y + area.height - 36, width, 26);
}

static void clock_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    const clock_state *state = (const clock_state *)context;
    char time_text[32];
    char date_text[64];
    char elapsed_text[32];
    uint32_t utc = 0U;
    bool rtc_valid = false;
    struct reunix_calendar_time cal;
    uint64_t elapsed_ms = state->stopwatch_elapsed_ms;

    (void)window;
    ude_fb_fill_rect(fb, area, extra_bg);
    ude_fb_draw_text(fb, area.x + 10, area.y + 8, "Clock", extra_text, 1, area);
    ude_platform_format_clock(time_text, sizeof(time_text));
    ude_fb_draw_text(fb, area.x + 20, area.y + 34, time_text, extra_accent, 3, area);

    if (ude_platform_get_time_info(&utc, &rtc_valid) && rtc_valid) {
        reunix_epoch_to_calendar(utc, ude_platform_get_tz_offset(), &cal);
        snprintf(date_text, sizeof(date_text), "%04d-%02d-%02d  (24h=%s, UTC%+d min)",
                 cal.year, cal.month, cal.day, (clock_24h_flag != NULL && *clock_24h_flag) ? "on" : "off",
                 ude_platform_get_tz_offset());
    } else {
        snprintf(date_text, sizeof(date_text), "RTC unavailable");
    }
    ude_fb_draw_text(fb, area.x + 14, area.y + 82, date_text, extra_muted, 1, area);

    if (state->stopwatch_running) {
        uint64_t now = ude_platform_ticks_milliseconds();
        if (now >= state->stopwatch_start_ms) {
            elapsed_ms += now - state->stopwatch_start_ms;
        }
    }
    {
        unsigned elapsed32 = (unsigned)elapsed_ms;
        snprintf(elapsed_text, sizeof(elapsed_text), "Stopwatch %u.%u s",
                 elapsed32 / 1000U, (elapsed32 % 1000U) / 100U);
    }
    ude_fb_draw_text(fb, area.x + 14, area.y + 118, elapsed_text, extra_text, 1, area);
    extra_button(fb, clock_button_rect(area, 0), state->stopwatch_running ? "Stop" : "Start",
                 true);
    extra_button(fb, clock_button_rect(area, 1), "Reset", false);
    extra_button(fb, clock_button_rect(area, 2),
                 (clock_24h_flag != NULL && *clock_24h_flag) ? "12-Hour" : "24-Hour", false);
}

static bool clock_event(ude_window *window, const ude_event *event, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    clock_state *state = (clock_state *)context;
    ude_rect area = ude_wm_window_content_area(window);

    if (event->type != UDE_EVENT_MOUSE_DOWN ||
        event->data.mouse.button != UDE_MOUSE_BUTTON_LEFT) {
        return false;
    }
    if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y,
                            clock_button_rect(area, 0))) {
        if (state->stopwatch_running) {
            uint64_t now = ude_platform_ticks_milliseconds();
            if (now >= state->stopwatch_start_ms) {
                state->stopwatch_elapsed_ms += now - state->stopwatch_start_ms;
            }
            state->stopwatch_running = false;
        } else {
            state->stopwatch_start_ms = ude_platform_ticks_milliseconds();
            state->stopwatch_running = true;
        }
        return true;
    }
    if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y,
                            clock_button_rect(area, 1))) {
        state->stopwatch_running = false;
        state->stopwatch_elapsed_ms = 0;
        return true;
    }
    if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y,
                            clock_button_rect(area, 2))) {
        if (clock_24h_flag != NULL) {
            *clock_24h_flag = !(*clock_24h_flag);
        }
        return true;
    }
    return false;
}

bool ude_app_open_clock(ude_window_manager *manager, bool *clock_24h)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Clock");

    memset(&clock_ctx, 0, sizeof(clock_ctx));
    clock_24h_flag = clock_24h;
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &clock_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Clock", ude_rect_make(360, 130, 380, 260),
                                    UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = clock_draw;
    existing->handle_event = clock_event;
    existing->application_context = &clock_ctx;
    return true;
}

/* -------------------------------------------------------------------------
 * Text browser (plain HTTP feasibility)
 * ------------------------------------------------------------------------- */

typedef struct browser_state {
    char url[128];
    bool editing;
    char page_text[2048];
    char status[384];
} browser_state;

static browser_state browser_ctx;
static char browser_initial_url[128] = "http://10.0.2.2:8000/"; /* NOSONAR: QEMU host gateway on the plain-HTTP text browser */

static bool browser_block_tag(const char *cursor)
{
    char next = cursor[1];

    return next == 'p' || next == 'P' || next == 'b' || next == 'B' || next == 'l' ||
           next == 'L' || next == 'h' || next == 'H' || next == 'd' || next == 'D' ||
           next == '/';
}

static bool browser_emit_entity(const char **cursor, char *output, size_t *used,
                                size_t capacity)
{
    static const struct {
        const char *entity;
        char replacement;
    } entities[] = {
        {"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&nbsp;", ' '}
    };

    for (size_t index = 0; index < sizeof(entities) / sizeof(entities[0]); index++) {
        size_t length = strlen(entities[index].entity);

        if (strncmp(*cursor, entities[index].entity, length) == 0) {
            if (*used + 2 < capacity) {
                output[(*used)++] = entities[index].replacement;
            }
            *cursor += length - 1;
            return true;
        }
    }
    return false;
}

static void browser_strip_html(const char *input, char *output, size_t capacity)
{
    size_t out = 0;
    bool in_tag = false;
    bool skip_script = false;
    const char *cursor = input;

    while (*cursor != '\0' && out + 2 < capacity) {
        if (*cursor == '<') {
            if (strncmp(cursor, "<script", 7) == 0 || strncmp(cursor, "<style", 6) == 0) {
                skip_script = true;
            }
            if (strncmp(cursor, "</script", 8) == 0 || strncmp(cursor, "</style", 7) == 0) {
                skip_script = false;
            }
            if (browser_block_tag(cursor) && out > 0 && output[out - 1] != '\n') {
                output[out++] = '\n';
            }
            in_tag = true;
            cursor++;
            continue;
        }
        if (in_tag) {
            in_tag = *cursor != '>';
            cursor++;
            continue;
        }
        if (skip_script) {
            cursor++;
            continue;
        }
        if (*cursor == '&' && browser_emit_entity(&cursor, output, &out, capacity)) {
            cursor++;
            continue;
        }
        if (*cursor != '\r') {
            output[out++] = *cursor;
        }
        cursor++;
    }
    output[out] = '\0';
}

static bool browser_parse_url(const char *url, char *host, size_t host_capacity, int *port,
                              char *path, size_t path_capacity)
{
    const char *cursor = url;
    int host_len = 0;

    if (strncmp(cursor, "http://", 7) != 0) { /* NOSONAR: plain-HTTP browser is the documented transport */
        return false;
    }
    cursor += 7;
    while (*cursor != '\0' && *cursor != ':' && *cursor != '/' &&
           host_len < (int)host_capacity - 1) {
        host[host_len++] = *cursor++;
    }
    host[host_len] = '\0';
    if (*cursor == ':') {
        int value = 0;

        cursor++;
        while (*cursor >= '0' && *cursor <= '9') {
            value = value * 10 + (*cursor - '0');
            cursor++;
        }
        if (value > 0) {
            *port = value;
        }
    }
    snprintf(path, path_capacity, "%s", *cursor == '/' ? cursor : "/");
    return host[0] != '\0';
}

static void browser_go(void)
{
    char host[64];
    char path[128];
    char body[2048];
    char error[UDE_ERROR_CAPACITY] = {0};
    int port = 80;
    const char *html;

    if (!browser_parse_url(browser_ctx.url, host, sizeof(host), &port, path, sizeof(path))) {
        snprintf(browser_ctx.status, sizeof(browser_ctx.status),
                 "Only http:// URLs with a host are supported");
        return;
    }
    snprintf(browser_ctx.status, sizeof(browser_ctx.status), "Fetching %s:%d%s...", host, port,
             path);
    body[0] = '\0';
    if (!ude_platform_http_get(host, port, path, body, sizeof(body), error, sizeof(error))) {
        snprintf(browser_ctx.status, sizeof(browser_ctx.status), "%s", error);
        snprintf(browser_ctx.page_text, sizeof(browser_ctx.page_text), "%s", error);
        return;
    }
    html = strstr(body, "\r\n\r\n");
    if (html == NULL) {
        html = strstr(body, "\n\n");
    }
    if (html != NULL) {
        html += (html[0] == '\r') ? 4 : 2;
    } else {
        html = body;
    }
    browser_strip_html(html, browser_ctx.page_text, sizeof(browser_ctx.page_text));
    snprintf(browser_ctx.status, sizeof(browser_ctx.status),
             "Fetched %d bytes from %s:%d", (int)strlen(body), host, port);
}

static void browser_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    const browser_state *state = (const browser_state *)context;
    ude_rect url_box = ude_rect_make(area.x + 8, area.y + 8, area.width - 90, 24);
    ude_rect go = ude_rect_make(area.x + area.width - 78, area.y + 8, 70, 24);

    (void)window;
    ude_fb_fill_rect(fb, area, extra_bg);
    ude_fb_fill_rect(fb, url_box, extra_panel);
    ude_fb_draw_outline(fb, url_box, 1, state->editing ? extra_accent : extra_border);
    {
        char shown[140];
        snprintf(shown, sizeof(shown), "%s%s", state->url, state->editing ? "_" : "");
        ude_fb_draw_text(fb, url_box.x + 4, url_box.y + 8, shown, extra_text, 1, url_box);
    }
    extra_button(fb, go, "Go", true);
    ude_fb_draw_text(fb, area.x + 8, area.y + 38, state->status, extra_muted, 1, area);
    extra_draw_multiline(fb, ude_rect_make(area.x + 8, area.y + 56, area.width - 16,
                                           area.height - 62),
                         state->page_text, extra_text, (area.height - 62) / 14);
}

static bool browser_event(ude_window *window, const ude_event *event, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    browser_state *state = (browser_state *)context;
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect url_box = ude_rect_make(area.x + 8, area.y + 8, area.width - 90, 24);
    ude_rect go = ude_rect_make(area.x + area.width - 78, area.y + 8, 70, 24);

    if (event->type == UDE_EVENT_MOUSE_DOWN &&
        event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y, url_box)) {
            state->editing = true;
            return true;
        }
        if (extra_point_in_rect(event->data.mouse.x, event->data.mouse.y, go)) {
            state->editing = false;
            browser_go();
            return true;
        }
        state->editing = false;
        return true;
    }
    if (event->type == UDE_EVENT_KEY_DOWN && state->editing) {
        char ch = event->data.key.character;
        size_t len = strlen(state->url);

        if (event->data.key.keycode == UDE_KEY_ENTER) {
            state->editing = false;
            browser_go();
            return true;
        }
        if (event->data.key.keycode == UDE_KEY_BACKSPACE) {
            if (len > 0) {
                state->url[len - 1] = '\0';
            }
            return true;
        }
        if (event->data.key.keycode == UDE_KEY_ESCAPE) {
            state->editing = false;
            return true;
        }
        if (ch >= 32 && ch < 127 && len + 1 < sizeof(state->url)) {
            state->url[len] = ch;
            state->url[len + 1] = '\0';
            return true;
        }
    }
    return false;
}

bool ude_app_open_browser(ude_window_manager *manager, const char *initial_url)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Browser");

    memset(&browser_ctx, 0, sizeof(browser_ctx));
    snprintf(browser_ctx.url, sizeof(browser_ctx.url), "%s",
             initial_url != NULL && initial_url[0] != '\0' ? initial_url : browser_initial_url);
    browser_ctx.editing = true;
    snprintf(browser_ctx.status, sizeof(browser_ctx.status),
             "Text browser (plain HTTP) - numeric IPv4 hosts");
    snprintf(browser_ctx.page_text, sizeof(browser_ctx.page_text),
             "ReUnix text browser feasibility probe.\n\n"
             "Supported: HTTP/1.0 GET over the native AT&T Unix TCP stack,\n"
             "HTML tag stripping to plain text.\n"
             "Not supported: HTTPS/TLS, JavaScript, CSS layout, images.\n\n"
             "Enter an http://host:port/path URL and press Go.");
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &browser_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Browser",
                                    ude_rect_make(110, 80, 600, 420), UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = browser_draw;
    existing->handle_event = browser_event;
    existing->application_context = &browser_ctx;
    return true;
}


/* -------------------------------------------------------------------------
 * Document viewer (text documents; PDF rendering out of scope)
 * ------------------------------------------------------------------------- */

typedef struct document_state {
    char path[UDE_PATH_CAPACITY];
    char content[3072];
    char status[448];
} document_state;

static document_state document_ctx;

static void document_load(const char *path)
{
    char error[UDE_ERROR_CAPACITY] = {0};
    size_t length = 0;

    memset(&document_ctx, 0, sizeof(document_ctx));
    snprintf(document_ctx.path, sizeof(document_ctx.path), "%s",
             path != NULL && path[0] != '\0' ? path : "/etc/motd");
    if (!ude_platform_read_file(document_ctx.path, document_ctx.content,
                                sizeof(document_ctx.content) - 1U, &length, error,
                                sizeof(error))) {
        snprintf(document_ctx.status, sizeof(document_ctx.status),
                 "Unable to read %s", document_ctx.path);
        snprintf(document_ctx.content, sizeof(document_ctx.content),
                 "Open a text file from Files to view it here.\n"
                 "PDF rendering is out of scope for ReUnix UDE: no PDF engine\n"
                 "ships in the C11 tree.");
        return;
    }
    document_ctx.content[length] = '\0';
    if (strstr(document_ctx.content, "%PDF-") != NULL) {
        snprintf(document_ctx.status, sizeof(document_ctx.status),
                 "PDF detected: rendering out of scope (no PDF engine)");
        snprintf(document_ctx.content, sizeof(document_ctx.content),
                 "This file is a PDF document.\n\n"
                 "ReUnix UDE does not include a PDF renderer. PDF rendering is\n"
                 "explicitly out of scope in the C11 desktop; the document can be\n"
                 "viewed with historical Unix text tools or converted on a host.");
    } else {
        snprintf(document_ctx.status, sizeof(document_ctx.status),
                 "Text document: %s", document_ctx.path);
    }
}

static void document_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *context) /* NOSONAR: ude_window_* callback ABI */
{
    const document_state *state = (const document_state *)context;

    (void)window;
    ude_fb_fill_rect(fb, area, extra_bg);
    ude_fb_draw_text(fb, area.x + 8, area.y + 8, state->status, extra_accent, 1, area);
    extra_draw_multiline(fb, ude_rect_make(area.x + 8, area.y + 26, area.width - 16,
                                           area.height - 30),
                         state->content, extra_text, (area.height - 30) / 14);
}

bool ude_app_open_document(ude_window_manager *manager, const char *path)
{
    ude_window *existing = ude_wm_window_by_title(manager, "Unix - Documents");

    document_load(path);
    if (existing != NULL) {
        ude_wm_restore_window(manager, existing);
        ude_wm_focus_window(manager, existing);
        existing->application_context = &document_ctx;
        return true;
    }
    existing = ude_wm_create_window(manager, "Unix - Documents",
                                    ude_rect_make(160, 90, 540, 380), UDE_WINDOW_KIND_GENERIC);
    if (existing == NULL) {
        return false;
    }
    existing->draw = document_draw;
    existing->application_context = &document_ctx;
    return true;
}

void ude_apps_extra_reset(void)
{
    memset(&archive_ctx, 0, sizeof(archive_ctx));
    memset(&screenshot_ctx, 0, sizeof(screenshot_ctx));
    memset(&diskusage_ctx, 0, sizeof(diskusage_ctx));
    memset(&package_ctx, 0, sizeof(package_ctx));
    memset(&menueditor_ctx, 0, sizeof(menueditor_ctx));
    memset(&clock_ctx, 0, sizeof(clock_ctx));
    memset(&browser_ctx, 0, sizeof(browser_ctx));
    memset(&document_ctx, 0, sizeof(document_ctx));
    clock_24h_flag = NULL;
}
