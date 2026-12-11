#include "game.h"
#include "board_io.h"
#include "events.h"
#include "physics.h"
#include "pot.h"
#include "stm32h5xx.h"
#include "levels.h"

static Game g; // owned by the TIM2 ISR once the timer starts

static void set_state(GameState next) {
    g.state = next;
    g.state_ms = 0;
    events_push((Event){ .type = EV_STATE_CHANGED, .value = next });
}

static void load_level(uint8_t n) {
    g.level = n;
    g.level_ms = 0;
    g.bricks_left = 0;
    for (uint8_t r = 0; r < BRICK_ROWS; r++) {
        for (uint8_t c = 0; c < BRICK_COLS; c++) {
            g.bricks[r][c] = LEVELS[n].hp[r][c];
            if (g.bricks[r][c]) g.bricks_left++;
        }
    }
}

static void set_lives(uint8_t n) {
    g.lives = n;
    lives_show(n);
}

static void start_game(void) {
    g.score = 0;
    set_lives(MAX_LIVES);
    load_level(0);
    set_state(STATE_SERVE);
}

static void ball_lost(void) {
    set_lives(g.lives - 1);
    set_state(g.lives > 0 ? STATE_SERVE : STATE_GAME_OVER);
}

static void level_cleared(void) {
    if (g.lives < MAX_LIVES) set_lives(g.lives + 1);
    if (g.level + 1 < LEVEL_COUNT) {
        load_level(g.level + 1);
        set_state(STATE_SERVE);
    } else {
        set_state(STATE_WIN);
    }
}

void game_init(void) {
    g = (Game){ .lives = MAX_LIVES };
    lives_show(g.lives);
    set_state(STATE_TITLE);
}

void game_tick(void) {
    uint8_t presses = buttons_take_presses();
    bool pressed = presses & 1U; // green: start, launch, pause
    bool skip = presses & 2U; // red: demo shortcut, clears the level

    g.state_ms++;
    if (g.state != STATE_PAUSED) g.paddle_x = pot_position(SCREEN_W - PADDLE_W);

    switch (g.state) {
        case STATE_TITLE:
            if (pressed) start_game();
            break;
        case STATE_SERVE:
            physics_hold_ball(&g);
            if (pressed) {
                physics_launch(&g, LEVELS[g.level].speed_px_s);
                set_state(STATE_PLAY);
            }
            break;
        case STATE_PLAY: {
            if (pressed) { set_state(STATE_PAUSED); break; }
            if (skip) { level_cleared(); break; }

            g.level_ms++;
            PhysicsResult r = physics_step(&g);
            if (r == PHYS_BALL_LOST) ball_lost();
            else if (r == PHYS_LEVEL_CLEARED) level_cleared();
            break;
        }
        case STATE_PAUSED:
            if (pressed) set_state(STATE_PLAY);
            break;
        case STATE_GAME_OVER:
        case STATE_WIN:
            if (pressed) set_state(STATE_TITLE);
            break;
    }
}

/** USE THIS TO TAKE SNAPSHOT OF GAME STATE; critical section avoids race conditions */

void game_snapshot(Game *out) {
    NVIC_DisableIRQ(TIM2_IRQn);
    *out = g;
    NVIC_EnableIRQ(TIM2_IRQn);
}