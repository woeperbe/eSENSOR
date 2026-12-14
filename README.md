# eSensor32

Temperature (and humidity) sensor for the eClock, on an ESP32. It shows the current temperature on a 4-digit TM1637
display and the minimum and maximum on an 8-digit MAX7219 display, and has its own web pages.

## Hardware

![eSensor32 wiring](docs/schematic.png)


- ESP32 (4 MB flash, "ESP32 Dev Module")
- DS18B20 (Dallas, one-wire) or AM2302 (DHT22) on GPIO 5, detected at startup
- TM1637 4-digit display: CLK GPIO 18, DIO GPIO 19
- MAX7219 8-digit display: DIN GPIO 27, CLK GPIO 25, CS GPIO 26

## Features

- Web pages: main page with a copy of the LED displays and a 24-hour chart, temperatures, status, setup
- Minimum and maximum today and all time, restarted daily at 23:59 (optional)
- Readings to MySQL every 5 minutes, with an optional daily summary table
- Pushover notifications above or below a limit, over HTTPS with certificate check
- Settings backup to a file or to the cloud (FTP), restore from both
- Automatic firmware updates over HTTP, and Arduino OTA
- Telnet console for debug output

## Building

1. Copy `secrets.example.h` to `secrets.h` and fill in your own values. `secrets.h` is not in the repository.
2. Open `eSensor32Claude.ino` in the Arduino IDE (or Visual Micro), board "ESP32 Dev Module".
3. Libraries: WiFiManager, ArduinoJson, TelnetSpy, Dusk2Dawn, OneWire, DallasTemperature, DHT sensor library,
   TM1637Display, LedControl, ArduinoFTPClient, MySQL Connector Arduino, TimeLib.

## Files

| File | What it is |
|---|---|
| `eSensor32Claude.ino` | The sketch |
| `UiTheme.h` | Shared look of the web pages, styles and scripts served once and cached |
| `InfoPages.h` | Main, temperatures, status, maintenance and result pages |
| `SetupPage.h` | The setup page, one tab per section |
| `History.h` | 24-hour history in RAM and LittleFS, and the chart |
| `Notify.h` | Pushover notifications |
| `FsBackup.h` | Export and import of the LittleFS files |
| `secrets.example.h` | Template for `secrets.h` |
| `docs/schematic.svg`, `docs/schematic.png` | Wiring diagram (the SVG is the source of the PNG) |
