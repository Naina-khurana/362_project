#ifndef SD_CARD_H
#define SD_CARD_H

#include <stdint.h>
#include <stdbool.h>

bool sd_init(void);
bool sd_read_block(uint32_t block, uint8_t *buffer);
bool sd_write_block(uint32_t block, const uint8_t *buffer);
#endif