# idf-webpanel
![Sample Board dashboard](https://raw.githubusercontent.com/k-sukke/idf-webpanel/v0.0.2/docs/sample.png)

A simple metrics panel for ESP-IDF.

- Cards, headings and sizes are declared in C++. No HTML or JavaScript to write.
- The page is served from the ESP at `http://<hostname>.local/` and refreshes every second.
- There is no authentication: anyone on the same network can see the page.

See [CHANGELOG.md](https://github.com/k-sukke/idf-webpanel/blob/main/CHANGELOG.md) for the changes in each version.

## Installation

```bash
idf.py add-dependency "kei-abe/webpanel^0.0.5"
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

**1. Declare the dashboard.** A `panel::Board<T>` keeps one `T`, such as a struct of readings, and every card reads its value from it. Each card has a title, unit, number of decimals, and a lambda that returns the value from the `T`:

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
        {"T 1 Temperature", "°C", 1, [](const Readings &r) { return r.temperature; }},
        {"H 1 Humidity", "%", 1, [](const Readings &r) { return r.humidity; }},
        {"V 1 Voltage", "V", 1, [](const Readings &r) { return r.voltage; }},
        {"I 1 Current", "A", 1, [](const Readings &r) { return r.current; }},
        {"State", [](const Readings &r) { return r.running ? "Running" : "Stopped"; }},
    },
};
```

A card with only a title and a lambda shows text. Mistyped fields are compile errors.

**2. Start the server.** Once the network is up, start the HTTP server and mDNS at `http://sample.local/`:

```cpp
panel::init("sample", s_panel);
```

**3. Update the values.** From any task, change the fields you own with a lambda. The other fields keep their values:

```cpp
s_panel.update([&](Readings &r) {
  r.temperature = 21.5f;
  r.humidity = 40.0f;
});
```

Cards read the `T` only when the page asks for values, about once per second.

## Customizing the dashboard

These features are not used in the sample.

### Card lambdas

| Card | Lambda returns |
| --- | --- |
| Number: `{title, unit, decimals, lambda}` | Anything that converts to `float` (`int`, `bool`, ...) |
| Text: `{title, lambda}` | `const char *`, a `char` array or `std::string` |

The lambda takes the `T` and must not capture anything; a capture is a compile error. Read other state by putting it in the `T`. Naming the type (`const Readings &r`) rather than `auto &r` lets the editor complete the fields.

A lambda may return a `std::optional`: the card shows "—" while it is empty, for example before a sensor's first reading. A null `const char *` and a number that is not finite (NaN, infinity) also show "—".

```cpp
struct Readings {
  std::optional<float> temperature; // "—" until the first reading
  char firmware[16];
};

panel::Board<Readings> s_panel{
    "Sample Board",
    {
        {"Temperature", "°C", 1, [](const Readings &r) { return r.temperature; }},
        {"Temperature", "°F", 1, [](const Readings &r) -> std::optional<float> {
           if (!r.temperature) return std::nullopt;
           return *r.temperature * 1.8f + 32.0f;
         }},
        {"Firmware", [](const Readings &r) { return r.firmware; }},
    },
};
```

### Updating

`update` takes either a lambda that changes part of the `T`, or a whole new `T`:

```cpp
s_panel.update([&](Readings &r) { r.running = true; });  // only this field
s_panel.update(Readings{.temperature = 21.5f});          // every field
```

The lambda runs with the board locked: keep it short, and do not call `update` from it. `update` cannot be called from an ISR.

### Sections

Group cards under headings with `Section`:

```cpp
using Panel = panel::Board<Readings>;

Panel s_panel{
    "Sample Board",
    {
        Panel::Section{"Environment", {
            {"Temperature", "°C", 1, [](const Readings &r) { return r.temperature; }},
            {"Humidity", "%", 1, [](const Readings &r) { return r.humidity; }},
        }},
        Panel::Section{"Power", {
            {"Voltage", "V", 1, [](const Readings &r) { return r.voltage; }},
            {"Current", "A", 1, [](const Readings &r) { return r.current; }},
        }},
    },
};
```

When the `T` nests structs, a lambda reads nested fields directly:

```cpp
struct Temperatures {
  int8_t heatsink;
  int8_t transformer;
};

struct Telemetry {
  Temperatures temperatures;
  bool link_ok;
};

using Panel = panel::Board<Telemetry>;

Panel s_panel{
    "C2000",
    {
        Panel::Section{"System", {
            {"Link", [](const Telemetry &t) { return t.link_ok ? "OK" : "Lost"; }},
        }},
        Panel::Section{"Temperatures", {
            {"Heatsink", "°C", 0, [](const Telemetry &t) { return t.temperatures.heatsink; }},
            {"Transformer", "°C", 0, [](const Telemetry &t) { return t.temperatures.transformer; }},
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
        {"T 1 Temperature", "°C", 1, [](const Readings &r) { return r.temperature; }},
        {"H 1 Humidity", "%", 1, [](const Readings &r) { return r.humidity; }},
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
