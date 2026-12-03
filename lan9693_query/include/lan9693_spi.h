#ifndef LAN9693_SPI_H
#define LAN9693_SPI_H

#include <stdint.h>

// copied from mesa/demo/main.c
#define LAN9693_SPI_FREQ_HZ 5000000
#define LAN9693_SPI_ADDRESS_BYTES 3
#define LAN9693_SPI_DATA_BYTES 4
#define LAN9693_SPI_PADDING 1
#define LAN9693_SPI_READ_BYTES (LAN9693_SPI_ADDRESS_BYTES + LAN9693_SPI_PADDING + LAN9693_SPI_DATA_BYTES)
#define LAN9693_SPI_WRITE_BYTES (LAN9693_SPI_ADDRESS_BYTES + LAN9693_SPI_DATA_BYTES)
// using SPI_READ_BYTES for the actual number of bytes to transfer during both read/write transactions
// because its simpler to have a constant number (especially for mcp2210 adaptor) and the lan9693
// should ignore the extra trailing byte during write
// however this needs to be verified
#define LAN9693_SPI_BYTES_TO_XFER LAN9693_SPI_READ_BYTES

// forward declaration of incomplete type
typedef struct spi_context_t spi_context_t; 
typedef enum spi_ret_t spi_ret_t; 

spi_ret_t lan9693_spi_read(spi_context_t* ctx, const uint32_t addr, uint32_t *const value);
spi_ret_t lan9693_spi_write(spi_context_t* ctx, const uint32_t addr, const uint32_t value);

#endif