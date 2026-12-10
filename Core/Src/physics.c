/**
 * @file physics.c
 * @author Hayden Schultz
 * @brief Ball movement, collisions, and paddle angle control.
 * @date 2026-12-09
 */

#include "physics.h"
#include "events.h"
#include "game.h"
#include "levels.h"
#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#define BALL_MPX (BALL_SIZE * MPX)

// Angles are in degrees from vertical
#define MAX_ANGLE 60
#define LAUNCH_ANGLE 20
#define DEG_TO_RAD (3.14159265f / 180.0f)

static const uint8_t POINTS[] = {0, 10, 20, 50}; // By the brick's starting hp

static int32_t speed = 0; // px/s

/** Send the ball up at deg from vertical. Negative = left. */
static void send_up(Game *g, int32_t deg) {
    float rad = deg * DEG_TO_RAD;
    g->vx = (int32_t)(speed * sinf(rad));
    g->vy = (int32_t)(-speed * cosf(rad));
}

/** Damage the brick covering this point, if it exists */
static bool hit_brick_at(Game *g, int32_t x, int32_t y) {
    int32_t px = x / MPX, py = y / MPX;
    if (px < 0 || py < BRICK_TOP) return false;

    int32_t col = px / BRICK_W, row = (py - BRICK_TOP) / BRICK_H;
    if (col >= BRICK_COLS || row >= BRICK_ROWS) return false;
    if (g->bricks[row][col] == 0) return false;

    uint8_t left = --g->bricks[row][col];
    Event e = { .type = EV_BRICK_HIT, .row = row, .col = col, .value = left };
    if (left == 0) {
        e.type = EV_BRICK_BROKEN;
        e.value = POINTS[LEVELS[g->level].hp[row][col]];
        g->score += e.value;
        g->bricks_left--;
    }
    events_push(e);
    return true;
}

/** Check the ball's 4 corners, stopping at the first brick hit */
static bool hit_brick(Game *g) {
    int32_t x0 = g->ball_x, x1 = x0 + BALL_MPX - 1;
    int32_t y0 = g->ball_y, y1 = y0 + BALL_MPX - 1;
    return hit_brick_at(g, x0, y0) || hit_brick_at(g, x1, y0)
        || hit_brick_at(g, x0, y1) || hit_brick_at(g, x1, y1);
}

// X and Y move separately, so we know which side of the brick was hit for calculations

static void move_x(Game *g) {
    const int32_t max_x = SCREEN_W * MPX - BALL_MPX;
    int32_t old = g->ball_x;

    g->ball_x += g->vx; // px/s * 1ms = millipixels
    if (g->ball_x < 0) { g->ball_x = 0; g->vx = -g->vx; }
    else if (g->ball_x > max_x) { g->ball_x = max_x; g->vx = -g->vx; }

    if (hit_brick(g)) { g->ball_x = old; g->vx = -g->vx; }
}

static void move_y(Game *g) {
    int32_t old = g->ball_y;

    g->ball_y += g->vy;
    if (g->ball_y < HUD_H * MPX) { g->ball_y = HUD_H * MPX; g->vy = -g->vy; }

    if (hit_brick(g)) { g->ball_y = old; g->vy = -g->vy; }
}

/** Angle control: the exit angle depends on where the ball hits the paddle. */
static void bounce_paddle(Game *g) {
    const int32_t top = PADDLE_Y * MPX;
    int32_t paddle_l = g->paddle_x * MPX;
    int32_t bottom = g->ball_y + BALL_MPX;

    if (g->vy <= 0) return; // already moving up
    if (bottom < top || bottom > top + PADDLE_H * MPX) return;
    if (g->ball_x + BALL_MPX <= paddle_l || g->ball_x >= paddle_l + PADDLE_W * MPX) return;

    // Ball center relative to paddle center
    int32_t offset = (g->ball_x + BALL_MPX / 2) - (paddle_l + PADDLE_W * MPX / 2);

    // Scale the offset to an angle, center = 0, paddle edge = MAX_ANGLE
    int32_t deg = offset * MAX_ANGLE / (PADDLE_W * MPX / 2);
    if (deg > MAX_ANGLE) deg = MAX_ANGLE;
    if (deg < -MAX_ANGLE) deg = -MAX_ANGLE;

    g->ball_y = top - BALL_MPX;
    send_up(g, deg);
    events_push((Event){ .type = EV_PADDLE_HIT, .value = (uint16_t)deg });
}

void physics_hold_ball(Game *g) {
    g->ball_x = g->paddle_x * MPX + (PADDLE_W * MPX - BALL_MPX) / 2;
    g->ball_y = PADDLE_Y * MPX - BALL_MPX;
    g->vx = 0;
    g->vy = 0;
}

void physics_launch(Game *g, uint16_t speed_px_s) {
    speed = speed_px_s;
    // The low bit of the timer is effectively a random left/right
    send_up(g, (g->state_ms & 1U) ? -LAUNCH_ANGLE : LAUNCH_ANGLE);
}

PhysicsResult physics_step(Game *g) {
    move_x(g);
    move_y(g);
    bounce_paddle(g);

    if (g->bricks_left == 0) return PHYS_LEVEL_CLEARED;
    if (g->ball_y >= SCREEN_H * MPX) return PHYS_BALL_LOST;
    return PHYS_NONE;
}
