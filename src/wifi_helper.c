#include "wifi_helper.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/wifi_mgmt.h>

LOG_MODULE_DECLARE(MAIN);

static int wifi_found = 0;
static int channel = 0;
struct k_event net_evt;

void wifi_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event,
                        struct net_if *iface) {
    switch (mgmt_event) {
    case NET_EVENT_WIFI_CONNECT_RESULT: {
        LOG_INF("Connected");
        k_event_post(&net_evt, EVT_WIFI_CONNECTED);
        break;
    }
    case NET_EVENT_WIFI_DISCONNECT_RESULT: {
        LOG_INF("Disconnected");
        break;
    }
    default:
        break;
    }
}

void wifi_scan_event_handler(struct net_mgmt_event_callback *cb,
                             uint64_t mgmt_event, struct net_if *iface) {
    switch (mgmt_event) {
    case NET_EVENT_WIFI_SCAN_RESULT: {
        const struct wifi_scan_result *r = cb->info;

        LOG_INF("AP: %s ch %d rssi %d", r->ssid, r->channel, r->rssi);
        if (strncmp(r->ssid, CONFIG_WIFI_SSID, sizeof(CONFIG_WIFI_SSID) - 1) ==
            0) {
            wifi_found = 1;
            channel = r->channel;
        }
        break;
    }
    case NET_EVENT_WIFI_SCAN_DONE: {
        LOG_INF("SCAN_DONE");
        if (wifi_found) {
            connect_to_wifi(iface);
        }
        break;
    }
    default:
        break;
    }
}

int connect_to_wifi(struct net_if *sta_iface) {
    if (!sta_iface) {
        LOG_INF("STA: interface no initialized");
        return -EIO;
    }

    struct wifi_connect_req_params sta_config = {0};
    sta_config.ssid = (const uint8_t *)CONFIG_WIFI_SSID;
    sta_config.ssid_length = sizeof(CONFIG_WIFI_SSID) - 1;
    sta_config.psk = (const uint8_t *)CONFIG_WIFI_PSK;
    sta_config.psk_length = sizeof(CONFIG_WIFI_PSK) - 1;
    sta_config.security = WIFI_SECURITY_TYPE_PSK;
    sta_config.channel = channel;
    sta_config.band = WIFI_FREQ_BAND_2_4_GHZ;

    LOG_INF("Connecting to SSID: %s", sta_config.ssid);

    int ret = net_mgmt(NET_REQUEST_WIFI_CONNECT, sta_iface, &sta_config,
                       sizeof(struct wifi_connect_req_params));
    if (ret) {
        LOG_ERR("Unable to Connect to (%d)", ret);
    }

    return ret;
}
