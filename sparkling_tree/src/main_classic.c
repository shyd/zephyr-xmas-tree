#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>

#include "classic_pwm.h"
#include "sparkle.h"

#define CLASSIC_NODE DT_ALIAS(classic_tree)
#define STAR_NODE DT_NODELABEL(star)
#define LED_SPEC(node) GPIO_DT_SPEC_GET(node, gpios),

static const struct gpio_dt_spec leds[] = {DT_FOREACH_CHILD(CLASSIC_NODE, LED_SPEC)};
static const struct gpio_dt_spec star = GPIO_DT_SPEC_GET(STAR_NODE, gpios);
BUILD_ASSERT(ARRAY_SIZE(leds) == CLASSIC_LED_COUNT + 1U);
BUILD_ASSERT(TREE_LED_COUNT == CLASSIC_LED_COUNT + 1U);
BUILD_ASSERT(CONFIG_SYS_CLOCK_TICKS_PER_SEC == CLASSIC_PWM_HZ * CLASSIC_PWM_SLOTS);

static uint32_t red_pins[CLASSIC_LED_COUNT];
static uint32_t plans[2][CLASSIC_PWM_SLOTS];
static struct k_spinlock plan_lock;
static unsigned active_plan;
static bool plan_pending;

static void output_slot(struct k_timer *timer)
{
    static unsigned slot;
    static uint32_t previous;
    ARG_UNUSED(timer);

    if (slot == 0) {
        k_spinlock_key_t key = k_spin_lock(&plan_lock);
        if (plan_pending) {
            active_plan ^= 1U;
            plan_pending = false;
        }
        k_spin_unlock(&plan_lock, key);
    }

    uint32_t next = plans[active_plan][slot];
    gpio_port_clear_bits_raw(star.port, previous & ~next);
    gpio_port_set_bits_raw(star.port, next & ~previous);
    previous = next;
    slot = (slot + 1U) % CLASSIC_PWM_SLOTS;
}

K_TIMER_DEFINE(pwm_timer, output_slot, NULL);

int main(void)
{
    unsigned red = 0;
    for (unsigned i = 0; i < ARRAY_SIZE(leds); ++i) {
        if (leds[i].port != star.port || !gpio_is_ready_dt(&leds[i]) ||
            gpio_pin_configure_dt(&leds[i], GPIO_OUTPUT_INACTIVE) != 0) {
            return 1;
        }
        if (leds[i].pin != star.pin) {
            red_pins[red++] = BIT(leds[i].pin);
        }
    }

    if (gpio_pin_set_dt(&star, 1) != 0) {
        return 1;
    }
    if (TREE_STAR_TEST) {
        return 0;
    }

    static struct sparkle_state effect;
    static struct tree_rgb scene[TREE_LED_COUNT];
    uint8_t levels[CLASSIC_LED_COUNT];
    int64_t deadline = k_uptime_get();
    sparkle_init(&effect, (uint32_t)deadline, k_cycle_get_32() ^ 0x9e3779b9U);
    k_timer_start(&pwm_timer, K_TICKS(1), K_TICKS(1));

    for (;;) {
        k_spinlock_key_t key = k_spin_lock(&plan_lock);
        bool can_prepare = !plan_pending;
        unsigned next_plan = active_plan ^ 1U;
        k_spin_unlock(&plan_lock, key);

        if (can_prepare) {
            sparkle_render(&effect, (uint32_t)k_uptime_get(), scene);
            for (unsigned i = 0, output = 0; i < TREE_LED_COUNT; ++i) {
                if (i != TREE_STAR_INDEX) {
                    levels[output++] = scene[i].r;
                }
            }

            classic_pwm_plan(levels, red_pins, plans[next_plan]);
            key = k_spin_lock(&plan_lock);
            plan_pending = true;
            k_spin_unlock(&plan_lock, key);
        }

        deadline += TREE_FRAME_MS;
        int64_t now = k_uptime_get();
        if (deadline > now) {
            k_sleep(K_MSEC(deadline - now));
        } else {
            deadline = now;
            k_yield();
        }
    }
}
