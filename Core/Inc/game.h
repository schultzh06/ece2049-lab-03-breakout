/**
 * @file game.h
 * @author Hayden Schultz
 * @brief Describes macros, structures, and functions for breakout type game logic.
 * @date 2026-12-09
 */

#ifndef GAME_H
#define GAME_H

#include <stdint.h>

#define SCREEN_W 160
#define SCREEN_H 128
#define HUD_H 10

#define BRICK_ROWS 5
#define BRICK_COLS 8
#define BRICK_W 20
#define BRICK_H 6
#define BRICK_TOP 16

#define PADDLE_W 28
#define PADDLE_H 3
#define PADDLE_Y 120
#define BALL_SIZE 3
#define MAX_LIVES 3

#define MPX 1000 // milli-pixels per pixel

typedef enum {
    STATE_TITLE, STATE_SERVE, STATE_PLAY, STATE_PAUSED,
    STATE_LIFE_LOST, STATE_LEVEL_CLEAR, STATE_GAME_OVER
} GameState;

typedef struct {
    GameState state;
    uint32_t state_ms; // time spent in this state
    int32_t ball_x, ball_y; // top-left corner, milli-pixels
    int32_t vx, vy; // px/s = milli-pixels per ms
    int16_t paddle_x; // left edge, px
    uint8_t bricks[BRICK_ROWS][BRICK_COLS]; // hits left, 0 = empty
    uint8_t bricks_left, lives, level;
    uint32_t score, level_ms;
} Game;

void game_init(void); // call before timer_init()
void game_tick(void); // ISR only, every 1 ms
void game_snapshot(Game *out); // main loop only, safe copy

#endif