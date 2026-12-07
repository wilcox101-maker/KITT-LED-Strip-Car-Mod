#pragma once
#include <IPAddress.h>
enum { WL_CONNECTED=3 }; enum WiFiMode_t { WIFI_STA, WIFI_AP, WIFI_AP_STA };
#if defined(ARDUINO_ARCH_RP2040)
enum wl_enc_type { ENC_TYPE_NONE=7, ENC_TYPE_WPA2=4 };
struct WiFiC { int status(); void mode(WiFiMode_t); int beginNoBlock(const char*, const char* = nullptr); bool softAP(const char*, const char*);
  void disconnect(); void setHostname(const char*); IPAddress localIP(); IPAddress softAPIP(); IPAddress gatewayIP(); IPAddress subnetMask();
  int32_t RSSI(); int32_t RSSI(uint8_t); const char* SSID(uint8_t); uint8_t encryptionType(uint8_t); int8_t scanNetworks(bool=false); int8_t scanComplete(); uint8_t* macAddress(uint8_t*); };
#else
enum wifi_auth_mode_t { WIFI_AUTH_OPEN=0, WIFI_AUTH_WPA2_PSK=3 };
struct WiFiC { int status(); bool mode(WiFiMode_t); int begin(const char*, const char* = nullptr); bool softAP(const char*, const char*);
  bool disconnect(); bool setHostname(const char*); IPAddress localIP(); IPAddress softAPIP(); IPAddress gatewayIP(); IPAddress subnetMask();
  int8_t RSSI(); int32_t RSSI(uint8_t); String SSID(uint8_t); wifi_auth_mode_t encryptionType(uint8_t); int16_t scanNetworks(bool=false); int16_t scanComplete(); uint8_t* macAddress(uint8_t*); };
#endif
extern WiFiC WiFi;
