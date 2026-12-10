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

void game_init(void) {
    g = (Game){ .lives = MAX_LIVES };
    lives_show(g.lives);
    set_state(STATE_TITLE);
}

void game_tick(void) {
    bool pressed = buttons_take_presses() & 1U;
    g.state_ms++;
    //g.paddle_x = pot_position(SCREEN_W - PADDLE_W);
    // TEMP: autopilot until pot.c works, the paddle sweeps hit point to show angle control
    if (g.state == STATE_PLAY) {
        int32_t x = g.ball_x / MPX - (int32_t)(g.state_ms / 1000 % 26);
        if (x < 0) x = 0;
        if (x > SCREEN_W - PADDLE_W) x = SCREEN_W - PADDLE_W;
        g.paddle_x = x;
    }

    switch (g.state) {
        case STATE_TITLE:
            if (pressed) { load_level(0); set_state(STATE_SERVE); }
            break;
        case STATE_SERVE:
            physics_hold_ball(&g);
            if (pressed) {
                physics_launch(&g, LEVELS[g.level].speed_px_s);
                set_state(STATE_PLAY);
            }
            break;
        case STATE_PLAY: {
            PhysicsResult r = physics_step(&g);
            if (r == PHYS_BALL_LOST) {
                set_state(STATE_SERVE); // TODO: lose a life
            } else if (r == PHYS_LEVEL_CLEARED) {
                load_level(g.level);    // TODO: next level
                set_state(STATE_SERVE);
            }
            break;
        }
        default: // TODO: other states
            break;
    }
}

/** USE THIS TO TAKE SNAPSHOT OF GAME STATE; critical section avoids race conditions */

void game_snapshot(Game *out) {
    NVIC_DisableIRQ(TIM2_IRQn);
    *out = g;
    NVIC_EnableIRQ(TIM2_IRQn);
}