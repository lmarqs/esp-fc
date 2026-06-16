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
* `http://192.168.4.1/status` reports camera diagnostics (PSRAM, free heap,
  detected sensor PID and a test frame grab) — useful when the stream is blank

The camera is initialized at `QVGA` (320x240) with a 16MHz XCLK, which keeps the
current draw and WiFi impact low. With PSRAM (present on the AI-Thinker module)
two frame buffers are used, otherwise a single buffer is captured on demand.

> [!WARNING]
> Keeping WiFi and the camera active during flight consumes significant CPU and
> RAM and adds latency. Treat this as an FPV/experimentation feature, not a
> high-performance flight controller setup.

## Configuring with Betaflight Configurator

> [!IMPORTANT]
> Do **not** use an auto-reset USB-TTL adapter (one whose `DTR`/`RTS` are wired
> to `EN`/`IO0`, e.g. the ESP32-CAM-MB dock or most CH340 modules) to *configure*
> the board over serial.

When the Configurator opens the port it toggles `DTR`/`RTS`, and on such an
adapter that resets the ESP32 into the ROM bootloader. The firmware never runs,
so the Configurator reports *"No configuration received within 10 seconds"* and
disconnects. The firmware MSP itself is fine — it answers within ~2s of a normal
boot. To configure, use one of:

* **A plain 4-wire adapter** (recommended, verified) — connect only `5V`, `GND`,
  `U0T`, `U0R`; leave `DTR`/`RTS` unconnected. The board is never reset, so serial
  MSP works normally. Keep an auto-reset adapter around for flashing, or flash
  manually via `GPIO0`->`GND`.
* **MSP over WiFi** — ESP-FC can expose MSP over TCP (*Manual Selection* ->
  `tcp://192.168.4.1:1111`), which avoids the serial reset entirely. Note the TCP
  server currently only starts in WiFi config (rescue) mode, not automatically
  alongside the camera AP. See [wireless functions](/docs/wireless.md).

> [!NOTE]
> While WiFi is active the controller cannot be armed; a reboot is required.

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
