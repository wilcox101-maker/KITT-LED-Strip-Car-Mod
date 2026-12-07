#pragma once
#include <Arduino.h>
struct CRGB { union { struct { uint8_t r,g,b; }; uint8_t raw[3]; };
  CRGB():r(0),g(0),b(0){} CRGB(uint8_t R,uint8_t G,uint8_t B):r(R),g(G),b(B){}
  enum : uint32_t { Red=0xFF0000, Blue=0x0000FF, White=0xFFFFFF, Black=0 };
  CRGB(uint32_t c):r(c>>16),g(c>>8),b(c){} };
struct WS2812B{}; enum EOrder { GRB };
struct CFastLED { template<class C, uint8_t P, EOrder O> void addLeds(CRGB*, int){}
  void setBrightness(uint8_t){} void setMaxPowerInVoltsAndMilliamps(int, uint32_t){} void clear(bool=false){} void show(){} };
extern CFastLED FastLED;
void fadeToBlackBy(CRGB*, uint16_t, uint8_t); void fill_solid(CRGB*, int, const CRGB&);
