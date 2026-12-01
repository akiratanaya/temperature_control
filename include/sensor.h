#pragma once

#include <Arduino.h>
#include "system_types.h"

// Inisialisasi pin dan konfigurasi ADC ESP32
void initSensor();

// Pembacaan multi-sampling ADC (Raw & calibrated mV)
SensorReading readSensorADC();

// Rekonstruksi sinyal analog dan konversi matematis ke suhu (Celsius)
float calculateTemperature(uint32_t adcMilliVolts, float &originalVoltage, float &unoADC);

// Validasi sinyal sensor (range batas fisik dan batas tegangan ADC)
bool validateSensorReading(float temperature, uint32_t adcMilliVolts);
