#pragma once
#include <Arduino.h>
#include <functional>
enum ota_error_t { OTA_AUTH_ERROR, OTA_BEGIN_ERROR, OTA_CONNECT_ERROR, OTA_RECEIVE_ERROR, OTA_END_ERROR };
struct OTAC { void setHostname(const char*){} void setPassword(const char*){} void begin(){} void handle(){}
  void onStart(std::function<void()>){} void onEnd(std::function<void()>){}
  void onProgress(std::function<void(unsigned,unsigned)>){} void onError(std::function<void(ota_error_t)>){} };
extern OTAC ArduinoOTA;
