//+--------------------------------------------------------------------------
//
//  PROJECT:     KnightRiderFront Wireless Edition + OTA   (rev 5 - multi-board)
//
//  TARGETS (one source, board picked at compile time):
//    Raspberry Pi Pico W / Pico 2 W   Wi-Fi + web + OTA + BLE   (arduino-pico core)
//    Raspberry Pi Pico / Pico 2       Lights, pot, Serial only   (arduino-pico core)
//    ESP32  (classic, e.g. DevKitC)   Wi-Fi + web + OTA + BLE   (arduino-esp32 core 3.x)
//    ESP32-S3                         Wi-Fi + web + OTA + BLE
//    ESP32-C3                         Wi-Fi + web + OTA + BLE
//    ESP32-C6                         Wi-Fi + web + OTA + BLE
//    ESP32-S2                         Wi-Fi + web + OTA (no Bluetooth hardware)
//    Pin maps for each are in "HARDWARE PIN DEFINITIONS" below.
//    ESP8266 is not supported (no BLE, one ADC pin, too few safe GPIOs).
//
//  DESCRIPTION:
//  Controls a 60-LED WS2812B strip with:
//    - Classic red Knight Rider scanner (with fading trail)
//    - Amber turn signals that start at center and cycle
//    - Red brake light that expands from center
//    - Hazard (full red blink)
//    - Police mode (red/blue)
//    - First Responder mode (red/white)
//
//  CONTROL METHODS (all share the same command language):
//    1. Vehicle inputs via relays (highest safety priority)
//    2. GPIO mode pins (GP7 / GP8)
//    3. Bluetooth LE  (works with Dabble and iOS BLE Controller)
//    4. Wi-Fi web page + simple API  (live light bar + settings panel)
//    5. Serial Monitor
//    6. 10k potentiometer on GP26 for live scanner speed
//
//  COMMANDS (Serial, BLE, or Wi-Fi):
//    mode=N          → Normal / Auto mode
//    mode=P          → Police mode
//    mode=F          → First Responder mode
//    b=128           → Brightness 0-255
//    s=25            → Scanner speed in ms (lower = faster)
//    status          → Returns current status string
//    config          → Returns all settings  (key=value list)
//    save            → Save brightness, speed and all settings to flash
//    defaults        → Load factory defaults (send "save" to keep them)
//
//    Settings (all also editable on the web page):
//    eye=4      Scanner eye width each side (LEDs)    1-10
//    fade=60    Scanner trail fade per step (higher = shorter trail) 5-250
//    trail=7    Amber trail length (LEDs)             1-20
//    amb=36     Amber step time (ms)                  10-200
//    brk=25     Brake expansion step (ms)             5-200
//    haz=220    Hazard blink interval (ms)            50-1000
//    fl=110     Police / 1st Resp flash interval (ms) 30-1000
//    hold=800   Turn signal hold-off (ms)             300-2000
//    deb=20     Input debounce (ms)                   5-200
//    pot=1      Speed pot enabled (1) / disabled (0)
//    dead=40    Pot deadband (12-bit ADC counts)      5-500
//    ma=3500    Strip power limit at 5V (mA)          500-10000
//
//    Network (Serial / Web only - refused over BLE, which has no pairing):
//    wifi            → Network status
//    ssid=MyWiFi     → Home Wi-Fi name   (ssid=  with nothing = Access Point only)
//    wpass=secret    → Home Wi-Fi password (empty or 8-63 chars)
//    apssid=Name     → Access Point name
//    appass=secret   → Access Point password (8-63 chars)
//    host=Name       → Hostname (OTA port name, BLE name, name.local)
//    otapass=secret  → OTA upload password
//    token=KEY       → Web API key (token=  with nothing = no key)
//    netsave         → Save network settings to flash
//    reboot          → Restart (refused while brake / turn inputs are active)
//    Network changes apply after a reboot; the API key applies at once.
//
//  WEB API:
//    /             Control page (#lights and #network views)
//    /cmd?c=..     Run a command (add &k=KEY if an API key is set)
//    /status       Status text
//    /state        Live state as JSON (inputs, active effect, brightness, speed)
//    /config       Hardware info + settings table as JSON
//    /leds         Current LED colours as hex RRGGBB per LED (pre-brightness)
//    /net          Network status + saved network settings as JSON (no passwords)
//    /scan         GET = scan results;  POST start=1 = start a Wi-Fi scan
//    /netcfg       POST network settings (ssid, wpass, apssid, appass, host,
//                  otapass, newtoken, action=save|savereboot)
//    /reboot       POST = restart
//
//  INPUT WIRING (all seven inputs - pin numbers per board below):
//    Each relay's NO contact connects the GPIO to the board's GND.
//    Internal pull-ups are enabled; contact closed = active (LOW).
//    Recommended: external 4.7k-10k pull-up to 3V3 + 100nF to GND at each
//    input (long vehicle wiring), and a flyback diode across each relay coil.
//    NEVER connect vehicle 12V or 5V directly to any GPIO.
//
//  SPEED CONTROL:
//    The pot sets the speed whenever it is physically moved. An s=NN command
//    (Serial / BLE / Wi-Fi) sets the speed and stays in effect until the pot
//    is moved again. Turn the pot off with pot=0 if none is fitted.
//
//  BUILD - PLATFORMIO (recommended): use the supplied platformio.ini and pick
//    an environment (picow, pico2w, pico, pico2, esp32, esp32s3, esp32c3,
//    esp32c6, esp32s2). Libraries and board options are set there.
//
//  BUILD - ARDUINO IDE:
//    Libraries: FastLED (3.9 or newer). Nothing else - BLE comes with each core.
//    Pico W / Pico 2 W  (Board Manager: "Raspberry Pi Pico/RP2040/RP2350" by
//                        Earle Philhower - use a current release; BLE needs
//                        the core's own "BLE" library, not ArduinoBLE):
//      - Tools > IP/Bluetooth Stack > "IPv4 + Bluetooth"  (without it: no BLE)
//      - Tools > Flash Size > an option with a filesystem (FS) at least as
//        large as the sketch. OTA stores the new image in LittleFS first.
//    ESP32 family  (Board Manager: "esp32" by Espressif, version 3.x):
//      - Tools > Partition Scheme > "Minimal SPIFFS (1.9MB APP with OTA)"
//        (Wi-Fi + Bluetooth + web page does not fit the default 1.2MB app)
//      - ESP32-C3 / C6 / S2 / S3 with native USB: Tools > USB CDC On Boot >
//        Enabled, so Serial goes to the USB port.
//
//  OTA FIRMWARE UPDATE:
//    - Board must be on Wi-Fi (home network or its own Access Point)
//    - In Arduino IDE choose the network port:
//        "KnightRider-Front at 192.168.x.x"
//    - Upload as normal
//    - Password: knightota   (change it below!)
//    - LEDs (including brake) are OFF during the update - only update parked.
//
//  SAFETY PRIORITY (highest → lowest) - enforced in selectEffect():
//    1. Dedicated Brake pin
//    2. Vehicle turn signals / hazard (and "both sides" = brake)
//    3. GPIO mode pins
//    4. Wireless / Serial commands
//    5. Default scanner
//
//+--------------------------------------------------------------------------

#include <Arduino.h>
#include <FastLED.h>
#include <EEPROM.h>

#ifndef ENABLE_BLE
#define ENABLE_BLE 1                               // Set to 0 to build without Bluetooth
#endif

// ============================================================
//  PLATFORM DETECTION
//  HAS_WIFI / USE_BLE decide which features are compiled in.
// ============================================================

#if defined(ARDUINO_ARCH_RP2040)                   // arduino-pico: RP2040 and RP2350
  #define PLATFORM_RP2   1
  #define PLATFORM_ESP32 0
  #if defined(PICO_RP2350)
    #define CHIP_NAME "RP2350"
  #else
    #define CHIP_NAME "RP2040"
  #endif
  #if defined(PICO_CYW43_SUPPORTED)                // Pico W / Pico 2 W radio
    #define HAS_WIFI 1
  #else
    #define HAS_WIFI 0
  #endif
  #if HAS_WIFI && defined(ENABLE_BLUETOOTH)        // Set by "IPv4 + Bluetooth" stack option
    #define HAS_BLE_HW 1
  #else
    #define HAS_BLE_HW 0
  #endif

#elif defined(ARDUINO_ARCH_ESP32)
  #define PLATFORM_RP2   0
  #define PLATFORM_ESP32 1
  #define CHIP_NAME CONFIG_IDF_TARGET              // "esp32", "esp32s3", "esp32c3", ...
  #define HAS_WIFI 1
  #if defined(CONFIG_BT_ENABLED) && (defined(CONFIG_BLUEDROID_ENABLED) || defined(CONFIG_NIMBLE_ENABLED))
    #define HAS_BLE_HW 1                           // Not on ESP32-S2
  #else
    #define HAS_BLE_HW 0
  #endif

#else
  #error "Unsupported board. Build for Raspberry Pi Pico / Pico W / Pico 2 / Pico 2 W (Earle Philhower arduino-pico core) or ESP32 / S2 / S3 / C3 / C6 (Espressif arduino-esp32 core 3.x)."
#endif

#define USE_BLE (ENABLE_BLE && HAS_BLE_HW)

#if HAS_WIFI
  #include <WiFi.h>
  #include <WebServer.h>
  #include <ArduinoOTA.h>
  #if PLATFORM_RP2
    #define KR_WIFI_OPEN ENC_TYPE_NONE             // Open network in scan results
  #else
    #define KR_WIFI_OPEN WIFI_AUTH_OPEN
  #endif
#endif

#if USE_BLE && PLATFORM_RP2
  #include <BLE.h>                                 // arduino-pico's own BLE library (BTstack)
#elif USE_BLE && PLATFORM_ESP32
  #include <BLEDevice.h>                           // arduino-esp32's built-in BLE library
  #include <BLEServer.h>
  #include <BLE2902.h>
#endif

// Small platform helpers
inline void platformReboot() {
#if PLATFORM_RP2
  rp2040.reboot();
#else
  ESP.restart();
#endif
}

inline uint32_t platformFreeHeap() {
#if PLATFORM_RP2
  return rp2040.getFreeHeap();
#else
  return ESP.getFreeHeap();
#endif
}

// ============================================================
//  USER SETTINGS - FACTORY DEFAULTS
//  These are used until network settings are saved from the web page
//  (Network tab) or with the netsave command. After that, the saved
//  values in flash are used.
// ============================================================

// Leave WIFI_SSID empty ("") to make the board create its own Access Point
const char* WIFI_SSID     = "";                    // Example: "MyHomeWiFi"
const char* WIFI_PASSWORD = "";                    // Example: "mypassword"

const char* AP_SSID       = "KnightRider-Front";   // Name of the Access Point
const char* AP_PASSWORD   = "knight123";           // At least 8 characters - CHANGE THIS

const char* OTA_HOSTNAME  = "KnightRider-Front";   // Name shown in Arduino IDE
const char* OTA_PASSWORD  = "knightota";           // CHANGE THIS TO YOUR OWN PASSWORD

// Optional web API key. Empty = no key required.
// If set, open the page as  http://<ip>/?k=YOURKEY  (the page passes it on).
const char* API_TOKEN     = "";

// ============================================================
//  HARDWARE PIN DEFINITIONS
// ============================================================

//  Default pin map per board. Any pin can be overridden from the build
//  (e.g. platformio.ini build_flags = -DPIN_DATA=12) or by editing here.
//  Rules used when choosing these defaults:
//    - Inputs avoid boot-strapping pins (a closed relay at power-up must
//      not change the boot mode) and input-only pins without pull-ups.
//    - The pot is on an ADC1 pin (ESP32 ADC2 does not work while Wi-Fi runs).
//    - Nothing on flash / PSRAM / native-USB pins.
//  ALWAYS check these against your exact board's pinout before wiring.
//
//  Board            DATA  LF  LR  RF  RR  BRK  POLICE  1stRESP  POT
//  Pico / Pico W     14    2   3   4   5    6      7       8     26
//  ESP32 DevKitC     13   18  19  21  22   23     32      33     34
//  ESP32-S3 DevKitC  18    4   5   6   7   15     16      17      1
//  ESP32-C3 DevKitM  10    1   3   4   5    6      7      20      0
//  ESP32-C6 DevKitC  21    1   2   3  10   11     18      19      0
//  ESP32-S2 (Saola / S2 Mini)
//                    16    5   6   7   8    9     10      11      1

#if PLATFORM_RP2
  #define DEF_PINS 14, 2, 3, 4, 5, 6, 7, 8, 26
#elif defined(CONFIG_IDF_TARGET_ESP32)
  #define DEF_PINS 13, 18, 19, 21, 22, 23, 32, 33, 34
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define DEF_PINS 18, 4, 5, 6, 7, 15, 16, 17, 1
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  #define DEF_PINS 10, 1, 3, 4, 5, 6, 7, 20, 0
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
  #define DEF_PINS 21, 1, 2, 3, 10, 11, 18, 19, 0
#elif defined(CONFIG_IDF_TARGET_ESP32S2)
  #define DEF_PINS 16, 5, 6, 7, 8, 9, 10, 11, 1
#else
  #error "No default pin map for this ESP32 variant - define PIN_DATA ... PIN_POT yourself"
#endif

// Pick one value out of DEF_PINS by position
#define KR_PICK(n, ...)                       KR_PICK_EXPAND_(KR_PICK_SEL_##n, __VA_ARGS__)
#define KR_PICK_EXPAND_(sel, ...)              sel(__VA_ARGS__)
#define KR_PICK_SEL_0(a, b, c, d, e, f, g, h, i) a
#define KR_PICK_SEL_1(a, b, c, d, e, f, g, h, i) b
#define KR_PICK_SEL_2(a, b, c, d, e, f, g, h, i) c
#define KR_PICK_SEL_3(a, b, c, d, e, f, g, h, i) d
#define KR_PICK_SEL_4(a, b, c, d, e, f, g, h, i) e
#define KR_PICK_SEL_5(a, b, c, d, e, f, g, h, i) f
#define KR_PICK_SEL_6(a, b, c, d, e, f, g, h, i) g
#define KR_PICK_SEL_7(a, b, c, d, e, f, g, h, i) h
#define KR_PICK_SEL_8(a, b, c, d, e, f, g, h, i) i

#ifndef PIN_DATA
  #define PIN_DATA   KR_PICK(0, DEF_PINS)
#endif
#ifndef PIN_LF
  #define PIN_LF     KR_PICK(1, DEF_PINS)
#endif
#ifndef PIN_LR
  #define PIN_LR     KR_PICK(2, DEF_PINS)
#endif
#ifndef PIN_RF
  #define PIN_RF     KR_PICK(3, DEF_PINS)
#endif
#ifndef PIN_RR
  #define PIN_RR     KR_PICK(4, DEF_PINS)
#endif
#ifndef PIN_BRK
  #define PIN_BRK    KR_PICK(5, DEF_PINS)
#endif
#ifndef PIN_POLICE
  #define PIN_POLICE KR_PICK(6, DEF_PINS)
#endif
#ifndef PIN_FIRST
  #define PIN_FIRST  KR_PICK(7, DEF_PINS)
#endif
#ifndef PIN_POT
  #define PIN_POT    KR_PICK(8, DEF_PINS)
#endif

constexpr uint8_t  DATA_PIN       = PIN_DATA;      // Data wire to WS2812B strip
constexpr uint16_t NUM_LEDS       = 60;            // Number of LEDs on the strip
#define LED_CHIP_NAME  "WS2812B"                   // Shown on the web page
#define LED_ORDER_NAME "GRB"                       // Must match addLeds<> below

// Vehicle signal inputs - Active LOW (relay contact closes pin to GND)
constexpr uint8_t LF_PIN          = PIN_LF;        // Left Front turn signal
constexpr uint8_t LR_PIN          = PIN_LR;        // Left Rear turn signal
constexpr uint8_t RF_PIN          = PIN_RF;        // Right Front turn signal
constexpr uint8_t RR_PIN          = PIN_RR;        // Right Rear turn signal
constexpr uint8_t BRK_PIN         = PIN_BRK;       // Dedicated brake input (highest priority)

// Physical mode-select pins - Active LOW (switch/relay to GND)
constexpr uint8_t POLICE_PIN      = PIN_POLICE;    // To GND forces Police mode
constexpr uint8_t FIRST_RESP_PIN  = PIN_FIRST;     // To GND forces First Responder mode

// Analog input for live speed control
constexpr uint8_t SPEED_POT_PIN   = PIN_POT;       // Middle pin of 10k potentiometer (3V3 / GND on ends)

// ============================================================
//  FIXED CONSTANTS
// ============================================================

constexpr uint16_t STATUS_MS      = 1500;          // How often status is printed / sent
constexpr uint16_t SPEED_MIN_MS   = 10;            // Fastest scanner speed
constexpr uint16_t SPEED_MAX_MS   = 70;            // Slowest scanner speed
constexpr uint16_t POT_READ_MS    = 50;            // Pot sample interval
constexpr uint16_t ADC_MAX        = 4095;          // 12-bit ADC

constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 10000; // Station connect time before AP fallback
constexpr uint32_t WIFI_RETRY_MS           = 15000; // Reconnect interval if station link drops
constexpr uint8_t  SERIAL_LINE_MAX         = 64;    // Max Serial command length

// ============================================================
//  RUNTIME SETTINGS  (editable by command / web page, saved to flash)
// ============================================================

struct Config {
  uint16_t brightness;                             // 0-255
  uint16_t scannerSpeed;                           // ms per scanner step
  uint16_t eyeWidth;                               // Scanner eye width each side
  uint16_t scannerFade;                            // Trail fade per scanner step
  uint16_t amberTrail;                             // Amber trail length
  uint16_t amberMs;                                // Amber step time
  uint16_t brakeMs;                                // Brake expansion step
  uint16_t hazardMs;                               // Hazard blink interval
  uint16_t flashMs;                                // Police / First Responder flash
  uint16_t turnHoldMs;                             // Turn input hold-off
  uint16_t debounceMs;                             // Input debounce
  uint16_t usePot;                                 // 1 = speed pot enabled
  uint16_t potDeadband;                            // Pot movement needed to take over
  uint16_t maxMilliamps;                           // FastLED power limit at 5V
};

// Factory defaults (same values as rev 2)
const Config DEFAULT_CONFIG = {
  128,   // brightness
  28,    // scannerSpeed
  4,     // eyeWidth
  60,    // scannerFade
  7,     // amberTrail
  36,    // amberMs
  25,    // brakeMs
  220,   // hazardMs
  110,   // flashMs
  800,   // turnHoldMs
  20,    // debounceMs
  1,     // usePot
  40,    // potDeadband
  3500   // maxMilliamps
};

Config cfg = DEFAULT_CONFIG;
bool configDirty = false;                          // Changed since last save

// One table drives command parsing, range checks, "config" and the web settings panel
struct SettingDef {
  const char* key;
  const char* label;
  const char* unit;
  uint16_t minV;
  uint16_t maxV;
  uint16_t Config::* field;
};

const SettingDef SETTINGS[] = {
  { "eye",   "Scanner eye width (each side)",    "LEDs",   1,    10,    &Config::eyeWidth     },
  { "fade",  "Scanner trail fade per step",      "0-255",  5,    250,   &Config::scannerFade  },
  { "trail", "Amber trail length",               "LEDs",   1,    20,    &Config::amberTrail   },
  { "amb",   "Amber step time",                  "ms",     10,   200,   &Config::amberMs      },
  { "brk",   "Brake expansion step",             "ms",     5,    200,   &Config::brakeMs      },
  { "haz",   "Hazard blink interval",            "ms",     50,   1000,  &Config::hazardMs     },
  { "fl",    "Police / 1st Resp flash interval", "ms",     30,   1000,  &Config::flashMs      },
  { "hold",  "Turn signal hold-off",             "ms",     300,  2000,  &Config::turnHoldMs   },
  { "deb",   "Input debounce",                   "ms",     5,    200,   &Config::debounceMs   },
  { "pot",   "Speed pot enabled",                "on/off", 0,    1,     &Config::usePot       },
  { "dead",  "Pot deadband",                     "counts", 5,    500,   &Config::potDeadband  },
  { "ma",    "Strip power limit @ 5V",           "mA",     500,  10000, &Config::maxMilliamps },
};
constexpr size_t NUM_SETTINGS = sizeof(SETTINGS) / sizeof(SETTINGS[0]);

// Flash storage (EEPROM emulation - separate from the LittleFS area OTA uses)
constexpr uint32_t CFG_MAGIC   = 0x4B524633;       // "KRF3"
constexpr uint16_t CFG_VERSION = 1;                // Bump if Config layout changes

struct StoredConfig {
  uint32_t magic;
  uint16_t version;
  uint16_t size;
  Config   data;
};

// ============================================================
//  NETWORK SETTINGS  (editable on the Network page, saved to flash)
// ============================================================

struct NetConfig {
  char staSsid[33];                                // Home Wi-Fi name (empty = AP only)
  char staPass[64];                                // Home Wi-Fi password
  char apSsid[33];                                 // Access Point name
  char apPass[64];                                 // Access Point password (8-63)
  char hostname[32];                               // OTA / BLE / mDNS name
  char otaPass[33];                                // OTA upload password
  char apiToken[33];                               // Web API key (empty = none)
};

NetConfig netCfg;                                  // Edited copy (what the page shows / saves)
NetConfig netActive;                               // Copy the radio is running with (from boot)
bool netDirty = false;                             // netCfg changed since last save

constexpr uint16_t EEPROM_SIZE     = 512;
constexpr uint16_t NET_EEPROM_ADDR = 64;           // StoredConfig lives at 0
constexpr uint32_t NET_MAGIC       = 0x4B524E31;   // "KRN1"
constexpr uint16_t NET_VERSION     = 1;

struct StoredNet {
  uint32_t  magic;
  uint16_t  version;
  uint16_t  size;
  NetConfig data;
};
static_assert(NET_EEPROM_ADDR >= sizeof(StoredConfig), "Settings overlap in EEPROM");
static_assert(NET_EEPROM_ADDR + sizeof(StoredNet) <= EEPROM_SIZE, "EEPROM too small");

// Where a command came from - BLE has no pairing, so it may not change the network
enum class CmdSource : uint8_t { FROM_SERIAL, FROM_BLE, FROM_WEB };

// ============================================================
//  GLOBAL VARIABLES
// ============================================================

CRGB leds[NUM_LEDS];                               // Color data for every LED

// Operating mode that can be set by Serial / BLE / Wi-Fi
enum class Mode : uint8_t { NORMAL, POLICE, FIRST_RESP };
Mode forceMode  = Mode::NORMAL;                    // Requested by wireless / Serial
Mode activeMode = Mode::NORMAL;                    // After GPIO overrides

// What is actually being drawn this frame
enum class Effect : uint8_t { SCANNER, BRAKE, HAZARD, AMBER_LEFT, AMBER_RIGHT, POLICE, FIRST_RESP };
Effect lastEffect = Effect::SCANNER;
bool firstFrame = true;

// Simple software debouncer to clean noisy vehicle signals / relay bounce
struct Debouncer {
  uint32_t lastChange = 0;
  bool lastRaw = false;
  bool state = false;

  void update(bool raw, uint32_t now) {
    if (raw != lastRaw) {
      lastChange = now;
      lastRaw = raw;
    }
    if ((now - lastChange) >= cfg.debounceMs) {
      state = lastRaw;
    }
  }
};

// Turn input = debounce + hold-off, so a flashing vehicle signal reads
// as continuously active instead of dropping out every blink.
struct TurnInput {
  Debouncer deb;
  uint32_t lastHigh = 0;
  bool seen = false;

  void update(bool raw, uint32_t now) {
    deb.update(raw, now);
    if (deb.state) {
      lastHigh = now;
      seen = true;
    }
  }

  bool held(uint32_t now) const {
    return seen && (now - lastHigh) < cfg.turnHoldMs;
  }
};

TurnInput turnLF, turnLR, turnRF, turnRR;
Debouncer debBRK, debPolice, debFirstResp;

// Knight Rider scanner state
int scannerPos = NUM_LEDS / 2;
int scannerDir = 1;
uint32_t lastScanner = 0;

// Amber turn-signal state
int amberPos = NUM_LEDS / 2;
uint32_t lastAmber = 0;

// Brake animation state
int brakeLevel = 0;
uint32_t lastBrake = 0;

// Shared flash state for hazard / police / first responder
bool flashState = false;
uint32_t lastFlash = 0;

// Speed pot state
uint32_t lastPotRead = 0;
int potLastApplied = -1;                           // -1 = pot not read yet
bool speedFromPot = false;

// Status timer
uint32_t lastStatus = 0;

// Serial line buffer (non-blocking)
String serialLine;

// Network state
#if HAS_WIFI
WebServer server(80);
#endif
enum class NetState : uint8_t { OFF, CONNECTING, STA, AP, FAILED };
NetState netState = NetState::OFF;
uint32_t netTimer = 0;
bool staLinkLost = false;
bool netServicesStarted = false;                   // Web server + OTA running
bool bleOK  = false;
volatile bool otaInProgress = false;               // True while an OTA update is running
uint32_t rebootAt = 0;                             // millis() of a scheduled reboot (0 = none)
bool scanStarted = false;                          // A Wi-Fi scan has been requested

// Bluetooth LE UUIDs (unique to this project, same on every board)
#define KR_SVC_UUID  "19B10000-E8F2-537E-4F6C-D104768A1214"
#define KR_CMD_UUID  "19B10001-E8F2-537E-4F6C-D104768A1214"   // Phone writes commands here
#define KR_STAT_UUID "19B10002-E8F2-537E-4F6C-D104768A1214"   // Replies / status (read + notify)

#if USE_BLE
// BLE write callbacks run outside loop() (interrupt level on Pico, the BT
// task on ESP32), so they only copy the command here; loop() runs it.
char bleCmdBuf[65];
volatile bool bleCmdPending = false;
volatile bool bleClientConnected = false;

void bleQueueCommand(const char* data, size_t len) {
  if (bleCmdPending) return;                       // Previous command not handled yet - drop
  if (len > sizeof(bleCmdBuf) - 1) len = sizeof(bleCmdBuf) - 1;
  memcpy(bleCmdBuf, data, len);
  bleCmdBuf[len] = '\0';
  __sync_synchronize();                            // Buffer written before the flag
  bleCmdPending = true;
}
#endif

// ============================================================
//  HELPERS
// ============================================================

// Relay contact closes the pin to GND → LOW = active
inline bool pinActive(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

// Accepts only plain digits (1-5 chars). Rejects "abc", "", "-5", "12x".
bool parseUInt(const String& s, int& out) {
  if (s.length() == 0 || s.length() > 5) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s.charAt(i))) return false;
  }
  out = s.toInt();
  return true;
}

const char* modeName(Mode m) {
  switch (m) {
    case Mode::POLICE:     return "POLICE";
    case Mode::FIRST_RESP: return "1stRESP";
    default:               return "NORMAL";
  }
}

const char* effectName(Effect e) {
  switch (e) {
    case Effect::BRAKE:       return "BRAKE";
    case Effect::HAZARD:      return "HAZARD";
    case Effect::AMBER_LEFT:  return "LEFT";
    case Effect::AMBER_RIGHT: return "RIGHT";
    case Effect::POLICE:      return "POLICE";
    case Effect::FIRST_RESP:  return "1stRESP";
    default:                  return "SCAN";
  }
}

String netDescription() {
#if !HAS_WIFI
  return String("no Wi-Fi on this board");
#else
  switch (netState) {
    case NetState::STA:
      if (staLinkLost) return String("WiFi: reconnecting");
      return String("WiFi ") + WiFi.localIP().toString();
    case NetState::AP:         return String("AP ") + WiFi.softAPIP().toString();
    case NetState::CONNECTING: return String("WiFi: connecting");
    case NetState::FAILED:     return String("WiFi: failed");
    default:                   return String("WiFi: off");
  }
#endif
}

// ============================================================
//  SETTINGS: apply, range-check, load, save
// ============================================================

void clampConfig() {
  for (size_t i = 0; i < NUM_SETTINGS; i++) {
    uint16_t& v = cfg.*(SETTINGS[i].field);
    v = constrain(v, SETTINGS[i].minV, SETTINGS[i].maxV);
  }
  cfg.brightness   = constrain(cfg.brightness, (uint16_t)0, (uint16_t)255);
  cfg.scannerSpeed = constrain(cfg.scannerSpeed, SPEED_MIN_MS, SPEED_MAX_MS);
}

void applyConfig() {
  clampConfig();
  FastLED.setBrightness((uint8_t)cfg.brightness);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, cfg.maxMilliamps);  // Brightness limiter (not a fuse)
}

bool loadConfig() {
  StoredConfig st;
  EEPROM.get(0, st);
  if (st.magic == CFG_MAGIC && st.version == CFG_VERSION && st.size == sizeof(Config)) {
    cfg = st.data;
    clampConfig();                                 // Guard against corrupted values
    configDirty = false;
    return true;
  }
  cfg = DEFAULT_CONFIG;
  configDirty = false;
  return false;
}

bool saveConfig() {
  StoredConfig st;
  st.magic   = CFG_MAGIC;
  st.version = CFG_VERSION;
  st.size    = sizeof(Config);
  st.data    = cfg;
  EEPROM.put(0, st);
  if (!EEPROM.commit()) return false;
  configDirty = false;
  return true;
}

// ---------- Network settings ----------

void copyStr(char* dst, size_t cap, const char* src) {
  strncpy(dst, src, cap - 1);
  dst[cap - 1] = '\0';
}

void defaultNetConfig(NetConfig& n) {
  memset(&n, 0, sizeof(n));
  copyStr(n.staSsid,  sizeof(n.staSsid),  WIFI_SSID);
  copyStr(n.staPass,  sizeof(n.staPass),  WIFI_PASSWORD);
  copyStr(n.apSsid,   sizeof(n.apSsid),   AP_SSID);
  copyStr(n.apPass,   sizeof(n.apPass),   AP_PASSWORD);
  copyStr(n.hostname, sizeof(n.hostname), OTA_HOSTNAME);
  copyStr(n.otaPass,  sizeof(n.otaPass),  OTA_PASSWORD);
  copyStr(n.apiToken, sizeof(n.apiToken), API_TOKEN);
}

bool validSsid(const String& s, bool allowEmpty) {
  if (s.length() == 0) return allowEmpty;
  return s.length() <= 32;
}

bool validWpaPass(const String& s, bool allowEmpty) {
  if (s.length() == 0) return allowEmpty;
  if (s.length() < 8 || s.length() > 63) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (c < 32 || c > 126) return false;           // Printable ASCII only
  }
  return true;
}

bool validHostname(const String& s) {
  if (s.length() < 1 || s.length() > 31) return false;
  if (s.charAt(0) == '-' || s.charAt(s.length() - 1) == '-') return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (!isAlphaNumeric(c) && c != '-') return false;
  }
  return true;
}

bool validSecret(const String& s, bool allowEmpty) {
  // OTA password / API key: no spaces, URL-safe characters
  if (s.length() == 0) return allowEmpty;
  if (s.length() > 32) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (!isAlphaNumeric(c) && c != '-' && c != '_' && c != '.') return false;
  }
  return true;
}

void sanitizeNetConfig(NetConfig& n) {
  // Force termination, then fall back to defaults for anything invalid
  n.staSsid[sizeof(n.staSsid) - 1]   = '\0';
  n.staPass[sizeof(n.staPass) - 1]   = '\0';
  n.apSsid[sizeof(n.apSsid) - 1]     = '\0';
  n.apPass[sizeof(n.apPass) - 1]     = '\0';
  n.hostname[sizeof(n.hostname) - 1] = '\0';
  n.otaPass[sizeof(n.otaPass) - 1]   = '\0';
  n.apiToken[sizeof(n.apiToken) - 1] = '\0';
  NetConfig d;
  defaultNetConfig(d);
  if (!validSsid(n.apSsid, false))        copyStr(n.apSsid,   sizeof(n.apSsid),   d.apSsid);
  if (!validWpaPass(n.apPass, false))     copyStr(n.apPass,   sizeof(n.apPass),   d.apPass);
  if (!validHostname(n.hostname))         copyStr(n.hostname, sizeof(n.hostname), d.hostname);
  if (!validSecret(n.otaPass, false))     copyStr(n.otaPass,  sizeof(n.otaPass),  d.otaPass);
  if (!validSecret(n.apiToken, true))     n.apiToken[0] = '\0';
  if (!validWpaPass(n.staPass, true))     n.staPass[0] = '\0';
}

bool loadNetConfig() {
  StoredNet st;
  EEPROM.get(NET_EEPROM_ADDR, st);
  bool ok = (st.magic == NET_MAGIC && st.version == NET_VERSION && st.size == sizeof(NetConfig));
  if (ok) {
    netCfg = st.data;
    sanitizeNetConfig(netCfg);
  } else {
    defaultNetConfig(netCfg);
  }
  netActive = netCfg;
  netDirty = false;
  return ok;
}

bool saveNetConfig() {
  StoredNet st;
  st.magic   = NET_MAGIC;
  st.version = NET_VERSION;
  st.size    = sizeof(NetConfig);
  st.data    = netCfg;
  EEPROM.put(NET_EEPROM_ADDR, st);
  if (!EEPROM.commit()) return false;
  netDirty = false;
  return true;
}

// True if saved settings differ from what the radio is running (reboot to apply)
bool netRebootNeeded() {
  return strcmp(netCfg.staSsid,  netActive.staSsid)  != 0 ||
         strcmp(netCfg.staPass,  netActive.staPass)  != 0 ||
         strcmp(netCfg.apSsid,   netActive.apSsid)   != 0 ||
         strcmp(netCfg.apPass,   netActive.apPass)   != 0 ||
         strcmp(netCfg.hostname, netActive.hostname) != 0 ||
         strcmp(netCfg.otaPass,  netActive.otaPass)  != 0;
}

// Reboot is refused while the vehicle is signalling - the strip goes dark during restart
bool vehicleInputsActive() {
  uint32_t now = millis();
  return debBRK.state || turnLF.held(now) || turnLR.held(now) ||
         turnRF.held(now) || turnRR.held(now);
}

String requestReboot() {
  if (vehicleInputsActive()) {
    return "ERR Brake/turn input active - reboot refused";
  }
  rebootAt = millis() + 1500;                      // Time for the reply to be sent
  if (rebootAt == 0) rebootAt = 1;
  return "OK Rebooting in 2 s";
}

// JSON string escaping for SSIDs and other user text
String jsonEscape(const char* s) {
  String out;
  for (; *s; s++) {
    char c = *s;
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if ((uint8_t)c < 0x20) {
      char buf[7];
      snprintf(buf, sizeof(buf), "\\u%04x", (uint8_t)c);
      out += buf;
    }
    else out += c;
  }
  return out;
}

#if HAS_WIFI
String macString() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(buf);
}

// Short network summary for the "wifi" command (fits the 128-byte BLE status)
String getNetStatusString() {
  String s = "Net:" + netDescription();
  s += " Host:";
  s += netActive.hostname;
  if (netState == NetState::STA && !staLinkLost) {
    s += " RSSI:" + String(WiFi.RSSI());
  }
  if (netDirty) s += " *unsaved";
  else if (netRebootNeeded()) s += " *reboot to apply";
  return s;
}
#endif  // HAS_WIFI

// ============================================================
//  UNIFIED COMMAND PROCESSOR
//  Serial, BLE and Wi-Fi all call this function so behaviour is identical
// ============================================================

String getStatusString() {
  // Mode = requested mode, Act = what the strip is really showing
  String s = "Mode:";
  s += modeName(forceMode);
  if (activeMode != forceMode) {
    s += "(GPIO:";
    s += modeName(activeMode);
    s += ")";
  }
  s += " Act:";
  s += effectName(lastEffect);
  s += " Bri:" + String(cfg.brightness);
  s += " Spd:" + String(cfg.scannerSpeed);
  s += speedFromPot ? "(pot)" : "(set)";
  if (configDirty) s += " *unsaved";
  return s;
}

// Compact "key=value" list - short enough for the 128-byte BLE characteristic
String getConfigString() {
  String s;
  for (size_t i = 0; i < NUM_SETTINGS; i++) {
    if (i) s += ' ';
    s += SETTINGS[i].key;
    s += '=';
    s += String(cfg.*(SETTINGS[i].field));
  }
  return s;
}

// Network keys keep their case (passwords, SSIDs); everything else is case-insensitive
bool isNetKey(const String& key) {
  return key == "ssid" || key == "wpass" || key == "apssid" || key == "appass" ||
         key == "host" || key == "otapass" || key == "token";
}

// Hide secrets when echoing commands to the Serial log
String maskForLog(const String& cmd) {
  int eq = cmd.indexOf('=');
  if (eq < 1) return cmd;
  String key = cmd.substring(0, eq);
  key.trim();
  key.toLowerCase();
  if (key == "wpass" || key == "appass" || key == "otapass" || key == "token") {
    return key + "=****";
  }
  return cmd;
}

String processNetCommand(const String& key, const String& val) {
  if (key == "ssid") {
    if (!validSsid(val, true)) return "ERR SSID must be 0-32 characters";
    copyStr(netCfg.staSsid, sizeof(netCfg.staSsid), val.c_str());
    if (val.length() == 0) netCfg.staPass[0] = '\0';   // Forget network
  } else if (key == "wpass") {
    if (!validWpaPass(val, true)) return "ERR Wi-Fi password must be empty or 8-63 characters";
    copyStr(netCfg.staPass, sizeof(netCfg.staPass), val.c_str());
  } else if (key == "apssid") {
    if (!validSsid(val, false)) return "ERR AP name must be 1-32 characters";
    copyStr(netCfg.apSsid, sizeof(netCfg.apSsid), val.c_str());
  } else if (key == "appass") {
    if (!validWpaPass(val, false)) return "ERR AP password must be 8-63 characters";
    copyStr(netCfg.apPass, sizeof(netCfg.apPass), val.c_str());
  } else if (key == "host") {
    if (!validHostname(val)) return "ERR Hostname: 1-31 letters, digits or -";
    copyStr(netCfg.hostname, sizeof(netCfg.hostname), val.c_str());
  } else if (key == "otapass") {
    if (!validSecret(val, false)) return "ERR OTA password: 1-32 of A-Z a-z 0-9 - _ .";
    copyStr(netCfg.otaPass, sizeof(netCfg.otaPass), val.c_str());
  } else if (key == "token") {
    if (!validSecret(val, true)) return "ERR API key: 0-32 of A-Z a-z 0-9 - _ .";
    copyStr(netCfg.apiToken, sizeof(netCfg.apiToken), val.c_str());   // Applies at once
  }
  netDirty = true;
  if (key == "token") return "OK API key set (send netsave to keep)";
  return "OK " + key + " set (send netsave, then reboot)";
}

String processCommand(String raw, CmdSource src) {
  raw.trim();

  if (raw.length() == 0) {
    return "Empty command";
  }

  // Split key=value. Only the key is lower-cased here.
  int eq = raw.indexOf('=');
  String key = (eq < 0) ? raw : raw.substring(0, eq);
  String val = (eq < 0) ? String("") : raw.substring(eq + 1);
  key.trim();
  key.toLowerCase();
  val.trim();

  bool fromBle = (src == CmdSource::FROM_BLE);

  // Word commands
  if (eq < 0) {
    if (key == "status")   return getStatusString();
    if (key == "config")   return getConfigString();
#if HAS_WIFI
    if (key == "wifi")     return getNetStatusString();
#else
    if (key == "wifi" || key == "netsave") return "ERR No Wi-Fi on this board";
#endif
    if (key == "save")     return saveConfig() ? "OK Saved" : "ERR Save failed";
    if (key == "defaults") {
      cfg = DEFAULT_CONFIG;
      applyConfig();
      speedFromPot = false;
      configDirty = true;
      return "OK Defaults loaded (send save to keep)";
    }
    if (key == "netsave") {
      if (fromBle) return "ERR Network changes not allowed over BLE";
      if (!saveNetConfig()) return "ERR Save failed";
      return netRebootNeeded() ? "OK Network saved - reboot to apply" : "OK Network saved";
    }
    if (key == "reboot") {
      if (fromBle) return "ERR Reboot not allowed over BLE";
      return requestReboot();
    }
    return "ERR Unknown command";
  }

  if (key.length() == 0) {
    return "ERR Unknown command";
  }

  // Network settings - case preserved, never over BLE
  if (isNetKey(key)) {
#if !HAS_WIFI
    return "ERR No Wi-Fi on this board";
#endif
    if (fromBle) return "ERR Network changes not allowed over BLE";
    return processNetCommand(key, val);
  }

  val.toLowerCase();

  // Mode command: mode=N / mode=P / mode=F
  if (key == "mode") {
    if (val.length() < 1) {
      return "ERR Bad mode";
    }
    char m = val.charAt(0);
    if (m == 'n') {
      forceMode = Mode::NORMAL;
      return "OK Mode=NORMAL";
    }
    if (m == 'p') {
      forceMode = Mode::POLICE;
      return "OK Mode=POLICE";
    }
    if (m == 'f') {
      forceMode = Mode::FIRST_RESP;
      return "OK Mode=1stRESP";
    }
    return "ERR Unknown mode";
  }

  int v;

  // Brightness command: b=128
  if (key == "b") {
    if (!parseUInt(val, v)) {
      return "ERR Bad brightness (0-255)";
    }
    cfg.brightness = constrain(v, 0, 255);
    FastLED.setBrightness((uint8_t)cfg.brightness);
    configDirty = true;
    return "OK Brightness=" + String(cfg.brightness);
  }

  // Speed command: s=25
  if (key == "s") {
    if (!parseUInt(val, v)) {
      return "ERR Bad speed (" + String(SPEED_MIN_MS) + "-" + String(SPEED_MAX_MS) + ")";
    }
    cfg.scannerSpeed = constrain(v, (int)SPEED_MIN_MS, (int)SPEED_MAX_MS);
    speedFromPot = false;                          // Holds until the pot is moved
    configDirty = true;
    return "OK Speed=" + String(cfg.scannerSpeed);
  }

  // Table-driven settings: eye=4, haz=220, ...
  for (size_t i = 0; i < NUM_SETTINGS; i++) {
    const SettingDef& sd = SETTINGS[i];
    if (key == sd.key) {
      if (!parseUInt(val, v)) {
        return "ERR Bad value for " + key + " (" + String(sd.minV) + "-" + String(sd.maxV) + ")";
      }
      cfg.*(sd.field) = constrain(v, (int)sd.minV, (int)sd.maxV);
      applyConfig();
      if (sd.field == &Config::usePot && cfg.usePot) {
        potLastApplied = -1;                       // Re-read pot immediately when re-enabled
      }
      configDirty = true;
      return "OK " + key + "=" + String(cfg.*(sd.field));
    }
  }

  return "ERR Unknown command";
}

// ============================================================
//  SERIAL (non-blocking line reader)
// ============================================================

void serviceSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (serialLine.length() > 0) {
        Serial.println(processCommand(serialLine, CmdSource::FROM_SERIAL));
        serialLine = "";
      }
    } else if (serialLine.length() < SERIAL_LINE_MAX) {
      serialLine += c;
    }
  }
}

// ============================================================
//  BLUETOOTH LE
//  Same service and UUIDs on every board. Commands arrive on KR_CMD_UUID,
//  replies and the periodic status go out on KR_STAT_UUID (read + notify).
// ============================================================

#if USE_BLE && PLATFORM_RP2
// ---------- Pico W / Pico 2 W: arduino-pico BLE library (BTstack) ----------
BLECharacteristic* cmdChar  = nullptr;
BLECharacteristic* statChar = nullptr;

void onBleCmdWrite(BLECharacteristic* c) {       // Interrupt level - copy only
  bleQueueCommand((const char*)c->valueData(), c->valueLen());
}

bool bleStart(const char* name) {
  BLE.begin(String(name));
  BLEService* svc = new BLEService(BLEUUID(String(KR_SVC_UUID)));
  cmdChar  = new BLECharacteristic(BLEUUID(String(KR_CMD_UUID)),  BLERead | BLEWrite,  "Command");
  statChar = new BLECharacteristic(BLEUUID(String(KR_STAT_UUID)), BLERead | BLENotify, "Status");
  cmdChar->onWrite(onBleCmdWrite);
  svc->addCharacteristic(cmdChar);
  svc->addCharacteristic(statChar);
  BLE.server()->addService(svc);
  BLE.startAdvertising(true);
  return true;
}

void bleSetStatus(const String& s) {             // Also notifies subscribed phones
  if (statChar) statChar->setValue((const uint8_t*)s.c_str(), s.length());
}

const char* bleStateName() { return "advertising"; }   // Library has no connected flag

#elif USE_BLE && PLATFORM_ESP32
// ---------- ESP32 family: built-in BLE library ----------
BLECharacteristic* cmdChar  = nullptr;
BLECharacteristic* statChar = nullptr;

class KRServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* s) override { bleClientConnected = true; }
  void onDisconnect(BLEServer* s) override {
    bleClientConnected = false;
    BLEDevice::startAdvertising();               // Let the phone reconnect
  }
};

class KRCmdCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {  // BT task - copy only
    auto v = c->getValue();                       // std::string (core 2.x) or String (3.x)
    bleQueueCommand(v.c_str(), v.length());
  }
};

bool bleStart(const char* name) {
  BLEDevice::init(name);
  BLEServer* srv = BLEDevice::createServer();
  srv->setCallbacks(new KRServerCallbacks());
  BLEService* svc = srv->createService(KR_SVC_UUID);
  cmdChar = svc->createCharacteristic(KR_CMD_UUID,
              BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_WRITE |
              BLECharacteristic::PROPERTY_WRITE_NR);
  cmdChar->setCallbacks(new KRCmdCallbacks());
  statChar = svc->createCharacteristic(KR_STAT_UUID,
              BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  statChar->addDescriptor(new BLE2902());
  svc->start();
  BLEAdvertising* adv = BLEDevice::getAdvertising();
  adv->addServiceUUID(KR_SVC_UUID);
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
  return true;
}

void bleSetStatus(const String& s) {
  if (!statChar) return;
  statChar->setValue((uint8_t*)s.c_str(), s.length());
  if (bleClientConnected) statChar->notify();
}

const char* bleStateName() { return bleClientConnected ? "connected" : "advertising"; }
#endif

#if USE_BLE
// Called from loop(): run a command a phone sent
void serviceBle() {
  if (!bleCmdPending) return;
  __sync_synchronize();
  String value = String(bleCmdBuf);
  bleCmdPending = false;
  value.trim();
  if (value.length() == 0) return;

  String result = processCommand(value, CmdSource::FROM_BLE);
  bleSetStatus(result);                           // Reply so the phone can read it

  Serial.print("BLE: ");
  Serial.print(maskForLog(value));
  Serial.print(" -> ");
  Serial.println(result);
}

bool setupBLE() {
  if (!bleStart(netActive.hostname)) {
    Serial.println("ERROR: BLE start failed");
    return false;
  }
  bleSetStatus("Ready");
  Serial.print("BLE advertising as '");
  Serial.print(netActive.hostname);
  Serial.println("'");
  return true;
}
#endif

// ============================================================
//  WIFI WEB PAGE + OTA  (boards with Wi-Fi only)
// ============================================================

#if HAS_WIFI


const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>KnightRider Front</title>
  <style>
    body{font-family:sans-serif;background:#111;color:#eee;margin:0;padding:12px;text-align:center}
    h2{margin:6px 0 10px}
    h3{margin:4px 0 12px;font-size:.85em;color:#999;text-transform:uppercase;letter-spacing:.1em}
    .card{background:#1b1b1b;border-radius:14px;padding:14px;margin:10px auto;max-width:720px}
    #bar{display:flex;gap:2px;padding:10px 8px;background:#050505;border-radius:10px;border:1px solid #333}
    #bar div{flex:1;height:26px;border-radius:2px;background:#161616;transition:background .05s}
    .ends{display:flex;justify-content:space-between;font-size:.75em;color:#777;margin-top:5px}
    #act{color:#eee;font-weight:bold;letter-spacing:.05em}
    .pills{margin-top:8px}
    .pills span{display:inline-block;padding:4px 10px;margin:3px;border-radius:999px;background:#262626;color:#666;font-size:.8em}
    .pills span.on{background:#c00;color:#fff}
    .pills span.amb.on{background:#f80;color:#000}
    .pills span.gp.on{background:#2d5fd0;color:#fff}
    button{font-size:1.15em;padding:12px 20px;margin:6px;border:none;border-radius:12px;min-width:110px;cursor:pointer}
    .n{background:#555;color:#fff}.p{background:#c00;color:#fff}.f{background:#f80;color:#000}
    .g{background:#333;color:#eee;font-size:.95em;min-width:0}
    input[type=range]{width:85%;margin:6px 0}
    #status{font-size:.95em;color:#0f0;min-height:1.3em;margin:10px 0 0}
    table{width:100%;border-collapse:collapse;font-size:.9em}
    td{padding:6px 4px;border-bottom:1px solid #262626;text-align:left}
    td.v{width:100px}
    td.u{color:#777;width:56px;font-size:.85em}
    td input[type=number]{width:84px;padding:6px;border-radius:6px;border:1px solid #444;background:#0d0d0d;color:#eee;font-size:1em}
    td input.chg{border-color:#f80}
    #dirty{color:#f80;font-size:.85em;min-height:1.2em}
    .info{font-size:.8em;color:#888;margin:8px 0 0}
    .tabs{display:flex;max-width:720px;margin:0 auto 4px;background:#1b1b1b;border-radius:12px;padding:4px}
    .tabs a{flex:1;padding:10px;border-radius:9px;color:#aaa;text-decoration:none;font-weight:bold}
    .tabs a.on{background:#c00;color:#fff}
    .kv td:first-child{color:#999;width:40%}
    .kv td{font-family:ui-monospace,Menlo,Consolas,monospace;font-size:.92em}
    .form{text-align:left}
    .form label{display:block;font-size:.85em;color:#aaa;margin:12px 0 4px}
    .form input[type=text],.form input[type=password]{width:100%;box-sizing:border-box;padding:10px;border-radius:8px;border:1px solid #444;background:#0d0d0d;color:#eee;font-size:1em}
    .row{display:flex;gap:8px;align-items:center}
    .row input{flex:1}
    .row button{margin:0}
    .hint{font-size:.78em;color:#777;margin:4px 0 0}
    #scanres button{display:flex;justify-content:space-between;width:100%;margin:6px 0;text-align:left;background:#262626;color:#eee;font-size:.95em;padding:10px 12px}
    #scanres .sig{color:#8c8}
    .warnline{color:#f80;font-size:.85em;min-height:1.2em;margin:8px 0 0}
    #netmsg{min-height:1.3em;color:#0f0;font-size:.95em}
    #netmsg.err{color:#f55}
    .danger{background:#5a1a1a;color:#fdd}
  </style>
</head>
<body>
  <h2>KnightRider Front</h2>
  <div class="tabs"><a href="#lights" id="t_lights" class="on">Lights</a><a href="#network" id="t_network">Network</a></div>

  <div id="v_lights">
  <div class="card">
    <div id="bar"></div>
    <div class="ends"><span>0 &middot; Left</span><span id="act">--</span><span id="lastIdx">-- &middot; Right</span></div>
    <div class="pills">
      <span id="i_brk">BRAKE</span><span id="i_lf" class="amb">LF</span><span id="i_lr" class="amb">LR</span><span id="i_rf" class="amb">RF</span><span id="i_rr" class="amb">RR</span><span id="i_gp7" class="gp">GP7 Police</span><span id="i_gp8" class="gp">GP8 1st Resp</span>
    </div>
  </div>

  <div class="card">
    <div>
      <button class="n" onclick="send('mode=N')">Normal</button>
      <button class="p" onclick="send('mode=P')">Police</button>
      <button class="f" onclick="send('mode=F')">1st Resp</button>
    </div>
    <p>Brightness: <span id="bv">128</span></p>
    <input id="bri" type="range" min="0" max="255" value="128"
           oninput="$('bv').innerText=this.value"
           onchange="send('b='+this.value)">
    <p>Speed: <span id="sv">28</span> ms <span id="ssrc" style="color:#777"></span></p>
    <input id="spd" type="range" min="10" max="70" value="28"
           oninput="$('sv').innerText=this.value"
           onchange="send('s='+this.value)">
    <p id="status">Status: --</p>
  </div>

  <div class="card">
    <h3>Settings</h3>
    <table id="settings"></table>
    <p id="dirty"></p>
    <button class="g" onclick="send('save')">Save to flash</button>
    <button class="g" onclick="send('defaults')">Restore defaults</button>
    <p class="info" id="hw"></p>
  </div>
  </div>

  <div id="v_network" hidden>
    <div class="card">
      <h3>Connection</h3>
      <table class="kv" id="netst"></table>
      <p class="warnline" id="netwarn"></p>
    </div>

    <div class="card form">
      <h3 style="text-align:center">Home Wi-Fi</h3>
      <label for="n_ssid">Network name (SSID)</label>
      <div class="row"><input type="text" id="n_ssid" maxlength="32" autocomplete="off" placeholder="None - Access Point only"><button class="g" id="scanbtn" onclick="scan()">Scan</button></div>
      <div id="scanres"></div>
      <label for="n_wpass">Password</label>
      <input type="password" id="n_wpass" maxlength="63" autocomplete="new-password" placeholder="unchanged">
      <p class="hint" id="h_wpass"></p>
      <p class="hint">If the board can't join within 10 seconds at power-up, it starts its own Access Point instead.</p>
      <button class="g" onclick="forget()">Forget network</button>
    </div>

    <div class="card form">
      <h3 style="text-align:center">Access Point</h3>
      <label for="n_apssid">Access Point name</label>
      <input type="text" id="n_apssid" maxlength="32" autocomplete="off">
      <label for="n_appass">Access Point password (8-63 characters)</label>
      <input type="password" id="n_appass" maxlength="63" autocomplete="new-password" placeholder="unchanged">
    </div>

    <div class="card form">
      <h3 style="text-align:center">Device &amp; security</h3>
      <label for="n_host">Hostname (OTA port, Bluetooth name, name.local)</label>
      <input type="text" id="n_host" maxlength="31" autocomplete="off">
      <label for="n_otapass">OTA upload password</label>
      <input type="password" id="n_otapass" maxlength="32" autocomplete="new-password" placeholder="unchanged">
      <label for="n_token">Web API key</label>
      <div class="row"><input type="text" id="n_token" maxlength="32" autocomplete="off" placeholder="unchanged" oninput="tokenEdited=true"><button class="g" onclick="clearToken()">Remove</button></div>
      <p class="hint" id="h_token"></p>
    </div>

    <div class="card">
      <p id="netmsg"></p>
      <button class="g" onclick="saveNet(false)">Save</button>
      <button class="p" onclick="saveNet(true)">Save &amp; reboot</button>
      <button class="g danger" onclick="rebootNow()">Reboot</button>
      <p class="info">Wi-Fi, Access Point, hostname and OTA changes apply after a reboot. A new API key applies straight away.
        Reboot is refused while a brake or turn input is active, because the lights go off while it restarts.</p>
    </div>
  </div>

  <script>
    var K=new URLSearchParams(location.search).get('k')||'';
    var cells=[], N=0, BRI=128;
    function $(i){return document.getElementById(i);}
    function send(c){
      return fetch('/cmd?c='+encodeURIComponent(c)+'&k='+encodeURIComponent(K))
        .then(function(r){return r.text();})
        .then(function(t){
          $('status').innerText=t;
          if(t.indexOf('OK')===0 && !/^(mode|b|s)=/i.test(c)) loadConfig();
          pollState();
        })
        .catch(function(){$('status').innerText='Error';});
    }
    function buildBar(n){
      var b=$('bar'); b.innerHTML=''; cells=[];
      for(var i=0;i<n;i++){var d=document.createElement('div'); d.title='LED '+i; b.appendChild(d); cells.push(d);}
      $('lastIdx').innerHTML=(n-1)+' &middot; Right';
    }
    function loadConfig(){
      fetch('/config').then(function(r){return r.json();}).then(function(c){
        if(c.leds!==N){N=c.leds; buildBar(N);}
        $('spd').min=c.speedMin; $('spd').max=c.speedMax;
        $('hw').innerText=(c.board?c.board.toUpperCase()+' · ':'')+c.leds+' x '+c.chip+' ('+c.order+') on GPIO '+c.pin+' · '+c.net;
        var t=$('settings'); t.innerHTML='';
        c.settings.forEach(function(s){
          var tr=document.createElement('tr'), inp;
          var td1=document.createElement('td'); td1.innerText=s.l; td1.title='Command: '+s.k+'=  (default '+s.d+')';
          var td2=document.createElement('td'); td2.className='v';
          var td3=document.createElement('td'); td3.className='u'; td3.innerText=s.u;
          inp=document.createElement('input');
          if(s.min===0 && s.max===1){
            inp.type='checkbox'; inp.checked=s.v===1;
            inp.onchange=function(){send(s.k+'='+(inp.checked?1:0));};
          }else{
            inp.type='number'; inp.min=s.min; inp.max=s.max; inp.value=s.v;
            if(s.v!==s.d) inp.className='chg';
            inp.onchange=function(){send(s.k+'='+inp.value);};
          }
          td2.appendChild(inp); tr.appendChild(td1); tr.appendChild(td2); tr.appendChild(td3); t.appendChild(tr);
        });
      }).catch(function(){});
    }
    function pill(id,on){$(id).className=$(id).className.replace(/ ?on/g,'')+(on?' on':'');}
    function pollState(){
      fetch('/state').then(function(r){return r.json();}).then(function(s){
        BRI=s.bri;
        var b=$('bri'), p=$('spd');
        if(document.activeElement!==b){b.value=s.bri; $('bv').innerText=s.bri;}
        if(document.activeElement!==p){p.value=s.spd; $('sv').innerText=s.spd;}
        $('ssrc').innerText='('+(s.src==='pot'?'from pot':'set')+')';
        $('act').innerText=s.act;
        $('status').innerText=s.txt;
        pill('i_brk',s.in.brk); pill('i_lf',s.in.lf); pill('i_lr',s.in.lr); pill('i_rf',s.in.rf);
        pill('i_rr',s.in.rr); pill('i_gp7',s.in.gp7); pill('i_gp8',s.in.gp8);
        $('dirty').innerText=s.dirty?'Unsaved changes - press Save to keep them after power-off':'';
      }).catch(function(){});
    }
    // ---------- Views ----------
    function route(){
      var net=(location.hash==='#network');
      $('v_lights').hidden=net; $('v_network').hidden=!net;
      $('t_lights').className=net?'':'on'; $('t_network').className=net?'on':'';
      if(net) loadNet(true);
    }
    window.addEventListener('hashchange',route);

    // ---------- Network ----------
    var tokenEdited=false, rebootWatch=null;
    function netMsg(t){ var m=$('netmsg'); m.innerText=t; m.className=(t.indexOf('ERR')===0)?'err':''; }
    function fmtUp(s){ var d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);
      return (d?d+'d ':'')+(d||h?h+'h ':'')+m+'m'; }
    function sigText(r){ if(!r) return '--'; var q=r>=-55?'excellent':r>=-67?'good':r>=-75?'fair':'weak'; return r+' dBm ('+q+')'; }
    function row(k,v){ return '<tr><td>'+k+'</td><td>'+v+'</td></tr>'; }
    function esc(s){ return String(s).replace(/[&<>"]/g,function(c){return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c];}); }
    function loadNet(fill){
      return fetch('/net').then(function(r){return r.json();}).then(function(s){
        var modes={STA:'Home Wi-Fi',AP:'Access Point',CONNECTING:'Connecting...',RECONNECTING:'Reconnecting...',FAILED:'Wi-Fi failed',OFF:'Off'};
        var h=row('Mode',modes[s.mode]||s.mode)+row(s.mode==='AP'?'AP name':'Network',esc(s.ssid||'--'))+
          row('IP address',s.ip||'--')+row('Gateway',s.gw||'--')+row('Subnet',s.mask||'--');
        if(s.mode==='STA'||s.mode==='RECONNECTING') h+=row('Signal',sigText(s.rssi));
        h+=row('Hostname',esc(s.host)+' <span style="color:#777">('+esc(s.host).toLowerCase()+'.local)</span>')+
          row('MAC',s.mac)+row('Bluetooth',s.ble)+row('Uptime',fmtUp(s.up))+row('Free memory',Math.round(s.heap/1024)+' KB');
        $('netst').innerHTML=h;
        var w=[];
        if(s.dirty) w.push('Unsaved network changes.');
        else if(s.reboot) w.push('Saved settings differ from what is running - reboot to apply.');
        if(s.defaultPw) w.push('Default AP or OTA password in use - change it below.');
        if(!s.cfg.token) w.push('No API key set - anyone who can join this network can change settings.');
        $('netwarn').innerText=w.join(' ');
        if(fill){
          $('n_ssid').value=s.cfg.ssid; $('n_apssid').value=s.cfg.apssid; $('n_host').value=s.cfg.host;
          $('n_wpass').value=''; $('n_appass').value=''; $('n_otapass').value=''; $('n_token').value=''; tokenEdited=false;
          $('n_wpass').placeholder=s.cfg.wpass?'unchanged (set)':'none (open network)';
          $('h_wpass').innerText='Leave blank to keep the saved password.';
          $('n_appass').placeholder='unchanged (set)';
          $('n_otapass').placeholder='unchanged (set)';
          $('n_token').placeholder=s.cfg.token?'unchanged (set)':'none';
          $('h_token').innerText=s.cfg.token?'Open the page as http://'+(s.ip||'<ip>')+'/?k=YOURKEY to use it.':'Recommended: set a key so only you can change settings.';
        }
      });
    }
    function post(path,p){
      p.append('k',K);
      return fetch(path,{method:'POST',body:p}).then(function(r){return r.text();});
    }
    function scan(){
      var b=$('scanbtn'), out=$('scanres'); b.disabled=true; b.innerText='Scanning'; out.innerHTML='';
      var tries=0, done=function(){b.disabled=false; b.innerText='Scan';};
      post('/scan',new URLSearchParams({start:'1'})).then(function(){
        (function poll(){
          fetch('/scan').then(function(r){return r.json();}).then(function(s){
            if(s.state==='running' && ++tries<25){ setTimeout(poll,600); return; }
            done();
            if(s.state!=='done'){ out.innerHTML='<p class="hint">Scan failed. Scanning may not work while the board is running its own Access Point.</p>'; return; }
            if(!s.nets.length){ out.innerHTML='<p class="hint">No networks found.</p>'; return; }
            s.nets.sort(function(a,b){return b.r-a.r;});
            s.nets.forEach(function(n){
              var btn=document.createElement('button');
              btn.innerHTML='<span>'+esc(n.s)+(n.o?' <span style="color:#777">(open)</span>':'')+'</span><span class="sig">'+n.r+' dBm</span>';
              btn.onclick=function(){ $('n_ssid').value=n.s; out.innerHTML=''; $('n_wpass').value=''; $('n_wpass').placeholder=n.o?'none (open network)':'enter password'; if(!n.o) $('n_wpass').focus(); };
              out.appendChild(btn);
            });
          }).catch(function(){done(); out.innerHTML='<p class="hint">Scan failed.</p>';});
        })();
      }).catch(done);
    }
    function forget(){ $('n_ssid').value=''; $('n_wpass').value=''; netMsg('Network cleared - press Save to apply. The board will run as an Access Point.'); }
    function clearToken(){ $('n_token').value=''; tokenEdited=true; netMsg('API key will be removed when you press Save.'); }
    function saveNet(reboot){
      var p=new URLSearchParams();
      p.append('ssid',$('n_ssid').value.trim());
      if($('n_wpass').value) p.append('wpass',$('n_wpass').value);
      p.append('apssid',$('n_apssid').value.trim());
      if($('n_appass').value) p.append('appass',$('n_appass').value);
      p.append('host',$('n_host').value.trim());
      if($('n_otapass').value) p.append('otapass',$('n_otapass').value);
      var newKey=$('n_token').value.trim();
      if(tokenEdited) p.append('newtoken',newKey);
      p.append('action',reboot?'savereboot':'save');
      post('/netcfg',p).then(function(t){
        netMsg(t);
        if(t.indexOf('OK')!==0) return;
        if(tokenEdited){ K=newKey; tokenEdited=false; }
        if(t.indexOf('rebooting')>=0) watchReboot(); else loadNet(true);
      }).catch(function(){netMsg('ERR No response from device');});
    }
    function rebootNow(){
      post('/reboot',new URLSearchParams()).then(function(t){ netMsg(t); if(t.indexOf('OK')===0) watchReboot(); })
        .catch(function(){netMsg('ERR No response from device');});
    }
    function watchReboot(){
      var t0=Date.now(); clearInterval(rebootWatch);
      netMsg('Rebooting... If the Wi-Fi settings changed, reconnect your phone to the new network and reopen this page.');
      rebootWatch=setInterval(function(){
        if(Date.now()-t0<3000) return;
        fetch('/net').then(function(r){ if(!r.ok) throw 0; clearInterval(rebootWatch); netMsg('Device is back online.'); loadNet(true); loadConfig(); })
          .catch(function(){ if(Date.now()-t0>60000){ clearInterval(rebootWatch); netMsg('Device did not come back on this network - it may now be on a different one.'); } });
      },1500);
    }
    setInterval(function(){ if(!$('v_network').hidden) loadNet(false).catch(function(){}); },3000);

    function pollLeds(){
      if(document.hidden || !cells.length || $('v_lights').hidden){setTimeout(pollLeds,400); return;}
      fetch('/leds').then(function(r){return r.text();}).then(function(h){
        var n=Math.min(cells.length, Math.floor(h.length/6));
        var k=0.25+0.75*BRI/255;   // approximate on-screen brightness
        for(var i=0;i<n;i++){
          var r=parseInt(h.substr(i*6,2),16), g=parseInt(h.substr(i*6+2,2),16), bl=parseInt(h.substr(i*6+4,2),16);
          var c=cells[i];
          if(r|g|bl){
            var col='rgb('+Math.round(r*k)+','+Math.round(g*k)+','+Math.round(bl*k)+')';
            c.style.background=col; c.style.boxShadow='0 0 8px '+col;
          }else{c.style.background=''; c.style.boxShadow='';}
        }
      }).catch(function(){}).then(function(){setTimeout(pollLeds,120);});
    }
    loadConfig(); pollState(); pollLeds(); route();
    setInterval(pollState,1000);
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send_P(200, "text/html", HTML_PAGE);
}

// API key check (uses the live key, so a new key applies at once)
bool tokenOK() {
  if (strlen(netCfg.apiToken) == 0) return true;
  if (server.arg("k") == netCfg.apiToken) return true;
  server.send(403, "text/plain", "ERR Bad key");
  return false;
}

void handleCmd() {
  if (!tokenOK()) return;
  if (!server.hasArg("c")) {
    server.send(400, "text/plain", "ERR Missing command");
    return;
  }
  String result = processCommand(server.arg("c"), CmdSource::FROM_WEB);
  server.send(200, "text/plain", result);
}

void handleNet() {
  // Live network status + saved settings for the Network page. Never returns passwords.
  String j = "{\"mode\":\"";
  switch (netState) {
    case NetState::STA:        j += staLinkLost ? "RECONNECTING" : "STA"; break;
    case NetState::AP:         j += "AP";         break;
    case NetState::CONNECTING: j += "CONNECTING"; break;
    case NetState::FAILED:     j += "FAILED";     break;
    default:                   j += "OFF";        break;
  }
  j += "\"";

  if (netState == NetState::STA) {
    j += ",\"ssid\":\"" + jsonEscape(netActive.staSsid) + "\"";
    j += ",\"ip\":\"" + WiFi.localIP().toString() + "\"";
    j += ",\"gw\":\"" + WiFi.gatewayIP().toString() + "\"";
    j += ",\"mask\":\"" + WiFi.subnetMask().toString() + "\"";
    j += ",\"rssi\":" + String(staLinkLost ? 0 : (int)WiFi.RSSI());
  } else if (netState == NetState::AP) {
    j += ",\"ssid\":\"" + jsonEscape(netActive.apSsid) + "\"";
    j += ",\"ip\":\"" + WiFi.softAPIP().toString() + "\"";
    j += ",\"gw\":\"" + WiFi.softAPIP().toString() + "\"";
    j += ",\"mask\":\"255.255.255.0\"";
    j += ",\"rssi\":0";
  } else {
    j += ",\"ssid\":\"\",\"ip\":\"\",\"gw\":\"\",\"mask\":\"\",\"rssi\":0";
  }

  j += ",\"mac\":\"" + macString() + "\"";
  j += ",\"host\":\"" + jsonEscape(netActive.hostname) + "\"";
#if USE_BLE
  j += ",\"ble\":\"";
  j += bleOK ? bleStateName() : "off";
  j += "\"";
#elif HAS_BLE_HW
  j += ",\"ble\":\"disabled in build\"";
#else
  j += ",\"ble\":\"not available on this board\"";
#endif
  j += ",\"up\":" + String(millis() / 1000);
  j += ",\"heap\":" + String(platformFreeHeap());

  // Saved (edited) settings for the form - passwords only as "is set" flags
  j += ",\"cfg\":{\"ssid\":\"" + jsonEscape(netCfg.staSsid) + "\"";
  j += ",\"apssid\":\"" + jsonEscape(netCfg.apSsid) + "\"";
  j += ",\"host\":\"" + jsonEscape(netCfg.hostname) + "\"";
  j += ",\"wpass\":";   j += netCfg.staPass[0]  ? "1" : "0";
  j += ",\"appass\":";  j += netCfg.apPass[0]   ? "1" : "0";
  j += ",\"otapass\":"; j += netCfg.otaPass[0]  ? "1" : "0";
  j += ",\"token\":";   j += netCfg.apiToken[0] ? "1" : "0";
  j += "}";
  j += ",\"dirty\":";  j += netDirty ? "1" : "0";
  j += ",\"reboot\":"; j += netRebootNeeded() ? "1" : "0";
  j += ",\"defaultPw\":";
  j += (strcmp(netActive.apPass, "knight123") == 0 || strcmp(netActive.otaPass, "knightota") == 0) ? "1" : "0";
  j += "}";
  server.send(200, "application/json", j);
}

void handleScanStart() {
  // POST /scan  start=1  - begins an asynchronous scan so the lights keep running
  if (!tokenOK()) return;
  int8_t r = WiFi.scanNetworks(true);
  scanStarted = (r != -2);                         // -2 = scan could not start
  server.send(200, "application/json", scanStarted ? "{\"state\":\"running\"}" : "{\"state\":\"failed\"}");
}

void handleScanResults() {
  // GET /scan - results of the last scan (strongest entry per SSID, max 20)
  if (!scanStarted) {
    server.send(200, "application/json", "{\"state\":\"idle\"}");
    return;
  }
  int n = WiFi.scanComplete();
  if (n == -1) {
    server.send(200, "application/json", "{\"state\":\"running\"}");
    return;
  }
  if (n < 0) {
    server.send(200, "application/json", "{\"state\":\"failed\"}");
    return;
  }
  String j = "{\"state\":\"done\",\"nets\":[";
  int listed = 0;
  for (int i = 0; i < n && listed < 20; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() == 0) continue;              // Hidden network
    bool dup = false;                              // Keep only the strongest entry per SSID
    for (int k = 0; k < n; k++) {
      if (k != i && ssid == WiFi.SSID(k) &&
          (WiFi.RSSI(k) > WiFi.RSSI(i) || (WiFi.RSSI(k) == WiFi.RSSI(i) && k < i))) {
        dup = true;
        break;
      }
    }
    if (dup) continue;
    if (listed++) j += ',';
    j += "{\"s\":\"" + jsonEscape(ssid.c_str()) + "\"";
    j += ",\"r\":" + String((int)WiFi.RSSI(i));
    j += ",\"o\":";
    j += (WiFi.encryptionType(i) == KR_WIFI_OPEN) ? "1" : "0";
    j += '}';
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleNetCfg() {
  // POST from the Network page. Every field is checked before anything changes.
  if (!tokenOK()) return;

  String ssid    = server.hasArg("ssid")    ? server.arg("ssid")    : String(netCfg.staSsid);
  String wpass   = server.arg("wpass");      // Empty = keep current
  String apssid  = server.hasArg("apssid")  ? server.arg("apssid")  : String(netCfg.apSsid);
  String appass  = server.arg("appass");     // Empty = keep current
  String host    = server.hasArg("host")    ? server.arg("host")    : String(netCfg.hostname);
  String otapass = server.arg("otapass");    // Empty = keep current
  bool   newTok  = server.hasArg("newtoken");
  String token   = server.arg("newtoken");
  ssid.trim(); apssid.trim(); host.trim(); token.trim();

  String err;
  if (!validSsid(ssid, true))                              err = "ERR Wi-Fi name must be 0-32 characters";
  else if (wpass.length() && !validWpaPass(wpass, false))  err = "ERR Wi-Fi password must be 8-63 characters";
  else if (!validSsid(apssid, false))                      err = "ERR AP name must be 1-32 characters";
  else if (appass.length() && !validWpaPass(appass, false)) err = "ERR AP password must be 8-63 characters";
  else if (!validHostname(host))                           err = "ERR Hostname: 1-31 letters, digits or -";
  else if (otapass.length() && !validSecret(otapass, false)) err = "ERR OTA password: 1-32 of A-Z a-z 0-9 - _ .";
  else if (newTok && !validSecret(token, true))            err = "ERR API key: 0-32 of A-Z a-z 0-9 - _ .";
  if (err.length()) {
    server.send(400, "text/plain", err);
    return;
  }

  bool ssidChanged = (ssid != netCfg.staSsid);
  copyStr(netCfg.staSsid, sizeof(netCfg.staSsid), ssid.c_str());
  if (ssid.length() == 0)      netCfg.staPass[0] = '\0';                 // Forget network
  else if (wpass.length())     copyStr(netCfg.staPass, sizeof(netCfg.staPass), wpass.c_str());
  else if (ssidChanged)        netCfg.staPass[0] = '\0';                 // New network, no password given = open
  copyStr(netCfg.apSsid, sizeof(netCfg.apSsid), apssid.c_str());
  if (appass.length())  copyStr(netCfg.apPass,  sizeof(netCfg.apPass),  appass.c_str());
  copyStr(netCfg.hostname, sizeof(netCfg.hostname), host.c_str());
  if (otapass.length()) copyStr(netCfg.otaPass, sizeof(netCfg.otaPass), otapass.c_str());
  if (newTok)           copyStr(netCfg.apiToken, sizeof(netCfg.apiToken), token.c_str());

  if (!saveNetConfig()) {
    server.send(500, "text/plain", "ERR Save failed");
    return;
  }

  if (server.arg("action") == "savereboot") {
    if (!netRebootNeeded()) {
      server.send(200, "text/plain", "OK Saved (nothing needs a reboot)");
      return;
    }
    String r = requestReboot();
    if (r.startsWith("OK")) {
      server.send(200, "text/plain", "OK Saved - rebooting in 2 s");
    } else {
      server.send(200, "text/plain", "OK Saved - reboot refused while brake/turn input is active");
    }
    return;
  }
  server.send(200, "text/plain", netRebootNeeded() ? "OK Saved - reboot to apply" : "OK Saved");
}

void handleReboot() {
  if (!tokenOK()) return;
  server.send(200, "text/plain", requestReboot());
}

void handleStatus() {
  server.send(200, "text/plain", getStatusString());
}

void handleState() {
  // Live state for the web page (polled about once a second)
  uint32_t now = millis();
  String j = "{\"bri\":" + String(cfg.brightness);
  j += ",\"spd\":" + String(cfg.scannerSpeed);
  j += ",\"src\":\"";  j += speedFromPot ? "pot" : "set";
  j += "\",\"mode\":\""; j += modeName(forceMode);
  j += "\",\"active\":\""; j += modeName(activeMode);
  j += "\",\"act\":\""; j += effectName(lastEffect);
  j += "\",\"dirty\":"; j += configDirty ? "1" : "0";
  j += ",\"in\":{\"brk\":"; j += debBRK.state ? "1" : "0";
  j += ",\"lf\":";  j += turnLF.held(now) ? "1" : "0";
  j += ",\"lr\":";  j += turnLR.held(now) ? "1" : "0";
  j += ",\"rf\":";  j += turnRF.held(now) ? "1" : "0";
  j += ",\"rr\":";  j += turnRR.held(now) ? "1" : "0";
  j += ",\"gp7\":"; j += debPolice.state ? "1" : "0";
  j += ",\"gp8\":"; j += debFirstResp.state ? "1" : "0";
  j += "},\"txt\":\""; j += getStatusString();
  j += "\"}";
  server.send(200, "application/json", j);
}

void handleConfig() {
  // Hardware description + full settings table, so the page builds itself
  String j = "{\"leds\":" + String(NUM_LEDS);
  j += ",\"pin\":" + String(DATA_PIN);
  j += ",\"chip\":\"" LED_CHIP_NAME "\",\"order\":\"" LED_ORDER_NAME "\"";
  j += ",\"board\":\"" CHIP_NAME "\"";
  j += ",\"speedMin\":" + String(SPEED_MIN_MS);
  j += ",\"speedMax\":" + String(SPEED_MAX_MS);
  j += ",\"net\":\"" + netDescription() + "\"";
  j += ",\"settings\":[";
  for (size_t i = 0; i < NUM_SETTINGS; i++) {
    const SettingDef& sd = SETTINGS[i];
    if (i) j += ',';
    j += "{\"k\":\"";  j += sd.key;
    j += "\",\"l\":\""; j += sd.label;
    j += "\",\"u\":\""; j += sd.unit;
    j += "\",\"min\":"; j += String(sd.minV);
    j += ",\"max\":";   j += String(sd.maxV);
    j += ",\"v\":";     j += String(cfg.*(sd.field));
    j += ",\"d\":";     j += String(DEFAULT_CONFIG.*(sd.field));
    j += '}';
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void handleLeds() {
  // RRGGBB per LED, last frame sent to the strip (before global brightness).
  // handleClient() runs before the next frame is drawn, so this is a clean frame.
  static const char HEX_DIGITS[] = "0123456789ABCDEF";
  static char buf[NUM_LEDS * 6 + 1];
  char* p = buf;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    const CRGB& c = leds[i];
    *p++ = HEX_DIGITS[c.r >> 4]; *p++ = HEX_DIGITS[c.r & 0x0F];
    *p++ = HEX_DIGITS[c.g >> 4]; *p++ = HEX_DIGITS[c.g & 0x0F];
    *p++ = HEX_DIGITS[c.b >> 4]; *p++ = HEX_DIGITS[c.b & 0x0F];
  }
  *p = '\0';
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", buf);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

void setupOTA() {
  // Configure Over-The-Air update
  ArduinoOTA.setHostname(netActive.hostname);
  ArduinoOTA.setPassword(netActive.otaPass);

  ArduinoOTA.onStart([]() {
    // Called when an OTA update begins
    otaInProgress = true;
    FastLED.clear(true);                 // Turn all LEDs off during update
    Serial.println("OTA Start - LEDs paused");
  });

  ArduinoOTA.onEnd([]() {
    // Called when the update finishes successfully
    otaInProgress = false;
    Serial.println("\nOTA End - rebooting...");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    // Print progress percentage
    if (total > 0) {
      Serial.printf("OTA Progress: %u%%\r", (progress * 100) / total);
    }
  });

  ArduinoOTA.onError([](ota_error_t error) {
    // Called if something goes wrong
    otaInProgress = false;
    Serial.printf("OTA Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR)          Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR)    Serial.println(PLATFORM_RP2 ? "Begin Failed (check Tools > Flash Size has an FS area)" : "Begin Failed (check the partition scheme has OTA)");
    else if (error == OTA_CONNECT_ERROR)  Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR)  Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR)      Serial.println("End Failed");
    else                                  Serial.println("Unknown");
  });

  ArduinoOTA.begin();
  Serial.println("OTA ready");
  Serial.print("Hostname: ");
  Serial.println(netActive.hostname);
}

// Web server + OTA are started once, as soon as any network is up
void startNetServices() {
  if (netServicesStarted) return;

  server.on("/", HTTP_GET, handleRoot);
  server.on("/cmd", HTTP_GET, handleCmd);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/state", HTTP_GET, handleState);
  server.on("/config", HTTP_GET, handleConfig);
  server.on("/leds", HTTP_GET, handleLeds);
  server.on("/net", HTTP_GET, handleNet);
  server.on("/scan", HTTP_GET, handleScanResults);
  server.on("/scan", HTTP_POST, handleScanStart);
  server.on("/netcfg", HTTP_POST, handleNetCfg);
  server.on("/reboot", HTTP_POST, handleReboot);
  server.onNotFound(handleNotFound);
  server.begin();
  Serial.println("Web server started");

  setupOTA();                                      // Only after Wi-Fi is running
  netServicesStarted = true;
}

void startAccessPoint() {
  WiFi.disconnect();
#if PLATFORM_ESP32
  WiFi.mode(WIFI_AP_STA);                          // STA side idle - lets the Network page scan
#else
  WiFi.mode(WIFI_AP);
#endif
  if (!WiFi.softAP(netActive.apSsid, netActive.apPass)) {
    netState = NetState::FAILED;
    Serial.println("ERROR: Failed to start Access Point - continuing without Wi-Fi");
    return;
  }
  netState = NetState::AP;
  Serial.print("Access Point started: ");
  Serial.println(netActive.apSsid);
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());
  startNetServices();
}

// Non-blocking: starts the connection and returns immediately.
// serviceWiFi() in loop() finishes the job, so the lights work during boot.
// An empty password joins an open network
void beginStation() {
#if PLATFORM_RP2
  // Pico: WiFi.begin() blocks, beginNoBlock() returns at once
  if (netActive.staPass[0]) {
    WiFi.beginNoBlock(netActive.staSsid, netActive.staPass);
  } else {
    WiFi.beginNoBlock(netActive.staSsid);
  }
#else
  // ESP32: WiFi.begin() already returns at once
  if (netActive.staPass[0]) {
    WiFi.begin(netActive.staSsid, netActive.staPass);
  } else {
    WiFi.begin(netActive.staSsid);
  }
#endif
}

void beginWiFi() {
  WiFi.setHostname(netActive.hostname);
  if (strlen(netActive.staSsid) > 0) {
    Serial.print("Connecting to WiFi: ");
    Serial.println(netActive.staSsid);
    WiFi.mode(WIFI_STA);
    beginStation();
    netState = NetState::CONNECTING;
    netTimer = millis();
  } else {
    startAccessPoint();
  }
}

void serviceWiFi(uint32_t now) {
  switch (netState) {
    case NetState::CONNECTING:
      if (WiFi.status() == WL_CONNECTED) {
        netState = NetState::STA;
        staLinkLost = false;
        Serial.print("WiFi connected. IP: ");
        Serial.println(WiFi.localIP());
        startNetServices();
      } else if (now - netTimer >= WIFI_CONNECT_TIMEOUT_MS) {
        Serial.println("WiFi connection failed - starting Access Point");
        startAccessPoint();
      }
      break;

    case NetState::STA:
      // Reconnect if the home network drops after boot
      if (WiFi.status() != WL_CONNECTED) {
        if (!staLinkLost) {
          staLinkLost = true;
          netTimer = now;
          Serial.println("WiFi link lost - will retry");
        } else if (now - netTimer >= WIFI_RETRY_MS) {
          netTimer = now;
          Serial.println("WiFi reconnecting...");
          beginStation();
        }
      } else if (staLinkLost) {
        staLinkLost = false;
        Serial.print("WiFi reconnected. IP: ");
        Serial.println(WiFi.localIP());
      }
      break;

    default:
      break;
  }
}

#endif  // HAS_WIFI

// ============================================================
//  LED ANIMATION FUNCTIONS
// ============================================================

void doScanner(uint32_t now) {
  // Classic Knight Rider effect with fading trail.
  // The strip is NOT cleared in scanner mode; the trail fades once per step,
  // so its length is the same at any loop rate.
  if (now - lastScanner >= cfg.scannerSpeed) {
    lastScanner = now;
    fadeToBlackBy(leds, NUM_LEDS, (uint8_t)cfg.scannerFade);
    scannerPos += scannerDir;

    // Bounce at the ends of the strip
    if (scannerPos >= (int)NUM_LEDS) {
      scannerPos = NUM_LEDS - 1;
      scannerDir = -1;
    } else if (scannerPos < 0) {
      scannerPos = 0;
      scannerDir = 1;
    }
  }

  // Draw the bright red eye (never darker than the trail already there)
  int w = cfg.eyeWidth;
  for (int i = -w; i <= w; i++) {
    int idx = scannerPos + i;
    if (idx >= 0 && idx < (int)NUM_LEDS) {
      uint8_t v = (i == 0) ? 255 :
                  (abs(i) == 1) ? 200 :
                  (abs(i) == 2) ? 130 : 60;
      leds[idx] = CRGB(max(leds[idx].r, v), 0, 0);
    }
  }
}

void doAmber(uint32_t now, int dir) {
  // dir = -1 (left) or +1 (right)
  // Starts at center and repeatedly runs toward the chosen end

  if (now - lastAmber >= cfg.amberMs) {
    lastAmber = now;
    amberPos += dir;

    // Reached the end → jump back to center and start again
    if (dir > 0 && amberPos >= (int)NUM_LEDS) {
      amberPos = NUM_LEDS / 2;
    }
    if (dir < 0 && amberPos < 0) {
      amberPos = NUM_LEDS / 2;
    }
  }

  // Draw long amber trail
  int len = cfg.amberTrail;
  for (int i = -len; i <= 0; i++) {
    int idx = amberPos + (i * dir);
    if (idx >= 0 && idx < (int)NUM_LEDS) {
      int v = 255 - abs(i) * 30;
      if (v < 40) v = 40;
      leds[idx] = CRGB(v, v / 3, 0);          // Amber colour
    }
  }
}

void doBrake(uint32_t now) {
  // Red expands outward from the centre of the strip
  if (brakeLevel < (NUM_LEDS / 2 + 3)) {
    if (now - lastBrake >= cfg.brakeMs) {
      lastBrake = now;
      brakeLevel++;
    }
  }

  int center = NUM_LEDS / 2;
  int start  = constrain(center - brakeLevel, 0, NUM_LEDS - 1);
  int end    = constrain(center + brakeLevel, 0, NUM_LEDS - 1);

  for (int i = start; i <= end; i++) {
    leds[i] = CRGB::Red;
  }
}

void doHazard(uint32_t now) {
  // Whole strip blinks red
  if (now - lastFlash >= cfg.hazardMs) {
    lastFlash = now;
    flashState = !flashState;
  }
  if (flashState) {
    fill_solid(leds, NUM_LEDS, CRGB::Red);
  }
}

void doPolice(uint32_t now) {
  // Alternating red / blue halves
  if (now - lastFlash >= cfg.flashMs) {
    lastFlash = now;
    flashState = !flashState;
  }

  constexpr uint16_t HALF_A = NUM_LEDS / 2;
  constexpr uint16_t HALF_B = NUM_LEDS - HALF_A;   // Correct for odd LED counts

  if (flashState) {
    fill_solid(leds, HALF_A, CRGB::Red);
    fill_solid(leds + HALF_A, HALF_B, CRGB::Blue);
  } else {
    fill_solid(leds, HALF_A, CRGB::Blue);
    fill_solid(leds + HALF_A, HALF_B, CRGB::Red);
  }
}

void doFirstResponder(uint32_t now) {
  // Alternating red / white
  if (now - lastFlash >= cfg.flashMs) {
    lastFlash = now;
    flashState = !flashState;
  }
  fill_solid(leds, NUM_LEDS, flashState ? CRGB::Red : CRGB::White);
}

void updateSpeedFromPot(uint32_t now) {
  // The pot only takes control when it is physically moved, so it does not
  // overwrite speeds set by Serial / BLE / Wi-Fi every loop.
  if (!cfg.usePot) return;
  if (now - lastPotRead < POT_READ_MS) return;
  lastPotRead = now;

  uint32_t sum = 0;
  for (uint8_t i = 0; i < 4; i++) {
    sum += analogRead(SPEED_POT_PIN);              // Average 4 samples to reduce noise
  }
  int raw = constrain((int)(sum / 4), 0, (int)ADC_MAX);

  if (potLastApplied < 0 || abs(raw - potLastApplied) >= (int)cfg.potDeadband) {
    potLastApplied = raw;
    cfg.scannerSpeed = map(raw, 0, ADC_MAX, SPEED_MIN_MS, SPEED_MAX_MS);
    speedFromPot = true;
  }
}

// ============================================================
//  EFFECT SELECTION - implements the SAFETY PRIORITY list
// ============================================================

Effect selectEffect(uint32_t now) {
  bool lf  = turnLF.held(now);
  bool lr  = turnLR.held(now);
  bool rf  = turnRF.held(now);
  bool rr  = turnRR.held(now);
  bool brk = debBRK.state;

  bool leftActive   = lf || lr;
  bool rightActive  = rf || rr;
  bool hazardActive = lf && lr && rf && rr;        // All four turn inputs = Hazard
  bool bothSides    = leftActive && rightActive;

  // GPIO pins override Serial / BLE / Wi-Fi
  if (debPolice.state) {
    activeMode = Mode::POLICE;
  } else if (debFirstResp.state) {
    activeMode = Mode::FIRST_RESP;
  } else {
    activeMode = forceMode;
  }

  // 1. Dedicated brake - absolute highest priority, in every mode
  if (brk)          return Effect::BRAKE;
  // 2. Vehicle signals
  if (hazardActive) return Effect::HAZARD;
  if (bothSides)    return Effect::BRAKE;          // Both sides active also counts as brake
  if (leftActive)   return Effect::AMBER_LEFT;
  if (rightActive)  return Effect::AMBER_RIGHT;
  // 3 + 4. GPIO / wireless modes
  if (activeMode == Mode::POLICE)     return Effect::POLICE;
  if (activeMode == Mode::FIRST_RESP) return Effect::FIRST_RESP;
  // 5. Default
  return Effect::SCANNER;
}

// ============================================================
//  SETUP - runs once at power-up
// ============================================================

void setup() {
  // Saved settings first, so the strip starts with the right brightness
  EEPROM.begin(EEPROM_SIZE);
  bool loaded = loadConfig();
  bool netLoaded = loadNetConfig();

  // LEDs and inputs next, so nothing waits on the radio
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  applyConfig();
  FastLED.clear(true);

  // Relay contacts close to GND → internal pull-ups
  pinMode(LF_PIN, INPUT_PULLUP);
  pinMode(LR_PIN, INPUT_PULLUP);
  pinMode(RF_PIN, INPUT_PULLUP);
  pinMode(RR_PIN, INPUT_PULLUP);
  pinMode(BRK_PIN, INPUT_PULLUP);
  pinMode(POLICE_PIN, INPUT_PULLUP);
  pinMode(FIRST_RESP_PIN, INPUT_PULLUP);

  analogReadResolution(12);

  Serial.begin(115200);                            // No boot delay - USB serial may miss the banner

  Serial.println(F("----------------------------------------"));
  Serial.println(F("KnightRiderFront Wireless + OTA  rev 5"));
  Serial.println(F("----------------------------------------"));
  Serial.print(F("Board: " CHIP_NAME "   Wi-Fi: "));
  Serial.print(HAS_WIFI ? F("yes") : F("no"));
  Serial.print(F("   BLE: "));
  Serial.println(USE_BLE ? F("yes") : (HAS_BLE_HW ? F("disabled in build") : F("no")));
  Serial.println(loaded ? F("Settings loaded from flash") : F("No saved settings - using defaults"));
  Serial.println(netLoaded ? F("Network settings loaded from flash") : F("No saved network settings - using defaults"));

#if HAS_WIFI
  if (strcmp(netActive.apPass, "knight123") == 0 || strcmp(netActive.otaPass, "knightota") == 0) {
    Serial.println(F("WARNING: default AP / OTA passwords in use - change them"));
  }
#endif

#if USE_BLE
  // Start Bluetooth LE
  bleOK = setupBLE();
  if (!bleOK) {
    Serial.println(F("WARNING: BLE not available - continuing without it"));
  }
#endif

#if HAS_WIFI
  // Start Wi-Fi (non-blocking). Web server and OTA start once a network is up.
  beginWiFi();
#endif

  Serial.println(F("Setup complete. System running."));
}

// ============================================================
//  MAIN LOOP - runs continuously
// ============================================================

void loop() {
#if HAS_WIFI
  // Service OTA requests as early as possible
  if (netServicesStarted) {
    ArduinoOTA.handle();
  }
#endif

  // While an OTA update is in progress, do almost nothing else
  if (otaInProgress) {
    delay(1);
    return;
  }

  uint32_t now = millis();

  // Scheduled reboot (from the web page or Serial). Re-checked here so a
  // brake / turn input that appears in the last 1.5 s still cancels it.
  if (rebootAt != 0 && (int32_t)(now - rebootAt) >= 0) {
    if (vehicleInputsActive()) {
      rebootAt = 0;
      Serial.println("Reboot cancelled - brake/turn input active");
    } else {
      Serial.println("Rebooting...");
      Serial.flush();
      FastLED.clear(true);
      delay(50);
      platformReboot();
    }
  }

  // Read and debounce all inputs first (safety)
  turnLF.update(pinActive(LF_PIN), now);
  turnLR.update(pinActive(LR_PIN), now);
  turnRF.update(pinActive(RF_PIN), now);
  turnRR.update(pinActive(RR_PIN), now);
  debBRK.update(pinActive(BRK_PIN), now);
  debPolice.update(pinActive(POLICE_PIN), now);
  debFirstResp.update(pinActive(FIRST_RESP_PIN), now);

  // Keep network stacks alive
#if HAS_WIFI
  serviceWiFi(now);
  if (netServicesStarted) {
    server.handleClient();                         // Before drawing, so /leds sees a finished frame
  }
#endif
#if USE_BLE
  if (bleOK) {
    serviceBle();                                  // Run any command a phone sent
  }
#endif

  // Handle Serial commands (always available, never blocks)
  serviceSerial();

  // Update scanner speed from the potentiometer (only when moved)
  updateSpeedFromPot(now);

  // ---------- CHOOSE AND DRAW THE EFFECT ----------
  Effect effect = selectEffect(now);
  bool entering = firstFrame || (effect != lastEffect);

  // Scanner keeps its buffer for the fading trail; everything else redraws from black
  if (effect != Effect::SCANNER || entering) {
    FastLED.clear();
  }

  // Restart each animation cleanly when it begins
  if (entering) {
    switch (effect) {
      case Effect::BRAKE:
        brakeLevel = 0;
        lastBrake = now;
        break;
      case Effect::AMBER_LEFT:
      case Effect::AMBER_RIGHT:
        amberPos = NUM_LEDS / 2;
        lastAmber = now;
        break;
      case Effect::HAZARD:
      case Effect::POLICE:
      case Effect::FIRST_RESP:
        flashState = true;
        lastFlash = now;
        break;
      default:
        break;
    }
  }

  switch (effect) {
    case Effect::BRAKE:       doBrake(now);          break;
    case Effect::HAZARD:      doHazard(now);         break;
    case Effect::AMBER_LEFT:  doAmber(now, -1);      break;   // Amber chase left
    case Effect::AMBER_RIGHT: doAmber(now, 1);       break;   // Amber chase right
    case Effect::POLICE:      doPolice(now);         break;
    case Effect::FIRST_RESP:  doFirstResponder(now); break;
    default:                  doScanner(now);        break;   // Default Knight Rider scanner
  }

  lastEffect = effect;
  firstFrame = false;

  // Send the new colours to the physical LED strip
  FastLED.show();

  // Periodic status output
  if (now - lastStatus >= STATUS_MS) {
    lastStatus = now;
    String st = getStatusString();

#if USE_BLE
    // Push status to BLE if it is running
    if (bleOK) {
      bleSetStatus(st);
    }
#endif

    Serial.println(st);
  }
}
