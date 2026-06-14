#pragma once

#include "Target/Target.h"

#ifdef ESPFC_ESP32CAM

namespace Espfc {
namespace Connect {

// OV2640 camera + MJPEG http streaming server for the AI-Thinker ESP32-CAM.
// The stream runs on its own esp_http_server task, so once started it does
// not need to be polled from the main loop.
class CameraServer
{
public:
  CameraServer();

  // Initializes the camera and starts the http server. Requires an active
  // WiFi interface (AP or STA). Safe to call more than once.
  int begin();

  bool isInitialized() const { return _initialized; }

private:
  bool initCamera();
  bool startServer();

  bool _initialized;
};

}
}

#endif
