#include <assert.h>

#include "classic_pwm.h"
#include "sparkle.h"

static void check_schedule(const uint8_t levels[CLASSIC_LED_COUNT],
                           const uint32_t pins[CLASSIC_LED_COUNT])
{
    uint32_t slots[CLASSIC_PWM_SLOTS];
    unsigned counts[CLASSIC_LED_COUNT] = {0};
    unsigned requested[CLASSIC_LED_COUNT];
    unsigned group_total[2] = {0};

    classic_pwm_plan(levels, pins, slots);
    for (unsigned slot = 0; slot < CLASSIC_PWM_SLOTS; ++slot) {
        uint32_t low_group = slots[slot] & UINT32_C(0x0000fff0);
        uint32_t high_group = slots[slot] & UINT32_C(0x0fff0000);
        assert((slots[slot] & ~(low_group | high_group)) == 0);
        assert((low_group & (low_group - 1U)) == 0);
        assert((high_group & (high_group - 1U)) == 0);
        for (unsigned i = 0; i < CLASSIC_LED_COUNT; ++i) {
            counts[i] += (slots[slot] & pins[i]) != 0;
        }
    }

    for (unsigned i = 0; i < CLASSIC_LED_COUNT; ++i) {
        requested[i] = (levels[i] * CLASSIC_PWM_SLOTS + 254U) / 255U;
        group_total[i / (CLASSIC_LED_COUNT / 2U)] += requested[i];
    }
    for (unsigned i = 0; i < CLASSIC_LED_COUNT; ++i) {
        assert(counts[i] <= requested[i]);
        assert((counts[i] != 0) == (levels[i] != 0));
        if (group_total[i / (CLASSIC_LED_COUNT / 2U)] <= CLASSIC_PWM_SLOTS) {
            assert(counts[i] == requested[i]);
        }
    }
}

int main(void)
{
    uint32_t pins[CLASSIC_LED_COUNT];
    uint8_t levels[CLASSIC_LED_COUNT] = {0};
    for (unsigned i = 0; i < CLASSIC_LED_COUNT; ++i) {
        pins[i] = UINT32_C(1) << (i + 4U);
    }
    check_schedule(levels, pins);
    levels[0] = 77;
    levels[CLASSIC_LED_COUNT - 1U] = 51;
    check_schedule(levels, pins);

    for (unsigned i = 0; i < CLASSIC_LED_COUNT; ++i) {
        levels[i] = UINT8_MAX;
    }
    check_schedule(levels, pins);

    struct sparkle_state state;
    struct tree_rgb frame[TREE_LED_COUNT];
    sparkle_init(&state, 0, 1234);
    for (uint32_t t = 0; t < 10000U; t += TREE_FRAME_MS) {
        sparkle_render(&state, t, frame);
        assert(frame[TREE_STAR_INDEX].r > 0);
        assert(frame[TREE_STAR_INDEX].r == frame[TREE_STAR_INDEX].g);
        assert(frame[TREE_STAR_INDEX].r == frame[TREE_STAR_INDEX].b);
        for (unsigned i = 0, n = 0; i < TREE_LED_COUNT; ++i) {
            if (i != TREE_STAR_INDEX) {
                assert(frame[i].g == 0 && frame[i].b == 0);
                assert((frame[i].r == 0) == (TREE_STAR_TEST != 0));
                levels[n++] = frame[i].r;
            }
        }
        check_schedule(levels, pins);
    }
}
