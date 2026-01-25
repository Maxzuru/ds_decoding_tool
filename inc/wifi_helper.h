#ifndef WIFI_HELPER_H
#define WIFI_HELPER_H

#include <stdint.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/wifi_mgmt.h>

#define EVT_WIFI_CONNECTED BIT(0)

#define NET_EVENT_WIFI_MASK                                                    \
    (NET_EVENT_WIFI_CONNECT_RESULT | NET_EVENT_WIFI_DISCONNECT_RESULT)
#define NET_EVENT_WIFI_SCAN_MASK                                               \
    (NET_EVENT_WIFI_SCAN_RESULT | NET_EVENT_WIFI_SCAN_DONE |                   \
     NET_EVENT_WIFI_RAW_SCAN_RESULT)

void wifi_event_handler(struct net_mgmt_event_callback *cb, uint64_t mgmt_event,
                        struct net_if *iface);
void wifi_scan_event_handler(struct net_mgmt_event_callback *cb,
                             uint64_t mgmt_event, struct net_if *iface);
int connect_to_wifi(struct net_if *sta_iface);

extern struct k_event net_evt;
#endif
