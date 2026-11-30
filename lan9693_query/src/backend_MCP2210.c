#include "../include/spi_hal.h"
#include <libusb-1.0/libusb.h>
#include <stdlib.h>
#include <string.h>

#define VID 0x04D8
#define PID 0x00DE

struct spi_context_t {
    libusb_device* device;
    libusb_device_handle* handle;
    unsigned char epout_addr;
    unsigned char epin_addr;
    ssize_t timeout_ms; 
}; 

typedef struct __attribute__((packed)) mcp2210_cfg_report_t  {
    uint8_t opcode;
    uint8_t reserved1[3];
    uint8_t bitrate[4];
    uint8_t idle_cs[2];
    uint8_t active_cs[2];
    uint8_t cs_data_delay[2];
    uint8_t cs_deasserted_delay[2];
    uint8_t subsequent_data_delay[2];
    uint8_t bytes_to_xfer[2];
    uint8_t spi_mode;
    uint8_t dc[43];
} mcp2210_cfg_report_t;

typedef struct __attribute__((packed)) mcp2210_data_report_t  {
    uint8_t opcode;
    uint8_t bytes_to_xfer;
    uint8_t reserved[2];
    uint8_t data[60];
} mcp2210_data_report_t; 

// intitializing the usb to spi adaptor with libusb
int spi_init(spi_context_t **ctx, spi_setup_t *setup) {
    int ret = libusb_init_context(NULL, LIBUSB_OPTION_MAX, 1); 
    if (ret < 0) {
        printf("libusb_init_context failed with: %s\n", libusb_error_name(ret)); 
        libusb_exit(NULL);
        exit(ret);
    }
    spi_context_t* c = calloc(1, sizeof(spi_context_t));
    libusb_device** list; 
    int devices_found = libusb_get_device_list(NULL, &list);
    if (&list == NULL) {
        printf("libusb_get_device_list failed!"); 
        libusb_exit(NULL);
        exit(1);
    }
    if (devices_found > 0) {
        for (int i = 0; i < devices_found; i++) {
            struct libusb_device_descriptor desc;
            int _ret = libusb_get_device_descriptor(list[i], &desc); 
             if (_ret < 0) {
                printf("libusb_get_device_descriptor failed with: %s\n", libusb_error_name(_ret)); 
                libusb_exit(NULL);
                exit(_ret);
            }
            // inspect descriptor to identify if its the usb to serial adaptor
            // can add a more thorough check later
            if (desc.idProduct == PID && desc.idVendor == VID) {
                if (desc.bDeviceClass == LIBUSB_CLASS_HID) {
                    // found device!
                    c->device = list[i]; 
                    int ret = libusb_open(c->device, c->handle); 
                    if (ret != 0) {
                        printf("libusb_open failed with: %s\n", libusb_error_name(ret));
                        libusb_close(c->handle); 
                        libusb_exit(NULL); 
                        exit(ret);
                    }
                    // use libusb_endpoint_descriptor to access the endpoint address and fill out endpoint_addr with that
                    struct libusb_config_descriptor* config; 
                    libusb_get_active_config_descriptor(c->device, &config); 
                    if (config->bDescriptorType == LIBUSB_DT_HID) {
                        struct libusb_interface intf = config->interface[0]; 
                        if (intf.num_altsetting > 0) {
                            struct libusb_interface_descriptor *desc = intf.altsetting; 
                            int endpoints = desc->bNumEndpoints;
                            if (endpoints >= 2) { 
                                if (desc->endpoint[0].bEndpointAddress & LIBUSB_ENDPOINT_IN) {
                                    c->epin_addr = desc->endpoint[0].bEndpointAddress;
                                } else {
                                    c->epout_addr = desc->endpoint[0].bEndpointAddress;
                                }
                                if (desc->endpoint[1].bEndpointAddress & LIBUSB_ENDPOINT_IN) {
                                    c->epin_addr = desc->endpoint[1].bEndpointAddress;
                                } else {
                                    c->epout_addr = desc->endpoint[1].bEndpointAddress;
                                }
                            }                            
                        }
                    } 
                    ret = libusb_set_auto_detach_kernel_driver(c->handle, 1);
                    if (ret == LIBUSB_ERROR_NOT_SUPPORTED) {
                        printf("Kernel detachment not supported on this platform\n");
                    }
                    ret = libusb_claim_interface(c->handle, 0);
                    if (ret != 0) {
                        printf("libusb_claim_interface failed with: %s\n", libusb_error_name(ret)); 
                        libusb_close(c->handle); 
                        libusb_exit(NULL);
                        exit(ret);
                    }
                    break;
                } 
            } 
        }
        if (c->device == NULL || c->handle == NULL) {
            printf("Could not find device!");
            libusb_exit(NULL);
            exit(1); 
        }
        libusb_close(c->handle); 
    } else {
        printf("No devices found!");
        libusb_exit(NULL);
        exit(1); 
    }
    mcp2210_cfg_report_t setup_xfer = {0}; 
    setup_xfer.bitrate[3] = setup->bitrate_hz & 0xFF; 
    setup_xfer.bitrate[2] = (setup->bitrate_hz >> 1) & 0xFF;
    setup_xfer.bitrate[1] = (setup->bitrate_hz >> 2) & 0xFF; 
    setup_xfer.bitrate[0] = (setup->bitrate_hz >> 3) & 0xFF;
    setup_xfer.active_cs[0] = setup->active_cs_low? 0x00 : 0xFF;
    setup_xfer.active_cs[1] = setup->active_cs_low? 0x00 : 0xFF;
    setup_xfer.idle_cs[0] = setup->idle_cs_high? 0xFF : 0x00;
    setup_xfer.idle_cs[1] = setup->idle_cs_high? 0xFF : 0x00; 
    setup_xfer.spi_mode = setup->mode;
    c->timeout_ms = setup->timeout_ms; 
    int xferred_bytes = 0; 
    libusb_interrupt_transfer(c->handle, c->epout_addr, &setup_xfer, sizeof(setup_xfer), &xferred_bytes, setup->timeout_ms);   
    if (xferred_bytes != sizeof(setup_xfer)) {
        printf("SPI transfer failed!");
    }
    *ctx = c; 
    return 0; 
}

// returns the number of bytes successfully transferred or -1 if receive failed
int spi_xfer(spi_context_t *ctx, const uint8_t *tx, uint8_t *rx, size_t len) {
    mcp2210_data_report_t data_xfer = {0};
    data_xfer.bytes_to_xfer = len;
    memcpy(data_xfer.data, tx, len); 
    int xferred_bytes = 0;
    libusb_interrupt_transfer(ctx->handle, ctx->epout_addr, &data_xfer, sizeof(data_xfer), &xferred_bytes, ctx->timeout_ms);    
    // add rx here
    return xferred_bytes;
}

void spi_close(spi_context_t **ctx) {
    spi_context_t* c = *ctx;
    libusb_release_interface(c->handle, 0);
    libusb_close(c->handle); 
    libusb_exit(NULL);
    free(c);
    *ctx = NULL; 
}
