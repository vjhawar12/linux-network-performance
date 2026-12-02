#ifndef LAN9693_REGS_H
#define LAN9693_REGS_H

#include <stdint.h>
#include <stdio.h>

static inline uint32_t fa_ioreg(
    uint32_t t, uint32_t o, uint32_t gi, uint32_t gw, 
    uint32_t ri, uint32_t rw, uint32_t gc, uint32_t rc
) {
    if ((gi >= gc) || (ri >= rc)) {
        fprintf(stderr, __FILE__, __LINE__, "Illegal register address!");
        return 0xffffffff;
    }
    return (t + (o) + ((gi) * (gw)) + (ri) + (rw));
}

#define IOREG(t, o, gi, gw, ri, rw, gc, rc) fa_ioreg(t, o, gi, gw, ri, rw, gc, rc)
#define REG_ADDR(p) IOREG(p)
#define FA_REG(...) __VA_ARGS__

#define VTSS_FLA_IO_ORIGIN1_OFFSET  0x02000000U
#define VTSS_FLA_IO_OFFSET1(offset) (VTSS_FLA_IO_ORIGIN1_OFFSET + (offset))
#define VTSS_TO_DEVCPU_GCB (VTSS_FLA_IO_OFFSET1(0x00010000U) >> 2U)
#define VTSS_DEVCPU_GCB_CHIP_ID FA_REG(VTSS_TO_DEVCPU_GCB,0U,0U,0U,0U,0U,1U,1U)
#define VTSS_DEV10G_RX_IN_BYTES_CNT(target) FA_REG(target,93U,0U,0U,0U,0U,1U,1U)
#define VTSS_DEV10G_RX_OK_BYTES_CNT(target) FA_REG(target,93U,0U,0U,0U,2U,1U,1U)
#define VTSS_DEV10G_TX_OUT_BYTES_CNT(target) FA_REG(target,93U,0U,0U,0U,6U,1U,1U)
#define VTSS_DEV10G_TX_OK_BYTES_CNT(target) FA_REG(target,93U,0U,0U,0U,8U,1U,1U)
#define VTSS_DEV10G_RX_UC_CNT(target) FA_REG(target,15U,0U,0U,0U,3U,1U,1U)
#define VTSS_DEV10G_TX_UC_CNT(target) FA_REG(target,15U,0U,0U,0U,22U,1U,1U)
#define VTSS_DEV10G_RX_MC_CNT(target) FA_REG(target,15U,0U,0U,0U,4U,1U,1U)
#define VTSS_DEV10G_TX_MC_CNT(target) FA_REG(target,15U,0U,0U,0U,23U,1U,1U)
#define VTSS_DEV10G_RX_BC_CNT(target) FA_REG(target,15U,0U,0U,0U,5U,1U,1U)
#define VTSS_DEV10G_TX_BC_CNT(target) FA_REG(target,15U,0U,0U,0U,24U,1U,1U)
#define VTSS_DEV10G_RX_CRC_ERR_CNT(target) FA_REG(target,15U,0U,0U,0U,6U,1U,1U)
#define VTSS_DEV10G_RX_SYMBOL_ERR_CNT(target) FA_REG(target,15U,0U,0U,0U,0U,1U,1U)
#define VTSS_DEV10G_RX_BAD_BYTES_CNT(target) FA_REG(target,93U,0U,0U,0U,4U,1U,1U)
#define VTSS_DEV10G_RX_UNDERSIZE_CNT(target) FA_REG(target,15U,0U,0U,0U,7U,1U,1U)
#define VTSS_DEV10G_RX_OVERSIZE_CNT(target) FA_REG(target,15U,0U,0U,0U,11U,1U,1U)
#define VTSS_DEV10G_RX_FRAGMENTS_CNT(target) FA_REG(target,15U,0U,0U,0U,8U,1U,1U)
#define VTSS_DEV10G_RX_JABBERS_CNT(target) FA_REG(target,15U,0U,0U,0U,12U,1U,1U)
#define VTSS_DEV10G_RX_IN_RANGE_LEN_ERR_CNT(target) FA_REG(target,15U,0U,0U,0U,9U,1U,1U)
#define VTSS_DEV10G_RX_OUT_OF_RANGE_LEN_ERR_CNT(target) FA_REG(target,15U,0U,0U,0U,10U,1U,1U)
#define VTSS_DEV10G_RX_UNSUP_OPCODE_CNT(target) FA_REG(target,15U,0U,0U,0U,2U,1U,1U)
#define VTSS_DEV10G_RX_PAUSE_CNT(target) FA_REG(target,15U,0U,0U,0U,1U,1U,1U)
#define VTSS_DEV10G_TX_PAUSE_CNT(target) FA_REG(target,15U,0U,0U,0U,21U,1U,1U)
#define VTSS_TO_XQS (VTSS_FLA_IO_OFFSET1(0x000c0000U) >> 2U)
#define VTSS_XQS_STAT_CFG  FA_REG(VTSS_TO_XQS,1436U,0U,0U,0U,215U,1U,1U)
#define VTSS_XQS_CNT(gi) FA_REG(VTSS_TO_XQS,0U,gi,1U,0U,0U,1024U,1U)
#define VTSS_BITMASK(x) ((1U << (x)) - 1)
#define VTSS_ENCODE_BITFIELD(x,o,w) (((x) & VTSS_BITMASK(w)) << (o))
#define VTSS_F_XQS_STAT_CFG_STAT_VIEW(x) VTSS_ENCODE_BITFIELD(x,5U,10U)
#define VTSS_XQS_STAT_CNT_CFG FA_REG(VTSS_TO_XQS,1436U,0U,0U,0U,0U,1U,1U)
#define VTSS_F_XQS_STAT_CNT_CFG_DROP_COUNT_EGRESS(x) VTSS_ENCODE_BITFIELD(x,0U,1U)

#endif