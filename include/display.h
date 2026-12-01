#pragma once

#include "system_types.h"

// Inisialisasi LCD 16x2 via I2C
void initDisplay();

// Update teks tampilan LCD sesuai snapshot status sistem
void updateDisplay(const SystemState &state);
