# ESP32-CAM support

ESP-FC can run on the **AI-Thinker ESP32-CAM** board and stream live video from
the on board OV2640 camera over WiFi while acting as a flight controller. This
is **experimental** and comes with important hardware trade-offs, please read
this page carefully before using it.

## Firmware

Use the `esp32cam` firmware/build environment:

```
pio run -e esp32cam
```

The board has no USB interface, so it must be flashed with an external
USB-to-serial (TTL) adapter:

* board `5V`/`GND` to adapter `5V`/`GND`
* board `U0T` (GPIO1) to adapter `RX`
* board `U0R` (GPIO3) to adapter `TX`
* connect `GPIO0` to `GND` to enter the bootloader, then power cycle
* remove the `GPIO0`-`GND` jumper and power cycle to run the firmware

## Camera streaming

ESP-FC brings up a WiFi access point named **`ESP-FC`** and serves the MJPEG
stream from an HTTP server on port `80`:

* connect to the `ESP-FC` access point
* open `http://192.168.4.1/` in a browser to view the live stream
* the raw stream is available at `http://192.168.4.1/stream`

The camera is initialized at `VGA` (640x480) resolution when PSRAM is present
(it is on the AI-Thinker module) and `QVGA` otherwise.

> [!WARNING]
> Keeping WiFi and the camera active during flight consumes significant CPU and
> RAM and adds latency. Treat this as an FPV/experimentation feature, not a
> high-performance flight controller setup.

## Pin mapping

The OV2640 camera and the microSD slot occupy almost every usable GPIO. Only the
SD data lines and UART0 are practically free, so this target has **no SPI bus**
and **no analog (voltage/current) inputs**. Use an **I2C gyro** and the built-in
**ESP-NOW** receiver (which needs no pins).

| Function          | GPIO          | Notes                                        |
|-------------------|---------------|----------------------------------------------|
| Motor 1..4        | 12, 13, 15, 14| shared with the SD slot, leave SD unused     |
| I2C SCL / SDA     | 2 / 4         | GPIO4 also drives the flash LED (flickers)   |
| UART0 TX / RX     | 1 / 3         | MSP/CLI and flashing                         |
| LED               | 33            | on board red led (active low)                |
| Receiver          | ESP-NOW       | default, no pins required                    |

Reserved by the camera: GPIO 0, 5, 18, 19, 21, 22, 23, 25, 26, 27, 32, 34, 35,
36, 39. Strapping pins to keep in mind at boot: 0, 2, 12, 15.

All pins can be remapped at runtime with the CLI `resource` command, see the
[CLI reference](/docs/cli.md).
