#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>
#include "pins.h"

#define NUM_SERVOS      4

// Smraza S51 9g pulse limits in microseconds.
// Tune after attaching tendons to prevent mechanical stalling.
#define SERVO_MIN_US    500
#define SERVO_MAX_US    2500
#define SERVO_CENTER_US 1500

void servo_init_all(void);
void servo_set_pulse_us(uint8_t idx, uint16_t pulse_us);
void servo_set_angle(uint8_t idx, float angle_deg);
void servo_set_normalized(uint8_t idx, float norm, float alpha);

#endif // SERVO_H
