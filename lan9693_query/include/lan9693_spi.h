#ifndef LAN9693_SPI_H
#define LAN9693_SPI_H

#include <stdint.h>

// copied from mesa/demo/main.c
const uint16_t LAN9693_SPI_FREQ_HZ = 5000000;
const uint8_t LAN9693_SPI_ADDRESS_BYTES = 3;
const uint8_t LAN9693_SPI_DATA_BYTES = 4;
const uint8_t LAN9693_SPI_PADDING = 1;
const uint8_t LAN9693_SPI_READ_BYTES = LAN9693_SPI_ADDRESS_BYTES + LAN9693_SPI_PADDING + LAN9693_SPI_DATA_BYTES;
const uint8_t LAN9693_SPI_WRITE_BYTES = LAN9693_SPI_ADDRESS_BYTES + LAN9693_SPI_DATA_BYTES;
// using SPI_READ_BYTES for the actual number of bytes to transfer during both read/write transactions
// because its simpler to have a constant number (especially for mcp2210 adaptor) and the lan9693
// should ignore the extra trailing byte during write
// however this needs to be verified
const uint8_t LAN9693_SPI_BYTES_TO_XFER = LAN9693_SPI_READ_BYTES;

#endif