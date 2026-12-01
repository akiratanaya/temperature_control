#pragma once

#include <Arduino.h>

// Inisialisasi NVS Flash (Preferences)
void initStorage();

// Baca & Simpan Setpoint ke NVS Flash
float loadStoredSetpoint(float defaultVal);
void saveStoredSetpoint(float sp);

// Baca & Simpan Parameter PID ke NVS Flash
void loadStoredPID(double &kp, double &ki, double &kd, double defKp, double defKi, double defKd);
void saveStoredPID(double kp, double ki, double kd);

// Mekanisme penundaan commit ke Flash (menjaga keawetan Flash saat tombol ditekan cepat)
void markSetpointChangedForDeferredSave();
void processDeferredStorage();
