#include "protocol.h"
#include "tcp_server.h"
#include "wifi_helper.h"
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi_mgmt.h>

#define LED0_NODE DT_ALIAS(led0)

LOG_MODULE_REGISTER(MAIN);

static struct net_if *sta_iface;
static struct net_mgmt_event_callback cb;
static struct net_mgmt_event_callback wifi_scan_cb;
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

int main() {
    if (!gpio_is_ready_dt(&led)) {
        return 0;
    }
    int ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        return 0;
    }
    gpio_pin_set_dt(&led, 0);
    k_event_init(&net_evt);
    net_mgmt_init_event_callback(&cb, wifi_event_handler, NET_EVENT_WIFI_MASK);
    net_mgmt_add_event_callback(&cb);
    net_mgmt_init_event_callback(&wifi_scan_cb, wifi_scan_event_handler,
                                 NET_EVENT_WIFI_SCAN_MASK);
    net_mgmt_add_event_callback(&wifi_scan_cb);

    sta_iface = net_if_get_wifi_sta();
    struct wifi_scan_params params = {0};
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
    // signal ready to receive
    gpio_pin_set_dt(&led, 1);
    tcp_loop();

    return 0;
}
