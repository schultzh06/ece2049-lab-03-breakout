#include "game.h"
#include "board_io.h"
#include "events.h"
#include "physics.h"
#include "pot.h"
#include "stm32h5xx.h"

static Game g; // owned by the TIM2 ISR once the timer starts

static void set_state(GameState next) {
    g.state = next;
    g.state_ms = 0;
    events_push((Event){ .type = EV_STATE_CHANGED, .value = next });
}

void game_init(void) {
    g = (Game){ .lives = MAX_LIVES };
    lives_show(g.lives);
    set_state(STATE_TITLE);
}

void game_tick(void) {
    bool pressed = buttons_take_presses() & 1U;
    g.state_ms++;
    g.paddle_x = pot_position(SCREEN_W - PADDLE_W);

    switch (g.state) {
        case STATE_TITLE:
            if (pressed) set_state(STATE_SERVE);
            break;
        case STATE_SERVE:
            physics_hold_ball(&g);
            if (pressed) set_state (STATE_TITLE); // TEMP TODO: will launch ball
            break;
        default: // TODO: other states :)
            break;
    }
}

/** USE THIS TO TAKE SNAPSHOT OF GAME STATE; critical section avoids race conditions */

void game_snapshot(Game *out) {
    NVIC_DisableIRQ(TIM2_IRQn);
    *out = g;
    NVIC_EnableIRQ(TIM2_IRQn);
}