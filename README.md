# Telemetry decoding over WiFi

This program decodes [[https://cfs.gsfc.nasa.gov/][cFS]] telemetry data over WiFi using Zephyr. After starting the board will connect to the specified WiFi after scanning, signal readiness with the LED and open a TCP server. After receiving the binary file, it will be decoded on the board and sent back as a string.

## Requirements

- ZephyrRTOS
- Board with WiFi support and LED (e.g. ESP32C6)
- create wifi.conf file in base directory with Wifi SSID and PSK
- Telemetry data binary

```
CONFIG_WIFI_SSID="somewifi"
CONFIG_WIFI_PSK="somepassword"
```

## Limitations

- Only decodes up to a 100 packages (heap size)
- TCP server is single threaded
- Expects correct binary, as no checks apart from buffer size are implemented

## Instructions
Adapt the following instructions to your board:

1. git clone https://github.com/Maxzuru/ds_decoding_tool (<-- insert as workspace project)
2. cd ds_decoding_tool
3. west build -b xiao_esp32c6/esp32c6/hpcore --sysbuild -p always
4. west flash
5. west espressif monitor
6. python send_file file.bin 192.168.33.5 4242 (<-- adapt file path and IP)

## Example output

### Client
```
header:
  app_id:                427
  has_sec:               1
  pkt_type:              0
  ccsds_ver:             0
  seg_flags:             3
  seq_count:             1
  length:                69
body:
  time:                  2023-12-07T09:11:57.396108Z
  cmd_accepted_cnt:      1
  cmd_rejected_cnt:      100
  dest_tbl_load_cnt:     200
  dest_tbl_err_cnt:      255
  filter_tbl_load_cnt:   150
  filter_tbl_err_cnt:    239
  app_enable_state:      1
  spare8:                0
  file_write_cnt:        741
  file_write_err_cnt:    61439
  file_update_cnt:       57095
  file_update_err_cnt:   52991
  disabled_pkt_cnt:      31
  ignored_pkt_cnt:       4026531839
  filtered_pkt_cnt:      3758096383
  passed_pkt_cnt:        3489661624
  filter_tbl_filename:   C:\ds.tbl
```

### Server
```
*** Booting Zephyr OS build v4.3.0-4440-g81fd57078de4 ***
[00:00:00.093,000] <inf> MAIN: scanning...
[00:00:02.503,000] <inf> MAIN: AP: 2406XXXXXX ch 4 rssi -73
[00:00:02.505,000] <inf> MAIN: SCAN_DONE
[00:00:02.505,000] <inf> MAIN: Connecting to SSID: 2406XXXXXX
[00:00:04.635,000] <inf> net_dhcpv4: Received: 192.168.33.5
[00:00:04.636,000] <inf> MAIN: Connected
[00:00:04.636,000] <inf> MAIN: starting tcp server
[00:00:04.636,000] <inf> MAIN: Ready for connection on port 4242...
[00:00:10.563,000] <inf> MAIN: Connection #0 from 192.168.32.254
[00:00:10.565,000] <inf> MAIN: length to read: 7600
[00:00:11.538,000] <inf> MAIN: Decoded 100 packages
````

## Resources

protocol sources:
- https://github.com/nasa/DS/blob/2.5.1/fsw/src/ds_msg.h
- https://github.com/billvb/core-flight-executive/blob/master/cfe/fsw/cfe-core/src/inc/ccsds.h

samples and docs used:
- https://docs.zephyrproject.org/latest/samples/net/sockets/echo/README.html#sockets-echo
- https://docs.zephyrproject.org/latest/samples/net/wifi/shell/README.html#wifi-shell
- https://docs.zephyrproject.org/latest/kernel/services/synchronization/events.html#
- https://docs.zephyrproject.org/latest/samples/net/wifi/apsta_mode/README.html#wifi-ap-sta-mode
- https://docs.zephyrproject.org/latest/connectivity/networking/api/sockets.html#bsd-sockets-interface
- https://docs.zephyrproject.org/latest/services/logging/index.html
