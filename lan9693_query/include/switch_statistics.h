#ifndef SWITCH_STATISTICS_H
#define SWITCH_STATISTICS_H

#include <stdint.h>
#include <stdbool.h>

typedef struct switch_stats_t {
    uint32_t rx_bad_bytes_delta;
    uint32_t rx_bad_bytes_prev;
    uint32_t rx_crc_errors;
    uint32_t rx_undersize_errors;
    uint32_t rx_oversize_errors;
    uint64_t frames_discarded_by_ingress_analyzer;
    uint64_t frames_discarded_by_egress_queues;
} switch_stats_t;

typedef struct port_conf_t {
    uint8_t  port_index;
    uint32_t mac_target;
    bool     is_10g;
    uint8_t  ana_drop_slot;
    uint32_t xqs_stat_view;  
    uint32_t xqs_cnt_idx;
} port_conf_t; 

bool lan9693_query_init(spi_context_t *ctx, spi_setup_t *setup, const port_conf_t *cnf);  
uint32_t lan9693_query_get_chipid(spi_context_t *ctx); 
void lan9693_query_get_switch_stats(spi_context_t *ctx, switch_stats_t *stats, const port_conf_t *cnf); 
void lan9693_query_close(spi_context_t *ctx); 

#endif