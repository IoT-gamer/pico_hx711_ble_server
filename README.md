# Pico HX711 BLE Server (Peripheral)

This project implements a Bluetooth Low Energy (BLE) server on the **Raspberry Pi Pico 2W** (or Pico W) to interface with an **HX711 load cell amplifier**. It allows you to monitor weight data wirelessly and perform remote taring via a BLE connection.

## Features
* **Wireless Weight Monitoring:** Streams weight data as a 4-byte IEEE 754 float via BLE Notifications.   Remote * **Control:** Supports a remote "Tare" command over BLE.
* **Optimized Polling:** Uses a BTstack timer (250ms period) to sample the HX711 without blocking the BLE stack.
* **Automatic Advertising:** Automatically starts advertising on boot and restarts advertising when a client disconnects. 

## Hardware Requirements
* **Microcontroller:** Raspberry Pi Pico 2W or Pico W.
* **Sensor:** HX711 Load Cell Amplifier + Load Cell.
* **Connections:**
    * **HX711 CLK:** GP14   
    * **HX711 DATA:** GP15   
    * **Power:** 3.3V and GND.

## Software Structure
### GATT Profile
The server defines a custom service (`0000FF10...`) with two primary characteristics:
* **Weight Data (0xFF11):** A `NOTIFY` characteristic that sends the current weight.
* **Control (0xFF12):** A `WRITE_WITHOUT_RESPONSE` characteristic. Sending `0x01` triggers a tare command.

### Key Files
* `main.c:` Initializes the hardware (HX711 and CYW43), sets up the BTstack, and manages the main measurement loop.   
* `ble_server.c:` Handles BLE advertising, connection events, and GATT read/write callbacks.   
* `hx711_profile.gatt:` The definition file for the BLE services and characteristics.   
* `CMakeLists.txt:` Build configuration, including the automatic fetching of the `pico-hx711` library.   

## Setup and Installation
**1. Calibration**

In `main.c`, you may need to update the scale factor to match your specific load cell:
```c
hx711_set_scale(&hx, 2280.f); // Replace 2280.f with your calibrated value
```
**2. Build and Flash**

* Use VSCode with the official [Pico extension](https://marketplace.visualstudio.com/items?itemName=raspberry-pi.raspberry-pi-pico) for easier building and flashing.
* `Ctlr+Shift+P` -> `CMake: Configure`
* Click `Compile` in bottom bar.
* Put your Pico W into BOOTSEL mode (hold the BOOTSEL button while plugging it in).
* Click `Run` in bottom bar to flash the firmware.

## Usage
1. Power on the Pico. The onboard LED/Console will indicate "BLE Ready and Advertising."
2. Use a BLE scanner app (like nRF Connect) to find a device named **"Pico-HX711"**.
3. Connect to the device and subscribe to the **Weight** characteristic (`0xFF11`) to receive live data.
4. To zero the scale, write 0x01 to the Control characteristic (`0xFF12`).

## Dependencies
This project automatically fetches the following library:
* [pico-hx711](https://github.com/IoT-gamer/pico-hx711)

## License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
