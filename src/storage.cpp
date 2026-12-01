#include "storage.h"
#include "config.h"
#include "system_types.h"
#include <Preferences.h>
#include <cmath>

static Preferences s_prefs;
static const char* PREFS_NAMESPACE = "temp_ctrl";
static const char* KEY_SETPOINT    = "setpoint";
static const char* KEY_KP          = "kp";
static const char* KEY_KI          = "ki";
static const char* KEY_KD          = "kd";

static bool s_setpointPendingSave = false;
static unsigned long s_lastSetpointChangeMillis = 0;

void initStorage() {
    // Membuka namespace dalam mode read/write
    s_prefs.begin(PREFS_NAMESPACE, false);
    Serial.println("[STORAGE] NVS Storage diinisialisasi.");
}

float loadStoredSetpoint(float defaultVal) {
    if (!s_prefs.isKey(KEY_SETPOINT)) {
        Serial.printf("[STORAGE] Setpoint belum tersimpan, menggunakan default: %.1f C\n", defaultVal);
        return defaultVal;
    }

    float sp = s_prefs.getFloat(KEY_SETPOINT, defaultVal);
    if (!std::isfinite(sp) || sp < SETPOINT_MIN || sp > SETPOINT_MAX) {
        Serial.printf("[STORAGE] Nilai NVS tidak valid (%.1f), reset ke default: %.1f C\n", sp, defaultVal);
        return defaultVal;
    }

    Serial.printf("[STORAGE] Memuat Setpoint dari NVS: %.1f C\n", sp);
    return sp;
}

void saveStoredSetpoint(float sp) {
    sp = constrain(sp, SETPOINT_MIN, SETPOINT_MAX);
    s_prefs.putFloat(KEY_SETPOINT, sp);
    Serial.printf("[STORAGE] Berhasil menyimpan Setpoint ke NVS: %.1f C\n", sp);
}

void loadStoredPID(double &kp, double &ki, double &kd, double defKp, double defKi, double defKd) {
    if (s_prefs.isKey(KEY_KP) && s_prefs.isKey(KEY_KI) && s_prefs.isKey(KEY_KD)) {
        double loadedKp = s_prefs.getDouble(KEY_KP, defKp);
        double loadedKi = s_prefs.getDouble(KEY_KI, defKi);
        double loadedKd = s_prefs.getDouble(KEY_KD, defKd);

        if (std::isfinite(loadedKp) && loadedKp >= 0 &&
            std::isfinite(loadedKi) && loadedKi >= 0 &&
            std::isfinite(loadedKd) && loadedKd >= 0) {
            kp = loadedKp;
            ki = loadedKi;
            kd = loadedKd;
            Serial.printf("[STORAGE] Memuat PID dari NVS: Kp=%.2f, Ki=%.2f, Kd=%.2f\n", kp, ki, kd);
            return;
        }
    }

    kp = defKp;
    ki = defKi;
    kd = defKd;
    Serial.printf("[STORAGE] Menggunakan default PID: Kp=%.2f, Ki=%.2f, Kd=%.2f\n", kp, ki, kd);
}

void saveStoredPID(double kp, double ki, double kd) {
    s_prefs.putDouble(KEY_KP, kp);
    s_prefs.putDouble(KEY_KI, ki);
    s_prefs.putDouble(KEY_KD, kd);
    Serial.printf("[STORAGE] Berhasil menyimpan PID ke NVS: Kp=%.2f, Ki=%.2f, Kd=%.2f\n", kp, ki, kd);
}

void markSetpointChangedForDeferredSave() {
    s_setpointPendingSave = true;
    s_lastSetpointChangeMillis = millis();
}

void processDeferredStorage() {
    if (s_setpointPendingSave) {
        if (millis() - s_lastSetpointChangeMillis >= NVS_COMMIT_DELAY_MS) {
            float sp = getSystemSetpoint();
            saveStoredSetpoint(sp);
            s_setpointPendingSave = false;
        }
    }
}
