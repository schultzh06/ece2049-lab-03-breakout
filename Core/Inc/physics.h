/**
 * @file physics.h
 * @author Hayden Schultz
 * @brief Defines physics macros, data structures, and functions for game physics.
 * @date 2026-12-09
 * 
 * Speed in this game is calculated by millipixel, so the ball's position is tracked more
 * accurately than the large step size of actual pixels (SCREEN_W * SCREEN_H)
 */

#ifndef PHYSICS_H
#define PHYSICS_H

#include "game.h"

typedef enum { PHYS_NONE, PHYS_BALL_LOST, PHYS_LEVEL_CLEARED } PhysicsResult;

void physics_hold_ball(Game *g); // rest ball on paddle
void physics_launch(Game *g, uint16_t speed_px_s);
PhysicsResult physics_step(Game *g); // advance a ms

#endif