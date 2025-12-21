#ifndef RADIO_GLUE_H
#define RADIO_GLUE_H

#include <stddef.h>
#include <stdbool.h>
#include <inttypes.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize RadioLib SX1262 module object and SPI.
// Returns 0 on success, negative on error.
int radiolib_lora_init(void);

// Begin LoRa with explicit parameters. freq in MHz, bw in kHz.
// Returns 0 on success, negative on error.
int radiolib_lora_begin(float freq_mhz,
                        float bw_khz,
                        uint8_t sf,
                        uint8_t cr,
                        uint8_t sync_word,
                        int8_t power_dbm,
                        uint16_t preamble_len,
                        float tcxo_voltage,
                        bool use_regulator_ldo);

// Begin LoRa with sane defaults for US915.
int radiolib_lora_begin_default(void);

// Transmit a buffer. Returns 0 on success, negative on error.
int radiolib_lora_send(const uint8_t* data, size_t len);

#ifdef __cplusplus
}
#endif

#endif // RADIO_GLUE_H

