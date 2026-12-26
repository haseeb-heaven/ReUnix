/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include <string.h>

#include "ude/USnake.h"
#include "ude/ude_fb.h"
#include "ude/ude_theme.h"
#include "ude/ude_wm.h"

#include "test_harness.h"

static void test_snake_init_and_food(void)
{
    usnake_game game;

    usnake_init(&game, 1000);
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_READY, game.state);
    UDE_CHECK_EQUAL_INT(3, game.length);
    UDE_CHECK_EQUAL_INT(0, game.score);
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_RIGHT, game.direction);
    UDE_CHECK_EQUAL_INT(USNAKE_GRID_WIDTH / 2, game.body[0].x);
    UDE_CHECK_EQUAL_INT(USNAKE_GRID_HEIGHT / 2, game.body[0].y);
    UDE_CHECK(game.food.x >= 0 && game.food.x < USNAKE_GRID_WIDTH);
    UDE_CHECK(game.food.y >= 0 && game.food.y < USNAKE_GRID_HEIGHT);
    UDE_CHECK(!usnake_occupies(&game, game.food.x, game.food.y));
    UDE_CHECK(usnake_occupies(&game, game.body[0].x, game.body[0].y));
    UDE_CHECK(strcmp(usnake_state_name(USNAKE_STATE_READY), "Ready") == 0);
    UDE_CHECK(strcmp(usnake_state_name(USNAKE_STATE_GAME_OVER), "Game Over") == 0);
}

static void test_snake_tick_and_movement(void)
{
    usnake_game game;
    int start_x;
    int events;

    usnake_init(&game, 1000);
    start_x = game.body[0].x;
    UDE_CHECK(!usnake_tick(&game, 2000)); /* not running yet */
    UDE_CHECK(usnake_start(&game, 1000));
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_RUNNING, game.state);
    UDE_CHECK_EQUAL_INT(0, usnake_tick(&game, 1050));
    UDE_CHECK_EQUAL_INT(start_x, game.body[0].x);

    events = usnake_tick(&game, 1120);
    UDE_CHECK((events & USNAKE_STEP_MOVED) != 0);
    UDE_CHECK((events & USNAKE_STEP_ATE) == 0);
    UDE_CHECK_EQUAL_INT(start_x + 1, game.body[0].x);
    UDE_CHECK_EQUAL_INT(3, game.length);

    /* Food sits four cells ahead: the fourth step scores and grows. */
    for (int index = 0; index < 3; index++) {
        events = usnake_tick(&game, (uint64_t)(1240 + index * USNAKE_STEP_INTERVAL_MS));
        if (index == 2) {
            UDE_CHECK((events & USNAKE_STEP_ATE) != 0);
        }
    }
    UDE_CHECK_EQUAL_INT(1, game.score);
    UDE_CHECK_EQUAL_INT(4, game.length);
    UDE_CHECK(!usnake_occupies(&game, game.food.x, game.food.y));
}

static void test_snake_direction_rules(void)
{
    usnake_game game;

    usnake_init(&game, 0);
    UDE_CHECK(!usnake_set_direction(&game, USNAKE_DIR_LEFT));
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_RIGHT, game.next_direction);
    UDE_CHECK(usnake_set_direction(&game, USNAKE_DIR_UP));
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_UP, game.next_direction);
    UDE_CHECK(usnake_start(&game, 0));
    UDE_CHECK(usnake_tick(&game, USNAKE_STEP_INTERVAL_MS) != 0);
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_UP, game.direction);
    UDE_CHECK(usnake_set_direction(&game, USNAKE_DIR_LEFT));
    UDE_CHECK(!usnake_set_direction(&game, USNAKE_DIR_DOWN));
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_LEFT, game.next_direction);
}

static void test_snake_wall_collision(void)
{
    usnake_game game;
    int events = 0;

    usnake_init(&game, 0);
    UDE_CHECK(usnake_start(&game, 0));
    for (int step = 0; step < USNAKE_GRID_WIDTH; step++) {
        events = usnake_step(&game);
        if ((events & USNAKE_STEP_DIED) != 0) {
            break;
        }
    }
    UDE_CHECK((events & USNAKE_STEP_DIED) != 0);
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_GAME_OVER, game.state);
    UDE_CHECK(!usnake_set_direction(&game, USNAKE_DIR_UP));
    UDE_CHECK_EQUAL_INT(0, usnake_step(&game));
}

static void test_snake_self_collision(void)
{
    usnake_game game;
    int events;

    usnake_init(&game, 0);
    UDE_CHECK(usnake_start(&game, 0));
    game.length = 5;
    game.body[0].x = 5;
    game.body[0].y = 5;
    game.body[1].x = 4;
    game.body[1].y = 5;
    game.body[2].x = 4;
    game.body[2].y = 6;
    game.body[3].x = 5;
    game.body[3].y = 6;
    game.body[4].x = 6;
    game.body[4].y = 6;
    game.direction = USNAKE_DIR_LEFT;
    game.next_direction = USNAKE_DIR_LEFT;
    game.food.x = 20;
    game.food.y = 10;
    events = usnake_step(&game);
    UDE_CHECK((events & USNAKE_STEP_DIED) != 0);
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_GAME_OVER, game.state);
}

static void test_snake_pause_and_steer(void)
{
    usnake_game game;
    int head_x;
    int head_y;

    usnake_init(&game, 1000);
    usnake_toggle_pause(&game, 1000);
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_RUNNING, game.state);
    usnake_toggle_pause(&game, 1000);
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_PAUSED, game.state);
    head_x = game.body[0].x;
    head_y = game.body[0].y;
    UDE_CHECK_EQUAL_INT(0, usnake_tick(&game, 5000));
    UDE_CHECK_EQUAL_INT(head_x, game.body[0].x);
    UDE_CHECK_EQUAL_INT(head_y, game.body[0].y);
    usnake_toggle_pause(&game, 5000);
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_RUNNING, game.state);
    UDE_CHECK(usnake_tick(&game, 5000 + USNAKE_STEP_INTERVAL_MS) != 0);

    usnake_init(&game, 0);
    UDE_CHECK(!usnake_steer_to_cell(&game, game.body[0].x, game.body[0].y));
    UDE_CHECK(usnake_steer_to_cell(&game, game.body[0].x, game.body[0].y + 5));
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_DOWN, game.next_direction);
    UDE_CHECK(usnake_steer_to_cell(&game, game.body[0].x + 6, game.body[0].y + 1));
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_RIGHT, game.next_direction);
    usnake_init(&game, 0);
    UDE_CHECK(usnake_start(&game, 0));
    UDE_CHECK(usnake_set_direction(&game, USNAKE_DIR_UP));
    UDE_CHECK(usnake_step(&game) != 0);
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_UP, game.direction);
    UDE_CHECK(usnake_steer_to_cell(&game, 2, game.body[0].y));
    UDE_CHECK_EQUAL_INT(USNAKE_DIR_LEFT, game.next_direction);
}

static void test_snake_window(void)
{
    ude_framebuffer framebuffer;
    ude_window_manager manager;
    ude_window *window;
    usnake_game *game;
    ude_rect area;
    ude_rect pause_button;
    uint64_t next;
    ude_event event;

    UDE_CHECK(ude_fb_create(&framebuffer, 800, 600, UDE_PIXEL_FORMAT_RGB888));
    ude_wm_init(&manager, ude_rect_make(0, 0, 800, 600), ude_theme_dark());
    UDE_CHECK(ude_app_open_snake(&manager));
    window = ude_wm_window_by_title(&manager, USNAKE_WINDOW_TITLE);
    UDE_CHECK(window != NULL);
    UDE_CHECK(window != NULL && window->draw != NULL);
    UDE_CHECK(window != NULL && window->handle_event != NULL);
    UDE_CHECK(window != NULL && window->tick != NULL);
    UDE_CHECK(window != NULL && window->close != NULL);
    game = window != NULL ? (usnake_game *)window->application_context : NULL;
    UDE_CHECK(game != NULL);
    if (window == NULL || game == NULL) {
        ude_fb_destroy(&framebuffer);
        return;
    }

    area = ude_wm_window_content_area(window);
    window->draw(window, &framebuffer, area, window->application_context);
    UDE_CHECK(ude_fb_checksum(&framebuffer) != 0);

    event = ude_event_make_key(UDE_EVENT_KEY_DOWN, UDE_KEY_RIGHT, '\0', 0);
    UDE_CHECK(window->handle_event(window, &event, window->application_context));
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_RUNNING, game->state);

    next = game->next_step_ms;
    UDE_CHECK(window->tick(window, next, game));
    UDE_CHECK(window->tick(window, next + USNAKE_STEP_INTERVAL_MS, game));
    UDE_CHECK(window->tick(window, next + 2U * USNAKE_STEP_INTERVAL_MS, game));
    UDE_CHECK(window->tick(window, next + 3U * USNAKE_STEP_INTERVAL_MS, game));
    UDE_CHECK_EQUAL_INT(1, game->score);

    pause_button.width = 76;
    pause_button.height = 22;
    pause_button.x = area.x + area.width - 10 - 48 - 6 - 76 - 6 - 76;
    pause_button.y = area.y + 8;
    event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, pause_button.x + 8, pause_button.y + 8,
                                 UDE_MOUSE_BUTTON_LEFT);
    UDE_CHECK(window->handle_event(window, &event, window->application_context));
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_PAUSED, game->state);

    event = ude_event_make_mouse(UDE_EVENT_MOUSE_DOWN, pause_button.x + 8, pause_button.y + 8,
                                 UDE_MOUSE_BUTTON_LEFT);
    UDE_CHECK(window->handle_event(window, &event, window->application_context));
    UDE_CHECK_EQUAL_INT(USNAKE_STATE_RUNNING, game->state);

    event = ude_event_make_key(UDE_EVENT_KEY_DOWN, 0, 'q', 0);
    UDE_CHECK(window->handle_event(window, &event, window->application_context));
    UDE_CHECK(ude_wm_window_by_title(&manager, USNAKE_WINDOW_TITLE) == NULL);
    ude_fb_destroy(&framebuffer);
}

void ude_test_snake(void)
{
    test_snake_init_and_food();
    test_snake_tick_and_movement();
    test_snake_direction_rules();
    test_snake_wall_collision();
    test_snake_self_collision();
    test_snake_pause_and_steer();
    test_snake_window();
}
