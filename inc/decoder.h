#ifndef DECODER_H
#define DECODER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "protocol.h"

typedef struct {
    uint16_t stream_id;
    uint16_t sequence;
    uint16_t length;
    uint8_t time[CCSDS_TIME_SIZE];
    uint8_t cmd_accepted_counter;
    uint8_t cmd_rejected_counter;
    uint8_t dest_tbl_load_counter;
    uint8_t dest_tbl_err_counter;
    uint8_t filter_tbl_load_counter;
    uint8_t filter_tbl_err_counter;
    uint8_t app_enable_state;
    uint8_t spare8;
    uint16_t file_write_counter;
    uint16_t file_write_err_counter;
    uint16_t file_update_counter;
    uint16_t file_update_err_counter;
    uint32_t disabled_pkt_counter;
    uint32_t ignored_pkt_counter;
    uint32_t filtered_pkt_counter;
    uint32_t passed_pkt_counter;
    uint8_t filter_tbl_filename[OS_MAX_PATH_LEN];
} DS_HkRecord;

typedef struct {
    char* src;
    size_t pos;
    size_t size;
} buf_reader;

size_t print_record_line(char* buf, size_t index, const DS_HkRecord *r);
bool decode_record_from_stream(buf_reader *fp, DS_HkRecord *out_record);

#endif
