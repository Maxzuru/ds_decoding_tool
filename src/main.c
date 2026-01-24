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


LOG_MODULE_REGISTER(MAIN);

static struct net_if *sta_iface;
static struct net_mgmt_event_callback cb;
static struct net_mgmt_event_callback wifi_scan_cb;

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
        LOG_ERR("error scanning");
    }
    LOG_INF("scanning...");
    // connect_to_wifi(sta_iface);

    // uint8_t buf[MAX_SIZE];
    // size_t pos = 0;
    // buf_reader reader =  { buf, pos, MAX_SIZE};

    // DS_HkRecord record;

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
