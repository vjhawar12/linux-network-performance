#include "../include/spi_hal.h"
#include "../include/lan9693_spi.h"
#include "../include/lan9693_regs.h"
#include "../include/switch_statistics.h"

static spi_context_t *ctx = NULL;
static spi_setup_t setup = {
    .active_cs_low = true,
    .idle_cs_high = true,
    .bitrate_hz = LAN9693_SPI_FREQ_HZ,
    .mode = SPI_MODE_0,
    .bytes_to_xfer = LAN9693_SPI_BYTES_TO_XFER
};

static switch_stats_t switch_stats = {0};

bool lan9693_query_init() {
    return spi_init(&ctx, &setup) == 0;
}

uint32_t lan9693_query_get_chipid() {
    uint32_t chip_id = 0;
    lan9693_spi_read(ctx, REG_ADDR(VTSS_DEVCPU_GCB_CHIP_ID), &chip_id); 
    return chip_id; 
}

switch_stats_t lan9693_query_get_switch_stats() {
    // tracks frames rejected at the RX MAC
    uint32_t rx_bad_bytes_cnt = 0; 
    lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_BAD_BYTES_CNT(VTSS_TO_DEV10G_0)), &rx_bad_bytes_cnt); 
    switch_stats.rx_bad_bytes_delta = rx_bad_bytes_cnt - switch_stats.rx_bad_bytes_prev; 
    switch_stats.rx_bad_bytes_prev = rx_bad_bytes_cnt; 
    if (switch_stats.rx_bad_bytes_delta > 0) { 
        lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_CRC_ERR_CNT(VTSS_TO_DEV10G_0)), &switch_stats.rx_crc_errors); 
        lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_UNDERSIZE_CNT(VTSS_TO_DEV10G_0)), &switch_stats.rx_undersize_errors); 
        lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_OVERSIZE_CNT(VTSS_TO_DEV10G_0)), &switch_stats.rx_oversize_errors); 
    }
    // tracks frames that passed MAC/CRC but discarded by the ingress analyzer
    // gi value is the port index for the ingress port 
    // ri value depends on whether the switch was configured by MESA/velocityDRIVE or if its being initialized over spi
    int gi, ri; 
    lan9693_spi_read(ctx, REG_ADDR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_LSB_CNT(gi, ri)), &switch_stats.frames_discarded_by_ingress_analyzer);
    // tracks frames dropped by egress port queues
    return switch_stats;
}

void lan9693_query_close() {
    spi_close(&ctx);
}