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

/** Level, score and time. Only redraws when something changed. */
static void draw_hud(const Game *s, bool force) {
    static uint32_t old_score, old_sec;
    uint32_t sec = s->level_ms / 1000; // ms -> s
    if (!force && s->score == old_score && sec == old_sec) return;
    old_score = s->score;
    old_sec = sec;

    char buf[32];
    if (s->state == STATE_PAUSED)
        snprintf(buf, sizeof buf, "Lv%u  %05lu  PAUSED", s->level + 1, (unsigned long)s->score);
    else
        snprintf(buf, sizeof buf, "Lv%u  %05lu  %02lu:%02lu ", s->level + 1, (unsigned long)s->score,
                 (unsigned long)(sec / 60), (unsigned long)(sec % 60));

    Display_setTextWrap(false);
    Display_setTextSize(1, 1);
    Display_setTextColorWithBg(ST77XX_WHITE, ST77XX_BLACK);
    Display_setCursor(2, 1);
    Display_print(buf);
}

static void draw_end(const Game *s, const char *msg, uint16_t color) {
    char buf[24];
    snprintf(buf, sizeof buf, "Score: %lu", (unsigned long)s->score);
    draw_centered(msg, 30, 2, color);
    draw_centered(buf, 70, 1, ST77XX_WHITE);
    draw_centered("Press green", 95, 1, ST77XX_WHITE);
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
        case STATE_GAME_OVER: draw_end(s, "GAME OVER", ST77XX_RED); break;
        case STATE_WIN:       draw_end(s, "YOU WIN!", ST77XX_GREEN); break;
        default: break;
    }
}

/** Draws every frame, for things that change constantly like ball or paddle */
void render_frame(void) {
    if (!timer_frame_due()) return;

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
    
    // PLAY and PAUSED keep the field that SERVE drew
    bool field = s.state == STATE_SERVE || s.state == STATE_PLAY || s.state == STATE_PAUSED;
    if (redraw && s.state != STATE_PLAY && s.state != STATE_PAUSED) draw_screen(&s);
    if (field) {
        draw_moving(&s);
        draw_hud(&s, redraw);
    }
}