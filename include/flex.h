// flex.h — ADC driver for the four flex sensors (GP40-43 = ADC0-3)
#ifndef FLEX_H
#define FLEX_H

#include <stdbool.h>
#include <stdint.h>

#define FLEX_COUNT      4       // fingers 0..3 on GP40..GP43
#define FLEX_MAX_ANGLE  90.0f   // angle reported when a finger is fully bent

void     flex_init(void);

// Per finger (i = 0..3)
uint16_t flex_read_raw_ch(int i);       // averaged 12-bit reading, 0..4095
float    flex_get_bend_ch(int i);       // 0.0 = straight, 1.0 = fully bent
float    flex_bend_from_raw(int i, uint16_t raw);  // same, from a reading you already have
float    flex_get_angle_ch(int i);      // 0..FLEX_MAX_ANGLE degrees
bool     flex_is_active(int i);         // false if no sensor was seen at calibration

// Shared
float    flex_raw_to_volts(uint16_t raw);
void     flex_calibrate(void);          // records straight + bent for every finger
void     flex_set_calibration_ch(int i, uint16_t straight, uint16_t bent);

// Finger 1 (GP40) shortcuts, kept so older code still builds
uint16_t flex_read_raw(void);
float    flex_get_bend(void);
float    flex_get_angle(void);

#endif
