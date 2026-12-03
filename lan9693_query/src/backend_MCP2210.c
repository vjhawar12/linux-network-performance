#include "../include/spi_hal.h"
#include "../include/lan9693_spi.h"
#include <libusb-1.0/libusb.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define VID 0x04D8
#define PID 0x00DE

struct spi_context_t {
    libusb_device* device;
    libusb_device_handle* handle;
    unsigned char epout_addr;
    unsigned char epin_addr;
    ssize_t timeout_ms; 
}; 

typedef struct __attribute__((packed)) mcp2210_chip_settings {
    uint8_t opcode; 
    uint8_t reserved1[3];
    uint8_t gp_pin_designation[9];
    uint8_t gpio_output[2];
    uint8_t gpio_dir[2];
    uint8_t other;
    uint8_t reserved[46]; 
} mcp2210_chip_settings;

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

typedef struct __attribute__((packed)) mcp2210_data_recvd_t {
    uint8_t opcode;
    uint8_t success;
    uint8_t num_bytes_recvd;
    uint8_t status;
    uint8_t data[60]; 
} mcp2210_data_recvd_t; 

// intitializing the usb to spi adaptor with libusb
spi_ret_t spi_init(spi_context_t **ctx, spi_setup_t *setup) {
    struct libusb_init_option opts[] = {
        {
            .option = LIBUSB_OPTION_LOG_LEVEL,
            .value = { .ival = LIBUSB_LOG_LEVEL_WARNING },
        },
    };
    int ret = libusb_init_context(NULL, opts, 1); 
    if (ret < 0) {
        printf("libusb_init_context failed with: %s\n", libusb_error_name(ret)); 
        libusb_exit(NULL);
        return ret; 
    }
    spi_context_t* c = (spi_context_t*)calloc(1, sizeof(spi_context_t));
    libusb_device** list = NULL; 
    int devices_found = libusb_get_device_list(NULL, &list);
    if (devices_found > 0) {
        for (int i = 0; i < devices_found; i++) {
            struct libusb_device_descriptor desc;
            int _ret = libusb_get_device_descriptor(list[i], &desc); 
            if (_ret < 0) {
                printf("libusb_get_device_descriptor failed with: %s\n", libusb_error_name(_ret)); 
                libusb_exit(NULL);
                return _ret;
            }
            // inspect descriptor to identify if its the usb to serial adaptor
            // can add a more thorough check later
            if (desc.idProduct == PID && desc.idVendor == VID) {
                // found device!
                c->device = list[i]; 
                int ret = libusb_open(c->device, &c->handle); 
                if (ret != 0) {
                    printf("libusb_open failed with: %s\n", libusb_error_name(ret));
                    libusb_close(c->handle); 
                    libusb_exit(NULL); 
                    return ret;
                }
                // use libusb_endpoint_descriptor to access the endpoint address and fill out endpoint_addr with that
                struct libusb_config_descriptor* config = NULL; 
                libusb_get_active_config_descriptor(c->device, &config); 
                struct libusb_interface intf = config->interface[0]; 
                if (intf.num_altsetting > 0) {
                    const struct libusb_interface_descriptor *desc = intf.altsetting; 
                    if (desc->bInterfaceClass == LIBUSB_CLASS_HID) {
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
                    return ret;
                }
                break;
            } 
        }
        if (c->device == NULL || c->handle == NULL) {
            printf("Could not find device!");
            libusb_exit(NULL);
            return SPI_SETUP_FAILED; 
        }
    } else {
        printf("No devices found!");
        libusb_exit(NULL);
        return SPI_SETUP_FAILED;
    }
    mcp2210_chip_settings chip_settings_xfer = {0};
    chip_settings_xfer.opcode = 0x21;
    chip_settings_xfer.gp_pin_designation[0] = 0x01;
    int xferred_bytes = 0;
    libusb_interrupt_transfer(c->handle, c->epout_addr, (unsigned char*)&chip_settings_xfer, sizeof(chip_settings_xfer), &xferred_bytes, setup->timeout_ms); 
    mcp2210_chip_settings chip_settings_resp = {0};
    libusb_interrupt_transfer(c->handle, c->epin_addr, (unsigned char*)&chip_settings_resp, sizeof(chip_settings_resp), &xferred_bytes, setup->timeout_ms);   
    mcp2210_cfg_report_t setup_xfer = {0};
    setup_xfer.opcode = 0x40;
    setup_xfer.bitrate[0] = setup->bitrate_hz & 0xFF; 
    setup_xfer.bitrate[1] = (setup->bitrate_hz >> 8) & 0xFF;
    setup_xfer.bitrate[2] = (setup->bitrate_hz >> 16) & 0xFF; 
    setup_xfer.bitrate[3] = (setup->bitrate_hz >> 24) & 0xFF;
    setup_xfer.active_cs[0] = setup->active_cs_low? 0x00 : 0xFE;
    setup_xfer.active_cs[1] = setup->active_cs_low? 0x00 : 0xFF;
    setup_xfer.idle_cs[0] = setup->idle_cs_high? 0xFF : 0x00;
    setup_xfer.idle_cs[1] = setup->idle_cs_high? 0xFF : 0x00; 
    setup_xfer.bytes_to_xfer[0] = setup->bytes_to_xfer & 0xFF;
    setup_xfer.bytes_to_xfer[1] = (setup->bytes_to_xfer >> 8) & 0xFF; 
    setup_xfer.spi_mode = setup->mode;
    c->timeout_ms = setup->timeout_ms; 
    xferred_bytes = 0; 
    int attempts = 0;
    int max_attempts = 5; 
    retry:
    libusb_interrupt_transfer(c->handle, c->epout_addr, (unsigned char*)&setup_xfer, sizeof(setup_xfer), &xferred_bytes, setup->timeout_ms);   
    if (xferred_bytes != sizeof(setup_xfer)) {
        printf("SPI setup failed!");
        return SPI_SETUP_FAILED; 
    }
    mcp2210_cfg_report_t setup_response = {0};
    libusb_interrupt_transfer(c->handle, c->epin_addr, (unsigned char*)&setup_response, sizeof(setup_response), &xferred_bytes, setup->timeout_ms);
    uint8_t status_code = *((uint8_t*)&setup_response + 1);
    switch (status_code) {
        case 0x00:
            // check bytes 4-20 and verify they match setup_xfer
            if (memcmp((uint8_t*)&setup_xfer + 4,  (uint8_t*)&setup_response + 4, 17) != 0 || xferred_bytes != sizeof(setup_xfer)) {
                printf("SPI setup failed!\n");
                return SPI_SETUP_FAILED;
            } else {
                printf("SPI setup succeeded!\n");
            }
            break;
        case 0xF8:
            printf("Settings not written yet!\n");
            if (attempts > max_attempts) {
                return SPI_SETUP_FAILED; 
            }
            attempts++;
            goto retry;
        default:
            return SPI_SETUP_FAILED; 
    }
    *ctx = c; 
    return SPI_SETUP_SUCCESS; 
}

// len must be <= 60 due to the tx/rx buffers on the mcp2210 
// returns SPI_TRANSFER_FINISHED for success
spi_ret_t spi_xfer(spi_context_t *ctx, const uint8_t *tx, uint8_t *rx, size_t len, int *xferred_bytes) {
    if (len > 60) return -3; 
    int attempts = 0; 
    int max_attempts = 50; 
    int ret = 0; 
    mcp2210_data_report_t data_xfer = {0}; 
    data_xfer.opcode = 0x42;
    data_xfer.bytes_to_xfer = len;
    memcpy(data_xfer.data, tx, data_xfer.bytes_to_xfer);
    resend:  
    int usb_xferred = 0; 
    libusb_interrupt_transfer(ctx->handle, ctx->epout_addr, (unsigned char*)&data_xfer, sizeof(data_xfer), &usb_xferred, ctx->timeout_ms);     
    mcp2210_data_recvd_t data_recvd = {0}; 
    data_recvd.opcode = 0x42;
    int bytes_recvd = 0;
    libusb_interrupt_transfer(ctx->handle, ctx->epin_addr, (unsigned char*)&data_recvd, sizeof(data_recvd), &bytes_recvd, ctx->timeout_ms);
    // inspect data_xfer byte index 1 to determine which response 1-5 you're getting and then determine what to do next
    uint8_t status_code = data_recvd.success;
    switch (status_code) {
        // response 1: spi bus owned by external host
        case 0xF7:
            ret = SPI_BUS_OWNED;
            break;
        case 0x00:
            switch (data_recvd.status) {
                // response 2: data accepted; transfer starting
                case 0x20:
                    data_xfer.bytes_to_xfer = 0;
                    attempts++;
                    if (attempts < max_attempts) {
                        goto resend;   
                    }
                     ret = SPI_RETRIES_EXCEEDED; 
                    break; 
                // response 4: spi engine waiting for more data
                case 0x30:
                    ret = SPI_WAITING_FOR_DATA;
                    break;
                // response 5: spi transfer finished
                case 0x10:
                    if (data_recvd.num_bytes_recvd < len) {                        
                        memcpy(rx, data_recvd.data, data_recvd.num_bytes_recvd);
                        *xferred_bytes = data_recvd.num_bytes_recvd;
                    } else {
                        memcpy(rx, data_recvd.data, len);
                        *xferred_bytes = len;
                    }
                    ret = SPI_TRANSFER_FINISHED; 
                    break;
                default:
                    ret = SPI_ERR_UNKNOWN;
                    break;
            }
            break;
        // response 3: spi busy busy; ongoing transfer
        case 0xF8:
            attempts++;
            if (attempts < max_attempts) {
                goto resend;   
            }
            ret = SPI_RETRIES_EXCEEDED; 
            break;
        default:
            ret = SPI_ERR_UNKNOWN; 
            break;
    }
    return ret;
}

void spi_close(spi_context_t **ctx) {
    spi_context_t* c = *ctx;
    libusb_release_interface(c->handle, 0);
    libusb_close(c->handle); 
    libusb_exit(NULL);
    free(c);
    *ctx = NULL; 
}
