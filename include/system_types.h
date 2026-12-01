#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "config.h"

// Struktur hasil pembacaan mentah ADC
struct SensorReading {
    uint32_t raw;
    uint32_t milliVolts;
};

// Struktur status sistem yang dibagikan antar FreeRTOS tasks
struct SystemState {
    float temperature;
    float setpoint;

    uint32_t adcRaw;
    uint32_t adcMilliVolts;
    float originalMilliVolts;
    float unoEquivalentADC;

    double pidOutput;
    double kp;
    double ki;
    double kd;

    bool sensorValid;
    bool heaterState;
    bool pidEnabled;
};

// Global mutex untuk proteksi data thread-safe antar Core
extern SemaphoreHandle_t g_stateMutex;
extern SystemState g_systemState;

// Helper thread-safe accessor functions
SystemState getSystemStateSnapshot();
float getSystemSetpoint();
void updateSystemSetpoint(float newSetpoint, bool triggerSave = true);
void updateSystemPIDTunings(double kp, double ki, double kd);
void updateSystemSensorData(float temp, SensorReading reading, float origVolt, float unoADC, bool valid);
void updateSystemHeaterState(bool heaterOn, double pidOut);
