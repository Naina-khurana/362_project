#ifndef SPI_H
#define SPI_H

#include <stdint.h>

void spi_bus_init(void);
void spi_bus_set_speed(uint32_t baudrate);
uint8_t spi_transfer(uint8_t data);

#endif