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

bool lan9693_query_init(spi_context_t* ctx, spi_setup_t *setup);  
uint32_t lan9693_query_get_chipid(spi_context_t* ctx); 
void lan9693_query_get_switch_stats(spi_context_t* ctx, switch_stats_t* stats); 
void lan9693_query_close(spi_context_t *ctx); 

#endif