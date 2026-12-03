// flex.c — ADC driver for the four flex sensors
//
// Wiring per finger 
//   3V3 -> fixed resistor -> GPxx (ADC) -> flex sensor -> GND
//   plus 100 nF from GPxx to GND to smooth noise
// Finger 1 = GP40 (ADC0), finger 2 = GP41 (ADC1),
// finger 3 = GP42 (ADC2), finger 4 = GP43 (ADC3).
//

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "pins.h"
#include "flex.h"

#define FLEX_SAMPLES     16     // averaged per reading
#define CAL_SAMPLES      50     // readings averaged per calibration point
#define CAL_COUNTDOWN_S  4      // seconds to get into position
#define FLEX_MIN_SPAN    150    // straight vs bent must differ by this many counts
#define FLOAT_SETTLE_US  500    // wait after switching the pull resistor
#define FLOAT_DIFF       2000   // pull-up vs pull-down reading gap that means "nothing wired"

static const uint flex_pins[FLEX_COUNT] = {
    FLEX_PIN_1, FLEX_PIN_2, FLEX_PIN_3, FLEX_PIN_4
};

static uint16_t raw_straight[FLEX_COUNT] = {0, 0, 0, 0};
static uint16_t raw_bent[FLEX_COUNT]     = {4095, 4095, 4095, 4095};
static bool     active[FLEX_COUNT]       = {true, true, true, true};

static bool valid_ch(int i) {
    return i >= 0 && i < FLEX_COUNT;
}


void flex_init(void) {
    adc_init();
    for (int i = 0; i < FLEX_COUNT; i++) {
        adc_gpio_init(flex_pins[i]);    // disables digital input + pulls on the pad
    }
}


uint16_t flex_read_raw_ch(int i) {
    if (!valid_ch(i)) return 0;
    adc_select_input(flex_pins[i] - 40);    // GP40-47 = ADC0-7 on the RP2350B
    adc_read();                       // throw away first sample after switching
    uint32_t sum = 0;
    for (int s = 0; s < FLEX_SAMPLES; s++) {
        sum += adc_read();
    }
    return (uint16_t)(sum / FLEX_SAMPLES);
}


float flex_raw_to_volts(uint16_t raw) {
    return raw * 3.3f / 4095.0f;
}


// stores the straight and bent values for one finger
// and marks it active if they differ enough
void flex_set_calibration_ch(int i, uint16_t straight, uint16_t bent) {
    if (!valid_ch(i)) return;
    raw_straight[i] = straight;
    raw_bent[i]     = bent;
    int span = (int)bent - (int)straight;
    if (span < 0) span = -span;
    active[i] = span >= FLEX_MIN_SPAN;
}


// An ADC pin with nothing wired to it picks up stray voltage
// so it can look like a real sensor. To check, briefly pull the pin up, then
// down, with the chip's internal resistors (~50k). A floating pin follows the
// pull almost to 3.3V and 0V. A wired divider barely moves, because the 100 nF
// cap and the divider resistors hold the voltage steady.
static bool is_floating(int i) {
    uint pin = flex_pins[i];

    gpio_set_pulls(pin, true, false);       // pull up
    sleep_us(FLOAT_SETTLE_US);
    int up = flex_read_raw_ch(i);

    gpio_set_pulls(pin, false, true);       // pull down
    sleep_us(FLOAT_SETTLE_US);
    int down = flex_read_raw_ch(i);

    gpio_disable_pulls(pin);                // back to normal analog input
    sleep_us(FLOAT_SETTLE_US);

    return (up - down) > FLOAT_DIFF;
}


static void countdown(const char *what) {
    printf("\n>>> %s\n", what);
    for (int s = CAL_COUNTDOWN_S; s > 0; s--) {
        printf("    %d...\n", s);
        sleep_ms(1000);
    }
}


// Samples all fingers CAL_SAMPLES(50) times and averages the readings
static void sample_all(uint16_t out[FLEX_COUNT]) {
    uint32_t sum[FLEX_COUNT] = {0};
    for (int n = 0; n < CAL_SAMPLES; n++) {
        for (int i = 0; i < FLEX_COUNT; i++) {
            sum[i] += flex_read_raw_ch(i);
        }
        sleep_ms(10);
    }
    for (int i = 0; i < FLEX_COUNT; i++) {
        out[i] = (uint16_t)(sum[i] / CAL_SAMPLES);
    }
}

// Calibrates all fingers by sampling straight and bent positions
void flex_calibrate(void) {
    uint16_t straight[FLEX_COUNT];
    uint16_t bent[FLEX_COUNT];

    printf("\n=== Flex calibration ===\n");

    countdown("Hold the finger STRAIGHT and keep it still");
    sample_all(straight);
    printf("    straight recorded\n");

    countdown("Now BEND the finger fully (about 90 degrees) and hold");
    sample_all(bent);
    printf("    bent recorded\n\n");

    for (int i = 0; i < FLEX_COUNT; i++) {
        flex_set_calibration_ch(i, straight[i], bent[i]);
        if (is_floating(i)) active[i] = false;     // nothing wired on this pin
        if (active[i]) {
            printf("Finger %d (GP%u)  straight=%4u  bent=%4u  OK\n",
                   i + 1, flex_pins[i], straight[i], bent[i]);
        }
    }
    printf("========================\n\n");
}

// Works whether the voltage goes up or down when bending
float flex_bend_from_raw(int i, uint16_t raw) {
    if (!valid_ch(i) || !active[i]) return 0.0f;
    int span = (int)raw_bent[i] - (int)raw_straight[i];
    if (span == 0) return 0.0f;

    float b = (float)((int)raw - (int)raw_straight[i]) / (float)span;
    if (b < 0.0f) b = 0.0f;
    if (b > 1.0f) b = 1.0f;
    return b;
}

// Returns the bend value (0.0 to 1.0) for a finger, or 0.0 if not active
float flex_get_bend_ch(int i) {
    return flex_bend_from_raw(i, flex_read_raw_ch(i));
}

float flex_get_angle_ch(int i) {
    return flex_get_bend_ch(i) * FLEX_MAX_ANGLE;
}

bool flex_is_active(int i) {
    return valid_ch(i) && active[i];
}

// Finger 1 shortcuts 
uint16_t flex_read_raw(void)  { return flex_read_raw_ch(0); }
float    flex_get_bend(void)  { return flex_get_bend_ch(0); }
float    flex_get_angle(void) { return flex_get_angle_ch(0); }