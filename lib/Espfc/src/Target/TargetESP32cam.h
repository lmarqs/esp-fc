#pragma once

// AI-Thinker ESP32-CAM target.
//
// The OV2640 camera (and the on board microSD slot) occupy almost every
// usable GPIO. Only the SD data lines (2, 4, 12, 13, 14, 15) and UART0
// (1, 3) are practically free for flight controller use, so this target
// has no SPI bus and no analog inputs. Use an I2C gyro and the built in
// ESP-NOW receiver (no extra pins required).
//
//   camera pins (reserved): 0, 5, 18, 19, 21, 22, 23, 25, 26, 27, 32, 34, 35, 36, 39
//   strapping pins (boot):  0, 2, 12, 15
//
// All pins below are remappable at runtime via the CLI `resource` command.

#define ESPFC_ESP32CAM

#define ESPFC_INPUT
#define ESPFC_INPUT_PIN -1 // ppm (no free pin by default, assign via cli)

#define ESPFC_OUTPUT_COUNT 4
#define ESPFC_OUTPUT_0 12
#define ESPFC_OUTPUT_1 13
#define ESPFC_OUTPUT_2 15
#define ESPFC_OUTPUT_3 14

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

// I2C gyro. Note: SDA (GPIO4) also drives the on board flash LED, so it
// will flicker dimly during bus activity. Remap if this is undesirable.
#define ESPFC_I2C_0
#define ESPFC_I2C_0_SCL 2
#define ESPFC_I2C_0_SDA 4
#define ESPFC_I2C_0_SOFT

#define ESPFC_BUZZER_PIN -1
#define ESPFC_BUTTON_PIN -1 // GPIO0 is the camera XCLK (and boot strapping), keep it free
#define ESPFC_LED_PIN 33 // on board red led (active low)

#define ESPFC_ADC_SCALE (3.3f / 4096)

// ESP-NOW receiver by default, it needs no pins and brings up the WiFi AP
// that the camera stream is served on.
#define ESPFC_FEATURE_MASK (FEATURE_RX_SPI | FEATURE_DYNAMIC_FILTER)

// the camera + WiFi streaming share the CPU with the flight loop, so cap the
// gyro/loop rate lower than other targets to keep some headroom
#define ESPFC_GYRO_I2C_RATE_MAX 1000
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
