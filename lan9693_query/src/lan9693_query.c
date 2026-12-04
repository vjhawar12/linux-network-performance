#include "../include/spi_hal.h"
#include "../include/lan9693_spi.h"
#include "../include/lan9693_regs.h"
#include "../include/switch_statistics.h"

/* 
switch_settings_t port0_cfg = {
    .port_idx          = 0,
    .mac_target        = VTSS_TO_DEV10G_0,
    .is_10g            = true,
    .ana_drop_slot     = 0,
    .xqs_stat_view     = 0,
    .xqs_cnt_idx       = 0,
    .spi_padding_bytes = 1,
};
*/

spi_ret_t lan9693_query_init(spi_context_t *ctx) {
    spi_ret_t ret = 0; 
    ret |= lan9693_spi_write(ctx, REG_ADDR(VTSS_XQS_STAT_CFG), VTSS_F_XQS_STAT_CFG_STAT_CLEAR_SHOT(0));
    ret |= lan9693_spi_write(ctx, REG_ADDR(VTSS_XQS_STAT_CNT_CFG), VTSS_F_XQS_STAT_CNT_CFG_DROP_COUNT_EGRESS(1)); 
    // use the following 2 register writes if velocitydrive/mesa is configuring the switch
    ret |= lan9693_spi_write(
        ctx, 
        REG_ADDR(
            VTSS_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK(
                REG_CNT_ANA_AC_PORT_FILTER
            )
        ),
        VTSS_F_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK_GLOBAL_EVENT_MASK(0x30001)
    );
    // count policer drops
    ret |= lan9693_spi_write(
        ctx, 
        REG_ADDR(
            VTSS_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK(
                REG_CNT_ANA_AC_PORT_POLICER_DROPS
            )
        ),
        VTSS_F_ANA_AC_STAT_GLOBAL_CFG_PORT_STAT_GLOBAL_EVENT_MASK_GLOBAL_EVENT_MASK(0xf0f0)
    ); 
    return ret;
}

uint32_t lan9693_query_get_chipid(spi_context_t *ctx) {
    uint32_t chip_id = 0;
    spi_ret_t ret = lan9693_spi_read(ctx, REG_ADDR(VTSS_DEVCPU_GCB_CHIP_ID), &chip_id); 
    if (ret == SPI_TRANSFER_FINISHED) {
        return chip_id;
    } 
    return ret; 
}

spi_ret_t lan9693_query_update_switch_stats(spi_context_t *ctx, switch_stats_t *stats, const port_conf_t *cnf) {
    // selecting the port from port_conf_t *cnf
    spi_ret_t ret = 0;
    static bool start = true;
    ret |= lan9693_spi_write(ctx, REG_ADDR(VTSS_XQS_STAT_CFG), VTSS_F_XQS_STAT_CFG_STAT_VIEW(cnf->port_index)); 
    // tracks frames rejected at the RX MAC
    uint32_t rx_bad_bytes_cnt = 0; 
    if (cnf->is_10g) {
        ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_BAD_BYTES_CNT(cnf->mac_target)), &rx_bad_bytes_cnt); 
        stats->rx_bad_bytes_delta = rx_bad_bytes_cnt - stats->rx_bad_bytes_prev; 
        stats->rx_bad_bytes_prev = rx_bad_bytes_cnt; 
        if (start || stats->rx_bad_bytes_delta > 0) { 
            ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_CRC_ERR_CNT(cnf->mac_target)), &(stats->rx_crc_errors)); 
            ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_UNDERSIZE_CNT(cnf->mac_target)), &(stats->rx_undersize_errors)); 
            ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_DEV10G_RX_OVERSIZE_CNT(cnf->mac_target)), &(stats->rx_oversize_errors)); 
            start = false;
        }
    } else {
        ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_ASM_RX_BAD_BYTES_CNT(cnf->mac_target)), &rx_bad_bytes_cnt); 
        stats->rx_bad_bytes_delta = rx_bad_bytes_cnt - stats->rx_bad_bytes_prev; 
        stats->rx_bad_bytes_prev = rx_bad_bytes_cnt; 
        if (start || stats->rx_bad_bytes_delta > 0) { 
            ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_ASM_RX_CRC_ERR_CNT(cnf->mac_target)), &(stats->rx_crc_errors)); 
            ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_ASM_RX_UNDERSIZE_CNT(cnf->mac_target)), &(stats->rx_undersize_errors)); 
            ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_ASM_RX_OVERSIZE_CNT(cnf->mac_target)), &(stats->rx_oversize_errors)); 
            start = false;
        }
    }
    // tracks frames that passed MAC/CRC but discarded by the ingress analyzer
    // gi value is the port index for the ingress port
    // ri value depends on whether the switch was configured by MESA/velocityDRIVE or if its being initialized over spi
    uint32_t frames_lsb = 0; 
    ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_LSB_CNT(cnf->port_index, cnf->ana_drop_slot)), &frames_lsb);
    uint32_t frames_msb = 0;
    ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_ANA_AC_STAT_CNT_CFG_PORT_STAT_MSB_CNT(cnf->port_index, cnf->ana_drop_slot)), &frames_msb);
    stats->frames_discarded_by_ingress_analyzer = ((uint64_t)frames_msb << 32) | frames_lsb;
    // tracks frames discarded by egress queues
    // Read transmitted frames for QoS queue 'q' (0..7)
    uint64_t total_drop_frames = 0;
    for (int q = 0; q < 8; q++) {
        uint32_t green_drop = 0, yellow_drop = 0;
        ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_XQS_CNT(0 + q)), &green_drop);
        ret |= lan9693_spi_read(ctx, REG_ADDR(VTSS_XQS_CNT(8 + q)), &yellow_drop);
        total_drop_frames += (uint64_t)green_drop + yellow_drop;
    }
    stats->frames_discarded_by_egress_queues = total_drop_frames;
    return ret;
}

uint64_t get_aggregate_switch_stats(switch_stats_t *stats) {
    return (
        stats->frames_discarded_by_egress_queues + 
        stats->frames_discarded_by_ingress_analyzer + 
        stats->rx_crc_errors + 
        stats->rx_oversize_errors + 
        stats->rx_undersize_errors
    ); 
}
