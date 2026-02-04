#include <Arduino.h>
#include <SPI.h>
#include "esp_log.h"
#include "SX1262.h"
#include "SX126x.h"
#include "radio_glue.h"
#include "sdkconfig.h"

// Resolve pin configuration from lora_arduino Kconfig if present; otherwise fall back to legacy CONFIG_* from ra01s.
#if defined(CONFIG_LORA_ARD_NSS_GPIO)
#define LORA_ARD_PIN_NSS  CONFIG_LORA_ARD_NSS_GPIO
#define LORA_ARD_PIN_RST  CONFIG_LORA_ARD_RST_GPIO
#define LORA_ARD_PIN_BUSY CONFIG_LORA_ARD_BUSY_GPIO
#define LORA_ARD_PIN_SCLK CONFIG_LORA_ARD_SCLK_GPIO
#define LORA_ARD_PIN_MISO CONFIG_LORA_ARD_MISO_GPIO
#define LORA_ARD_PIN_MOSI CONFIG_LORA_ARD_MOSI_GPIO
#if defined(CONFIG_LORA_ARD_DIO1_GPIO)
#define LORA_ARD_PIN_DIO1 CONFIG_LORA_ARD_DIO1_GPIO
#endif
#define LORA_ARD_PIN_TXEN CONFIG_LORA_ARD_TXEN_GPIO
#define LORA_ARD_PIN_RXEN CONFIG_LORA_ARD_RXEN_GPIO
#elif defined(CONFIG_NSS_GPIO)
#define LORA_ARD_PIN_NSS  CONFIG_NSS_GPIO
#define LORA_ARD_PIN_RST  CONFIG_RST_GPIO
#define LORA_ARD_PIN_BUSY CONFIG_BUSY_GPIO
#define LORA_ARD_PIN_SCLK CONFIG_SCLK_GPIO
#define LORA_ARD_PIN_MISO CONFIG_MISO_GPIO
#define LORA_ARD_PIN_MOSI CONFIG_MOSI_GPIO
#if defined(CONFIG_DIO1_GPIO)
#define LORA_ARD_PIN_DIO1 CONFIG_DIO1_GPIO
#endif
#define LORA_ARD_PIN_TXEN CONFIG_TXEN_GPIO
#define LORA_ARD_PIN_RXEN CONFIG_RXEN_GPIO
#else
#error "No SX126x pin configuration found. Set pins in menuconfig (lora_arduino or ra01s)."
#endif

#ifndef LORA_ARD_PIN_DIO1
#define LORA_ARD_PIN_DIO1 (-1)
#endif
#ifndef LORA_ARD_PIN_TXEN
#define LORA_ARD_PIN_TXEN (-1)
#endif
#ifndef LORA_ARD_PIN_RXEN
#define LORA_ARD_PIN_RXEN (-1)
#endif

static Module* g_mod = nullptr;
static SX1262* g_radio = nullptr;
static const char* TAG_RL = "RadioLibGlue";

static uint8_t rl_normalize_cr(uint8_t cr) {
  switch (cr) {
    case RADIOLIB_SX126X_LORA_CR_4_5:
      return 5;
    case RADIOLIB_SX126X_LORA_CR_4_6:
      return 6;
    case RADIOLIB_SX126X_LORA_CR_4_7:
      return 7;
    case RADIOLIB_SX126X_LORA_CR_4_8:
      return 8;
    default:
      break;
  }
  if (cr >= 5 && cr <= 8) {
    return cr;
  }
  return cr;
}

static int rl_map_error(int16_t st) {
  // RadioLib uses negative for errors, 0 for OK.
  if (st == RADIOLIB_ERR_NONE) {
    return 0;
  }
  return (int)st;
}

int radiolib_lora_init(void) {
  if (g_radio) {
    return 0;
  }
  // Ensure Arduino core is initialized when using Arduino-ESP32 as an ESP-IDF component.
  initArduino();

  // Ensure SPI is initialized with configured pins on ESP32 Arduino core.
  // Pass SS = -1 to prevent Arduino SPI from toggling CS automatically; RadioLib manages CS manually.
  SPI.begin(LORA_ARD_PIN_SCLK, LORA_ARD_PIN_MISO, LORA_ARD_PIN_MOSI, -1);
  SPI.setHwCs(false);

  // Use a conservative SPI speed and mode for init.
  SPISettings spiSettings(1000000, MSBFIRST, SPI_MODE0);

  // Construct the RadioLib Module and radio instance.
  uint32_t dio1Pin = RADIOLIB_NC;
  if ((int)LORA_ARD_PIN_DIO1 >= 0) {
    dio1Pin = (uint32_t)LORA_ARD_PIN_DIO1;
  }

  g_mod = new Module((uint32_t)LORA_ARD_PIN_NSS,
                     dio1Pin,
                     (uint32_t)LORA_ARD_PIN_RST,
                     (uint32_t)LORA_ARD_PIN_BUSY,
                     SPI,
                     spiSettings);

  if (!g_mod) {
    return -1;
  }

  g_radio = new SX1262(g_mod);
  if (!g_radio) {
    delete g_mod;
    g_mod = nullptr;
    return -2;
  }

  // If TX/RX enable pins are defined, configure RF switch control.
  uint32_t rxEnPin = RADIOLIB_NC;
  uint32_t txEnPin = RADIOLIB_NC;
  if ((int)LORA_ARD_PIN_RXEN >= 0) {
    rxEnPin = (uint32_t)LORA_ARD_PIN_RXEN;
  }
  if ((int)LORA_ARD_PIN_TXEN >= 0) {
    txEnPin = (uint32_t)LORA_ARD_PIN_TXEN;
  }
  if (rxEnPin != RADIOLIB_NC || txEnPin != RADIOLIB_NC) {
    g_radio->setRfSwitchPins(rxEnPin, txEnPin);
  }

  ESP_LOGI(TAG_RL, "SPI pins SCLK=%d MISO=%d MOSI=%d NSS=%d RST=%d BUSY=%d DIO1=%d",
           (int)LORA_ARD_PIN_SCLK, (int)LORA_ARD_PIN_MISO, (int)LORA_ARD_PIN_MOSI,
           (int)LORA_ARD_PIN_NSS, (int)LORA_ARD_PIN_RST, (int)LORA_ARD_PIN_BUSY,
           (int)LORA_ARD_PIN_DIO1);

  if ((int)LORA_ARD_PIN_RXEN >= 0 || (int)LORA_ARD_PIN_TXEN >= 0) {
    ESP_LOGI(TAG_RL, "RF switch pins RXEN=%d TXEN=%d",
             (int)LORA_ARD_PIN_RXEN, (int)LORA_ARD_PIN_TXEN);
  }

  return 0;
}

int radiolib_lora_begin(float freq_mhz,
                        float bw_khz,
                        uint8_t sf,
                        uint8_t cr,
                        uint8_t sync_word,
                        int8_t power_dbm,
                        uint16_t preamble_len,
                        float tcxo_voltage,
                        bool use_regulator_ldo) {
  if (!g_radio) {
    int rc = radiolib_lora_init();
    if (rc != 0) {
      return rc;
    }
  }

  uint8_t codingRate = rl_normalize_cr(cr);
  if (codingRate != cr) {
    ESP_LOGW(TAG_RL, "Adjusting coding rate value from %u to %u", (unsigned)cr, (unsigned)codingRate);
  }

  int16_t st = g_radio->begin(
      freq_mhz,            // frequency in MHz
      bw_khz,              // bandwidth in kHz
      sf,                  // spreading factor
      codingRate,          // coding rate constant
      sync_word,           // sync word
      power_dbm,           // output power dBm
      preamble_len,        // preamble symbols
      tcxo_voltage,        // 0.0 if no TCXO
      use_regulator_ldo    // false to prefer DC-DC
    );

  if (st != RADIOLIB_ERR_NONE) {
    ESP_LOGE(TAG_RL, "SX1262 begin failed: %d", (int)st);
  } else {

    // Your RadioLib fork uses setCRC(len, initial, polynomial, inverted).
    // For LoRa: any non-zero len enables CRC; other params are ignored.
    g_radio->setCRC(1, 0, 0, false);

    ESP_LOGI(TAG_RL,
             "SX1262 configured (freq=%.3f MHz bw=%.0f kHz sf=%u cr=%u sync=0x%02X pwr=%d dBm preamble=%u tcxo=%.1fV ldo=%d)",
             freq_mhz, bw_khz, (unsigned)sf, (unsigned)cr, (unsigned)sync_word, (int)power_dbm,
             (unsigned)preamble_len, tcxo_voltage, use_regulator_ldo ? 1 : 0);
  }

  return rl_map_error(st);
}

int radiolib_lora_begin_default(void) {
  // Frequency
  float freq_mhz = 915.0f;
#if defined(CONFIG_LORA_ARD_433MHZ)
  freq_mhz = 433.0f;
#elif defined(CONFIG_LORA_ARD_868MHZ)
  freq_mhz = 868.0f;
#elif defined(CONFIG_LORA_ARD_915MHZ)
  freq_mhz = 904.3f;   ;
#elif defined(CONFIG_LORA_ARD_OTHER)
  freq_mhz = (float)CONFIG_LORA_ARD_OTHER_FREQ_MHZ;
#endif

  // Bandwidth
  float bw_khz = 125.0f;
#if defined(CONFIG_LORA_ARD_BW_125)
  bw_khz = 125.0f;
#elif defined(CONFIG_LORA_ARD_BW_250)
  bw_khz = 250.0f;
#elif defined(CONFIG_LORA_ARD_BW_500)
  bw_khz = 500.0f;
#endif

  // SF
  uint8_t sf = 7;
#if defined(CONFIG_LORA_ARD_SF)
  sf = CONFIG_LORA_ARD_SF;
#endif

  // CR
  uint8_t cr = RADIOLIB_SX126X_LORA_CR_4_5;
#if defined(CONFIG_LORA_ARD_CR_4_5)
  cr = RADIOLIB_SX126X_LORA_CR_4_5;
#elif defined(CONFIG_LORA_ARD_CR_4_6)
  cr = RADIOLIB_SX126X_LORA_CR_4_6;
#elif defined(CONFIG_LORA_ARD_CR_4_7)
  cr = RADIOLIB_SX126X_LORA_CR_4_7;
#elif defined(CONFIG_LORA_ARD_CR_4_8)
  cr = RADIOLIB_SX126X_LORA_CR_4_8;
#endif

  // Sync word
  uint8_t sync = 0x34;
#if defined(CONFIG_LORA_ARD_PUBLIC_SYNC)
  sync = 0x34;
#else
  sync = 0x12;
#endif

  // TX power
  int8_t pwr = 22;
#if defined(CONFIG_LORA_ARD_TX_POWER_DBM)
  pwr = CONFIG_LORA_ARD_TX_POWER_DBM;
#endif

  // Preamble
  uint16_t preamble = 8;
#if defined(CONFIG_LORA_ARD_PREAMBLE_LEN)
  preamble = CONFIG_LORA_ARD_PREAMBLE_LEN;
#endif

  // TCXO voltage
  float tcxo = 0.0f;
#if defined(CONFIG_LORA_ARD_USE_TCXO)
  #if defined(CONFIG_LORA_ARD_TCXO_1600)
    tcxo = 1.6f;
  #elif defined(CONFIG_LORA_ARD_TCXO_1700)
    tcxo = 1.7f;
  #elif defined(CONFIG_LORA_ARD_TCXO_1800)
    tcxo = 1.8f;
  #elif defined(CONFIG_LORA_ARD_TCXO_2200)
    tcxo = 2.2f;
  #elif defined(CONFIG_LORA_ARD_TCXO_2400)
    tcxo = 2.4f;
  #elif defined(CONFIG_LORA_ARD_TCXO_2700)
    tcxo = 2.7f;
  #elif defined(CONFIG_LORA_ARD_TCXO_3000)
    tcxo = 3.0f;
  #elif defined(CONFIG_LORA_ARD_TCXO_3300)
    tcxo = 3.3f;
  #endif
#endif

  // Regulator selection
  bool use_ldo = false;
#if defined(CONFIG_LORA_ARD_USE_LDO)
  use_ldo = true;
#endif

  return radiolib_lora_begin(
      freq_mhz,
      bw_khz,
      sf,
      cr,
      sync,
      pwr,
      preamble,
      tcxo,
      use_ldo
    );
}

int radiolib_lora_send(const uint8_t* data, size_t len) {
  if (!g_radio) {
    int rc = radiolib_lora_begin_default();
    if (rc != 0) {
      return rc;
    }
  }
  int16_t st = g_radio->transmit(data, len);
  return rl_map_error(st);
}
