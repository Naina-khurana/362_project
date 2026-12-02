// main.c — ProtoPaw
//
// FLEX mode  finger bend (ADC)  -> servo (PWM)
// TILT mode  wrist pitch (I2C)  -> servo (PWM)
// Onboard button GP21 (GPIO) switches modes, TFT (SPI) shows live telemetry.
//
// Serial output (115200) shows the raw ADC sample, the divider voltage and the
// calibrated bend angle in degrees for one finger (Objective 1).

#include <stdio.h>
#include "pico/stdlib.h"
#include "pins.h"
#include "flex.h"
#include "servo.h"
#include "imu.h"
#include "button.h"
#include "tft.h"

#define TEST_MODE_RAW_ADC 0   // 1 = only print raw ADC + volts (no calibration)

#define MODE_FLEX 0
#define MODE_TILT 1

#define LOOP_MS          10   // 100 Hz control loop
#define TFT_EVERY_N      10   // redraw screen every 10 loops (~10 Hz)
#define PRINT_EVERY_N    20   // serial print every 20 loops (~5 Hz)
#define SERVO_MAX_ANGLE  180.0f
#define SERVO_FINGER     0    // which finger drives the servo (0 = GP40)

#define PRINT_FINGER     0    // finger shown on the serial monitor (0 = GP40)

int main(void) {
    stdio_init_all();
    sleep_ms(3000);           // give the serial monitor time to connect
    printf("ProtoPaw starting\n");

    flex_init();
    servo_init();

#if TEST_MODE_RAW_ADC
    for (;;) {
        uint16_t raw = flex_read_raw_ch(PRINT_FINGER);
        printf("raw=%4u  volts=%.3f\n", raw, flex_raw_to_volts(raw));
        sleep_ms(200);
    }
#endif

    button_init();
    bool imu_ok = imu_init();
    if (!imu_ok) printf("Running FLEX mode only (no IMU)\n");
    tft_init();

    flex_calibrate();

    int   mode = MODE_FLEX;
    float filtered = 0.0f;
    int   loop_count = 0;
    uint16_t raw[FLEX_COUNT];

    for (;;) {
        // GPIO: mode switch
        if (button_pressed() && imu_ok) {
            mode = (mode == MODE_FLEX) ? MODE_TILT : MODE_FLEX;
            printf("Mode -> %s\n", mode == MODE_FLEX ? "FLEX" : "TILT");
        }

        // Inputs: sample every finger once per loop (ADC)
        for (int i = 0; i < FLEX_COUNT; i++) {
            raw[i] = flex_read_raw_ch(i);
        }
        float bend = flex_bend_from_raw(SERVO_FINGER, raw[SERVO_FINGER]);
        imu_update();                           // I2C
        float tilt = imu_get_tilt();

        // Pick source, smooth, drive servo
        float target = (mode == MODE_FLEX) ? bend : tilt;
        filtered = 0.8f * filtered + 0.2f * target;
        float angle = filtered * SERVO_MAX_ANGLE;
        servo_set_angle(angle);                 // PWM

        loop_count++;

        // SPI: screen is slow, update less often than the servo
        if (loop_count % TFT_EVERY_N == 0) {
            tft_update(bend, imu_get_pitch(), imu_get_roll(), angle, mode);
        }
        sleep_ms(10);

        servo_init();                   // Run once at startup
        servo_set_normalized(val, 0.2f);
        if (loop_count % PRINT_EVERY_N == 0) {
            uint16_t r = raw[PRINT_FINGER];
            printf("raw=%4u  volts=%.2f  angle=%5.1f deg\n",
                   r, flex_raw_to_volts(r),
                   flex_bend_from_raw(PRINT_FINGER, r) * FLEX_MAX_ANGLE);
        }

        sleep_ms(LOOP_MS);
    }
}
