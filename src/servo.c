// servo.c — PWM driver for MG90S

#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"
#include "pins.h"
#include "servo.h"

#define SERVO_MIN_US     1000
#define SERVO_MAX_US     2000
#define SERVO_MAX_DEG    180.0f
#define SERVO_PERIOD_US  20000

#ifdef SERVO_PIN

static uint slice;
static uint channel;

void servo_init(void) {
    gpio_set_function(SERVO_PIN, GPIO_FUNC_PWM);

    slice = pwm_gpio_to_slice_num(SERVO_PIN);
    channel = pwm_gpio_to_channel(SERVO_PIN);

    float div = (float)clock_get_hz(clk_sys) / 1000000.0f;

    pwm_set_clkdiv(slice, div);
    pwm_set_wrap(slice, SERVO_PERIOD_US - 1);

    pwm_set_chan_level(slice, channel, 
        (SERVO_MIN_US + SERVO_MAX_US) / 2);

    pwm_set_enabled(slice, true);
}

void servo_set_pulse_us(uint16_t us) {
    if (us < SERVO_MIN_US) us = SERVO_MIN_US;
    if (us > SERVO_MAX_US) us = SERVO_MAX_US;

    pwm_set_chan_level(slice, channel, us);
}

void servo_set_angle(float deg) {
    if (deg < 0.0f) deg = 0.0f;
    if (deg > SERVO_MAX_DEG) deg = SERVO_MAX_DEG;

    uint16_t us = SERVO_MIN_US +
        (uint16_t)((deg / SERVO_MAX_DEG) *
        (SERVO_MAX_US - SERVO_MIN_US));

    servo_set_pulse_us(us);
}

#else

// Temporarily disable servo until PCB pin is assigned.

void servo_init(void) {}

void servo_set_pulse_us(uint16_t us) {
    (void)us;
}

void servo_set_angle(float deg) {
    (void)deg;
}

#endif