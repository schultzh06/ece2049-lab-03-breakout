// STUB: TODO add two more
#include "levels.h"
const Level LEVELS[] = {
    { .speed_px_s = 90, .hp = {
        {0,1,1,0,0,1,1,0},
        {1,1,2,1,1,2,1,1},
        {1,2,0,2,2,0,2,1},
        {0,1,2,1,1,2,1,0},
        {0,0,1,1,1,1,0,0},
    }},
};
const uint8_t LEVEL_COUNT = sizeof LEVELS / sizeof LEVELS[0];