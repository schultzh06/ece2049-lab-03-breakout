/**
 * @file pot.h
 * @author Hayden Schultz (you@domain.com)
 * @brief 
 * @date 2026-12-09
 */

#ifndef POT_H
#define POT_H

#include <stdint.h>

void pot_init(void);
void pot_sample(void); // ISR only, NO BLOCKING
int16_t pot_position(int16_t max); // filtered position, 0..max
int16_t pot_raw(void);

#endif