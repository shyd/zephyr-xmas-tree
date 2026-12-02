#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/sys/util.h>

#include "sparkle.h"

#define STRIP_NODE DT_ALIAS(led_strip)
BUILD_ASSERT(DT_PROP(STRIP_NODE, chain_length) == TREE_LED_COUNT,
	     "Overlay and effect must have the same LED count");

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);
static struct sparkle_state effect;
static struct tree_rgb scene[TREE_LED_COUNT];
static struct led_rgb tx[TREE_LED_COUNT];

int main(void)
{
	if (!device_is_ready(strip)) {
		printk("Tree LED driver is not ready\n");
		return 1;
	}

	int64_t deadline = k_uptime_get();
	sparkle_init(&effect, (uint32_t)deadline, k_cycle_get_32() ^ 0x9e3779b9U);
	printk("Sparkling tree: 25 LEDs, golden star index %u, target period %u ms\n",
	       TREE_STAR_INDEX, TREE_FRAME_MS);

	for (;;) {
		sparkle_render(&effect, (uint32_t)k_uptime_get(), scene);
		for (size_t i = 0; i < TREE_LED_COUNT; ++i) {
			/* APA102 overwrites tx while encoding BGR. Rebuild every element. */
			tx[i] = (struct led_rgb){.r = scene[i].r, .g = scene[i].g, .b = scene[i].b};
		}
		int err = led_strip_update_rgb(strip, tx, TREE_LED_COUNT);
		if (err < 0) {
			printk("Tree output failed: %d\n", err);
			return err;
		}

		deadline += TREE_FRAME_MS;
		int64_t now = k_uptime_get();
		if (deadline > now) {
			k_sleep(K_MSEC(deadline - now));
		} else {
			/* Drop missed frame deadlines instead of sending catch-up bursts. */
			deadline = now;
			k_yield();
		}
	}
}
