/**
 * @file events.h
 * @author Hayden Schultz
 * @brief Defines macros, structures, and functions for events.
 * @date 2026-12-09
 * 
 * Events are separate as they are pushed by the ISR, when the event criteria is met,
 * but are popped and executed by the main loop as they pertain to the game's display.
 */

#ifndef EVENTS_H
#define EVENTS_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    EV_STATE_CHANGED, // value = new GameState
    EV_BRICK_HIT, // row, col, value = hits left
    EV_BRICK_BROKEN, // row, col, value = points
    EV_PADDLE_HIT
} EventType;

typedef struct {
    EventType type;
    uint8_t row, col;
    uint16_t value;
} Event;

void events_push(Event e); // ISR only
bool events_pop(Event *out); // main loop only

#endif