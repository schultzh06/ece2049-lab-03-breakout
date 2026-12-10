/**
 * @file levels.h
 * @author Hayden Schultz
 * @brief Defines data structures and functions for the game's progressing level system.
 * @date 2026-12-09
 */

#ifndef LEVELS_H
#define LEVELS_H

#include "game.h"
#include <stdint.h>

typedef struct {
    uint8_t hp[BRICK_ROWS][BRICK_COLS]; // 0 = empty, 1-3 = hits to break
    uint16_t speed_px_s;
} Level;

extern const Level LEVELS[];
extern const uint8_t LEVEL_COUNT;

#endif