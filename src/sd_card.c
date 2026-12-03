#include "sd_card.h"
#include "spi.h"
#include "pins.h"
#include "pico/stdlib.h"
#include <stdio.h>

static bool sd_ready = false;

static void sd_select(void)
{
    gpio_put(PIN_CS, 1);
    gpio_put(SD_CS, 0);
    spi_transfer(0xFF);
}

static void sd_deselect(void)
{
    gpio_put(SD_CS, 1);
    spi_transfer(0xFF);
}

static uint8_t sd_command(
    uint8_t cmd,
    uint32_t arg,
    uint8_t crc
)
{
    sd_deselect();
    sd_select();

    spi_transfer(0x40 | cmd);
    spi_transfer(arg >> 24);
    spi_transfer(arg >> 16);
    spi_transfer(arg >> 8);
    spi_transfer(arg);
    spi_transfer(crc);

    for (int i = 0; i < 10; i++)
    {
        uint8_t response = spi_transfer(0xFF);

        if (!(response & 0x80)) {
            printf("CMD%u response: 0x%02X\n", cmd, response);
            return response;
        }
    }
    printf("CMD%u: No response\n", cmd);
    return 0xFF;
}

bool sd_init(void)
{
    sd_ready = false;

    spi_bus_set_speed(100000);
    gpio_put(PIN_CS, 1);
    gpio_put(SD_CS, 1);

    sleep_ms(100);

    // At least 74 clock cycles with CS high
    for (int i = 0; i < 10; i++)
        spi_transfer(0xFF);

    // CMD0: Enter SPI idle state
    if (sd_command(0, 0, 0x95) != 0x01)
        goto fail;

    // CMD8: Check SD version and voltage
    if (sd_command(8, 0x1AA, 0x87) != 0x01)
        goto fail;

    uint8_t r7[4];

    for (int i = 0; i < 4; i++)
        r7[i] = spi_transfer(0xFF);

    if (r7[2] != 0x01 || r7[3] != 0xAA)
        goto fail;

    // ACMD41: Initialize SDHC card
    uint8_t response = 0xFF;

    for (int i = 0; i < 200; i++)
    {
        uint8_t r = sd_command(55, 0, 0x01);

        if (r > 0x01)
            goto fail;

        response = sd_command(
            41, 0x40000000, 0x01
        );

        if (response == 0x00)
            break;

        if (response != 0x01)
            goto fail;

        sleep_ms(10);
    }

    if (response != 0x00)
        goto fail;

    // CMD58: Read OCR register
    if (sd_command(58, 0, 0x01) != 0x00)
        goto fail;

    uint8_t ocr[4];

    for (int i = 0; i < 4; i++)
        ocr[i] = spi_transfer(0xFF);

    // Verify high-capacity card
    if ((ocr[0] & 0xC0) != 0xC0)
        goto fail;

    sd_deselect();

    spi_bus_set_speed(4000000);

    sd_ready = true;
    return true;

fail:
    sd_deselect();
    return false;
}

bool sd_read_block(uint32_t block, uint8_t *buffer)
{
    if (!sd_ready || buffer == NULL)
        return false;

    spi_bus_set_speed(4000000);

    // CMD17: Read single block
    if (sd_command(17, block, 0x01) != 0x00)
    {
        sd_deselect();
        return false;
    }

    uint8_t token = 0xFF;

    absolute_time_t timeout =
        make_timeout_time_ms(500);

    while (!time_reached(timeout))
    {
        token = spi_transfer(0xFF);

        if (token != 0xFF)
            break;
    }

    if (token != 0xFE)
    {
        sd_deselect();
        return false;
    }

    // Read 512 bytes
    for (int i = 0; i < 512; i++)
        buffer[i] = spi_transfer(0xFF);

    // Discard CRC
    spi_transfer(0xFF);
    spi_transfer(0xFF);

    sd_deselect();

    return true;
}

bool sd_write_block(uint32_t block, const uint8_t *buffer)
{
    if (!sd_ready)
        return false;

    spi_bus_set_speed(4000000);

    // CMD24: Write a single 512-byte sector
    if (sd_command(24, block, 0x01) != 0x00)
    {
        sd_deselect();
        return false;
    }

    spi_transfer(0xFF);

    // Start block token
    spi_transfer(0xFE);

    // Send 512 bytes
    for (int i = 0; i < 512; i++)
        spi_transfer(buffer[i]);

    // Dummy CRC
    spi_transfer(0xFF);
    spi_transfer(0xFF);

    // Check data acceptance
    uint8_t response = spi_transfer(0xFF);

    if ((response & 0x1F) != 0x05)
    {
        sd_deselect();
        return false;
    }

    // Wait until card finishes writing
    absolute_time_t timeout = make_timeout_time_ms(2000);

    while (spi_transfer(0xFF) != 0xFF)
    {
        if (time_reached(timeout))
        {
            sd_deselect();
            return false;
        }
    }

    sd_deselect();
    return true;
}