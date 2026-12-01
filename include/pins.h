#ifndef PINS_H
#define PINS_H

// ---------- ADC: Flex sensor ----------
#define FLEX_PIN        40
#define FLEX_ADC_CH     0

// ---------- I2C: MPU6050 IMU ----------
#define IMU_I2C         i2c0
#define IMU_SDA         4
#define IMU_SCL         5
#define IMU_ADDR        0x68

// ---------- Shared SPI0 bus ----------
#define LCD_SPI         spi0
#define SD_SPI          spi0

#define PIN_SCK         18
#define PIN_SDI         19      // MOSI
#define PIN_SDO         16      // MISO

// ---------- TFT LCD (J9) ----------
#define PIN_CS          17
#define PIN_nRESET      20
#define PIN_DC          23

// ---------- MicroSD (J10) ----------
#define SD_CS           22

// ---------- Onboard pushbuttons ----------
#define MODE_BTN_PIN    21
#define PLAY_BTN_PIN    26

// ---------- Available onboard LEDs ----------
#define LED_GREEN       24
#define LED_BLUE        25

// ---------- PWM: Servo ----------
// SERVO_PIN must be reassigned according to PCB.

#endif