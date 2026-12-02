#define TEST_SERVO
#ifdef TEST_SERVO

#include "pico/stdlib.h"
#include "servo.h"
#include <stdio.h>

int main(void) {
    stdio_init_all();
    servo_init_all();
    sleep_ms(1000);

    while (true) {
        // Test each servo one by one
        for (uint8_t i = 0; i < NUM_SERVOS; i++) {
            printf("Testing Servo %d (GP%d)\n", i + 1, SERVO_PIN_1 + i);
            servo_set_angle_idx(i, 0.0f);
            sleep_ms(500);
            servo_set_angle_idx(i, 180.0f);
            sleep_ms(500);
            servo_set_angle_idx(i, 90.0f);
            sleep_ms(300);
        }

        // Test all 4 sweeping together
        printf("All 4 servos sweeping together\n");
        for (float a = 0.0f; a <= 180.0f; a += 3.0f) {
            for (uint8_t i = 0; i < NUM_SERVOS; i++) servo_set_angle_idx(i, a);
            sleep_ms(20);
        }
        for (float a = 180.0f; a >= 0.0f; a -= 3.0f) {
            for (uint8_t i = 0; i < NUM_SERVOS; i++) servo_set_angle_idx(i, a);
            sleep_ms(20);
        }
    }
}

#endif // TEST_SERVO
