#include "servo.h"
#include "pico/stdlib.h"
#include "hardware/pwm.h"
#include "hardware/clocks.h"

static const uint servo_pins[NUM_SERVOS] = {
    SERVO_PIN_1, // idx 0 -> GP6 (Slice 3A)
    SERVO_PIN_2, // idx 1 -> GP7 (Slice 3B)
    SERVO_PIN_3, // idx 2 -> GP8 (Slice 4A)
    SERVO_PIN_4  // idx 3 -> GP9 (Slice 4B)
};

static float current_norm[NUM_SERVOS] = {0.0f, 0.0f, 0.0f, 0.0f};

void servo_init_all(void) {
    float clkdiv = (float)clock_get_hz(clk_sys) / 1000000.0f; // 1 MHz (1 tick = 1 us)

    pwm_config config = pwm_get_default_config();
    pwm_config_set_clkdiv(&config, clkdiv);
    pwm_config_set_wrap(&config, 19999); // 20,000 us = 20 ms = 50 Hz

    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        gpio_set_function(servo_pins[i], GPIO_FUNC_PWM);
        uint slice = pwm_gpio_to_slice_num(servo_pins[i]);
        pwm_init(slice, &config, true);
        servo_set_pulse_us_idx(i, SERVO_CENTER_US);
    }
}

void servo_set_pulse_us_idx(uint8_t idx, uint16_t pulse_us) {
    if (idx >= NUM_SERVOS) return;

    if (pulse_us < SERVO_MIN_US) pulse_us = SERVO_MIN_US;
    if (pulse_us > SERVO_MAX_US) pulse_us = SERVO_MAX_US;

    pwm_set_gpio_level(servo_pins[idx], pulse_us);
}

void servo_set_angle_idx(uint8_t idx, float angle_deg) {
    if (idx >= NUM_SERVOS) return;

    if (angle_deg < 0.0f)   angle_deg = 0.0f;
    if (angle_deg > 180.0f) angle_deg = 180.0f;

    uint16_t pulse_us = (uint16_t)(SERVO_MIN_US + (angle_deg / 180.0f) * (SERVO_MAX_US - SERVO_MIN_US));
    servo_set_pulse_us_idx(idx, pulse_us);
}

void servo_set_normalized_idx(uint8_t idx, float norm, float alpha) {
    if (idx >= NUM_SERVOS) return;

    if (norm < 0.0f) norm = 0.0f;
    if (norm > 1.0f) norm = 1.0f;

    current_norm[idx] = (alpha * norm) + ((1.0f - alpha) * current_norm[idx]);

    uint16_t pulse_us = (uint16_t)(SERVO_MIN_US + current_norm[idx] * (SERVO_MAX_US - SERVO_MIN_US));
    servo_set_pulse_us_idx(idx, pulse_us);
}

// Single-servo wrappers (default to idx 0 / SERVO_PIN_1)
void servo_init(void) {
    servo_init_all(); // Initializes all 4 pins safely
}

void servo_set_pulse_us(uint16_t pulse_us) {
    servo_set_pulse_us_idx(0, pulse_us);
}

void servo_set_angle(float angle_deg) {
    servo_set_angle_idx(0, angle_deg);
}

void servo_set_normalized(float norm, float alpha) {
    servo_set_normalized_idx(0, norm, alpha);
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