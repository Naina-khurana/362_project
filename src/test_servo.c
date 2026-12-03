#include "pico/stdlib.h"
#include "servo.h"
#include <stdio.h>

void test_servo_run(void) {
    servo_init_all();
    sleep_ms(1000);

    while (true) {

        // Test each servo individually
        for (uint8_t i = 0; i < NUM_SERVOS; i++) {
            printf("Testing Servo %d\n", i + 1);

            servo_set_angle_idx(i, 0.0f);
            sleep_ms(500);

            servo_set_angle_idx(i, 180.0f);
            sleep_ms(500);

            servo_set_angle_idx(i, 90.0f);
            sleep_ms(300);
        }

        // Sweep all servos together
        printf("All 4 servos sweeping together\n");

        for (float a = 0.0f; a <= 180.0f; a += 3.0f) {
            for (uint8_t i = 0; i < NUM_SERVOS; i++) {
                servo_set_angle_idx(i, a);
            }
            sleep_ms(20);
        }

        for (float a = 180.0f; a >= 0.0f; a -= 3.0f) {
            for (uint8_t i = 0; i < NUM_SERVOS; i++) {
                servo_set_angle_idx(i, a);
            }
            sleep_ms(20);
        }
    }
}