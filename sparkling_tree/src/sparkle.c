#include "sparkle.h"

#include <stddef.h>
#include <string.h>

#ifdef TREE_CLASSIC
static const struct tree_rgb gold = {255, 255, 255};
static const struct tree_rgb background = {3, 0, 0};
static const struct tree_rgb palette[] = {{255, 0, 0}};
#else
static const struct tree_rgb gold = {255, 132, 0};
static const struct tree_rgb background = {0, 8, 0};
static const struct tree_rgb palette[] = {
	{255, 25, 4},    /* red */
	{30, 95, 255},   /* blue */
	{45, 255, 85},   /* green */
	{255, 220, 160}, /* warm white */
	{200, 45, 255},  /* violet */
	{255, 145, 8},   /* amber */
};

#endif

/* Visual pseudo-randomness only; no entropy driver or cryptographic use. */
static uint32_t random_u32(struct sparkle_state *state)
{
	uint32_t x = state->rng;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	state->rng = x;
	return x;
}

static uint32_t random_range(struct sparkle_state *state, uint32_t low, uint32_t high)
{
	return low + random_u32(state) % (high - low + 1U);
}

static uint8_t dim(uint32_t channel)
{
	return (uint8_t)((channel * TREE_BRIGHTNESS_PERCENT + 50U) / 100U);
}

static uint8_t mix(uint8_t base, uint8_t peak, uint32_t level)
{
	return dim(((uint32_t)base * (255U - level) +
		    (uint32_t)peak * level + 127U) / 255U);
}

void sparkle_init(struct sparkle_state *state, uint32_t now_ms, uint32_t seed)
{
	memset(state, 0, sizeof(*state));
	state->rng = seed ? seed : 0x9e3779b9U;
	for (size_t i = 0; i < TREE_LED_COUNT; ++i) {
		state->pixels[i].phase_start_ms = now_ms;
		state->pixels[i].pause_ms = random_range(state, 20U, 1800U);
	}
}

void sparkle_render(struct sparkle_state *state, uint32_t now_ms,
		    struct tree_rgb frame[TREE_LED_COUNT])
{
	for (size_t i = 0; i < TREE_LED_COUNT; ++i) {
		if (i == TREE_STAR_INDEX) {
			frame[i] = (struct tree_rgb){dim(gold.r), dim(gold.g), dim(gold.b)};
			continue;
		}
		if (TREE_STAR_TEST) {
			frame[i] = (struct tree_rgb){0, 0, 0};
			continue;
		}

		struct sparkle_pixel *p = &state->pixels[i];
		/* Unsigned subtraction also works across the 32-bit uptime wrap. */
		uint32_t age = now_ms - p->phase_start_ms;
		if (!p->active && age >= p->pause_ms) {
			p->active = true;
			p->phase_start_ms = now_ms;
			p->fade_ms = random_range(state, TREE_FADE_MIN_MS, TREE_FADE_MAX_MS);
			p->color = palette[random_u32(state) % (sizeof(palette) / sizeof(palette[0]))];
			age = 0;
		}

		uint32_t level = 0;
		if (p->active) {
			if (age < TREE_ATTACK_MS) {
				level = 255U * age / TREE_ATTACK_MS;
			} else if (age < TREE_ATTACK_MS + p->fade_ms) {
				uint32_t remaining = TREE_ATTACK_MS + p->fade_ms - age;
				/* Quadratic decay: a brief bright flash followed by a soft tail. */
				level = (uint32_t)(255ULL * remaining * remaining /
						  ((uint64_t)p->fade_ms * p->fade_ms));
			} else {
				p->active = false;
				p->phase_start_ms = now_ms;
				p->pause_ms = random_range(state, TREE_PAUSE_MIN_MS, TREE_PAUSE_MAX_MS);
			}
		}
		frame[i] = (struct tree_rgb){
			mix(background.r, p->color.r, level),
			mix(background.g, p->color.g, level),
			mix(background.b, p->color.b, level),
		};
	}
}
