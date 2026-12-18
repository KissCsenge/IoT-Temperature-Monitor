
# IoT Temperature Monitor

An IoT project for monitoring temperature and humidity
using an ESP32 microcontroller and a DHT22 sensor.

The project runs in the Wokwi simulator and uses MQTT
for communication between the ESP32 and a web dashboard.

## Features

- Temperature and humidity monitoring
- LED temperature warning
- MQTT communication
- Adjustable temperature threshold
- Configuration saving to a virtual SD card
- Configuration loading after restart
- Simple web dashboard

## Technologies

- ESP32
- DHT22
- Arduino C++
- PlatformIO
- Wokwi Simulator
- MQTT (PubSubClient and MQTT.js)
- HTML, CSS and JavaScript
- microSD (SPI)

## MQTT

Broker: test.mosquitto.org

ESP32 port: 1883

WebSocket: wss://test.mosquitto.org:8081/mqtt

Topics:

- iot-csenge-2026/status
- iot-csenge-2026/control

### Supported commands

| Command | Description |
|---------|-------------|
| get | Request current sensor data |
| get_saved | Read saved configuration |
| set:30 | Set temperature threshold to 30 C |
| save | Save configuration to SD card |
| load | Load configuration from SD card |

## How to Run

1. Open the project in Visual Studio Code.
2. Install PlatformIO and the Wokwi extension.
3. Build the firmware using PlatformIO.
4. Start the Wokwi simulation.
5. Check the Serial Monitor for Wi-Fi, MQTT and SD status.
6. Open web/index.html in a browser.
7. Use the dashboard to monitor data and send commands.

An internet connection is required for MQTT communication.

## Configuration Storage

The temperature threshold is stored in /config.txt
on the virtual SD card.

The Wokwi configuration uses writeback = true to
preserve changes when the simulation stops.

## Project Structure

- src/main.cpp - ESP32 firmware
- platformio.ini - PlatformIO configuration
- diagram.json - Circuit diagram
- wokwi.toml - Simulation settings
- web/ - Web dashboard
- sdcard/ - Virtual SD card data
- docs/ - Project screenshots and documentation

## Limitations

This project uses a public MQTT test broker.
It is intended for educational purposes and simulation.

## Author

Cenge Kis 17/24
University of Novi Sad
Faculty of Sciences
