#include "../include/lan9693_spi.h"
#include "../include/spi_hal.h"
#include <string.h>
#include "../include/log.h"
#include <stdio.h>

#define TO_SPI(_a_) (_a_ & 0x007FFFFF) /* 23 bit SPI address */

// return 0 for success
spi_ret_t lan9693_spi_read(spi_context_t* ctx, const uint32_t addr, uint32_t *const value) {
    uint8_t     tx[LAN9693_SPI_BYTES_TO_XFER] = {0};
    uint8_t     rx[sizeof(tx)] = {0};
    uint32_t    siaddr = TO_SPI(addr);
    spi_ret_t   ret = 0;
    int         xferred_bytes = 0;
    memset(tx, 0xff, sizeof(tx));
    tx[0] = (uint8_t)(siaddr >> 16);
    tx[1] = (uint8_t)(siaddr >> 8);
    tx[2] = (uint8_t)(siaddr >> 0);
    ret = spi_xfer(ctx, tx, rx, LAN9693_SPI_BYTES_TO_XFER, &xferred_bytes);
    if (xferred_bytes != LAN9693_SPI_BYTES_TO_XFER) {
        LOG("# bytes expected: %d; received %d", LAN9693_SPI_BYTES_TO_XFER, xferred_bytes); 
        ret = SPI_TRANFER_FAILED; 
    } else {
        uint32_t rxword = (rx[3 + LAN9693_SPI_PADDING] << 24) | (rx[4 + LAN9693_SPI_PADDING] << 16) |
                      (rx[5 + LAN9693_SPI_PADDING] << 8) | (rx[6 + LAN9693_SPI_PADDING] << 0);
        *value = rxword;
        LOG(
            "RX: %02x %02x %02x-%02x %02x %02x %02x", 
            tx[0], tx[1], tx[2], rx[3 + LAN9693_SPI_PADDING],
            rx[4 + LAN9693_SPI_PADDING], rx[5 + LAN9693_SPI_PADDING], 
            rx[6 + LAN9693_SPI_PADDING]
        );
    }
    return ret;
}

spi_ret_t lan9693_spi_write(spi_context_t* ctx, const uint32_t addr, const uint32_t value) {
    uint8_t     tx[LAN9693_SPI_BYTES_TO_XFER] = {0};
    uint8_t     rx[sizeof(tx)] = {0};
    uint32_t    siaddr = TO_SPI(addr);
    int         xferred_bytes = 0;
    spi_ret_t   ret = 0;
    tx[0] = (uint8_t)(0x80 | (siaddr >> 16));
    tx[1] = (uint8_t)(siaddr >> 8);
    tx[2] = (uint8_t)(siaddr >> 0);
    tx[3] = (uint8_t)(value >> 24);
    tx[4] = (uint8_t)(value >> 16);
    tx[5] = (uint8_t)(value >> 8);
    tx[6] = (uint8_t)(value >> 0);
    LOG("TX: %02x %02x %02x-%02x %02x %02x %02x", tx[0], tx[1], tx[2], tx[3], tx[4], tx[5], tx[6]);
    ret = spi_xfer(ctx, tx, rx, LAN9693_SPI_BYTES_TO_XFER, &xferred_bytes);
    if (xferred_bytes != LAN9693_SPI_BYTES_TO_XFER) {
        LOG("# bytes expected: %d; transmitted %d", LAN9693_SPI_BYTES_TO_XFER, xferred_bytes); 
        ret = SPI_TRANFER_FAILED; 
    }
    return ret;
}