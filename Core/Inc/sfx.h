/**
 * @file sfx.h
 * @author Hayden Schultz (you@domain.com)
 * @brief Functions for sfx playback for the game.
 * @date 2026-12-09
 */

 #ifndef SFX_H
 #define SFX_H

 #include <stdint.h>

 void sfx_play(uint16_t freq_hz, uint16_t ms); // returns immediately
 void sfx_tick(void); // ISR only, every 1 ms

 #endif