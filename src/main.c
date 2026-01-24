#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "protocol.h"
#include <stdarg.h>
#include <time.h>
#include "wifi_helper.h"
#include "zephyr/kernel.h"
#include "zephyr/logging/log.h"
#include "zephyr/net/net_mgmt.h"
#include "zephyr/net/wifi_mgmt.h"
#include "tcp_server.h"

#define MAX_SIZE 4096
#define J2000_USEC 946727935816000ULL

LOG_MODULE_REGISTER(MAIN);

typedef struct {
    char* src;
    size_t pos;
    size_t size;
} buf_reader;

// LOG_MODULE_REGISTER(MAIN);

static struct net_if *sta_iface;
static struct net_mgmt_event_callback cb;
static struct net_mgmt_event_callback wifi_scan_cb;

int appendb(char *buf, size_t *pos, const char* format, ...) {
    if (*pos >= MAX_SIZE) return 0;
    
    va_list args;
    va_start(args, format);
    int n = vsnprintf(buf + *pos, MAX_SIZE - *pos, format, args);
    va_end(args);

    if (n < 0) return -1;

    if (n > MAX_SIZE - *pos) {
        buf[MAX_SIZE - 1] = '\0';
        return 0;
    }

    *pos += (size_t)n;

    return n;
}

static bool read_bytes(buf_reader *fp, uint8_t *out, size_t len) {
    if (fp->pos + len > fp->size) return false;
    memcpy(out, fp->src + fp->pos, len);
    fp->pos += len;
    return true;
}

static bool read_u8(buf_reader *fp, uint8_t *out) {
    return read_bytes(fp, out, sizeof(*out));
}

static bool read_u16_be(buf_reader *fp, uint16_t *out) {
    uint8_t bytes[2];
    if (!read_bytes(fp, bytes, sizeof(bytes))) {
        return false;
    }
    *out = (uint16_t)((uint16_t)bytes[0] << 8 | (uint16_t)bytes[1]);
    return true;
}

static bool read_u32_be(buf_reader *fp, uint32_t *out) {
    uint8_t bytes[4];
    if (!read_bytes(fp, bytes, sizeof(bytes))) {
        return false;
    }
    *out = ((uint32_t)bytes[0] << 24) |
           ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) |
           ((uint32_t)bytes[3]);
    return true;
}

static void convert_to_time_string(const uint8_t *buf, char *time_buf, uint32_t *usec) {
    uint32_t seconds = ((uint32_t)buf[0] << 24) |
                       ((uint32_t)buf[1] << 16) |
                       ((uint32_t)buf[2] << 8) |
                       ((uint32_t)buf[3]);
    uint16_t subseconds = (uint16_t)((uint16_t)buf[4] << 8 | (uint16_t)buf[5]);
    // convert to microseconds since J2000
    uint64_t j2000_ts_usec = (uint64_t)seconds * 1000000ULL + (uint64_t)subseconds * 1000000ULL / 65636ULL;
    // J2000_USEC is J2000 epoch in Unix epoch
    // we add the timestamp to the above, so we get
    // microseconds since Unix epoch
    uint64_t unix_usec = J2000_USEC + j2000_ts_usec;
    time_t sec = (time_t)(unix_usec / 1000000ULL);
    // get just the microseconds of the unix timestamp
    *usec = (uint32_t)(unix_usec % 1000000ULL);
    struct tm tm_utc;
    // convert to utc time
    gmtime_r(&sec, &tm_utc);
    strftime(time_buf, 32, "%Y-%m-%dT%H:%M:%S", &tm_utc);
}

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

static bool decode_record_from_stream(buf_reader *fp, DS_HkRecord *out_record) {
    if (!read_u16_be(fp, &out_record->stream_id)) return false;
    if (!read_u16_be(fp, &out_record->sequence)) return false;
    if (!read_u16_be(fp, &out_record->length)) return false;
    if (!read_bytes(fp, out_record->time, CCSDS_TIME_SIZE)) return false;
    if (!read_u8(fp, &out_record->cmd_accepted_counter)) return false;
    if (!read_u8(fp, &out_record->cmd_rejected_counter)) return false;
    if (!read_u8(fp, &out_record->dest_tbl_load_counter)) return false;
    if (!read_u8(fp, &out_record->dest_tbl_err_counter)) return false;
    if (!read_u8(fp, &out_record->filter_tbl_load_counter)) return false;
    if (!read_u8(fp, &out_record->filter_tbl_err_counter)) return false;
    if (!read_u8(fp, &out_record->app_enable_state)) return false;
    if (!read_u8(fp, &out_record->spare8)) return false;
    if (!read_u16_be(fp, &out_record->file_write_counter)) return false;
    if (!read_u16_be(fp, &out_record->file_write_err_counter)) return false;
    if (!read_u16_be(fp, &out_record->file_update_counter)) return false;
    if (!read_u16_be(fp, &out_record->file_update_err_counter)) return false;
    if (!read_u32_be(fp, &out_record->disabled_pkt_counter)) return false;
    if (!read_u32_be(fp, &out_record->ignored_pkt_counter)) return false;
    if (!read_u32_be(fp, &out_record->filtered_pkt_counter)) return false;
    if (!read_u32_be(fp, &out_record->passed_pkt_counter)) return false;
    if (!read_bytes(fp, out_record->filter_tbl_filename, OS_MAX_PATH_LEN)) return false;
    return true;
}

static void print_record_line(size_t index, const DS_HkRecord *r) {
    uint16_t app_id = r->stream_id & 0x07FF;
    uint8_t has_sec = (uint8_t)((r->stream_id & 0x0800) >> 11);
    uint8_t pkt_type = (uint8_t)((r->stream_id & 0x1000) >> 12);
    uint8_t ccsds_ver = (uint8_t)((r->stream_id & 0xE000) >> 13);
    uint16_t seq_count = r->sequence & 0x3FFF;
    uint8_t seg_flags = (uint8_t)((r->sequence & 0xC000) >> 14);
    char buf[MAX_SIZE];
    size_t pos = 0;
    
    char time_buf[32];
    uint32_t usec;
    convert_to_time_string(r->time, time_buf, &usec);

    appendb(buf, &pos, "header:\n");
    appendb(buf, &pos, "\tapp_id: \t%u\n", app_id);
    appendb(buf, &pos, "\thas_sec: \t%u\n", has_sec);
    appendb(buf, &pos, "\tpkt_type:\t%u\n", pkt_type);
    appendb(buf, &pos, "\tccsds_ver:\t%u\n", ccsds_ver);
    appendb(buf, &pos, "\tseg_flags:\t%u\n", seg_flags);
    appendb(buf, &pos, "\tseq_count:\t%u\n", seq_count);
    appendb(buf, &pos, "\tlength:  \t%u\n", r->length);
    appendb(buf, &pos, "body:\n");
    appendb(buf, &pos, "\ttime:              \t%s.%06uZ\n", time_buf, usec);
    appendb(buf, &pos, "\tcmd_accepted_cnt:  \t%u\n", r->cmd_accepted_counter);
    appendb(buf, &pos, "\tcmd_rejected_cnt:  \t%u\n", r->cmd_rejected_counter);
    appendb(buf, &pos, "\tdest_tbl_load_cnt: \t%u\n", r->dest_tbl_load_counter);
    appendb(buf, &pos, "\tdest_tbl_err_cnt:  \t%u\n", r->dest_tbl_err_counter);
    appendb(buf, &pos, "\tfilter_tbl_load_cnt:\t%u\n", r->filter_tbl_load_counter);
    appendb(buf, &pos, "\tfilter_tbl_err_cnt: \t%u\n", r->filter_tbl_err_counter);
    appendb(buf, &pos, "\tapp_enable_state:      \t%u\n", r->app_enable_state);
    appendb(buf, &pos, "\tspare8:          \t%u\n", r->spare8);
    appendb(buf, &pos, "\tfile_write_cnt:    \t%u\n", r->file_write_counter);
    appendb(buf, &pos, "\tfile_write_err_cnt:\t%u\n", r->file_write_err_counter);
    appendb(buf, &pos, "\tfile_update_cnt:   \t%u\n", r->file_update_counter);
    appendb(buf, &pos, "\tfile_update_err_cnt:\t%u\n", r->file_update_err_counter);
    appendb(buf, &pos, "\tdisabled_pkt_cnt:  \t%u\n", r->disabled_pkt_counter);
    appendb(buf, &pos, "\tignored_pkt_cnt:   \t%u\n", r->ignored_pkt_counter);
    appendb(buf, &pos, "\tfiltered_pkt_cnt:  \t%u\n", r->filtered_pkt_counter);
    appendb(buf, &pos, "\tpassed_pkt_cnt:    \t%u\n", r->passed_pkt_counter);
    appendb(buf, &pos, "\tfilter_tbl_filename: \t%s\n", r->filter_tbl_filename);
    printf("%s", buf);
}

int main() {
    k_event_init(&net_evt);
    net_mgmt_init_event_callback(&cb, wifi_event_handler, NET_EVENT_WIFI_MASK);
    net_mgmt_add_event_callback(&cb);
    net_mgmt_init_event_callback(&wifi_scan_cb, wifi_scan_event_handler, NET_EVENT_WIFI_SCAN_MASK);
    net_mgmt_add_event_callback(&wifi_scan_cb);
    
    sta_iface = net_if_get_wifi_sta();
    struct wifi_scan_params params = { 0 };
    params.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    params.bands = BIT(WIFI_FREQ_BAND_2_4_GHZ);
    if (net_mgmt(NET_REQUEST_WIFI_SCAN, sta_iface, &params, sizeof(params))) {
        printf("error scanning");
    }
    printf("scanning...\n");
    // connect_to_wifi(sta_iface);

    uint8_t buf[MAX_SIZE];
    size_t pos = 0;
    buf_reader reader =  { buf, pos, MAX_SIZE};

    DS_HkRecord record;

    k_event_wait(&net_evt, EVT_WIFI_CONNECTED, false, K_FOREVER);

    LOG_INF("starting tcp server");

    tcp_loop();
    // for (size_t i = 0; i < 100; ++i) {
    //     if (!decode_record_from_stream(&reader, &record)) {
    //         printf("Error reading record from file\n");
    //         return 1;
    //     }

    //     print_record_line(i, &record);
    // }

    return 0;
}
