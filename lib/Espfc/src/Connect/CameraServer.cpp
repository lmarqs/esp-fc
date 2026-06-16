#include "Connect/CameraServer.h"

#ifdef ESPFC_ESP32CAM

#include <Arduino.h>
#include <cstring>
#include "esp_camera.h"
#include "img_converters.h"
#include "esp_http_server.h"

// AI-Thinker ESP32-CAM (OV2640) pin map
#define CAM_PIN_PWDN  32
#define CAM_PIN_RESET -1
#define CAM_PIN_XCLK   0
#define CAM_PIN_SIOD  26
#define CAM_PIN_SIOC  27
#define CAM_PIN_D7    35
#define CAM_PIN_D6    34
#define CAM_PIN_D5    39
#define CAM_PIN_D4    36
#define CAM_PIN_D3    21
#define CAM_PIN_D2    19
#define CAM_PIN_D1    18
#define CAM_PIN_D0     5
#define CAM_PIN_VSYNC 25
#define CAM_PIN_HREF  23
#define CAM_PIN_PCLK  22

#define PART_BOUNDARY "123456789000000000000987654321"

static const char* STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static httpd_handle_t s_httpd = NULL;

static esp_err_t indexHandler(httpd_req_t* req)
{
  static const char html[] =
    "<!doctype html><html><head>"
    "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
    "<title>ESP-FC Camera</title>"
    "<style>body{margin:0;background:#000}img{width:100%;height:auto;display:block}</style>"
    "</head><body><img src=\"/stream\"></body></html>";
  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, html, HTTPD_RESP_USE_STRLEN);
}

// Plain text diagnostics, readable from a browser at /status. Useful on the
// ESP32-CAM where there is no easy serial access during flight.
static esp_err_t statusHandler(httpd_req_t* req)
{
  sensor_t* sensor = esp_camera_sensor_get();
  camera_fb_t* fb = esp_camera_fb_get();
  const bool frame_ok = fb != NULL;
  const unsigned frame_len = fb ? fb->len : 0;
  const int frame_w = fb ? fb->width : 0;
  const int frame_h = fb ? fb->height : 0;
  if(fb) esp_camera_fb_return(fb);

  char body[256];
  int n = snprintf(body, sizeof(body),
    "psram=%d\n"
    "free_heap=%u\n"
    "sensor=%d\n"
    "sensor_pid=0x%02x\n"
    "frame_ok=%d\n"
    "frame_len=%u\n"
    "frame=%dx%d\n",
    (int)psramFound(), (unsigned)ESP.getFreeHeap(),
    sensor ? 1 : 0, sensor ? sensor->id.PID : 0,
    (int)frame_ok, frame_len, frame_w, frame_h);

  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, body, n);
}

static esp_err_t streamHandler(httpd_req_t* req)
{
  esp_err_t res = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);
  if(res != ESP_OK) return res;

  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  char part_buf[64];
  while(true)
  {
    camera_fb_t* fb = esp_camera_fb_get();
    if(!fb) { res = ESP_FAIL; break; }

    uint8_t* jpg_buf = NULL;
    size_t jpg_len = 0;
    bool jpg_owned = false; // true when we allocated jpg_buf and must free it

    if(fb->format != PIXFORMAT_JPEG)
    {
      jpg_owned = frame2jpg(fb, 80, &jpg_buf, &jpg_len);
      esp_camera_fb_return(fb);
      fb = NULL;
      if(!jpg_owned) { res = ESP_FAIL; break; }
    }
    else
    {
      jpg_buf = fb->buf;
      jpg_len = fb->len;
    }

    res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));
    if(res == ESP_OK)
    {
      int hlen = snprintf(part_buf, sizeof(part_buf), STREAM_PART, (unsigned)jpg_len);
      res = httpd_resp_send_chunk(req, part_buf, hlen);
    }
    if(res == ESP_OK)
    {
      res = httpd_resp_send_chunk(req, (const char*)jpg_buf, jpg_len);
    }

    if(jpg_owned) free(jpg_buf);
    if(fb) esp_camera_fb_return(fb);

    if(res != ESP_OK) break; // client disconnected
  }
  return res;
}

namespace Espfc {
namespace Connect {

CameraServer::CameraServer(): _initialized(false) {}

bool CameraServer::initCamera()
{
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = CAM_PIN_D0;
  config.pin_d1 = CAM_PIN_D1;
  config.pin_d2 = CAM_PIN_D2;
  config.pin_d3 = CAM_PIN_D3;
  config.pin_d4 = CAM_PIN_D4;
  config.pin_d5 = CAM_PIN_D5;
  config.pin_d6 = CAM_PIN_D6;
  config.pin_d7 = CAM_PIN_D7;
  config.pin_xclk = CAM_PIN_XCLK;
  config.pin_pclk = CAM_PIN_PCLK;
  config.pin_vsync = CAM_PIN_VSYNC;
  config.pin_href = CAM_PIN_HREF;
  config.pin_sccb_sda = CAM_PIN_SIOD;
  config.pin_sccb_scl = CAM_PIN_SIOC;
  config.pin_pwdn = CAM_PIN_PWDN;
  config.pin_reset = CAM_PIN_RESET;
  // 16MHz xclk is gentler on the power supply than 20MHz, which matters when
  // the board is also running WiFi (brownouts are the most common failure)
  config.xclk_freq_hz = 16000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;

  if(!psramFound())
  {
    // without PSRAM keep a single DRAM buffer and capture on demand
    config.fb_count = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }

  return esp_camera_init(&config) == ESP_OK;
}

bool CameraServer::startServer()
{
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  config.ctrl_port = 32768;
  config.max_uri_handlers = 4;
  config.stack_size = 8192; // the default 4096 is tight for the stream handler
  config.core_id = 0; // keep the http task off the flight controller core (1)

  if(httpd_start(&s_httpd, &config) != ESP_OK) return false;

  httpd_uri_t index_uri = { .uri = "/", .method = HTTP_GET, .handler = indexHandler, .user_ctx = NULL };
  httpd_uri_t stream_uri = { .uri = "/stream", .method = HTTP_GET, .handler = streamHandler, .user_ctx = NULL };
  httpd_uri_t status_uri = { .uri = "/status", .method = HTTP_GET, .handler = statusHandler, .user_ctx = NULL };
  httpd_register_uri_handler(s_httpd, &index_uri);
  httpd_register_uri_handler(s_httpd, &stream_uri);
  httpd_register_uri_handler(s_httpd, &status_uri);

  return true;
}

int CameraServer::begin()
{
  if(_initialized) return 1;
  if(!initCamera()) return 0;
  if(!startServer()) return 0;
  _initialized = true;
  return 1;
}

}
}

#endif
