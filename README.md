# idf-webpanel
![Sample Board dashboard](https://raw.githubusercontent.com/k-sukke/idf-webpanel/v0.0.2/docs/sample.png)

A simple metrics panel for ESP-IDF.

- Cards, headings and sizes are declared in C++. No HTML or JavaScript to write.
- The page is served from the ESP at `http://<hostname>.local/` and refreshes every second.
- There is no authentication: anyone on the same network can see the page.

See [CHANGELOG.md](https://github.com/k-sukke/idf-webpanel/blob/main/CHANGELOG.md) for the changes in each version.

## Installation

```bash
idf.py add-dependency "kei-abe/webpanel^0.0.4"
```

Initialize NVS, `esp_netif` and the default event loop, then call `panel::init` once. The panel does not set up Wi-Fi; see `examples/panel/main/main.cpp`.

## Quick start (`examples/panel`)

Clone [this repository](https://github.com/k-sukke/idf-webpanel), then build and flash `examples/panel` to run the sample dashboard.

### 1. Configure Wi-Fi in sdkconfig

Set the SSID and password via `protocol_examples_common`.

```bash
cd examples/panel
idf.py menuconfig
```

Configure these options:

- `Example Connection Configuration` → `WiFi SSID`
- `Example Connection Configuration` → `WiFi Password`

### 2. Build and start the ESP

```bash
idf.py set-target esp32   # change to match your target
idf.py build
idf.py -p PORT flash monitor
```

Replace `PORT` with your serial port (e.g. `/dev/ttyUSB0`, `/dev/cu.usbserial-*`).

After boot, the serial log shows Wi-Fi connection and mDNS readiness.

### 3. Open in a browser

From a PC or phone on the same network, open:

```
http://sample.local/
```

> **Note:** If mDNS (`.local`) is unavailable, use the IP address printed in the serial log instead.

## What the sample does

`examples/panel/main/main.cpp` declares the dashboard layout and feeds live values into it.

### Declarative UI

Define a `Board` with cards (id, title, unit, decimals):

```cpp
panel::Board s_panel = panel::Board{
    "Sample Board",
    {
        {"t_1", "T 1 Temperature", "°C", 1},
        {"h_1", "H 1 Humidity", "%", 1},
        {"v_1", "V 1 Voltage", "V", 1},
        {"i_1", "I 1 Current", "A", 1},
    },
};
```

A `Board` holds up to 32 cards (`panel::MAX_CARDS`).

#### Headings

Group cards under headings with sections:

```cpp
panel::Board s_panel = panel::Board{
    "Sample Board",
    {
        panel::Section{"Environment", {{"t_1", "Temperature", "°C", 1}, {"h_1", "Humidity", "%", 1}}},
        panel::Section{"Power", {{"v_1", "Voltage", "V", 1}, {"i_1", "Current", "A", 1}}},
    },
};
```

#### Sizes

Pass a `Style` last to set the sizes of all cards at once (in pixels). Omitted fields keep their defaults:

```cpp
panel::Board s_panel = panel::Board{
    "Sample Board",
    {
        {"t_1", "T 1 Temperature", "°C", 1},
        {"h_1", "H 1 Humidity", "%", 1},
    },
    panel::Style{
        .value_size = 32,   // numbers
        .label_size = 13,   // titles, units and headings
        .card_width = 200,  // minimum width
        .card_padding = 14,
        .page_width = 1200, // maximum width
    },
};
```

### Updating values

Push new readings by card id (here, once per second with dummy values):

```cpp
s_panel.updateCard("t_1", static_cast<float>(tick % 100));
s_panel.updateCard("h_1", static_cast<float>(tick % 100));
s_panel.updateCard("v_1", static_cast<float>(tick % 100));
s_panel.updateCard("i_1", static_cast<float>(tick % 100));
```

Use `updateCardText` to show a text instead of a number:

```cpp
s_panel.updateCardText("state", "Running");
```

`panel::init("sample", s_panel)` starts the HTTP server and mDNS at `http://sample.local/`.
