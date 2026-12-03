#include "classic_pwm.h"

#include <string.h>

#define GROUP_SIZE (CLASSIC_LED_COUNT / 2U)

void classic_pwm_plan(const uint8_t levels[CLASSIC_LED_COUNT],
                      const uint32_t pins[CLASSIC_LED_COUNT],
                      uint32_t slots[CLASSIC_PWM_SLOTS])
{
    memset(slots, 0, sizeof(*slots) * CLASSIC_PWM_SLOTS);

    for (unsigned group = 0; group < CLASSIC_LED_COUNT; group += GROUP_SIZE) {
        unsigned lit = 0;
        unsigned total_extra = 0;
        unsigned requested[GROUP_SIZE];

        for (unsigned i = 0; i < GROUP_SIZE; ++i) {
            requested[i] = (levels[group + i] * CLASSIC_PWM_SLOTS + 254U) / 255U;
            if (requested[i] > 0) {
                ++lit;
                total_extra += requested[i] - 1U;
            }
        }

        unsigned remaining = CLASSIC_PWM_SLOTS - lit;
        unsigned slot = 0;
        for (unsigned i = 0; i < GROUP_SIZE; ++i) {
            unsigned width = requested[i];
            if (width > 0 && total_extra > remaining) {
                /* Keep one slot per visible LED and scale only the extra brightness. */
                width = 1U + (width - 1U) * remaining / total_extra;
            }
            for (unsigned end = slot + width; slot < end; ++slot) {
                slots[slot] |= pins[group + i];
            }
        }
    }
}
