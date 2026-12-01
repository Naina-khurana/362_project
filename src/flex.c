// flex.c — ADC driver for the four flex sensors
//
// Wiring per finger (matches the PCB, J5-J8):
//   3V3 -> fixed resistor -> GPxx (ADC) -> flex sensor -> GND
//   plus 100 nF from GPxx to GND to smooth noise
// Finger 1 = GP40 (ADC0), finger 2 = GP41 (ADC1),
// finger 3 = GP42 (ADC2), finger 4 = GP43 (ADC3).
//
// With the resistor on top, bending raises the sensor's resistance, so the
// reading goes UP as the finger bends. Calibration works either way round.
//
// Pick the resistor near the sensor's flat-to-bent middle (22k to 51k for a
// 2.2" sensor). A 470 ohm or 4.7k resistor barely moves the reading.

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "pins.h"
#include "flex.h"

#define FLEX_SAMPLES     16     // averaged per reading
#define CAL_SAMPLES      50     // readings averaged per calibration point
#define CAL_COUNTDOWN_S  4      // seconds to get into position
#define FLEX_MIN_SPAN    150    // straight vs bent must differ by this many counts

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
    (void)adc_read();                       // throw away first sample after switching
    uint32_t sum = 0;
    for (int s = 0; s < FLEX_SAMPLES; s++) {
        sum += adc_read();
    }
    return (uint16_t)(sum / FLEX_SAMPLES);
}

float flex_raw_to_volts(uint16_t raw) {
    return raw * 3.3f / 4095.0f;
}

void flex_set_calibration_ch(int i, uint16_t straight, uint16_t bent) {
    if (!valid_ch(i)) return;
    raw_straight[i] = straight;
    raw_bent[i]     = bent;
    int span = (int)bent - (int)straight;
    if (span < 0) span = -span;
    active[i] = span >= FLEX_MIN_SPAN;
}

static void countdown(const char *what) {
    printf("\n>>> %s\n", what);
    for (int s = CAL_COUNTDOWN_S; s > 0; s--) {
        printf("    %d...\n", s);
        sleep_ms(1000);
    }
}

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

void flex_calibrate(void) {
    uint16_t straight[FLEX_COUNT];
    uint16_t bent[FLEX_COUNT];

    printf("\n=== Flex calibration ===\n");

    countdown("Hold ALL fingers STRAIGHT and keep them still");
    sample_all(straight);
    printf("    straight recorded\n");

    countdown("Now BEND all fingers fully (about 90 degrees) and hold");
    sample_all(bent);
    printf("    bent recorded\n\n");

    for (int i = 0; i < FLEX_COUNT; i++) {
        flex_set_calibration_ch(i, straight[i], bent[i]);
        printf("Finger %d (GP%u)  straight=%4u  bent=%4u  %s\n",
               i + 1, flex_pins[i], straight[i], bent[i],
               active[i] ? "OK" : "NOT USED (no change seen, check wiring)");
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
