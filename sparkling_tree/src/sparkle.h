#ifndef SPARKLING_TREE_SPARKLE_H
#define SPARKLING_TREE_SPARKLE_H

#include <stdbool.h>
#include <stdint.h>

/* Effect settings. RGB values and percentages describe LED drive, not lux. */
#define TREE_LED_COUNT 25U
#define TREE_STAR_INDEX 3U
#define TREE_FRAME_MS 20U
#define TREE_BRIGHTNESS_PERCENT 30U
#define TREE_ATTACK_MS 40U
#define TREE_FADE_MIN_MS 180U
#define TREE_FADE_MAX_MS 420U
#define TREE_PAUSE_MIN_MS 700U
#define TREE_PAUSE_MAX_MS 2200U

/* Set to 1 to illuminate only the star and verify its physical index. */
#ifndef TREE_STAR_TEST
#define TREE_STAR_TEST 0
#endif

#if TREE_STAR_INDEX >= TREE_LED_COUNT
#error "TREE_STAR_INDEX must be within the LED chain"
#endif
#if TREE_BRIGHTNESS_PERCENT > 100U || TREE_FRAME_MS == 0U || TREE_ATTACK_MS == 0U
#error "Invalid brightness, frame period, or attack duration"
#endif
#if TREE_FADE_MIN_MS == 0U || TREE_FADE_MAX_MS < TREE_FADE_MIN_MS
#error "Invalid fade interval"
#endif
#if TREE_PAUSE_MAX_MS < TREE_PAUSE_MIN_MS
#error "Invalid pause interval"
#endif

struct tree_rgb {
	uint8_t r, g, b;
};

struct sparkle_pixel {
	uint32_t phase_start_ms;
	uint32_t pause_ms;
	uint32_t fade_ms;
	struct tree_rgb color;
	bool active;
};

struct sparkle_state {
	uint32_t rng;
	struct sparkle_pixel pixels[TREE_LED_COUNT];
};

void sparkle_init(struct sparkle_state *state, uint32_t now_ms, uint32_t seed);
void sparkle_render(struct sparkle_state *state, uint32_t now_ms,
		    struct tree_rgb frame[TREE_LED_COUNT]);

#endif
