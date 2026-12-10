#include "render.h"
#include "game.h"
#include "events.h"
#include "game_timer.h"
#include "Adafruit_ST7735_API.h"
#include "Adafruit_ST7735_API.h"
#include "Adafruit_ST77xx_Macros.h"
#include <stdbool.h>
#include <stdint.h>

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

static void draw_screen(const Game *s) {
    Display_fillScreen(ST77XX_BLACK);
    switch (s->state) {
        case STATE_TITLE:
            draw_centered("BREAKOUT!!!!!", 30, 2, ST77XX_WHITE);
            draw_centered("Press green btn!!!?!!?!", 80, 1, ST77XX_WHITE);
            break;
        case STATE_SERVE:
            draw_centered("SERVE", 60, 1, ST77XX_WHITE);
            break;
        default: // TODO: remaining screens
            break;
    }
}

void render_frame(void) {
    if (!timer_frame_due()) return;

    bool redraw = false;
    Event e;
    while (events_pop(&e)) {
        switch (e.type) {
            case EV_STATE_CHANGED: redraw = true; break;
            case EV_BRICK_HIT:     break; // TODO: recolor brick
            case EV_BRICK_BROKEN:  break; // TODO: erase brick, popup
            case EV_PADDLE_HIT:    break; // TODO: flash paddle
        }
    }

    Game s;
    game_snapshot(&s); // after the events, so it's never older than them
    if (redraw) draw_screen(&s);
    // TODO: ball, paddle, HUD
}