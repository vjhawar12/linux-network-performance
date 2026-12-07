// SPI HAL

#ifndef SPI_HAL_H
#define SPI_HAL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <sys/types.h>

typedef enum spi_ret_t {
    SPI_TRANSFER_FINISHED = (1U << 0),
    SPI_RETRIES_EXCEEDED  = (1U << 1),
    SPI_WAITING_FOR_DATA  = (1U << 2),
    SPI_BUS_OWNED         = (1U << 3),
    SPI_SETUP_FAILED      = (1U << 4),
    SPI_SETUP_SUCCESS     = (1U << 5),
    SPI_ERR_UNKNOWN       = (1U << 6),
    SPI_TRANFER_FAILED    = (1U << 7)
} spi_ret_t;

typedef enum spi_mode_t {
    SPI_MODE_0,
    SPI_MODE_1,
    SPI_MODE_2,
    SPI_MODE_3
} spi_mode_t; 

typedef struct spi_setup_t {
    spi_mode_t mode;
    uint32_t bitrate_hz;
    uint16_t bytes_to_xfer;
    bool active_cs_low; 
    bool idle_cs_high;
    ssize_t timeout_ms; 
} spi_setup_t; 

// forward declaration of spi_context_t, itentionally making it an opaque type
// so that it's used internally by the backend while main.c just holds onto the pointer
// this is an incomplete type in translation units that don't include the definition
typedef struct spi_context_t spi_context_t; 

spi_ret_t spi_init(spi_context_t **ctx, spi_setup_t *setup);
spi_ret_t spi_xfer(spi_context_t *ctx, const uint8_t *tx, uint8_t *rx, size_t len, int *xferred_bytes); 
void spi_close(spi_context_t **ctx);

#endif