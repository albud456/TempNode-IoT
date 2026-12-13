# TempNode-C6

TempNode-C6 is a prototype of an autonomous climate node designed for battery-powered, remote operation. It measures temperature and humidity with a DHT22 sensor and publishes the readings over MQTT, with no host PC or cable involved once it is deployed. The idea was inspired from aiding an elderly family member: A small unattended sensor that keeps watch over conditions in their home and keeps reporting on its own, so family who live elsewhere can check in remotely while the person keeps living independently. A possible later extension is closing the loop with a heating element to hold a room setpoint.

A scheduled GitHub Action reads the data back from the broker and a daily workflow draws a public chart, so the whole path from sensor to dashboard runs without any server of my own.

![System architecture](docs/architecture.svg)

## Live data

![Temperature and humidity, last 7 days](https://raw.githubusercontent.com/albud456/TempNode-IoT/data/chart.png)

The chart is generated automatically and shows the last 7 days (times in UTC):

1. The node publishes temperature and humidity to an MQTT broker, which retains the latest message on each topic.
2. A GitHub Action reads the retained readings and appends them to `data.csv` on the `data` branch. It is scheduled every 30 minutes; GitHub's scheduler is best-effort, so individual runs can be delayed or skipped.
3. A second workflow runs once a day, plots the most recent 7 days from that file, and commits the image to the `data` branch.

This README embeds that image directly from the `data` branch, so the README itself never changes. GitHub caches embedded images, so the chart can lag behind the latest run by a few hours.

The full history stays in `data.csv`; the chart is a rolling window over it. Because the node is remote and its uplink is best-effort, the chart shows what the broker last held at each sample. If the node goes offline, the broker keeps serving the last retained value, so the timestamp inside each reading (not the time the sample was taken) is the reliable record of when it was measured. Gaps in the chart mean the node was offline or between samples.

## Scope

This repository is a working demo of the node and its data pipeline, not a deployed product. To keep it easy to inspect, it publishes non-personal sensor data to a public broker and shows the results in a public chart. A real home deployment would keep that data private (an authenticated, encrypted broker and no public dashboard) and would add alerting and a power budget measured in months. That is why security and low-power operation are the next steps for this project.

## Features

- **Autonomous operation.** On boot the node loads saved Wi-Fi credentials, joins the network, syncs its clock, and starts publishing, with no interaction needed.
- **Local provisioning.** The node runs its own WPA2-protected access point alongside the station connection. A small web page served from the device lets you:
  - enter Wi-Fi credentials, which are stored in NVS and reused on every boot
  - upload new firmware over the air
  - view the current sensor reading, connection state and device time
- **Over-the-air updates** with dual app partitions, so a new image is written to the inactive slot before the node switches to it.
- **MQTT telemetry.** Temperature and humidity are published as separate messages with a UTC timestamp, retained by the broker.
- **SNTP time sync** so every reading carries a trustworthy timestamp. Publishing is skipped until the clock is valid.
- **Status LED** showing Wi-Fi state, and a **BOOT-button reset** that clears the saved credentials so the node can be re-provisioned.
- **FreeRTOS structure.** Separate tasks for Wi-Fi management, the web server, SNTP and MQTT, communicating through queues and event groups.

### Message format

Each reading is published to `<topic-prefix>/<client-id>/<temperature|humidity>`. The client ID is derived from the device's MAC address, so several nodes can share a broker.

```json
{"dt": 1764500000, "v": 21.40}
```

`dt` is the UTC epoch time of the reading and `v` is the value (°C or % relative humidity).

## Firmware design

All tasks are pinned to core 0 (the ESP32-C6 is single-core, so this is portable rather than functional).

| Task | Priority | Role |
| --- | --- | --- |
| `mqtt_client_task` | 6 | Waits for the broker connection, reads the DHT22, publishes on an interval |
| `wifi_reset_button` | 6 | Woken by a GPIO interrupt via a semaphore; requests a Wi-Fi disconnect and credential clear |
| `wifi_app_task` | 5 | Central state machine for AP and station modes, driven by a message queue |
| `http_server` (httpd) | 4 | Serves the configuration page, JSON endpoints and the OTA upload |
| `sntp_sync` | 4 | Keeps the clock synchronised once the station has an IP |
| `http_monitor` | 3 | Tracks connection and OTA status for the web page |

The Wi-Fi task is the hub: Wi-Fi and IP events, web page requests and the reset button all post messages to its queue, and it decides what happens next (load or save credentials, start the web server, start MQTT, set the LED).

## Security

Given the current importance of online security along with the unrolling of the EU Cyber Resilience Act, security is a design goal of this project rather than an afterthought. See [Evolution](#evolution) for the reasoning.

| Area | Status |
| --- | --- |
| Provisioning access point protected with WPA2-PSK | Done |
| Device only publishes: it never subscribes to or acts on broker messages | Done |
| Payloads contain only sensor readings, no personal or network information | Done |
| TLS for the MQTT connection, with broker certificate verification | Planned |
| Authentication for the web configuration and OTA endpoints | Planned |
| Signed firmware images (secure boot / signature verification for OTA) | Planned |
| Hardening of input handling and logging in the provisioning server | Planned |

## Evolution

The first version was a simple temperature monitor that pushed readings to a managed cloud IoT platform using per-device certificates. It worked, but the setup was heavy for a portfolio project and hard for anyone else to reproduce, so I moved to a standard MQTT broker. That change also made it possible to build the data pipeline in the open: a scheduled GitHub Action and a self-updating chart replace a cloud backend.

Moving to a public, shared broker changed the threat model, and that is where security became a real part of the project. A device with a local configuration access point, a web server that accepts firmware, and an uplink to a broker I do not control has a much larger attack surface than a cloud-only sensor. Working through that list (anonymous brokers, unencrypted traffic, unauthenticated local endpoints, unsigned firmware) made it clear that connected devices cannot treat security as optional. Regulation such as the EU Cyber Resilience Act is moving the whole industry in the same direction, and security-aware embedded development is becoming a baseline skill rather than a specialty. Implementing it properly here, step by step, is both the right engineering decision and the most useful thing this project can show.

### Next: low-power operation

![Outdoor Test Setup](docs/setup.jpg)

In outdoor testing the TempNode was powered by a 10,000mAh LiPo power bank. Battery drain was tracked over an 11 hr period and showed ~120 mA average draw within the voltage plateau region of the bank. Assuming 75-85% usable battery capacity, this currently provides approx 65 hours of remote operation time. This is reasonable for an ESP with active wifi. The next step is a low-power mode: keeping the wifi and CPU off between samples (deep sleep with timer wake-up), bringing the access point and web server up only for provisioning or when requested, and publishing in short bursts. This has to be balanced against the clock (re-syncing time after each wake) and the publish interval the chart relies on.

## Hardware

| Item | Details |
| --- | --- |
| Board | ESP32-C6-DevKitC-1 |
| Sensor | DHT22 (AM2302), single-wire protocol read with timing-based driver code |
| Inputs / outputs | BOOT button for credential reset, onboard RGB LED for status |

Pin assignments are defined in the project headers (`DHT_GPIO`, `WIFI_RESET_BUTTON`).

## Getting started

Developed with ESP-IDF v5.5.6; newer releases are untested.

```bash
. ~/esp-idf/export.sh
idf.py set-target esp32c6
idf.py menuconfig          # broker URI, topic prefix, client ID prefix, QoS, retain, publish interval
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

Project defaults live in `sdkconfig.defaults`. Editing it has no effect once a generated `sdkconfig` exists, so delete `sdkconfig` and run `idf.py reconfigure` to pick up changes.

### First-time setup

1. Power the node. With no saved credentials it starts only its access point.
2. Join the access point from a phone or PC and open the configuration page.
3. Enter your Wi-Fi name and password. The node saves them, joins your network and begins publishing.
4. To change networks later, press the BOOT button to clear the saved credentials and repeat from step 2.

Firmware updates are uploaded from the same page as a `.bin` file; the node restarts into the new image once the update succeeds.

## Project structure

```
.
├── main/                 # firmware sources and embedded web page assets
├── docs/                 # architecture diagram
├── partitions.csv        # custom layout: NVS, two OTA app slots, SPIFFS
├── sdkconfig.defaults    # committed project settings
├── dependencies.lock     # pinned managed components
├── scripts/              # supporting scripts (data plotting)
└── .github/workflows/    # scheduled data logging and daily chart
```