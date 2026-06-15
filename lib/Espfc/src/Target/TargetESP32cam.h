#pragma once

// AI-Thinker ESP32-CAM as a minimal flight controller (no camera).
//
// This is the ESP32 target with the ESP32-CAM's pin map. The board only
// exposes 8 usable GPIOs, so there is no SPI bus, no analog input and only
// UART0. Everything else (RX protocol, features, port functions, I2C clock,
// tuning) stays at the stock ESP32 defaults and is configured over the CLI.
//
// I2C is on GPIO14/13 (free SD-data pins), not the obvious GPIO2/GPIO4:
// GPIO2 is a boot strapping pin (a gyro's I2C pull-up there blocks the
// bootloader) and GPIO4 drives the on-board flash LED. On 14/13 the gyro can
// stay connected while flashing. All pins are remappable via the CLI.

#define ESPFC_ESP32CAM

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN -1 // ppm (no free pin by default, assign via cli)

#define ESPFC_OUTPUT_COUNT 4
#define ESPFC_OUTPUT_0 12
#define ESPFC_OUTPUT_1 2
#define ESPFC_OUTPUT_2 15
#define ESPFC_OUTPUT_3 4

#define ESPFC_SERIAL_0
#define ESPFC_SERIAL_0_DEV Serial
#define ESPFC_SERIAL_0_DEV_T HardwareSerial
#define ESPFC_SERIAL_0_TX 1
#define ESPFC_SERIAL_0_RX 3
#define ESPFC_SERIAL_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_0_BAUD (SERIAL_SPEED_115200)
#define ESPFC_SERIAL_0_BBAUD (SERIAL_SPEED_NONE)

#define ESPFC_SERIAL_SOFT_0
#define ESPFC_SERIAL_SOFT_0_FN (SERIAL_FUNCTION_MSP)
#define ESPFC_SERIAL_SOFT_0_WIFI

#define ESPFC_SERIAL_REMAP_PINS
#define ESPFC_SERIAL_DEBUG_PORT SERIAL_UART_0
#define SERIAL_TX_FIFO_SIZE 0xFF

// Hardware I2C (no camera => no SCCB peripheral contention). Soft/bit-banged
// I2C busy-blocks the control loop ~600us per read and pins the CPU at 100%;
// hardware I2C is peripheral-clocked. Set the clock via the CLI `i2c_speed`.
#define ESPFC_I2C_0
#define ESPFC_I2C_0_SCL 14
#define ESPFC_I2C_0_SDA 13

#define ESPFC_BUZZER_PIN -1
#define ESPFC_BUTTON_PIN -1 // GPIO0 is a strapping pin, keep it free
#define ESPFC_LED_PIN 33 // on-board red led (active low)

#define ESPFC_ADC_SCALE (3.3f / 4096)

#define ESPFC_FEATURE_MASK (FEATURE_RX_SERIAL | FEATURE_DYNAMIC_FILTER)

#define ESPFC_GYRO_I2C_RATE_MAX 2000
#define ESPFC_GYRO_SPI_RATE_MAX 4000

#define ESPFC_DSHOT_TELEMETRY

#define ESPFC_FREE_RTOS
#ifndef CONFIG_FREERTOS_UNICORE
  #define ESPFC_MULTI_CORE
#endif

//#define ESPFC_FREE_RTOS_QUEUE
#define ESPFC_ATOMIC_QUEUE

#define ESPFC_DSP

#include "./TargetEsp32Common.h"
