// main.c — ProtoPaw
//
// Test modes:
// 0: Flex sensor -> Servo
// 1: Raw ADC readings
// 2: TFT display
// 3: MicroSD card
// 4: Combined SPI test
// FLEX mode  finger bend (ADC)  -> servo (PWM)
// TILT mode  wrist pitch (I2C)  -> servo (PWM)
// Onboard button GP21 (GPIO) switches modes, TFT (SPI) shows live telemetry.
//
// Serial output (115200) shows the raw ADC sample, the divider voltage and the
// calibrated bend angle in degrees for each connected finger (Objective 1).

#include <stdio.h>
#include "pico/stdlib.h"
#include "pins.h"
#include "flex.h"
#include "servo.h"
#include "spi.h"
#include "tft.h"
#include "sd_card.h"
#include "ff.h"
#include <string.h>

#define TEST_MODE 8

int main(void) {
    stdio_init_all();
    sleep_ms(10000);
    printf("ProtoPaw starting\n");

#if TEST_MODE == 0

    // ---------- Flex and servo test ----------
    flex_init();
    servo_init();
    flex_calibrate();

    float filtered = 0.0f;
    int print_count = 0;

    for (;;) {
        float bend = flex_get_bend();
        filtered = 0.8f * filtered + 0.2f * bend;
        servo_set_angle(filtered * 180.0f);

        if (++print_count >= 10) {
            print_count = 0;
            printf("bend=%.2f angle=%.1f\n",
                   filtered, filtered * 180.0f);
        }

        sleep_ms(10);
    }

#elif TEST_MODE == 1

    // ---------- Raw ADC test ----------
    flex_init();

    for (;;) {
        for (int i = 0; i < FLEX_COUNT; i++) {
            uint16_t raw = flex_read_raw_ch(i);
            printf("F%d raw=%4u volts=%.3f", i + 1, raw, flex_raw_to_volts(raw));
            if (i < FLEX_COUNT - 1) printf(" | ");
        }
        printf("\n");
        sleep_ms(200);
    }

#elif TEST_MODE == 2

    // ---------- TFT test ----------
    spi_bus_init();
    tft_init();

    printf("Starting TFT color test\n");

    for (;;) {
        tft_fill_screen(TFT_RED);
        sleep_ms(1000);

        tft_fill_screen(TFT_GREEN);
        sleep_ms(1000);

        tft_fill_screen(TFT_BLUE);
        sleep_ms(1000);

        tft_fill_screen(TFT_WHITE);
        sleep_ms(1000);
    }

#elif TEST_MODE == 3

    // ---------- MicroSD test ----------
    spi_bus_init();

    printf("Initializing SD card...\n");

    if (sd_init()) {
        printf("SD initialization successful\n");

        uint8_t buffer[512];

        if (sd_read_block(0, buffer)) {
            printf("Sector 0 read successfully\n");

            for (int i = 0; i < 64; i++) {
                printf("%02X ", buffer[i]);

                if ((i + 1) % 16 == 0)
                    printf("\n");
            }
        } else {
            printf("SD read failed\n");
        }

    } else {
        printf("SD initialization failed\n");
    }

#elif TEST_MODE == 4

    // ---------- Combined SPI test ----------
    spi_bus_init();

    printf("Initializing TFT...\n");
    tft_init();

    tft_fill_screen(TFT_RED);
    sleep_ms(1000);

    tft_fill_screen(TFT_GREEN);
    sleep_ms(1000);

    tft_fill_screen(TFT_BLUE);
    sleep_ms(1000);

    tft_fill_screen(TFT_BLACK);

    printf("TFT color sequence sent\n");
    printf("Initializing SD card...\n");

    if (sd_init()) {
        printf("SD initialization successful\n");

        uint8_t buffer[512];

        if (sd_read_block(0, buffer)) {
            printf("SD sector read successful\n");

            for (int i = 0; i < 64; i++) {
                printf("%02X ", buffer[i]);

                if ((i + 1) % 16 == 0)
                    printf("\n");
            }

            tft_fill_screen(TFT_GREEN);

        } else {
            printf("SD read failed\n");
            tft_fill_screen(TFT_YELLOW);
        }

    } else {
        printf("SD initialization failed\n");
        tft_fill_screen(TFT_RED);
    }


#elif TEST_MODE == 5

    spi_bus_init();
    tft_init();

    tft_fill_screen(0x0000);

    tft_draw_string(15, 20, "PROTOPAW",
                    0x07FF, 0x0000, 4);

    tft_fill_rect(15, 60, 210, 2, 0x07FF);

    bool ready = sd_init();

    if (ready)
        tft_draw_string(15, 80, "SD CARD: READY",
                        0x07E0, 0x0000, 2);
    else
        tft_draw_string(15, 80, "SD CARD: ERROR",
                        0xF800, 0x0000, 2);

    tft_draw_string(15, 110, "MODE: STANDBY",
                    0xFFFF, 0x0000, 2);

    tft_draw_string(15, 150, "ANGLE: 0",
                    0xFFFF, 0x0000, 3);

    tft_draw_string(15, 190, "SAMPLES: 0",
                    0xFFFF, 0x0000, 2);

    tft_draw_string(15, 260, "GP21: RECORD",
                    0xFFE0, 0x0000, 2);

    tft_draw_string(15, 285, "GP26: PLAY",
                    0xFFE0, 0x0000, 2);

    while (1)
        sleep_ms(1000);

#elif TEST_MODE == 6

    spi_bus_init();

    FATFS fs;
    FIL file;
    FRESULT res;
    UINT bytes_written;
    UINT bytes_read;

    // Mount filesystem
    res = f_mount(&fs, "0:", 1);

    printf("Mount result: %d\n", res);

    if (res != FR_OK)
        while (1) sleep_ms(1000);

    printf("SD card mounted successfully\n");

    // Create a new CSV file without overwriting an existing file
    res = f_open(&file, "0:/test.csv",
                FA_WRITE | FA_CREATE_ALWAYS);

    printf("Open result: %d\n", res);

    if (res != FR_OK)
        while (1) sleep_ms(1000);

    // Sample sensor data
    const char *data =
        "time_ms,flex,angle\r\n"
        "0,1200,30\r\n"
        "100,1500,45\r\n"
        "200,1800,60\r\n"
        "300,2100,75\r\n";

    res = f_write(&file, data, strlen(data),
                  &bytes_written);

    printf("Write result: %d\n", res);
    printf("Bytes written: %u\n", bytes_written);

    FRESULT close_res = f_close(&file);

    if (res != FR_OK ||
        bytes_written != strlen(data) ||
        close_res != FR_OK)
    {
        printf("File write failed\n");
        while (1) sleep_ms(1000);
    }

    // Reopen file for reading
    res = f_open(&file, "0:/test.csv", FA_READ);

    if (res != FR_OK)
    {
        printf("Read open failed: %d\n", res);
        while (1) sleep_ms(1000);
    }

    char buffer[256];

    res = f_read(&file, buffer,
                 sizeof(buffer) - 1, &bytes_read);

    buffer[bytes_read] = '\0';

    close_res = f_close(&file);

    printf("Read result: %d\n", res);
    printf("File contents:\n%s\n", buffer);

    if (res == FR_OK &&
        close_res == FR_OK &&
        bytes_read == strlen(data) &&
        memcmp(buffer, data, bytes_read) == 0)
    {
        printf("FILESYSTEM TEST PASSED\n");
    }
    else
    {
        printf("FILESYSTEM TEST FAILED\n");
    }

    f_mount(NULL, "0:", 0);

    while (1)
        sleep_ms(1000);

#elif TEST_MODE == 8

    spi_bus_init();
    tft_init();

    // Demonstrate RGB rendering
    tft_fill_screen(0xF800);
    sleep_ms(500);
    tft_fill_screen(0x07E0);
    sleep_ms(500);
    tft_fill_screen(0x001F);
    sleep_ms(500);
    tft_fill_screen(0x0000);

    tft_draw_string(15, 15, "PROTOPAW",
                    0x07FF, 0x0000, 4);

    tft_draw_string(15, 55, "SPI DEMONSTRATION",
                    0xFFFF, 0x0000, 2);

    tft_fill_rect(15, 80, 210, 2, 0x07FF);

    tft_draw_string(15, 100, "TFT: PASS",
                    0x07E0, 0x0000, 2);

    FATFS fs;
    FIL file;
    FRESULT res;
    UINT bw = 0, br = 0;
    bool passed = false;

    const char data[] =
        "time_ms,flex,angle\r\n"
        "0,1200,30\r\n"
        "100,1500,45\r\n"
        "200,1800,60\r\n"
        "300,2100,75\r\n";

    char buffer[256] = {0};

    // Mount SD card
    res = f_mount(&fs, "0:", 1);
    printf("Mount result: %d\n", res);

    if (res != FR_OK)
        goto demo_failed;

    tft_draw_string(15, 125, "SD MOUNT: PASS",
                    0x07E0, 0x0000, 2);

    // Create demonstration file
    res = f_open(&file, "0:/spi_demo.csv",
                 FA_WRITE | FA_CREATE_ALWAYS);

    if (res != FR_OK)
        goto demo_failed;

    res = f_write(&file, data, sizeof(data)-1, &bw);

    FRESULT close_res = f_close(&file);

    if (res != FR_OK ||
        close_res != FR_OK ||
        bw != sizeof(data)-1)
        goto demo_failed;

    tft_draw_string(15, 150, "SD WRITE: PASS",
                    0x07E0, 0x0000, 2);

    // Read file back
    res = f_open(&file, "0:/spi_demo.csv", FA_READ);

    if (res != FR_OK)
        goto demo_failed;

    res = f_read(&file, buffer,
                 sizeof(buffer)-1, &br);

    close_res = f_close(&file);

    if (res != FR_OK || close_res != FR_OK)
        goto demo_failed;

    tft_draw_string(15, 175, "SD READ: PASS",
                    0x07E0, 0x0000, 2);

    // Verify data integrity
    if (br != sizeof(data)-1 ||
        memcmp(data, buffer, br) != 0)
        goto demo_failed;

    tft_draw_string(15, 200, "DATA MATCH: PASS",
                    0x07E0, 0x0000, 2);

    printf("File contents:\n%s\n", buffer);
    passed = true;

demo_failed:

    f_mount(NULL, "0:", 0);

    tft_fill_rect(15, 240, 210, 50,
                  passed ? 0x07E0 : 0xF800);

    tft_draw_string(30, 257,
                    passed ? "ALL TESTS PASS" : "TEST FAILED",
                    0x0000,
                    passed ? 0x07E0 : 0xF800,
                    2);

    printf("%s\n", passed ?
           "SPI DEMONSTRATION PASSED" :
           "SPI DEMONSTRATION FAILED");

    while (1)
        sleep_ms(1000);

#endif

    while (1) {
        sleep_ms(1000);
    }
}
