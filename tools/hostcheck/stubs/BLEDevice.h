#pragma once
#include <Arduino.h>
// arduino-esp32 core 3.x BLE surface used by the sketch
class BLEServer; class BLECharacteristic;
struct BLEServerCallbacks { virtual ~BLEServerCallbacks(){} virtual void onConnect(BLEServer*){} virtual void onDisconnect(BLEServer*){} };
struct BLECharacteristicCallbacks { virtual ~BLECharacteristicCallbacks(){} virtual void onWrite(BLECharacteristic*){} };
struct BLEDescriptor {};
class BLECharacteristic { public: enum : uint32_t { PROPERTY_READ=1, PROPERTY_WRITE=2, PROPERTY_NOTIFY=4, PROPERTY_WRITE_NR=8 };
  void setCallbacks(BLECharacteristicCallbacks*){} String getValue(){return String("");} void setValue(uint8_t*, size_t){} void notify(){} void addDescriptor(BLEDescriptor*){} };
struct BLEService { BLECharacteristic* createCharacteristic(const char*, uint32_t){ return new BLECharacteristic(); } void start(){} };
class BLEServer { public: void setCallbacks(BLEServerCallbacks*){} BLEService* createService(const char*){ return new BLEService(); } };
struct BLEAdvertising { void addServiceUUID(const char*){} void setScanResponse(bool){} };
struct BLEDevice { static void init(String){} static BLEServer* createServer(){ return new BLEServer(); } static BLEAdvertising* getAdvertising(){ return nullptr; } static void startAdvertising(){} };
