#include "../include/spi_hal.h"
#include "../include/lan9693_spi.h"
#include "../include/lan9693_regs.h"
#include "../include/switch_statistics.h"

bool lan9693_query_init(spi_context_t* ctx, spi_setup_t *setup) {
    bool success = spi_init(ctx, setup) == 0;
    if (success) {
        int port_index = 0;
        lan9693_spi_write(ctx, REG_ADDR(VTSS_XQS_STAT_CNT_CFG), VTSS_F_XQS_STAT_CNT_CFG_DROP_COUNT_EGRESS(1)); 
        lan9693_spi_write(ctx, REG_ADDR(VTSS_XQS_STAT_CFG), VTSS_F_XQS_STAT_CFG_STAT_VIEW(port_index)); 
    } else {
        return false;
    }
}

uint32_t lan9693_query_get_chipid(spi_context_t* ctx) {
    uint32_t chip_id = 0;
    lan9693_spi_read(ctx, REG_ADDR(VTSS_DEVCPU_GCB_CHIP_ID), &chip_id); 
    return chip_id; 
}

void lan9693_query_get_switch_stats(spi_context_t* ctx, switch_stats_t* stats) {
    // tracks frames rejected at the RX MAC
    uint32_t rx_bad_bytes_cnt = 0; 
    lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_BAD_BYTES_CNT(VTSS_TO_DEV10G_0)), &rx_bad_bytes_cnt); 
    stats->rx_bad_bytes_delta = rx_bad_bytes_cnt - stats->rx_bad_bytes_prev; 
    stats->rx_bad_bytes_prev = rx_bad_bytes_cnt; 
    if (stats->rx_bad_bytes_delta > 0) { 
        lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_CRC_ERR_CNT(VTSS_TO_DEV10G_0)), stats->rx_crc_errors); 
        lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_UNDERSIZE_CNT(VTSS_TO_DEV10G_0)), stats->rx_undersize_errors); 
        lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_OVERSIZE_CNT(VTSS_TO_DEV10G_0)), stats->rx_oversize_errors); 
    }
    // tracks frames that passed MAC/CRC but discarded by the ingress analyzer
    // gi value is the port index for the ingress port
    // ri value depends on whether the switch was configured by MESA/velocityDRIVE or if its being initialized over spi
    int port_index = 0, ri = 0; 
    uint32_t frames_lsb = 0; 
    lan9693_spi_read(ctx, REG_ADDR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_LSB_CNT(port_index, ri)), frames_lsb);
    uint32_t frames_msb = 0;
    lan9693_spi_read(ctx, REG_ADDR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_LSB_CNT(port_index, ri)), frames_msb);
    stats->frames_discarded_by_ingress_analyzer = ((uint64_t)frames_lsb << 32) | frames_msb;
    // tracks frames discarded by egress queues
    // Read transmitted frames for QoS queue 'q' (0..7)
    uint64_t total_tx_frames = 0;
    uint64_t total_drop_frames = 0;
    for (int q = 0; q < 8; q++) {
        uint32_t green_tx, yellow_tx, green_drop, yellow_drop;
        REG_RD(VTSS_XQS_CNT(256 + q), &green_tx);
        REG_RD(VTSS_XQS_CNT(264 + q), &yellow_tx);
        REG_RD(VTSS_XQS_CNT(0 + q), &green_drop);
        REG_RD(VTSS_XQS_CNT(8 + q), &yellow_drop);
        total_tx_frames += (uint64_t)green_tx + yellow_tx;
        total_drop_frames += (uint64_t)green_drop + yellow_drop;
    }
    stats->frames_discarded_by_egress_queues = total_drop_frames;
}

void lan9693_query_close(spi_context_t *ctx) {
    spi_close(&ctx);
}