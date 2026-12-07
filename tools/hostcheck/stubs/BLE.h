#pragma once
#include <Arduino.h>
// arduino-pico BLE library surface used by the sketch (per its docs)
struct BLEUUID { BLEUUID(String){} };
enum { BLERead=1, BLEWrite=2, BLENotify=4 };
struct BLECharacteristic { BLECharacteristic(BLEUUID, uint16_t, const char* = nullptr, uint8_t = 0, uint8_t = 0){}
  void onWrite(void(*)(BLECharacteristic*)){} void setValue(const uint8_t*, size_t){} const void* valueData(){return nullptr;} size_t valueLen(){return 0;} };
struct BLEService { BLEService(BLEUUID){} void addCharacteristic(BLECharacteristic*){} };
struct BLEServer { void addService(BLEService*){} };
struct BLEClass { void begin(String){} BLEServer* server(){return nullptr;} void startAdvertising(bool){} };
extern BLEClass BLE;
