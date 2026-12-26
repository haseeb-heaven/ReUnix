/* ReUnix project code; not part of original AT&T Bell Labs Unix V7.
 * Snake: a small native C11 2D arcade game for the UDE desktop.
 * Provenance: MODERN (ReUnix native application, not an AT&T Unix original). */

#include "ude/USnake.h"
#include "ude/ude_fb.h"
#include "ude/ude_font.h"
#include "ude/ude_platform.h"

#include <stdio.h>
#include <string.h>

/* -------------------------------------------------------------------------
 * Pure game logic (no UDE dependencies beyond the shared types)
 * ------------------------------------------------------------------------- */

static void usnake_place_food(usnake_game *game)
{
    for (int attempt = 0; attempt < 512; attempt++) {
        int x;
        int y;

        game->rng = game->rng * 1664525U + 1013904223U;
        x = (int)((game->rng >> 16) % USNAKE_GRID_WIDTH);
        y = (int)((game->rng >> 8) % USNAKE_GRID_HEIGHT);
        if (!usnake_occupies(game, x, y)) {
            game->food.x = (int8_t)x;
            game->food.y = (int8_t)y;
            return;
        }
    }
    for (int y = 0; y < USNAKE_GRID_HEIGHT; y++) {
        for (int x = 0; x < USNAKE_GRID_WIDTH; x++) {
            if (!usnake_occupies(game, x, y)) {
                game->food.x = (int8_t)x;
                game->food.y = (int8_t)y;
                return;
            }
        }
    }
}

bool usnake_occupies(const usnake_game *game, int x, int y)
{
    if (game == NULL) {
        return false;
    }
    for (int index = 0; index < game->length; index++) {
        if (game->body[index].x == x && game->body[index].y == y) {
            return true;
        }
    }
    return false;
}

void usnake_init(usnake_game *game, uint64_t now_ms)
{
    int center_x;
    int center_y;

    if (game == NULL) {
        return;
    }
    memset(game, 0, sizeof(*game));
    center_x = USNAKE_GRID_WIDTH / 2;
    center_y = USNAKE_GRID_HEIGHT / 2;
    game->length = 3;
    game->body[0].x = (int8_t)center_x;
    game->body[0].y = (int8_t)center_y;
    game->body[1].x = (int8_t)(center_x - 1);
    game->body[1].y = (int8_t)center_y;
    game->body[2].x = (int8_t)(center_x - 2);
    game->body[2].y = (int8_t)center_y;
    game->direction = USNAKE_DIR_RIGHT;
    game->next_direction = USNAKE_DIR_RIGHT;
    game->state = USNAKE_STATE_READY;
    game->score = 0;
    game->steps = 0;
    game->rng = 0x5eed1234U;
    game->next_step_ms = now_ms;
    /* First apple sits four cells ahead so a single key starts a score. */
    game->food.x = (int8_t)(center_x + 4);
    game->food.y = (int8_t)center_y;
    if (game->food.x >= USNAKE_GRID_WIDTH) {
        usnake_place_food(game);
    }
}

bool usnake_set_direction(usnake_game *game, usnake_direction direction)
{
    if (game == NULL || game->state == USNAKE_STATE_GAME_OVER) {
        return false;
    }
    if (direction != USNAKE_DIR_RIGHT && direction != USNAKE_DIR_DOWN &&
        direction != USNAKE_DIR_LEFT && direction != USNAKE_DIR_UP) {
        return false;
    }
    if ((direction == USNAKE_DIR_UP && game->direction == USNAKE_DIR_DOWN) ||
        (direction == USNAKE_DIR_DOWN && game->direction == USNAKE_DIR_UP) ||
        (direction == USNAKE_DIR_LEFT && game->direction == USNAKE_DIR_RIGHT) ||
        (direction == USNAKE_DIR_RIGHT && game->direction == USNAKE_DIR_LEFT)) {
        return false;
    }
    game->next_direction = direction;
    return true;
}

bool usnake_start(usnake_game *game, uint64_t now_ms)
{
    if (game == NULL) {
        return false;
    }
    if (game->state == USNAKE_STATE_READY || game->state == USNAKE_STATE_PAUSED) {
        game->state = USNAKE_STATE_RUNNING;
        game->next_step_ms = now_ms + USNAKE_STEP_INTERVAL_MS;
        return true;
    }
    return false;
}

void usnake_toggle_pause(usnake_game *game, uint64_t now_ms)
{
    if (game == NULL) {
        return;
    }
    if (game->state == USNAKE_STATE_READY) {
        (void)usnake_start(game, now_ms);
    } else if (game->state == USNAKE_STATE_RUNNING) {
        game->state = USNAKE_STATE_PAUSED;
    } else if (game->state == USNAKE_STATE_PAUSED) {
        (void)usnake_start(game, now_ms);
    }
}

int usnake_step(usnake_game *game)
{
    int head_x;
    int head_y;
    int next_x;
    int next_y;
    int limit;
    bool eating;

    if (game == NULL || game->state != USNAKE_STATE_RUNNING) {
        return 0;
    }
    game->direction = game->next_direction;
    head_x = game->body[0].x;
    head_y = game->body[0].y;
    next_x = head_x;
    next_y = head_y;
    switch (game->direction) {
    case USNAKE_DIR_RIGHT:
        next_x++;
        break;
    case USNAKE_DIR_LEFT:
        next_x--;
        break;
    case USNAKE_DIR_DOWN:
        next_y++;
        break;
    case USNAKE_DIR_UP:
        next_y--;
        break;
    default:
        break;
    }
    if (next_x < 0 || next_x >= USNAKE_GRID_WIDTH || next_y < 0 ||
        next_y >= USNAKE_GRID_HEIGHT) {
        game->state = USNAKE_STATE_GAME_OVER;
        return USNAKE_STEP_DIED;
    }
    eating = (next_x == game->food.x && next_y == game->food.y);
    limit = game->length;
    if (limit > USNAKE_MAX_LENGTH) {
        limit = USNAKE_MAX_LENGTH;
    }
    for (int index = 0; index < limit; index++) {
        if (!eating && index == limit - 1) {
            continue;
        }
        if (game->body[index].x == next_x && game->body[index].y == next_y) {
            game->state = USNAKE_STATE_GAME_OVER;
            return USNAKE_STEP_DIED;
        }
    }
    if (eating) {
        if (limit >= USNAKE_MAX_LENGTH) {
            game->state = USNAKE_STATE_GAME_OVER;
            return USNAKE_STEP_DIED;
        }
        for (int index = limit; index > 0; index--) {
            game->body[index] = game->body[index - 1];
        }
        game->length++;
    } else if (limit > 1) {
        for (int index = limit - 1; index > 0; index--) {
            game->body[index] = game->body[index - 1];
        }
    }
    game->body[0].x = (int8_t)next_x;
    game->body[0].y = (int8_t)next_y;
    game->steps++;
    if (eating) {
        game->score++;
        usnake_place_food(game);
        return USNAKE_STEP_MOVED | USNAKE_STEP_ATE;
    }
    return USNAKE_STEP_MOVED;
}

int usnake_tick(usnake_game *game, uint64_t now_ms)
{
    int events = 0;
    int guard = 0;

    if (game == NULL || game->state != USNAKE_STATE_RUNNING) {
        return 0;
    }
    while (game->state == USNAKE_STATE_RUNNING && now_ms >= game->next_step_ms &&
           guard < USNAKE_MAX_LENGTH) {
        events |= usnake_step(game);
        game->next_step_ms += USNAKE_STEP_INTERVAL_MS;
        guard++;
    }
    return events;
}

bool usnake_steer_to_cell(usnake_game *game, int cell_x, int cell_y)
{
    int delta_x;
    int delta_y;
    int abs_x;
    int abs_y;

    if (game == NULL) {
        return false;
    }
    delta_x = cell_x - game->body[0].x;
    delta_y = cell_y - game->body[0].y;
    if (delta_x == 0 && delta_y == 0) {
        return false;
    }
    abs_x = delta_x < 0 ? -delta_x : delta_x;
    abs_y = delta_y < 0 ? -delta_y : delta_y;
    if (abs_x >= abs_y) {
        return usnake_set_direction(game, delta_x > 0 ? USNAKE_DIR_RIGHT : USNAKE_DIR_LEFT);
    }
    return usnake_set_direction(game, delta_y > 0 ? USNAKE_DIR_DOWN : USNAKE_DIR_UP);
}

const char *usnake_state_name(usnake_state state)
{
    switch (state) {
    case USNAKE_STATE_READY:
        return "Ready";
    case USNAKE_STATE_RUNNING:
        return "Running";
    case USNAKE_STATE_PAUSED:
        return "Paused";
    case USNAKE_STATE_GAME_OVER:
        return "Game Over";
    default:
        return "Unknown";
    }
}

/* -------------------------------------------------------------------------
 * UDE window rendering and input
 * ------------------------------------------------------------------------- */

static usnake_game g_snake;

static void usnake_layout(ude_rect area, ude_rect *board, int *cell, ude_rect *pause_button,
                          ude_rect *restart_button, ude_rect *quit_button)
{
    int cell_size;
    int board_width;
    int board_height;
    int available_height;
    int top;

    if (area.width < 1) {
        area.width = 1;
    }
    if (area.height < 1) {
        area.height = 1;
    }
    quit_button->width = 48;
    quit_button->height = 22;
    quit_button->x = area.x + area.width - quit_button->width - 10;
    quit_button->y = area.y + 8;
    restart_button->width = 76;
    restart_button->height = 22;
    restart_button->x = quit_button->x - restart_button->width - 6;
    restart_button->y = area.y + 8;
    pause_button->width = 76;
    pause_button->height = 22;
    pause_button->x = restart_button->x - pause_button->width - 6;
    pause_button->y = area.y + 8;

    top = area.y + 52;
    available_height = area.height - 52 - 20;
    if (available_height < 20) {
        available_height = 20;
    }
    cell_size = (area.width - 20) / USNAKE_GRID_WIDTH;
    if ((available_height / USNAKE_GRID_HEIGHT) < cell_size) {
        cell_size = available_height / USNAKE_GRID_HEIGHT;
    }
    if (cell_size < 6) {
        cell_size = 6;
    }
    board_width = cell_size * USNAKE_GRID_WIDTH;
    board_height = cell_size * USNAKE_GRID_HEIGHT;
    board->x = area.x + (area.width - board_width) / 2;
    board->y = top + (available_height - board_height) / 2;
    board->width = board_width;
    board->height = board_height;
    *cell = cell_size;
}

static void draw_button(ude_framebuffer *fb, ude_rect rect, const char *label, bool primary,
                        ude_rect clip)
{
    int text_width = ude_font_text_width(label, 1);
    int text_height = ude_font_text_height(1);

    ude_fb_fill_rect(fb, rect, primary ? (ude_color){52, 122, 84} : (ude_color){46, 54, 66});
    ude_fb_draw_outline(fb, rect, 1, primary ? (ude_color){74, 222, 128} : (ude_color){96, 108, 126});
    if (text_width > rect.width - 4) {
        ude_fb_draw_text(fb, rect.x + 4, rect.y + (rect.height - text_height) / 2, label,
                         (ude_color){240, 244, 248}, 1, clip);
    } else {
        ude_fb_draw_text(fb, rect.x + (rect.width - text_width) / 2,
                         rect.y + (rect.height - text_height) / 2, label,
                         (ude_color){240, 244, 248}, 1, clip);
    }
}

static void draw_centered_text(ude_framebuffer *fb, ude_rect area, int y, const char *text,
                               ude_color color)
{
    int width = ude_font_text_width(text, 1);

    ude_fb_draw_text(fb, area.x + (area.width - width) / 2, y, text, color, 1, area);
}

static void usnake_window_draw(ude_window *window, ude_framebuffer *fb, ude_rect area,
                               void *context) /* NOSONAR: UDE callback fixes non-const window */
{
    const usnake_game *game = (const usnake_game *)context;
    ude_rect board;
    ude_rect pause_button;
    ude_rect restart_button;
    ude_rect quit_button;
    char status[96];
    int cell;

    (void)window;
    if (game == NULL) {
        return;
    }
    usnake_layout(area, &board, &cell, &pause_button, &restart_button, &quit_button);

    ude_fb_fill_rect(fb, area, (ude_color){24, 28, 34});
    ude_fb_draw_text(fb, area.x + 12, area.y + 10, "[MODERN] Snake", (ude_color){74, 222, 128},
                     1, area);
    snprintf(status, sizeof(status), "Score: %d  Length: %d  State: %s", game->score, game->length,
             usnake_state_name(game->state));
    ude_fb_draw_text(fb, area.x + 12, area.y + 28, status, (ude_color){190, 200, 214}, 1, area);

    draw_button(fb, pause_button, game->state == USNAKE_STATE_PAUSED ? "Resume" : "Pause", false,
                area);
    draw_button(fb, restart_button, "Restart", true, area);
    draw_button(fb, quit_button, "Quit", false, area);

    ude_fb_fill_rect(fb, board, (ude_color){14, 18, 24});
    ude_fb_draw_outline(fb, board, 2, (ude_color){62, 78, 96});
    for (int y = 1; y < USNAKE_GRID_HEIGHT; y++) {
        ude_fb_draw_hline(fb, board.x + 1, board.y + y * cell, board.width - 2,
                          (ude_color){26, 34, 44});
    }
    for (int x = 1; x < USNAKE_GRID_WIDTH; x++) {
        ude_fb_draw_vline(fb, board.x + x * cell, board.y + 1, board.height - 2,
                          (ude_color){26, 34, 44});
    }

    {
        ude_rect food = ude_rect_make(board.x + game->food.x * cell + 2,
                                      board.y + game->food.y * cell + 2, cell - 3, cell - 3);
        ude_fb_fill_rect(fb, food, (ude_color){239, 68, 68});
        ude_fb_fill_rect(fb, ude_rect_make(food.x + food.width / 2 - 1, food.y + food.height / 2 - 1,
                                           3, 3),
                         (ude_color){254, 240, 138});
    }
    for (int index = game->length - 1; index >= 0; index--) {
        ude_rect segment = ude_rect_make(board.x + game->body[index].x * cell + 1,
                                         board.y + game->body[index].y * cell + 1, cell - 2,
                                         cell - 2);
        if (index == 0) {
            ude_fb_fill_rect(fb, segment, (ude_color){134, 239, 172});
        } else if ((index & 1) == 0) {
            ude_fb_fill_rect(fb, segment, (ude_color){34, 197, 94});
        } else {
            ude_fb_fill_rect(fb, segment, (ude_color){22, 163, 74});
        }
    }

    if (game->state == USNAKE_STATE_READY) {
        draw_centered_text(fb, board, board.y + 10,
                           "Press an arrow key or click the board to start", (ude_color){226, 232, 240});
    } else if (game->state == USNAKE_STATE_PAUSED) {
        draw_centered_text(fb, board, board.y + 10, "Paused - Space to resume",
                           (ude_color){253, 224, 71});
    } else if (game->state == USNAKE_STATE_GAME_OVER) {
        draw_centered_text(fb, board, board.y + 10,
                           "Game Over - press R or click the board to restart",
                           (ude_color){248, 113, 113});
    }

    draw_centered_text(fb, area, area.y + area.height - 16,
                       "Arrows/WASD steer  Space pause  R restart  Q quit  Click board to steer",
                       (ude_color){126, 140, 158});
}

static bool usnake_key_direction(int keycode, char character, usnake_direction *direction)
{
    if (keycode == UDE_KEY_UP || character == 'w' || character == 'W') {
        *direction = USNAKE_DIR_UP;
        return true;
    }
    if (keycode == UDE_KEY_DOWN || character == 's' || character == 'S') {
        *direction = USNAKE_DIR_DOWN;
        return true;
    }
    if (keycode == UDE_KEY_LEFT || character == 'a' || character == 'A') {
        *direction = USNAKE_DIR_LEFT;
        return true;
    }
    if (keycode == UDE_KEY_RIGHT || character == 'd' || character == 'D') {
        *direction = USNAKE_DIR_RIGHT;
        return true;
    }
    return false;
}

static void usnake_handle_start_pause_key(usnake_game *game, int keycode, uint64_t now)
{
    if (game->state == USNAKE_STATE_READY || game->state == USNAKE_STATE_PAUSED) {
        (void)usnake_start(game, now);
    } else if (keycode == UDE_KEY_ENTER && game->state == USNAKE_STATE_GAME_OVER) {
        usnake_init(game, now);
        (void)usnake_start(game, now);
    } else {
        usnake_toggle_pause(game, now);
    }
}

static bool usnake_handle_key(ude_window *window, usnake_game *game, const ude_event *event,
                              uint64_t now)
{
    int keycode = event->data.key.keycode;
    char character = event->data.key.character;
    usnake_direction direction;

    if (usnake_key_direction(keycode, character, &direction)) {
        if (game->state != USNAKE_STATE_GAME_OVER) {
            (void)usnake_set_direction(game, direction);
            if (game->state == USNAKE_STATE_READY) {
                (void)usnake_start(game, now);
            }
        }
        return true;
    }
    if (character == ' ' || keycode == UDE_KEY_ENTER) {
        usnake_handle_start_pause_key(game, keycode, now);
        fprintf(stderr, "REUNIX_SNAKE_APP_PAUSE state=%s\n", usnake_state_name(game->state));
        return true;
    }
    if (character == 'r' || character == 'R') {
        usnake_init(game, now);
        return true;
    }
    if (character == 'q' || character == 'Q') {
        (void)ude_wm_close_window(window->manager, window);
        return true;
    }
    return false;
}

static bool usnake_handle_mouse_down(ude_window *window, usnake_game *game, const ude_event *event,
                                     uint64_t now)
{
    ude_rect area = ude_wm_window_content_area(window);
    ude_rect board;
    ude_rect pause_button;
    ude_rect restart_button;
    ude_rect quit_button;
    int cell;
    int x = event->data.mouse.x;
    int y = event->data.mouse.y;

    usnake_layout(area, &board, &cell, &pause_button, &restart_button, &quit_button);
    if (ude_rect_contains(quit_button, x, y)) {
        (void)ude_wm_close_window(window->manager, window);
        return true;
    }
    if (ude_rect_contains(restart_button, x, y)) {
        usnake_init(game, now);
        return true;
    }
    if (ude_rect_contains(pause_button, x, y)) {
        usnake_toggle_pause(game, now);
        fprintf(stderr, "REUNIX_SNAKE_APP_PAUSE state=%s\n", usnake_state_name(game->state));
        return true;
    }
    if (ude_rect_contains(board, x, y)) {
        int cell_x = (x - board.x) / cell;
        int cell_y = (y - board.y) / cell;
        if (game->state == USNAKE_STATE_GAME_OVER) {
            usnake_init(game, now);
        }
        if (game->state == USNAKE_STATE_READY) {
            (void)usnake_start(game, now);
        }
        (void)usnake_steer_to_cell(game, cell_x, cell_y);
        return true;
    }
    return false;
}

static bool usnake_window_event(ude_window *window, const ude_event *event, void *context)
{
    usnake_game *game = (usnake_game *)context;
    uint64_t now = ude_platform_ticks_milliseconds();

    if (game == NULL || event == NULL) {
        return false;
    }
    if (event->type == UDE_EVENT_KEY_DOWN) {
        return usnake_handle_key(window, game, event, now);
    }
    if (event->type == UDE_EVENT_MOUSE_DOWN &&
        event->data.mouse.button == UDE_MOUSE_BUTTON_LEFT) {
        return usnake_handle_mouse_down(window, game, event, now);
    }
    return false;
}

static bool usnake_window_tick(ude_window *window, uint64_t now_ms,
                               void *context) /* NOSONAR: UDE callback signature */
{
    usnake_game *game = (usnake_game *)context;
    int events;

    (void)window;
    if (game == NULL) {
        return false;
    }
    events = usnake_tick(game, now_ms);
    if ((events & USNAKE_STEP_ATE) != 0) {
        fprintf(stderr, "REUNIX_SNAKE_APP_EAT score=%d\n", game->score);
    }
    if ((events & USNAKE_STEP_DIED) != 0) {
        fprintf(stderr, "REUNIX_SNAKE_APP_GAMEOVER score=%d steps=%d\n", game->score, game->steps);
    }
    return events != 0;
}

static void usnake_window_close(ude_window *window,
                                void *context) /* NOSONAR: UDE callback signature */
{
    const usnake_game *game = (const usnake_game *)context;

    (void)window;
    fprintf(stderr, "REUNIX_SNAKE_APP_EXIT score=%d steps=%d\n",
            game != NULL ? game->score : 0, game != NULL ? game->steps : 0);
}

bool ude_app_open_snake(ude_window_manager *manager)
{
    ude_window *window;

    if (manager == NULL) {
        return false;
    }
    window = ude_wm_window_by_title(manager, USNAKE_WINDOW_TITLE);
    if (window != NULL) {
        ude_wm_restore_window(manager, window);
        ude_wm_focus_window(manager, window);
        return true;
    }
    usnake_init(&g_snake, ude_platform_ticks_milliseconds());
    window = ude_wm_create_window(manager, USNAKE_WINDOW_TITLE, ude_rect_make(300, 110, 600, 460),
                                  UDE_WINDOW_KIND_GENERIC);
    if (window == NULL) {
        return false;
    }
    window->draw = usnake_window_draw;
    window->handle_event = usnake_window_event;
    window->tick = usnake_window_tick;
    window->close = usnake_window_close;
    window->application_context = &g_snake;
    fprintf(stderr, "REUNIX_SNAKE_APP_LAUNCHED grid=%dx%d\n", USNAKE_GRID_WIDTH,
            USNAKE_GRID_HEIGHT);
    return true;
}
