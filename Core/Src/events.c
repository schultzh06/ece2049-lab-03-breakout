/**
 * @file events.c
 * @author Hayden Schultz
 * @brief Implements a FIFO queue of size QUEUE_LEN for game events to be drawn.
 * @date 2026-12-09
 */

#include "events.h"

#define QUEUE_LEN 32U

static volatile Event queue[QUEUE_LEN];
static volatile uint8_t head = 0, tail = 0;

void events_push(Event e) {
    uint8_t next = (head + 1U) % QUEUE_LEN;
    if (next == tail) return; // If full, drop event
    queue[head] = e;
    head = next;
}

bool events_pop(Event *out) {
    if (tail == head) return false;
    *out = queue[tail];
    tail = (tail + 1U) % QUEUE_LEN;
    return true;
}