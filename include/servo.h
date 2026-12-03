#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>
#include "pins.h"

#define NUM_SERVOS       4

#define SERVO_MIN_US     500
#define SERVO_MAX_US     2500
#define SERVO_CENTER_US  1500

// Multi-servo API
void servo_init_all(void);
void servo_set_pulse_us_idx(uint8_t idx, uint16_t pulse_us);
void servo_set_angle_idx(uint8_t idx, float angle_deg);
void servo_set_normalized_idx(uint8_t idx, float norm, float alpha);

// Single-servo API
void servo_init(void);
void servo_set_pulse_us(uint16_t pulse_us);
void servo_set_angle(float angle_deg);
void servo_set_normalized(float norm, float alpha);

#endif // SERVO_H