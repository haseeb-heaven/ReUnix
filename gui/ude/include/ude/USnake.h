/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_SNAKE_H
#define UDE_SNAKE_H

#include <stdbool.h>
#include <stdint.h>

#include "ude/ude_wm.h"

#define USNAKE_GRID_WIDTH 28
#define USNAKE_GRID_HEIGHT 18
#define USNAKE_MAX_LENGTH (USNAKE_GRID_WIDTH * USNAKE_GRID_HEIGHT)
#define USNAKE_STEP_INTERVAL_MS 120U
#define USNAKE_WINDOW_TITLE "[MODERN] Snake"

#define USNAKE_STEP_MOVED 0x01
#define USNAKE_STEP_ATE 0x02
#define USNAKE_STEP_DIED 0x04

typedef enum usnake_direction {
    USNAKE_DIR_RIGHT = 0,
    USNAKE_DIR_DOWN,
    USNAKE_DIR_LEFT,
    USNAKE_DIR_UP
} usnake_direction;

typedef enum usnake_state {
    USNAKE_STATE_READY = 0,
    USNAKE_STATE_RUNNING,
    USNAKE_STATE_PAUSED,
    USNAKE_STATE_GAME_OVER
} usnake_state;

typedef struct usnake_cell {
    int8_t x;
    int8_t y;
} usnake_cell;

typedef struct usnake_game {
    usnake_cell body[USNAKE_MAX_LENGTH];
    int length;
    usnake_direction direction;
    usnake_direction next_direction;
    usnake_cell food;
    usnake_state state;
    int score;
    int steps;
    uint32_t rng;
    uint64_t next_step_ms;
} usnake_game;

void usnake_init(usnake_game *game, uint64_t now_ms);
bool usnake_set_direction(usnake_game *game, usnake_direction direction);
bool usnake_start(usnake_game *game, uint64_t now_ms);
void usnake_toggle_pause(usnake_game *game, uint64_t now_ms);
int usnake_step(usnake_game *game);
int usnake_tick(usnake_game *game, uint64_t now_ms);
bool usnake_steer_to_cell(usnake_game *game, int cell_x, int cell_y);
bool usnake_occupies(const usnake_game *game, int x, int y);
const char *usnake_state_name(usnake_state state);

bool ude_app_open_snake(ude_window_manager *manager);

#endif
