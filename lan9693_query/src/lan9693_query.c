#include "../include/spi_hal.h"
#include "../include/lan9693_spi.h"

void run() {
    spi_context_t *ctx = NULL;
    spi_setup_t setup = {
        .active_cs_low = true,
        .idle_cs_high = true,
        .bitrate_hz = LAN9693_SPI_FREQ_HZ,
        .mode = SPI_MODE_0,
        .bytes_to_xfer = LAN9693_SPI_BYTES_TO_XFER
    };
    spi_init(&ctx, &setup); 
    spi_close(&ctx);
}