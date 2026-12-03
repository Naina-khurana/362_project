
/*
 * main.c — ProtoPaw
 *
 * ADC:  Four flex sensor channels
 * PWM:  Servo control using finger 1
 * I2C:  MPU6050 wrist orientation
 * GPIO: Mode switching using GP21
 * SPI:  TFT live telemetry and SD card logging
 * Serial: Raw ADC, voltage and calibrated angle
 */

#include <stdio.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "pins.h"
#include "flex.h"
#include "servo.h"
#include "imu.h"
#include "button.h"
#include "spi.h"
#include "tft.h"
#include "sd_card.h"
#include "ff.h"

// ---------- Configuration ----------

#define TEST_MODE_RAW_ADC 0
#define TEST_MODE_IMU 0       // 1 = I2C demo: accel (g), gyro (deg/s), pitch, roll. Set back to 0 after

#define MODE_FLEX 0
#define MODE_TILT 1

#define LOOP_MS          10
#define TFT_EVERY_N      10
#define PRINT_EVERY_N    20
#define SD_EVERY_N       100

#define SERVO_MAX_ANGLE  180.0f
#define SERVO_FINGER     0

// ---------- SD Card ----------

static FATFS fs;
static FIL log_file;
static bool sd_ok = false;

// ---------- Serial Diagnostics ----------

static void print_fingers(const uint16_t raw[FLEX_COUNT]) {
    bool any = false;

    for (int i = 0; i < FLEX_COUNT; i++) {
        if (!flex_is_active(i))
            continue;

        if (any)
            printf(" | ");

        printf("F%d raw=%4u volts=%.2f angle=%5.1f deg",
               i + 1,
               raw[i],
               flex_raw_to_volts(raw[i]),
               flex_bend_from_raw(i, raw[i]) * FLEX_MAX_ANGLE);

        any = true;
    }

    if (!any)
        printf("No fingers connected (recalibrate: press RESET)");

    printf("\n");
}

// ---------- SPI: TFT Display ----------

static void display_init(void) {
    tft_init();
    tft_fill_screen(TFT_BLACK);

    tft_draw_string(10, 10, "ProtoPaw",
                    TFT_GREEN, TFT_BLACK, 3);

    tft_fill_rect(10, 40, 220, 2, TFT_WHITE);
}

static void display_update(float bend,
                           float pitch,
                           float roll,
                           float angle,
                           int mode,
                           bool imu_ok) {
    char buf[48];

    snprintf(buf, sizeof(buf), "Mode: %s",
             mode == MODE_FLEX ? "FLEX" : "TILT");

    tft_draw_string(10, 55, buf,
                    TFT_CYAN, TFT_BLACK, 2);

    snprintf(buf, sizeof(buf), "Flex: %5.1f deg ",
             bend * FLEX_MAX_ANGLE);

    tft_draw_string(10, 85, buf,
                    TFT_WHITE, TFT_BLACK, 2);

    snprintf(buf, sizeof(buf), "Servo: %5.1f deg ",
             angle);

    tft_draw_string(10, 115, buf,
                    TFT_WHITE, TFT_BLACK, 2);

    if (imu_ok) {
        snprintf(buf, sizeof(buf), "Pitch: %6.1f ",
                 pitch);

        tft_draw_string(10, 145, buf,
                        TFT_WHITE, TFT_BLACK, 2);

        snprintf(buf, sizeof(buf), "Roll:  %6.1f ",
                 roll);

        tft_draw_string(10, 175, buf,
                        TFT_WHITE, TFT_BLACK, 2);
    } else {
        tft_draw_string(10, 145, "IMU: Offline",
                        TFT_YELLOW, TFT_BLACK, 2);
    }

    tft_draw_string(10, 220,
                    sd_ok ? "SD: Logging" : "SD: Offline",
                    sd_ok ? TFT_GREEN : TFT_RED,
                    TFT_BLACK, 2);
}

// ---------- SPI: SD Initialization ----------

static void storage_init(void) {
    FRESULT result;
    UINT written;

    result = f_mount(&fs, "0:", 1);

    printf("Mount result: %d\n", result);

    if (result != FR_OK) {
        printf("SD mount failed\n");
        return;
    }

    result = f_open(&log_file,
                    "0:/motion.csv",
                    FA_WRITE | FA_OPEN_ALWAYS);

    printf("Open result: %d\n", result);

    if (result != FR_OK)
        return;

    // Append to existing file
    result = f_lseek(&log_file, f_size(&log_file));

    if (result != FR_OK) {
        f_close(&log_file);
        return;
    }

    // Write CSV header for a new file
    if (f_size(&log_file) == 0) {
        const char header[] =
            "time_ms,flex1,flex2,flex3,flex4,"
            "servo_angle,pitch,roll,mode\n";

        result = f_write(&log_file,
                         header,
                         sizeof(header) - 1,
                         &written);

        if (result != FR_OK ||
            written != sizeof(header) - 1) {
            f_close(&log_file);
            return;
        }
    }

    if (f_sync(&log_file) != FR_OK) {
        f_close(&log_file);
        return;
    }

    sd_ok = true;

    printf("SD logging ready\n");
}

// ---------- SPI: SD Data Logging ----------

static void storage_log(const uint16_t raw[FLEX_COUNT],
                        float angle,
                        float pitch,
                        float roll,
                        int mode) {
    if (!sd_ok)
        return;

    char buf[128];
    UINT written;

    unsigned long time_ms =
        (unsigned long)to_ms_since_boot(get_absolute_time());

    int len = snprintf(
        buf, sizeof(buf),
        "%lu,%u,%u,%u,%u,%.2f,%.2f,%.2f,%s\n",
        time_ms,
        raw[0],
        raw[1],
        raw[2],
        raw[3],
        angle,
        pitch,
        roll,
        mode == MODE_FLEX ? "FLEX" : "TILT"
    );

    if (len <= 0 || (size_t)len >= sizeof(buf))
        return;

    FRESULT result = f_write(&log_file,
                             buf,
                             (UINT)len,
                             &written);

    if (result != FR_OK || written != (UINT)len) {
        printf("SD write failed: %d\n", result);
        f_close(&log_file);
        sd_ok = false;
        return;
    }

    result = f_sync(&log_file);

    if (result != FR_OK) {
        printf("SD sync failed: %d\n", result);
        f_close(&log_file);
        sd_ok = false;
        return;
    }

    printf("SD: Data recorded\n");
}

// ==================== MAIN ====================

int main(void) {
    stdio_init_all();
    sleep_ms(3000);

    printf("ProtoPaw starting\n");

    // ---------- I2C Test Mode ----------

#if TEST_MODE_IMU

    if (!imu_init()) {
        for (;;)
            sleep_ms(1000);
    }

    for (int n = 0;; n++) {
        imu_update();

        if (n % 20 == 0) {
            imu_raw_t r;

            if (imu_read_raw(&r)) {
                printf("accel (g): %5.2f %5.2f %5.2f | gyro (deg/s): %7.1f %7.1f %7.1f | pitch %6.1f roll %6.1f\n",
                       r.ax / 16384.0f, r.ay / 16384.0f, r.az / 16384.0f,
                       r.gx / 131.0f, r.gy / 131.0f, r.gz / 131.0f,
                       imu_get_pitch(), imu_get_roll());
            }
            else {
                printf("IMU read FAILED, check wires\n");
            }
        }

        sleep_ms(10);
    }

#endif

    // ADC and PWM initialization
    flex_init();
    servo_init();

    // ---------- Raw ADC Test Mode ----------

#if TEST_MODE_RAW_ADC

    for (;;) {
        for (int i = 0; i < FLEX_COUNT; i++) {
            uint16_t raw = flex_read_raw_ch(i);

            printf("F%d raw=%4u volts=%.3f",
                   i + 1,
                   raw,
                   flex_raw_to_volts(raw));

            if (i < FLEX_COUNT - 1)
                printf(" | ");
        }

        printf("\n");
        sleep_ms(200);
    }

#endif

    // ---------- GPIO ----------

    button_init();

    // ---------- I2C ----------

    bool imu_ok = imu_init();

    if (!imu_ok)
        printf("Running FLEX mode only (no IMU)\n");

    // ---------- SPI ----------

    spi_bus_init();

    display_init();
    storage_init();

    // ---------- Flex Calibration ----------

    tft_draw_string(10, 260, "Calibrating...",
                    TFT_YELLOW, TFT_BLACK, 2);

    flex_calibrate();

    tft_fill_rect(0, 250, TFT_WIDTH, 40, TFT_BLACK);

    // ---------- Application State ----------

    int mode = MODE_FLEX;
    float filtered = 0.0f;
    unsigned int loop_count = 0;

    uint16_t raw[FLEX_COUNT] = {0};

    printf("Initialization complete\n");

    // ================= CONTROL LOOP =================

    for (;;) {

        // GPIO: Mode switching

        if (button_pressed() && imu_ok) {
            mode = (mode == MODE_FLEX)
                   ? MODE_TILT : MODE_FLEX;

            printf("Mode -> %s\n",
                   mode == MODE_FLEX ? "FLEX" : "TILT");
        }

        // ADC: Read all flex channels

        for (int i = 0; i < FLEX_COUNT; i++) {
            raw[i] = flex_read_raw_ch(i);
        }

        float bend = flex_bend_from_raw(
                         SERVO_FINGER,
                         raw[SERVO_FINGER]);

        // I2C: Read MPU6050

        float tilt = 0.0f;
        float pitch = 0.0f;
        float roll = 0.0f;

        if (imu_ok) {
            imu_update();

            tilt = imu_get_tilt();
            pitch = imu_get_pitch();
            roll = imu_get_roll();
        }

        // Select control source

        float target = (mode == MODE_FLEX)
                       ? bend : tilt;

        // Smooth servo movement

        filtered = 0.8f * filtered + 0.2f * target;

        float angle = filtered * SERVO_MAX_ANGLE;

        // PWM: Servo control

        servo_set_angle(angle);

        loop_count++;

        // SPI: TFT live telemetry

        if (loop_count % TFT_EVERY_N == 0) {
            display_update(bend,
                           pitch,
                           roll,
                           angle,
                           mode,
                           imu_ok);
        }

        // Serial: All active flex channels

        if (loop_count % PRINT_EVERY_N == 0) {
            print_fingers(raw);
        }

        // SPI: SD card recording

        if (loop_count % SD_EVERY_N == 0) {
            storage_log(raw,
                        angle,
                        pitch,
                        roll,
                        mode);
        }

        sleep_ms(LOOP_MS);
    }
}