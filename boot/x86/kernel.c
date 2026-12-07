/* ReUnix project code; not part of original Research Unix V7. */

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned int size_t;

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((volatile uint16_t *)0xB8000)

enum vga_color {
    VGA_BLACK = 0,
    VGA_BLUE = 1,
    VGA_GREEN = 2,
    VGA_CYAN = 3,
    VGA_RED = 4,
    VGA_MAGENTA = 5,
    VGA_BROWN = 6,
    VGA_LIGHT_GREY = 7,
    VGA_DARK_GREY = 8,
    VGA_LIGHT_BLUE = 9,
    VGA_LIGHT_GREEN = 10,
    VGA_LIGHT_CYAN = 11,
    VGA_LIGHT_RED = 12,
    VGA_LIGHT_MAGENTA = 13,
    VGA_YELLOW = 14,
    VGA_WHITE = 15,
};

static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg)
{
    return (uint8_t)(fg | (bg << 4));
}

static inline uint16_t vga_entry(char c, uint8_t color)
{
    return (uint16_t)c | ((uint16_t)color << 8);
}

static void put_at(char c, uint8_t color, size_t x, size_t y)
{
    if (x >= VGA_WIDTH || y >= VGA_HEIGHT) return;
    VGA_MEMORY[y * VGA_WIDTH + x] = vga_entry(c, color);
}

static void fill_rect(size_t x, size_t y, size_t w, size_t h, char c, uint8_t color)
{
    for (size_t yy = y; yy < y + h && yy < VGA_HEIGHT; yy++) {
        for (size_t xx = x; xx < x + w && xx < VGA_WIDTH; xx++) {
            put_at(c, color, xx, yy);
        }
    }
}


static void draw_text(size_t x, size_t y, const char *s, uint8_t color)
{
    for (size_t i = 0; s[i] && x + i < VGA_WIDTH; i++) {
        put_at(s[i], color, x + i, y);
    }
}


static void draw_window(size_t x, size_t y, size_t w, size_t h, const char *title, uint8_t body_color, uint8_t title_color)
{
    if (w < 2 || h < 2) return;
    /* title bar */
    fill_rect(x, y, w, 1, ' ', title_color);
    draw_text(x + 2, y, title, title_color);
    draw_text(x + w - 4, y, "[_][X]", title_color);
    /* body */
    fill_rect(x, y + 1, w, h - 1, ' ', body_color);
    /* border */
    for (size_t xx = x; xx < x + w; xx++) {
        put_at('-', body_color, xx, y + h - 1);
    }
    for (size_t yy = y + 1; yy < y + h; yy++) {
        put_at('|', body_color, x, yy);
        put_at('|', body_color, x + w - 1, yy);
    }
    put_at('+', body_color, x, y + h - 1);
    put_at('+', body_color, x + w - 1, y + h - 1);
}

static void draw_desktop(void)
{
    uint8_t desktop = vga_entry_color(VGA_LIGHT_GREY, VGA_BLUE);
    uint8_t topbar = vga_entry_color(VGA_BLACK, VGA_LIGHT_GREY);
    uint8_t taskbar = vga_entry_color(VGA_BLACK, VGA_LIGHT_GREY);
    uint8_t window_title = vga_entry_color(VGA_WHITE, VGA_BLUE);
    uint8_t window_body = vga_entry_color(VGA_BLACK, VGA_WHITE);
    uint8_t term_title = vga_entry_color(VGA_WHITE, VGA_DARK_GREY);
    uint8_t term_body = vga_entry_color(VGA_LIGHT_GREEN, VGA_BLACK);
    uint8_t icon_color = vga_entry_color(VGA_YELLOW, VGA_BLUE);

    fill_rect(0, 0, VGA_WIDTH, VGA_HEIGHT, ' ', desktop);

    /* top bar */
    fill_rect(0, 0, VGA_WIDTH, 1, ' ', topbar);
    draw_text(1, 0, "ReUnix 0.0.2-alpha  |  UDE (Unix Desktop Environment)", topbar);
    draw_text(62, 0, "Thompson-Ritchie", topbar);

    /* desktop icons */
    draw_text(2, 2, "[TERM]", icon_color);
    draw_text(2, 3, "Terminal", vga_entry_color(VGA_WHITE, VGA_BLUE));
    draw_text(2, 5, "[FILE]", icon_color);
    draw_text(2, 6, "Files", vga_entry_color(VGA_WHITE, VGA_BLUE));
    draw_text(2, 8, "[INFO]", icon_color);
    draw_text(2, 9, "About", vga_entry_color(VGA_WHITE, VGA_BLUE));

    /* terminal window */
    draw_window(14, 2, 40, 12, "Terminal - /bin/sh", term_title, term_title);
    draw_text(16, 3, "# uname -a", term_body);
    draw_text(16, 4, "ReUnix V7 x86 (Thompson-Ritchie Kernel)", term_body);
    draw_text(16, 5, "# ls /usr/bin", term_body);
    draw_text(16, 6, "sh  ls  cat  ed  vi  cc  make", term_body);
    draw_text(16, 7, "# echo hello-from-reunix", term_body);
    draw_text(16, 8, "hello-from-reunix", term_body);
    draw_text(16, 9, "# _", term_body);

    /* about window */
    draw_window(56, 4, 22, 9, "About ReUnix", window_title, window_title);
    draw_text(58, 5, "ReUnix 0.0.2-alpha", window_body);
    draw_text(58, 6, "Kernel: TRK", window_body);
    draw_text(58, 7, "Base: Unix V7", window_body);
    draw_text(58, 8, "Port: V7/x86", window_body);
    draw_text(58, 9, "Arch: IA-32", window_body);
    draw_text(58, 10, "UDE:  active", window_body);

    /* taskbar */
    fill_rect(0, 24, VGA_WIDTH, 1, ' ', taskbar);
    draw_text(1, 24, "[Menu]", taskbar);
    draw_text(9, 24, " Terminal ", vga_entry_color(VGA_WHITE, VGA_DARK_GREY));
    draw_text(20, 24, " About ", vga_entry_color(VGA_BLACK, VGA_LIGHT_GREY));
    draw_text(58, 24, "ReUnix x86 boot OK", taskbar);
}

void reunix_x86_main(uint32_t magic)
{
    (void)magic;
    draw_desktop();
    for (;;) {
        __asm__ volatile ("hlt");
    }
}
