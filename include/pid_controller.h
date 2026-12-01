#pragma once

#include <Arduino.h>

// Inisialisasi pengendali PID dan aktuator
void initPIDController(double kp, double ki, double kd);
void initActuator();

// Update parameter Kp, Ki, Kd secara dinamis
void updatePIDParameters(double kp, double ki, double kd);

// Komputasi langkah PID
double computePIDStep(float currentTemperature, float currentSetpoint, bool sensorValid);

// Kendali fisik Solid State Relay (SSR)
void setRelay(bool state);

// Kendali Time Proportioning (PWM frekuensi rendah untuk relay)
bool processTimeProportioning(
    unsigned long currentMillis,
    unsigned long &windowStartTime,
    double pidOutputMs,
    bool isSafeToHeat
);
