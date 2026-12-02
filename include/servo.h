#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>
#include "pins.h"

#define NUM_SERVOS      4

// Smraza S51 9g pulse width limits in microseconds.
// Tune after attaching tendons to prevent mechanical stalling.
#define SERVO_MIN_US    500
#define SERVO_MAX_US    2500
#define SERVO_CENTER_US 1500

// Multi-servo API (idx: 0 = SERVO_PIN_1 .. 3 = SERVO_PIN_4)
void servo_init_all(void);
void servo_set_pulse_us_idx(uint8_t idx, uint16_t pulse_us);
void servo_set_angle_idx(uint8_t idx, float angle_deg);
void servo_set_normalized_idx(uint8_t idx, float norm, float alpha);

// Backward-compatible single-servo API (controls Servo 1 / idx 0 so main.c never breaks)
void servo_init(void);
void servo_set_pulse_us(uint16_t pulse_us);
void servo_set_angle(float angle_deg);
void servo_set_normalized(float norm, float alpha);

#endif // SERVO_H
