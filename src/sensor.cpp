#include "sensor.h"
#include "config.h"
#include <cmath>

void initSensor() {
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_ADC, ADC_11db);
    Serial.println("[SENSOR] ADC ESP32 diinisialisasi (12-bit, 11dB attenuation).");
}

SensorReading readSensorADC() {
    uint64_t sumRaw = 0;
    uint64_t sumMilliVolts = 0;

    for (int i = 0; i < SENSOR_SAMPLES; i++) {
        sumRaw += analogRead(PIN_ADC);
        sumMilliVolts += analogReadMilliVolts(PIN_ADC);
        delayMicroseconds(250);
    }

    SensorReading result;
    result.raw = static_cast<uint32_t>(sumRaw / SENSOR_SAMPLES);
    result.milliVolts = static_cast<uint32_t>(sumMilliVolts / SENSOR_SAMPLES);

    return result;
}

float calculateTemperature(uint32_t adcMilliVolts, float &originalVoltage, float &unoADC) {
    // 1. Rekonstruksi tegangan sebelum pembagi tegangan (voltage divider)
    originalVoltage = static_cast<float>(adcMilliVolts) * DIVIDER_SCALE;

    // 2. Konversi level tegangan ke ekuivalen ADC Arduino Uno (10-bit, 0-1023)
    unoADC = (originalVoltage / UNO_ADC_REFERENCE_MV) * UNO_ADC_MAX;

    // 3. Model regresi eksponensial sensor NTC hasil pengkondisi sinyal analog
    float temperature = FIT_A * expf(FIT_B * unoADC);

    return temperature;
}

bool validateSensorReading(float temperature, uint32_t adcMilliVolts) {
    return std::isfinite(temperature) &&
           (temperature > 0.0f) &&
           (temperature < 120.0f) &&
           (adcMilliVolts <= MAX_ADC_PIN_MV);
}
