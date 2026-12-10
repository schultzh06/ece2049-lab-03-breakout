#include "render.h"
#include "game.h"
#include "events.h"
#include "game_timer.h"
#include "Adafruit_ST7735_API.h"
#include "Adafruit_ST7735_API.h"
#include "Adafruit_ST77xx_Macros.h"
#include "stm32h5xx_nucleo.h"
#include "pot.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static void draw_centered(const char *str, int16_t y, uint8_t size, uint16_t color) {
    int16_t x1, y1;
    uint16_t w, h;
    Display_setTextWrap(false);
    Display_setTextSize(size, size);
    Display_getTextBounds(str, 0, y, &x1, &y1, &w, &h);
    Display_setTextColor(color);
    Display_setCursor((Display_width() - (int16_t)w) / 2 - x1, y);
    Display_print(str);
}

static int16_t old_bx = -1, old_by, old_px = -1; // -1 means not drawn yet

static void draw_brick(uint8_t row, uint8_t col, uint8_t hp) {
    static const uint16_t COLORS[] = {ST77XX_BLACK, ST77XX_CYAN, ST77XX_ORANGE, ST77XX_MAGENTA};
    Display_fillRect(col * BRICK_W, BRICK_TOP + row * BRICK_H, BRICK_W, BRICK_H, COLORS[hp]);
}

static void draw_moving(const Game *s) {
    int16_t bx = s->ball_x / MPX, by = s->ball_y / MPX, px = s->paddle_x;

    if (px != old_px) {
        if (old_px >= 0) Display_fillRect(old_px, PADDLE_Y, PADDLE_W, PADDLE_H, ST77XX_BLACK);
        old_px = px;
    }
    if (bx != old_bx || by != old_by) {
        if (old_bx >= 0) Display_fillRect(old_bx, old_by, BALL_SIZE, BALL_SIZE, ST77XX_BLACK);
        old_bx = bx;
        old_by = by;
    }
    Display_fillRect(old_px, PADDLE_Y, PADDLE_W, PADDLE_H, ST77XX_WHITE);
    Display_fillRect(bx, by, BALL_SIZE, BALL_SIZE, ST77XX_WHITE);
}

/** Only for full screen redraws, things that change slowly like bricks */
static void draw_screen(const Game *s) {
    Display_fillScreen(ST77XX_BLACK);
    switch (s->state) {
        case STATE_TITLE:
            draw_centered("BREAKOUT!!!!!", 30, 2, ST77XX_WHITE);
            draw_centered("Press green btn!!!?!!?!", 80, 1, ST77XX_WHITE);
            break;
        case STATE_SERVE:
            old_bx = old_px = -1; // Screen is cleared so not drawn yet
            for (uint8_t r = 0; r < BRICK_ROWS; r++)
                for (uint8_t c = 0; c < BRICK_COLS; c++)
                    if (s->bricks[r][c]) draw_brick(r, c, s->bricks[r][c]);
            break;
        default: // TODO: remaining screens
            break;
    }
}

/** Draws every frame, for things that change constantly like ball or paddle */
void render_frame(void) {
    if (!timer_frame_due()) return;

    static uint8_t n = 0;
    if (++n % 15 == 0) printf("pot %u\r\n", pot_raw());

    bool redraw = false;
    Event e;
    while (events_pop(&e)) {
        switch (e.type) {
            case EV_STATE_CHANGED: redraw = true; break;
            case EV_BRICK_HIT: draw_brick(e.row, e.col, e.value); break;
            case EV_BRICK_BROKEN: draw_brick(e.row, e.col, 0); break;
            case EV_PADDLE_HIT: printf("angle %d\r\n", (int)(int16_t)e.value); break;
        }
    }

    Game s;
    game_snapshot(&s); // after the events, so it's never older than them
    if (redraw && s.state != STATE_PLAY) draw_screen(&s);
    if (s.state == STATE_SERVE || s.state == STATE_PLAY) draw_moving(&s);
}