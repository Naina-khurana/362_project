#include "spi.h"
#include "pins.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"

void spi_bus_init(void)
{
    // Deselect TFT
    gpio_init(PIN_CS);
    gpio_pull_up(PIN_CS);
    gpio_put(PIN_CS, 1);
    gpio_set_dir(PIN_CS, GPIO_OUT);

    // Deselect SD card
    gpio_init(SD_CS);
    gpio_pull_up(SD_CS);
    gpio_put(SD_CS, 1);
    gpio_set_dir(SD_CS, GPIO_OUT);

    // Initialize SPI0 at 400 kHz
    spi_init(spi0, 400000);

    gpio_set_function(PIN_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_SDI, GPIO_FUNC_SPI);
    gpio_set_function(PIN_SDO, GPIO_FUNC_SPI);
    gpio_pull_up(PIN_SDO);

    spi_set_format(
        spi0,
        8,
        SPI_CPOL_0,
        SPI_CPHA_0,
        SPI_MSB_FIRST
    );
}

void spi_bus_set_speed(uint32_t baudrate)
{
    spi_set_baudrate(spi0, baudrate);
}

uint8_t spi_transfer(uint8_t data)
{
    uint8_t received;

    spi_write_read_blocking(
        spi0, &data, &received, 1
    );

    return received;
}