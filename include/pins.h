// pins.h — ProtoPaw shared pin map (Proton / RP2350B)
//
// Matches the PCB in pcb362/pcb362.kicad_sch. Wire the breadboard the same way
// so the code works on both.
//
// Reserved on the Proton itself, do not reuse:
//   GP0/GP1   debug probe UART (printf over USB)
//   GP21/GP26 onboard pushbuttons (hardware debounced)
//   GP22-25   onboard LEDs (GP22 and GP23 are reused below for SD CS and TFT DC,
//             so the red and yellow LEDs will flicker; don't use them for status)
// ADC only exists on GP40-47 (ADC0-7) on the RP2350B.

#ifndef PINS_H
#define PINS_H

// ---------- ADC: flex sensor ----------
#define FLEX_PIN        40      // GP40 (first finger, used by the current code)
#define FLEX_ADC_CH     0       // GP40 = ADC0 (channel = pin - 40)
// PCB has all four flex sensors on GP40-43 = ADC0-3
#define FLEX_PIN_1      40
#define FLEX_PIN_2      41
#define FLEX_PIN_3      42
#define FLEX_PIN_4      43

// ---------- I2C: MPU6050 IMU ----------
#define IMU_I2C         i2c0
#define IMU_SDA         4       // I2C0 SDA
#define IMU_SCL         5       // I2C0 SCL
#define IMU_ADDR        0x68

// ---------- SPI0: TFT LCD + microSD share SCK/MOSI ----------
// The PCB uses SPI0 pins, so in the course lcd.c change "spi1" to "spi0".
#define LCD_SPI         spi0
#define PIN_SCK         18      // SPI0 SCK
#define PIN_SDI         19      // SPI0 TX (MOSI)
#define PIN_SDO 16  // SPI0 MISO
#define PIN_CS          17      // TFT chip select
#define PIN_DC          23      // TFT data/command
#define PIN_nRESET      20      // TFT reset

// microSD on the same bus (only if the team uses it)
#define SD_SPI          spi0
#define SD_MISO         16      // SPI0 RX
#define SD_CS           22

// ---------- PWM: servos (PCB connectors J12-J16) ----------
#define SERVO_PIN       6       // used by the current single-servo code
#define SERVO_PIN_1     6       // J12, PWM slice 3A
#define SERVO_PIN_2     7       // J13, PWM slice 3B
#define SERVO_PIN_3     8       // J14, PWM slice 4A
#define SERVO_PIN_4     9       // J15, PWM slice 4B
#define SERVO_PIN_5     10      // J16, PWM slice 5A
// Which servo is which finger (and the wrist) is up to the team.

// ---------- GPIO: mode button + status LEDs ----------
#define MODE_BTN_PIN    21      // onboard button, active high (tested)
#define LED_RED         22
#define LED_YELLOW      23
#define LED_GREEN       24
#define LED_BLUE        25
#define PLAY_BTN_PIN 26

#endif