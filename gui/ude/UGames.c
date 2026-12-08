/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/UGames.h"
#include "ude/ude_actions.h"
#include "ude/ude_fb.h"
#include "ude/ude_font.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum ude_game_id {
    UDE_GAME_ARITHMETIC = 0,
    UDE_GAME_BACKGAMMON,
    UDE_GAME_CHESS,
    UDE_GAME_FISH,
    UDE_GAME_FORTUNE,
    UDE_GAME_HANGMAN,
    UDE_GAME_QUIZ,
    UDE_GAME_WUMP,
    UDE_GAME_COUNT
} ude_game_id;

static const char *const game_names[UDE_GAME_COUNT] = {
    "arithmetic", "backgammon", "chess", "fish", "fortune", "hangman", "quiz", "wump"
};

static const char *const game_titles[UDE_GAME_COUNT] = {
    "Arithmetic", "Backgammon", "Chess", "Go Fish", "Fortune", "Hangman", "Quiz", "Hunt the Wumpus"
};

typedef struct game_runtime_state {
    ude_game_id active;
    uint32_t rng;
    char status[96];
    int score;
    int streak;
    union {
        struct {
            int a, b, op, answer;
            char input[16];
        } arith;
        struct {
            int board[24];
            int d1, d2;
            int turn;
            int selected;
        } bg;
        struct {
            char board[8][8];
            int sel_r, sel_c;
            int white_turn;
        } chess;
        struct {
            int player_hand[13];
            int cpu_hand[13];
            int pond;
            int player_books;
            int cpu_books;
        } fish;
        struct {
            int index;
        } fortune;
        struct {
            int word_idx;
            bool guessed[26];
            int wrong;
        } hangman;
        struct {
            int q_idx;
            int answered;
        } quiz;
        struct {
            int player;
            int wumpus;
            int pit1, pit2;
            int bat1, bat2;
            int arrows;
            bool shoot_mode;
            bool over;
        } wump;
    } u;
} game_runtime_state;

static game_runtime_state g_state;
static ude_app_launch_callback g_cli_cb = NULL;
static void *g_cli_ctx = NULL;
static int g_hub_selected = 0;

static uint32_t game_rand(void)
{
    g_state.rng = g_state.rng * 1103515245U + 12345U;
    return (g_state.rng >> 16) & 0x7FFFU;
}

static const char *path_basename(const char *p)
{
    const char *slash;
    if (p == NULL) {
        return "";
    }
    slash = strrchr(p, '/');
    return slash != NULL ? slash + 1 : p;
}

static int find_game_id(const char *path_or_name)
{
    const char *base = path_basename(path_or_name);
    for (int i = 0; i < UDE_GAME_COUNT; i++) {
        if (strcmp(base, game_names[i]) == 0 || strcmp(base, game_titles[i]) == 0) {
            return i;
        }
    }
    return -1;
}

bool ude_game_is_supported(const char *path_or_name)
{
    return find_game_id(path_or_name) >= 0;
}

static void arith_next(void)
{
    g_state.u.arith.op = (int)(game_rand() % 3U);
    g_state.u.arith.a = (int)(game_rand() % 12U) + 1;
    g_state.u.arith.b = (int)(game_rand() % 12U) + 1;
    if (g_state.u.arith.op == 0) {
        g_state.u.arith.answer = g_state.u.arith.a + g_state.u.arith.b;
    } else if (g_state.u.arith.op == 1) {
        if (g_state.u.arith.a < g_state.u.arith.b) {
            int t = g_state.u.arith.a;
            g_state.u.arith.a = g_state.u.arith.b;
            g_state.u.arith.b = t;
        }
        g_state.u.arith.answer = g_state.u.arith.a - g_state.u.arith.b;
    } else {
        g_state.u.arith.answer = g_state.u.arith.a * g_state.u.arith.b;
    }
    g_state.u.arith.input[0] = '\0';
}

static void chess_reset(void)
{
    static const char back_black[8] = {'r', 'n', 'b', 'q', 'k', 'b', 'n', 'r'};
    static const char back_white[8] = {'R', 'N', 'B', 'Q', 'K', 'B', 'N', 'R'};
    memset(g_state.u.chess.board, '.', sizeof(g_state.u.chess.board));
    for (int c = 0; c < 8; c++) {
        g_state.u.chess.board[0][c] = back_black[c];
        g_state.u.chess.board[1][c] = 'p';
        g_state.u.chess.board[6][c] = 'P';
        g_state.u.chess.board[7][c] = back_white[c];
    }
    g_state.u.chess.sel_r = -1;
    g_state.u.chess.sel_c = -1;
    g_state.u.chess.white_turn = 1;
}

static void bg_reset(void)
{
    memset(g_state.u.bg.board, 0, sizeof(g_state.u.bg.board));
    g_state.u.bg.board[0] = 2;
    g_state.u.bg.board[11] = 5;
    g_state.u.bg.board[16] = 3;
    g_state.u.bg.board[18] = 5;
    g_state.u.bg.board[23] = -2;
    g_state.u.bg.board[12] = -5;
    g_state.u.bg.board[7] = -3;
    g_state.u.bg.board[5] = -5;
    g_state.u.bg.d1 = (int)(game_rand() % 6U) + 1;
    g_state.u.bg.d2 = (int)(game_rand() % 6U) + 1;
    g_state.u.bg.turn = 1;
    g_state.u.bg.selected = -1;
}

static void fish_reset(void)
{
    memset(&g_state.u.fish, 0, sizeof(g_state.u.fish));
    g_state.u.fish.pond = 52;
    for (int i = 0; i < 7; i++) {
        g_state.u.fish.player_hand[game_rand() % 13U]++;
        g_state.u.fish.cpu_hand[game_rand() % 13U]++;
        g_state.u.fish.pond -= 2;
    }
}

static const char *const hangman_words[] = {
    "KERNEL", "UNIX", "SYSTEM", "SHELL", "PIPE", "INODE", "DAEMON", "SOCKET"
};

static void hangman_reset(void)
{
    memset(&g_state.u.hangman, 0, sizeof(g_state.u.hangman));
    g_state.u.hangman.word_idx = (int)(game_rand() % (sizeof(hangman_words) / sizeof(hangman_words[0])));
}

static const int wump_adj[20][3] = {
    {1, 4, 7}, {0, 2, 9}, {1, 3, 11}, {2, 4, 13}, {0, 3, 5},
    {4, 6, 14}, {5, 7, 16}, {0, 6, 8}, {7, 9, 17}, {1, 8, 10},
    {9, 11, 18}, {2, 10, 12}, {11, 13, 19}, {3, 12, 14}, {5, 13, 15},
    {14, 16, 19}, {6, 15, 17}, {8, 16, 18}, {10, 17, 19}, {12, 15, 18}
};

static void wump_reset(void)
{
    g_state.u.wump.player = 0;
    g_state.u.wump.wumpus = 5 + (int)(game_rand() % 14U);
    g_state.u.wump.pit1 = 3 + (int)(game_rand() % 7U);
    g_state.u.wump.pit2 = 11 + (int)(game_rand() % 8U);
    g_state.u.wump.bat1 = 2;
    g_state.u.wump.bat2 = 15;
    g_state.u.wump.arrows = 5;
    g_state.u.wump.shoot_mode = false;
    g_state.u.wump.over = false;
}

static void game_init_by_id(ude_game_id id)
{
    g_state.active = id;
    if (g_state.rng == 0U) {
        g_state.rng = 0x12345678U;
    }
    g_state.score = 0;
    g_state.streak = 0;
    switch (id) {
    case UDE_GAME_ARITHMETIC:
        arith_next();
        snprintf(g_state.status, sizeof(g_state.status), "Type answer and press Enter");
        break;
    case UDE_GAME_BACKGAMMON:
        bg_reset();
        snprintf(g_state.status, sizeof(g_state.status), "Click a point to move, or Roll Dice");
        break;
    case UDE_GAME_CHESS:
        chess_reset();
        snprintf(g_state.status, sizeof(g_state.status), "White to move");
        break;
    case UDE_GAME_FISH:
        fish_reset();
        snprintf(g_state.status, sizeof(g_state.status), "Click a rank button to ask CPU");
        break;
    case UDE_GAME_FORTUNE:
        g_state.u.fortune.index = (int)(game_rand() % 6U);
        snprintf(g_state.status, sizeof(g_state.status), "Click Next Fortune");
        break;
    case UDE_GAME_HANGMAN:
        hangman_reset();
        snprintf(g_state.status, sizeof(g_state.status), "Click letters or type A-Z");
        break;
    case UDE_GAME_QUIZ:
        g_state.u.quiz.q_idx = 0;
        g_state.u.quiz.answered = 0;
        snprintf(g_state.status, sizeof(g_state.status), "Select the correct answer");
        break;
    case UDE_GAME_WUMP:
        wump_reset();
        snprintf(g_state.status, sizeof(g_state.status), "Explore the cave or Shoot");
        break;
    default:
        break;
    }
}

static void draw_btn(ude_framebuffer *fb, ude_rect r, const char *label, bool accent)
{
    ude_fb_fill_rect(fb, r, accent ? (ude_color){61, 174, 233} : (ude_color){49, 54, 59});
    ude_fb_draw_outline(fb, r, 1, (ude_color){72, 92, 120});
    ude_fb_draw_text(fb, r.x + 8, r.y + (r.height - 10) / 2, label,
                     accent ? (ude_color){15, 19, 22} : (ude_color){239, 240, 241}, 1, r);
}

static bool pt_in(int x, int y, ude_rect r)
{
    return x >= r.x && y >= r.y && x < r.x + r.width && y < r.y + r.height;
}

static const char *const fortunes[] = {
    "Simplicity is the soul of efficiency. -- Bell Labs",
    "Write programs that do one thing and do it well.",
    "Everything is a file in Research Unix.",
    "A pipe connects the stdout of one tool to the stdin of the next.",
    "Keep the kernel small and the userland sharp.",
    "Measure before optimizing; test before shipping."
};

typedef struct quiz_item {
    const char *q;
    const char *opts[4];
    int correct;
} quiz_item;

static const quiz_item quiz_items[] = {
    {"Who authored Research Unix V7 at Bell Labs?",
     {"Thompson & Ritchie", "Torvalds & Stallman", "Joy & McKusick", "Wirth & Dijkstra"}, 0},
    {"Which syscall creates a pipe in Unix V7?",
     {"fork", "pipe", "mknod", "ioctl"}, 1},
    {"What is the default shell in Research Unix V7?",
     {"Bourne shell (sh)", "C shell", "Fish", "PowerShell"}, 0},
    {"What does IPC in V7 build upon?",
     {"Sockets", "Pipes & signals", "D-Bus", "RPC"}, 1}
};

static void game_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *ctx)
{
    char line[128];
    ude_rect reset_btn = ude_rect_make(area.x + area.width - 84, area.y + 8, 76, 24);
    (void)window;
    (void)ctx;

    ude_fb_fill_rect(fb, area, (ude_color){35, 38, 41});
    ude_fb_draw_text(fb, area.x + 12, area.y + 12, game_titles[g_state.active],
                     (ude_color){61, 174, 233}, 1, area);
    draw_btn(fb, reset_btn, "Restart", false);

    switch (g_state.active) {
    case UDE_GAME_ARITHMETIC: {
        const char ops[3] = {'+', '-', '*'};
        snprintf(line, sizeof(line), "Problem: %d %c %d = %s_",
                 g_state.u.arith.a, ops[g_state.u.arith.op], g_state.u.arith.b,
                 g_state.u.arith.input);
        ude_fb_draw_text(fb, area.x + 16, area.y + 52, line, (ude_color){239, 240, 241}, 1, area);
        snprintf(line, sizeof(line), "Score: %d  Streak: %d", g_state.score, g_state.streak);
        ude_fb_draw_text(fb, area.x + 16, area.y + 78, line, (ude_color){161, 169, 177}, 1, area);
        for (int i = 0; i < 12; i++) {
            const char *lbls[12] = {"7", "8", "9", "4", "5", "6", "1", "2", "3", "0", "Clr", "OK"};
            int col = i % 3;
            int row = i / 3;
            int bw = (area.width - 48) / 3;
            int bh = (area.height - 150) / 4;
            if (bh < 24) bh = 24;
            draw_btn(fb, ude_rect_make(area.x + 16 + col * (bw + 8),
                                       area.y + 106 + row * (bh + 6), bw, bh),
                     lbls[i], i == 11);
        }
        break;
    }
    case UDE_GAME_CHESS: {
        int board_sz = area.height - 76;
        if (area.width - 24 < board_sz) board_sz = area.width - 24;
        int sq = board_sz / 8;
        if (sq < 20) sq = 20;
        int bx = area.x + (area.width - sq * 8) / 2;
        int by = area.y + 40;
        for (int r = 0; r < 8; r++) {
            for (int c = 0; c < 8; c++) {
                ude_rect cell = ude_rect_make(bx + c * sq, by + r * sq, sq, sq);
                bool light = ((r + c) % 2) == 0;
                ude_color bg = light ? (ude_color){220, 224, 230} : (ude_color){76, 94, 118};
                if (g_state.u.chess.sel_r == r && g_state.u.chess.sel_c == c) {
                    bg = (ude_color){61, 174, 233};
                }
                ude_fb_fill_rect(fb, cell, bg);
                if (g_state.u.chess.board[r][c] != '.') {
                    char p[2] = {g_state.u.chess.board[r][c], '\0'};
                    bool is_w = (p[0] >= 'A' && p[0] <= 'Z');
                    ude_fb_draw_text(fb, cell.x + sq / 2 - 4, cell.y + sq / 2 - 5, p,
                                     is_w ? (ude_color){255, 255, 255} : (ude_color){15, 19, 22},
                                     1, cell);
                }
            }
        }
        break;
    }
    case UDE_GAME_BACKGAMMON: {
        int pw = (area.width - 32) / 12;
        if (pw < 16) pw = 16;
        int ph = (area.height - 110) / 2;
        if (ph < 40) ph = 40;
        for (int i = 0; i < 12; i++) {
            ude_rect top = ude_rect_make(area.x + 16 + i * pw, area.y + 42, pw - 2, ph);
            ude_rect bot = ude_rect_make(area.x + 16 + i * pw, area.y + 48 + ph, pw - 2, ph);
            ude_fb_fill_rect(fb, top, (i % 2) ? (ude_color){52, 60, 70} : (ude_color){70, 56, 52});
            ude_fb_fill_rect(fb, bot, (i % 2) ? (ude_color){70, 56, 52} : (ude_color){52, 60, 70});
            if (g_state.u.bg.board[12 + i] != 0) {
                snprintf(line, sizeof(line), "%d", g_state.u.bg.board[12 + i]);
                ude_fb_draw_text(fb, top.x + 4, top.y + 8, line, (ude_color){239, 240, 241}, 1, top);
            }
            if (g_state.u.bg.board[11 - i] != 0) {
                snprintf(line, sizeof(line), "%d", g_state.u.bg.board[11 - i]);
                ude_fb_draw_text(fb, bot.x + 4, bot.y + ph - 18, line, (ude_color){239, 240, 241}, 1, bot);
            }
        }
        snprintf(line, sizeof(line), "Dice: [%d] [%d]", g_state.u.bg.d1, g_state.u.bg.d2);
        ude_fb_draw_text(fb, area.x + 16, area.y + area.height - 54, line, (ude_color){239, 240, 241}, 1, area);
        draw_btn(fb, ude_rect_make(area.x + 140, area.y + area.height - 60, 96, 24), "Roll Dice", true);
        break;
    }
    case UDE_GAME_FISH: {
        snprintf(line, sizeof(line), "Books You: %d  CPU: %d  Pond: %d",
                 g_state.u.fish.player_books, g_state.u.fish.cpu_books, g_state.u.fish.pond);
        ude_fb_draw_text(fb, area.x + 16, area.y + 44, line, (ude_color){239, 240, 241}, 1, area);
        for (int r = 0; r < 13; r++) {
            int col = r % 5;
            int row = r / 5;
            int bw = (area.width - 56) / 5;
            snprintf(line, sizeof(line), "R%d(%d)", r + 1, g_state.u.fish.player_hand[r]);
            draw_btn(fb, ude_rect_make(area.x + 16 + col * (bw + 6), area.y + 72 + row * 34, bw, 28),
                     line, g_state.u.fish.player_hand[r] > 0);
        }
        break;
    }
    case UDE_GAME_FORTUNE: {
        ude_rect card = ude_rect_make(area.x + 16, area.y + 48, area.width - 32, area.height - 120);
        ude_fb_fill_rect(fb, card, (ude_color){27, 30, 32});
        ude_fb_draw_outline(fb, card, 1, (ude_color){61, 174, 233});
        ude_fb_draw_text(fb, card.x + 12, card.y + 20, fortunes[g_state.u.fortune.index],
                         (ude_color){239, 240, 241}, 1, card);
        draw_btn(fb, ude_rect_make(area.x + 16, area.y + area.height - 60, 140, 26),
                 "Next Fortune", true);
        break;
    }
    case UDE_GAME_HANGMAN: {
        const char *w = hangman_words[g_state.u.hangman.word_idx];
        char masked[32];
        size_t wl = strlen(w);
        for (size_t i = 0; i < wl && i * 2 + 1 < sizeof(masked); i++) {
            masked[i * 2] = g_state.u.hangman.guessed[w[i] - 'A'] ? w[i] : '_';
            masked[i * 2 + 1] = ' ';
            masked[i * 2 + 2] = '\0';
        }
        snprintf(line, sizeof(line), "Word: %s  (Wrong: %d/6)", masked, g_state.u.hangman.wrong);
        ude_fb_draw_text(fb, area.x + 16, area.y + 46, line, (ude_color){239, 240, 241}, 1, area);
        for (int i = 0; i < 26; i++) {
            int col = i % 9;
            int row = i / 9;
            char ch[2] = {(char)('A' + i), '\0'};
            int bw = (area.width - 64) / 9;
            if (bw < 22) bw = 22;
            draw_btn(fb, ude_rect_make(area.x + 16 + col * (bw + 4), area.y + 76 + row * 32, bw, 26),
                     ch, g_state.u.hangman.guessed[i]);
        }
        break;
    }
    case UDE_GAME_QUIZ: {
        const quiz_item *qi = &quiz_items[g_state.u.quiz.q_idx];
        ude_fb_draw_text(fb, area.x + 16, area.y + 46, qi->q, (ude_color){239, 240, 241}, 1, area);
        for (int i = 0; i < 4; i++) {
            draw_btn(fb, ude_rect_make(area.x + 16, area.y + 78 + i * 34, area.width - 32, 28),
                     qi->opts[i], false);
        }
        snprintf(line, sizeof(line), "Score: %d / %d", g_state.score, g_state.u.quiz.answered);
        ude_fb_draw_text(fb, area.x + 16, area.y + 220, line, (ude_color){161, 169, 177}, 1, area);
        break;
    }
    case UDE_GAME_WUMP: {
        int cur = g_state.u.wump.player;
        const int *adj = wump_adj[cur];
        snprintf(line, sizeof(line), "Room %d | Arrows: %d | Mode: %s",
                 cur + 1, g_state.u.wump.arrows, g_state.u.wump.shoot_mode ? "SHOOT" : "MOVE");
        ude_fb_draw_text(fb, area.x + 16, area.y + 46, line, (ude_color){239, 240, 241}, 1, area);
        for (int i = 0; i < 3; i++) {
            snprintf(line, sizeof(line), "Tunnel -> Room %d", adj[i] + 1);
            draw_btn(fb, ude_rect_make(area.x + 16 + i * 132, area.y + 80, 124, 28), line, false);
        }
        draw_btn(fb, ude_rect_make(area.x + 16, area.y + 122, 140, 26),
                 g_state.u.wump.shoot_mode ? "Switch to MOVE" : "Switch to SHOOT", true);
        break;
    }
    default:
        break;
    }

    ude_fb_draw_text(fb, area.x + 12, area.y + area.height - 22, g_state.status,
                     (ude_color){161, 169, 177}, 1, area);
}

static bool game_event(ude_window *window, const ude_event *ev, void *ctx)
{
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect reset_btn = ude_rect_make(area.x + area.width - 84, area.y + 8, 76, 24);
    (void)ctx;

    if (ev->type == UDE_EVENT_MOUSE_DOWN && ev->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = ev->data.mouse.x;
        int y = ev->data.mouse.y;
        if (pt_in(x, y, reset_btn)) {
            game_init_by_id(g_state.active);
            return true;
        }
        if (g_state.active == UDE_GAME_FORTUNE) {
            if (pt_in(x, y, ude_rect_make(area.x + 16, area.y + area.height - 60, 140, 26))) {
                g_state.u.fortune.index = (g_state.u.fortune.index + 1) % 6;
                return true;
            }
        } else if (g_state.active == UDE_GAME_CHESS) {
            int board_sz = area.height - 76;
            if (area.width - 24 < board_sz) board_sz = area.width - 24;
            int sq = board_sz / 8;
            if (sq < 20) sq = 20;
            int bx = area.x + (area.width - sq * 8) / 2;
            int by = area.y + 40;
            if (x >= bx && y >= by && x < bx + sq * 8 && y < by + sq * 8) {
                int r = (y - by) / sq;
                int c = (x - bx) / sq;
                if (g_state.u.chess.sel_r < 0) {
                    if (g_state.u.chess.board[r][c] != '.') {
                        g_state.u.chess.sel_r = r;
                        g_state.u.chess.sel_c = c;
                    }
                } else {
                    if (r != g_state.u.chess.sel_r || c != g_state.u.chess.sel_c) {
                        g_state.u.chess.board[r][c] =
                            g_state.u.chess.board[g_state.u.chess.sel_r][g_state.u.chess.sel_c];
                        g_state.u.chess.board[g_state.u.chess.sel_r][g_state.u.chess.sel_c] = '.';
                        g_state.u.chess.white_turn = !g_state.u.chess.white_turn;
                        snprintf(g_state.status, sizeof(g_state.status),
                                 g_state.u.chess.white_turn ? "White to move" : "Black to move");
                    }
                    g_state.u.chess.sel_r = -1;
                    g_state.u.chess.sel_c = -1;
                }
                return true;
            }
        } else if (g_state.active == UDE_GAME_BACKGAMMON) {
            if (pt_in(x, y, ude_rect_make(area.x + 140, area.y + area.height - 60, 96, 24))) {
                g_state.u.bg.d1 = (int)(game_rand() % 6U) + 1;
                g_state.u.bg.d2 = (int)(game_rand() % 6U) + 1;
                snprintf(g_state.status, sizeof(g_state.status), "Rolled %d and %d",
                         g_state.u.bg.d1, g_state.u.bg.d2);
                return true;
            }
        } else if (g_state.active == UDE_GAME_FISH) {
            for (int r = 0; r < 13; r++) {
                int col = r % 5;
                int row = r / 5;
                int bw = (area.width - 56) / 5;
                if (pt_in(x, y, ude_rect_make(area.x + 16 + col * (bw + 6),
                                              area.y + 72 + row * 34, bw, 28))) {
                    if (g_state.u.fish.cpu_hand[r] > 0) {
                        g_state.u.fish.player_hand[r] += g_state.u.fish.cpu_hand[r];
                        g_state.u.fish.cpu_hand[r] = 0;
                        snprintf(g_state.status, sizeof(g_state.status), "Got rank %d from CPU!", r + 1);
                    } else if (g_state.u.fish.pond > 0) {
                        int draw = (int)(game_rand() % 13U);
                        g_state.u.fish.player_hand[draw]++;
                        g_state.u.fish.pond--;
                        snprintf(g_state.status, sizeof(g_state.status), "Go Fish! Drew rank %d", draw + 1);
                    }
                    if (g_state.u.fish.player_hand[r] >= 4) {
                        g_state.u.fish.player_hand[r] -= 4;
                        g_state.u.fish.player_books++;
                    }
                    return true;
                }
            }
        } else if (g_state.active == UDE_GAME_HANGMAN) {
            for (int i = 0; i < 26; i++) {
                int col = i % 9;
                int row = i / 9;
                int bw = (area.width - 64) / 9;
                if (bw < 22) bw = 22;
                if (pt_in(x, y, ude_rect_make(area.x + 16 + col * (bw + 4),
                                              area.y + 76 + row * 32, bw, 26))) {
                    if (!g_state.u.hangman.guessed[i]) {
                        char ch = (char)('A' + i);
                        g_state.u.hangman.guessed[i] = true;
                        if (strchr(hangman_words[g_state.u.hangman.word_idx], ch) == NULL) {
                            g_state.u.hangman.wrong++;
                        }
                    }
                    return true;
                }
            }
        } else if (g_state.active == UDE_GAME_QUIZ) {
            for (int i = 0; i < 4; i++) {
                if (pt_in(x, y, ude_rect_make(area.x + 16, area.y + 78 + i * 34, area.width - 32, 28))) {
                    g_state.u.quiz.answered++;
                    if (i == quiz_items[g_state.u.quiz.q_idx].correct) {
                        g_state.score++;
                        snprintf(g_state.status, sizeof(g_state.status), "Correct!");
                    } else {
                        snprintf(g_state.status, sizeof(g_state.status), "Incorrect!");
                    }
                    g_state.u.quiz.q_idx = (g_state.u.quiz.q_idx + 1) % 4;
                    return true;
                }
            }
        } else if (g_state.active == UDE_GAME_WUMP) {
            int cur = g_state.u.wump.player;
            const int *adj = wump_adj[cur];
            if (pt_in(x, y, ude_rect_make(area.x + 16, area.y + 122, 140, 26))) {
                g_state.u.wump.shoot_mode = !g_state.u.wump.shoot_mode;
                return true;
            }
            for (int i = 0; i < 3; i++) {
                if (pt_in(x, y, ude_rect_make(area.x + 16 + i * 132, area.y + 80, 124, 28))) {
                    int target = adj[i];
                    if (g_state.u.wump.shoot_mode) {
                        if (g_state.u.wump.arrows > 0) {
                            g_state.u.wump.arrows--;
                            if (target == g_state.u.wump.wumpus) {
                                snprintf(g_state.status, sizeof(g_state.status), "You slew the Wumpus!");
                                g_state.u.wump.over = true;
                            } else {
                                snprintf(g_state.status, sizeof(g_state.status), "Missed!");
                            }
                        }
                        g_state.u.wump.shoot_mode = false;
                    } else {
                        g_state.u.wump.player = target;
                        if (target == g_state.u.wump.wumpus) {
                            snprintf(g_state.status, sizeof(g_state.status), "Eaten by the Wumpus!");
                            g_state.u.wump.over = true;
                        } else if (target == g_state.u.wump.pit1 || target == g_state.u.wump.pit2) {
                            snprintf(g_state.status, sizeof(g_state.status), "Fell into a pit!");
                            g_state.u.wump.over = true;
                        } else {
                            snprintf(g_state.status, sizeof(g_state.status), "Entered room %d", target + 1);
                        }
                    }
                    return true;
                }
            }
        } else if (g_state.active == UDE_GAME_ARITHMETIC) {
            for (int i = 0; i < 12; i++) {
                int col = i % 3;
                int row = i / 3;
                int bw = (area.width - 48) / 3;
                int bh = (area.height - 150) / 4;
                if (bh < 24) bh = 24;
                if (pt_in(x, y, ude_rect_make(area.x + 16 + col * (bw + 8),
                                              area.y + 106 + row * (bh + 6), bw, bh))) {
                    const char digits[10] = {'7', '8', '9', '4', '5', '6', '1', '2', '3', '0'};
                    if (i < 10) {
                        size_t l = strlen(g_state.u.arith.input);
                        if (l + 1 < sizeof(g_state.u.arith.input)) {
                            g_state.u.arith.input[l] = digits[i];
                            g_state.u.arith.input[l + 1] = '\0';
                        }
                    } else if (i == 10) {
                        g_state.u.arith.input[0] = '\0';
                    } else {
                        if (atoi(g_state.u.arith.input) == g_state.u.arith.answer) {
                            g_state.score++;
                            g_state.streak++;
                            snprintf(g_state.status, sizeof(g_state.status), "Right!");
                        } else {
                            g_state.streak = 0;
                            snprintf(g_state.status, sizeof(g_state.status), "Answer was %d", g_state.u.arith.answer);
                        }
                        arith_next();
                    }
                    return true;
                }
            }
        }
        return true;
    }

    if (ev->type == UDE_EVENT_KEY_DOWN && g_state.active == UDE_GAME_ARITHMETIC) {
        char ch = ev->data.key.character;
        if (ch >= '0' && ch <= '9') {
            size_t l = strlen(g_state.u.arith.input);
            if (l + 1 < sizeof(g_state.u.arith.input)) {
                g_state.u.arith.input[l] = ch;
                g_state.u.arith.input[l + 1] = '\0';
            }
            return true;
        }
        if (ev->data.key.keycode == UDE_KEY_BACKSPACE) {
            size_t l = strlen(g_state.u.arith.input);
            if (l > 0) g_state.u.arith.input[l - 1] = '\0';
            return true;
        }
        if (ev->data.key.keycode == UDE_KEY_ENTER) {
            if (atoi(g_state.u.arith.input) == g_state.u.arith.answer) {
                g_state.score++;
                g_state.streak++;
                snprintf(g_state.status, sizeof(g_state.status), "Right!");
            } else {
                g_state.streak = 0;
                snprintf(g_state.status, sizeof(g_state.status), "Answer was %d", g_state.u.arith.answer);
            }
            arith_next();
            return true;
        }
    }
    return false;
}

bool ude_game_open_gui(ude_window_manager *manager, const char *path_or_name)
{
    int id = find_game_id(path_or_name);
    ude_window *win;
    if (id < 0 || manager == NULL) {
        return false;
    }
    game_init_by_id((ude_game_id)id);
    win = ude_wm_window_by_title(manager, "Unix - Game");
    if (win != NULL) {
        ude_wm_restore_window(manager, win);
        ude_wm_focus_window(manager, win);
        return true;
    }
    win = ude_wm_create_window(manager, "Unix - Game", ude_rect_make(210, 70, 460, 340),
                               UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (win == NULL) {
        return false;
    }
    win->draw = game_draw;
    win->handle_event = game_event;
    return true;
}

static void games_hub_draw(ude_window *window, ude_framebuffer *fb, ude_rect area, void *ctx)
{
    (void)window;
    (void)ctx;
    ude_fb_fill_rect(fb, area, (ude_color){35, 38, 41});
    ude_fb_draw_text(fb, area.x + 12, area.y + 12,
                     "Research Unix V7 Games (GUI + CLI)", (ude_color){61, 174, 233}, 1, area);
    for (int i = 0; i < UDE_GAME_COUNT; i++) {
        int y = area.y + 38 + i * 28;
        ude_rect row = ude_rect_make(area.x + 12, y, area.width - 200, 24);
        ude_rect gui_btn = ude_rect_make(area.x + area.width - 178, y, 80, 24);
        ude_rect cli_btn = ude_rect_make(area.x + area.width - 90, y, 80, 24);
        ude_fb_fill_rect(fb, row,
                         i == g_hub_selected ? (ude_color){41, 128, 185} : (ude_color){27, 30, 32});
        ude_fb_draw_text(fb, row.x + 8, row.y + 7, game_titles[i],
                         (ude_color){239, 240, 241}, 1, row);
        draw_btn(fb, gui_btn, "Run GUI", true);
        draw_btn(fb, cli_btn, "Run CLI", false);
    }
}

static bool games_hub_event(ude_window *window, const ude_event *ev, void *ctx)
{
    ude_rect area = ude_wm_window_content_area(window);
    (void)ctx;
    if (ev->type == UDE_EVENT_MOUSE_DOWN && ev->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        int x = ev->data.mouse.x;
        int y = ev->data.mouse.y;
        for (int i = 0; i < UDE_GAME_COUNT; i++) {
            int ry = area.y + 38 + i * 28;
            ude_rect row = ude_rect_make(area.x + 12, ry, area.width - 200, 24);
            ude_rect gui_btn = ude_rect_make(area.x + area.width - 178, ry, 80, 24);
            ude_rect cli_btn = ude_rect_make(area.x + area.width - 90, ry, 80, 24);
            if (pt_in(x, y, row)) {
                g_hub_selected = i;
                return true;
            }
            if (pt_in(x, y, gui_btn)) {
                g_hub_selected = i;
                return ude_game_open_gui(window->manager, game_names[i]);
            }
            if (pt_in(x, y, cli_btn)) {
                g_hub_selected = i;
                if (g_cli_cb != NULL) {
                    if (i == UDE_GAME_CHESS) {
                        return g_cli_cb(g_cli_ctx, UDE_DESKTOP_ACTION_LAUNCH_TERMINAL,
                                        "echo Chess is GUI-only in V7; use Run GUI");
                    } else {
                        char cmd[128];
                        snprintf(cmd, sizeof(cmd),
                                 "/usr/games/%s||echo 'not installed; use GUI'",
                                 game_names[i]);
                        return g_cli_cb(g_cli_ctx, UDE_DESKTOP_ACTION_LAUNCH_TERMINAL, cmd);
                    }
                }
                return true;
            }
        }
    }
    return false;
}

bool ude_app_open_games(ude_window_manager *manager, ude_app_launch_callback cli_callback,
                        void *cli_context)
{
    ude_window *win;
    g_cli_cb = cli_callback;
    g_cli_ctx = cli_context;
    if (manager == NULL) {
        return false;
    }
    win = ude_wm_window_by_title(manager, "Unix - Games");
    if (win != NULL) {
        ude_wm_restore_window(manager, win);
        ude_wm_focus_window(manager, win);
        return true;
    }
    win = ude_wm_create_window(manager, "Unix - Games", ude_rect_make(180, 80, 440, 290),
                               UDE_WINDOW_KIND_SYSTEM_INFORMATION);
    if (win == NULL) {
        return false;
    }
    win->draw = games_hub_draw;
    win->handle_event = games_hub_event;
    return true;
}
