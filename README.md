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

`examples/panel/main/main.cpp` shows five cards and updates them once per second with dummy values.

**1. Declare the dashboard.** A `panel::Board<T>` reads every card from one `T`, such as a struct of readings. Each card has a title, unit, number of decimals, and a lambda that picks its value out of the `T`:

```cpp
struct Readings {
  float temperature;
  float humidity;
  float voltage;
  float current;
  bool running;
};

panel::Board<Readings> s_panel{
    "Sample Board",
    {
        {"T 1 Temperature", "°C", 1, [](auto &r) { return r.temperature; }},
        {"H 1 Humidity", "%", 1, [](auto &r) { return r.humidity; }},
        {"V 1 Voltage", "V", 1, [](auto &r) { return r.voltage; }},
        {"I 1 Current", "A", 1, [](auto &r) { return r.current; }},
        {"State", [](auto &r) { return r.running ? "Running" : "Stopped"; }},
    },
};
```

A card with only a title and a lambda shows text: the lambda returns a `const char *` or a `std::string`. Number lambdas may return any type that converts to `float`. Lambdas must not capture anything; a capture is a compile error.

**2. Start the server.** Once the network is up, start the HTTP server and mDNS at `http://sample.local/`:

```cpp
panel::init("sample", s_panel);
```

**3. Update the values.** Pass a new `Readings` to `update`, from any task. Every card reads its value from it:

```cpp
s_panel.update(Readings{.temperature = 21.5f, /* ... */ .running = true});
```

## Customizing the dashboard

These features are not used in the sample. A `Board` holds up to 32 cards (`panel::MAX_CARDS`).

### Sections

Group cards under headings with `Section`:

```cpp
using Panel = panel::Board<Readings>;

Panel s_panel{
    "Sample Board",
    {
        Panel::Section{"Environment", {
            {"Temperature", "°C", 1, [](auto &r) { return r.temperature; }},
            {"Humidity", "%", 1, [](auto &r) { return r.humidity; }},
        }},
        Panel::Section{"Power", {
            {"Voltage", "V", 1, [](auto &r) { return r.voltage; }},
            {"Current", "A", 1, [](auto &r) { return r.current; }},
        }},
    },
};
```

### Sizes

Pass a `panel::Style` as the last argument to resize all cards at once. Omitted fields keep their defaults:

```cpp
panel::Board<Readings> s_panel{
    "Sample Board",
    {
        {"T 1 Temperature", "°C", 1, [](auto &r) { return r.temperature; }},
        {"H 1 Humidity", "%", 1, [](auto &r) { return r.humidity; }},
    },
    panel::Style{.value_size = 32, .card_width = 200},
};
```

| Field | Default (px) | Description |
| --- | --- | --- |
| `value_size` | 44 | Numbers; text values are drawn at 64% of this |
| `label_size` | 14 | Card titles; units and headings scale with it |
| `card_width` | 240 | Minimum card width; cards stretch to fill the row |
| `card_padding` | 20 | Padding inside a card; the gap between cards scales with it |
| `page_width` | 640 | Maximum page width; wider pages fit more cards in a row |
