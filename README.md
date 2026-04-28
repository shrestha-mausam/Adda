# Adda ESP32 Light Module

Adda is ESP32 firmware for a Wi-Fi connected light module. The device stores Wi-Fi credentials, connects to an MQTT broker, registers with the Adda controller, and listens for light commands such as `ON`, `OFF`, `TOGGLE`, and `BLINK`.

This module is designed to work with the Adda controller software:

https://github.com/shrestha-mausam/adda-controller

The controller is responsible for discovering/registering ESP32 modules and publishing light commands over MQTT.

## What This Firmware Does

- Runs on an ESP32 using the Arduino framework.
- Starts a Wi-Fi setup portal when no saved Wi-Fi credentials exist.
- Stores Wi-Fi credentials in ESP32 non-volatile storage.
- Connects to the configured MQTT broker after Wi-Fi is available.
- Publishes light/device status messages.
- Subscribes to controller commands for turning the light on, off, toggling, or blinking.
- Uses GPIO `13` as the current light/LED output pin.

## Requirements

### Hardware

- ESP32 development board compatible with PlatformIO board `mhetesp32devkit`.
- USB cable for flashing and serial monitor.
- LED or light-control circuit connected to GPIO `13`.
- A Wi-Fi network reachable by the ESP32.
- An MQTT broker reachable from that Wi-Fi network.

### Software

- [Visual Studio Code](https://code.visualstudio.com/) with the PlatformIO extension, or PlatformIO Core.
- PlatformIO-supported Python environment.
- Adda controller software from:
  https://github.com/shrestha-mausam/adda-controller

PlatformIO installs the firmware libraries declared in `platformio.ini`:

- `PubSubClient@^2.8`
- `ArduinoJson@^6.21.0`

## Configuration

The main project settings are in `platformio.ini`:

```ini
[env:mhetesp32devkit]
platform = espressif32
board = mhetesp32devkit
framework = arduino
board_build.flash_size = 2MB
```

MQTT settings are currently defined in `include/config.h`:

```cpp
constexpr auto MQTT_BROKER_ADDRESS = "192.168.4.53";
constexpr auto MQTT_BROKER_PORT = 1883;
```

Update `MQTT_BROKER_ADDRESS` if your broker or Adda controller uses a different host/IP address.

## Getting Started

1. Clone or open this firmware project.

2. Install PlatformIO.

   With VS Code, install the PlatformIO IDE extension.

   Or install PlatformIO Core:

   ```sh
   pip install platformio
   ```

3. Connect the ESP32 over USB.

4. Build the firmware:

   ```sh
   pio run
   ```

5. Upload the firmware:

   ```sh
   pio run --target upload
   ```

6. Open the serial monitor:

   ```sh
   pio device monitor --baud 9600
   ```

## First-Time Wi-Fi Setup

When the device has no saved Wi-Fi credentials, it starts a setup access point:

- SSID: `ESP32-Setup`
- Password: `esp32setup`
- Portal URL: `http://192.168.4.1`

Connect your phone or computer to the setup network, open the portal, and enter your Wi-Fi SSID and password. If the ESP32 connects successfully, it saves the credentials and switches to MQTT mode.

On later boots, the module reuses the stored Wi-Fi credentials automatically. If it cannot connect, it starts the setup portal again.

## MQTT Integration

The ESP32 identifies itself using its Wi-Fi MAC address. The ID is generated in `Config::getEsp32Id()` as a 12-character uppercase hex string.

### Topics

- Command topic: `ADDA/LIGHTS/COMMAND`
- Status topic: `ADDA/LIGHTS/STATUS/<device_id>`
- Register topic: `ADDA/LIGHTS/REGISTER/<device_id>`
- Discovery topic constant: `ADDA/LIGHTS/DISCOVERY`

### Command Payload

The controller publishes commands to `ADDA/LIGHTS/COMMAND`:

```json
{
  "device_id": "DEVICE_ID_HERE",
  "action": "ON"
}
```

Supported actions:

- `ON`
- `OFF`
- `TOGGLE`
- `BLINK`

The ESP32 ignores commands whose `device_id` does not match its own ID.

### Status Payload

The ESP32 publishes status messages to `ADDA/LIGHTS/STATUS/<device_id>`:

```json
{
  "device_id": "DEVICE_ID_HERE",
  "light_status": "ON",
  "device_status": "ONLINE"
}
```

The MQTT last-will message publishes `device_status: "OFFLINE"` if the device disconnects unexpectedly.

## Controller Registration

This ESP32 module is intended to connect and register with the Adda controller:

https://github.com/shrestha-mausam/adda-controller

After the controller registers the module, it sends a message on:

```text
ADDA/LIGHTS/REGISTER/<device_id>
```

The firmware then stores the registration state and changes its status heartbeat interval from the unregistered interval to the registered interval.

## Serial Commands

The serial monitor also accepts local test commands:

- `ON`
- `OFF`
- `TOGGLE`
- `BLINK`
- `STATUS`
- `HELP`

Use these to verify the output pin and board behavior without the controller.

## Project Structure

```text
include/
  config.h              Project constants and MQTT broker settings
  controls_manager.h    Light command interface
  dto.h                 JSON payload DTOs
  mqtt.h                MQTT client and topic helpers
  network_manager.h     Wi-Fi, SoftAP, and MQTT mode management
  softap_portal.h       Wi-Fi setup portal interface
  storage_manager.h     ESP32 Preferences storage wrapper

src/
  main.cpp
  controls/
  network/
  storage/

platformio.ini
```

## Notes

- The active light output is currently hard-coded to GPIO `13`.
- The serial monitor uses baud rate `9600`.
- Wi-Fi credentials and device registration state are stored in ESP32 Preferences/NVS.
