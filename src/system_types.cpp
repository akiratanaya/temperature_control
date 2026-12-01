#include "system_types.h"
#include "storage.h"
#include "config.h"

SemaphoreHandle_t g_stateMutex = nullptr;

SystemState g_systemState = {
    .temperature        = NAN,
    .setpoint           = SETPOINT_DEFAULT,
    .adcRaw             = 0,
    .adcMilliVolts      = 0,
    .originalMilliVolts = 0.0f,
    .unoEquivalentADC   = 0.0f,
    .pidOutput          = 0.0,
    .kp                 = DEFAULT_KP,
    .ki                 = DEFAULT_KI,
    .kd                 = DEFAULT_KD,
    .sensorValid        = false,
    .heaterState        = false,
    .pidEnabled         = false
};

SystemState getSystemStateSnapshot() {
    SystemState snap;
    if (g_stateMutex && xSemaphoreTake(g_stateMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
        snap = g_systemState;
        xSemaphoreGive(g_stateMutex);
    } else {
        snap = g_systemState;
    }
    return snap;
}

float getSystemSetpoint() {
    float val = SETPOINT_DEFAULT;
    if (g_stateMutex && xSemaphoreTake(g_stateMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
        val = g_systemState.setpoint;
        xSemaphoreGive(g_stateMutex);
    }
    return val;
}

void updateSystemSetpoint(float newSetpoint, bool triggerSave) {
    if (g_stateMutex && xSemaphoreTake(g_stateMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
        g_systemState.setpoint = constrain(newSetpoint, SETPOINT_MIN, SETPOINT_MAX);
        xSemaphoreGive(g_stateMutex);
    }

    if (triggerSave) {
        markSetpointChangedForDeferredSave();
    }
}

void updateSystemPIDTunings(double kp, double ki, double kd) {
    if (g_stateMutex && xSemaphoreTake(g_stateMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
        g_systemState.kp = kp;
        g_systemState.ki = ki;
        g_systemState.kd = kd;
        xSemaphoreGive(g_stateMutex);
    }
}

void updateSystemSensorData(float temp, SensorReading reading, float origVolt, float unoADC, bool valid) {
    if (g_stateMutex && xSemaphoreTake(g_stateMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
        g_systemState.temperature        = temp;
        g_systemState.adcRaw             = reading.raw;
        g_systemState.adcMilliVolts      = reading.milliVolts;
        g_systemState.originalMilliVolts = origVolt;
        g_systemState.unoEquivalentADC   = unoADC;
        g_systemState.sensorValid        = valid;
        xSemaphoreGive(g_stateMutex);
    }
}

void updateSystemHeaterState(bool heaterOn, double pidOut) {
    if (g_stateMutex && xSemaphoreTake(g_stateMutex, pdMS_TO_TICKS(25)) == pdTRUE) {
        g_systemState.heaterState = heaterOn;
        g_systemState.pidOutput   = pidOut;
        xSemaphoreGive(g_stateMutex);
    }
}
