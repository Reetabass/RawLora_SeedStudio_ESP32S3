# ESP32 SX1262 LoRa Transmitter (ESP-IDF + RadioLib)

This project implements a **LoRa transmitter using an ESP32 and SX1262 radio module**, built on **ESP-IDF (FreeRTOS)** while leveraging **RadioLib (Arduino-based)** via a custom glue layer.

The goal of this repo is to demonstrate:
- Low-level LoRa bring-up on SX1262
- Integration of Arduino libraries into an ESP-IDF project
- Correct handling of SX1262 TCXO-based modules (e.g. Wio-SX1262)
- A clean, task-based transmit loop using FreeRTOS

---

## Hardware
- **MCU:** ESP32
- **LoRa Radio:** SX1262  
- **Module tested:** Seeed Studio **Wio-SX1262** (TCXO-based)
- **Frequency:** 915 MHz (configurable)
- **Sync Word:** Public (0x34)

---

## Software Stack
- **ESP-IDF** (v5.x)
- **FreeRTOS**
- **Arduino-ESP32 core** (as ESP-IDF component)
- **RadioLib** (SX1262 driver)

## References

- **RadioLib** — Universal wireless communication library
https://github.com/jgromes/RadioLib
