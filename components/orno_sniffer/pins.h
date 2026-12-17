#pragma once

// EXAMPLES ONLY: change to the GPIO numbers used by your existing wiring.
// These are GPIO numbers, not D1/D2 board labels. GPIO16 cannot interrupt.
#define ESP_SDO 5
#define ESP_SCK 4

static_assert(ESP_SDO >= 0 && ESP_SDO <= 15, "ESP_SDO must be GPIO0..15");
static_assert(ESP_SCK >= 0 && ESP_SCK <= 15, "ESP_SCK must be GPIO0..15");
static_assert(ESP_SDO != ESP_SCK, "Choose different data and clock pins");
static_assert(!(ESP_SDO >= 6 && ESP_SDO <= 11), "GPIO6..11 normally connect to flash");
static_assert(!(ESP_SCK >= 6 && ESP_SCK <= 11), "GPIO6..11 normally connect to flash");
