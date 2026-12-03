#ifndef SPARKLING_TREE_CLASSIC_PWM_H
#define SPARKLING_TREE_CLASSIC_PWM_H

#include <stdint.h>

#define CLASSIC_LED_COUNT 24U
#define CLASSIC_PWM_HZ 200U
#define CLASSIC_PWM_SLOTS 100U

void classic_pwm_plan(const uint8_t levels[CLASSIC_LED_COUNT],
                      const uint32_t pins[CLASSIC_LED_COUNT],
                      uint32_t slots[CLASSIC_PWM_SLOTS]);

#endif
