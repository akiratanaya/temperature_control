#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

#include "config.h"
#include "system_types.h"
#include "storage.h"
#include "sensor.h"
#include "pid_controller.h"
#include "display.h"
#include "web_interface.h"

// =====================================================================
// 1. FREERTOS TASK: KENDALI UTAMA & SAMPLING PID (CORE 1)
// =====================================================================
static void ControlTask(void *parameter) {
    unsigned long previousSensorMillis = 0;
    unsigned long windowStartTime = millis();
    double currentPidOutput = 0.0;
    float currentTemperature = NAN;
    bool sensorValid = false;

    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;) {
        unsigned long now = millis();

        // --- SAMPLING SENSOR SETIAP 2 DETIK ---
        if (previousSensorMillis == 0 || (now - previousSensorMillis >= SENSOR_INTERVAL_MS)) {
            previousSensorMillis = now;

            // 1. Baca ADC & hitung suhu
            SensorReading reading = readSensorADC();
            float origVolt = 0.0f;
            float unoADC = 0.0f;
            currentTemperature = calculateTemperature(reading.milliVolts, origVolt, unoADC);

            // 2. Validasi pembacaan sensor
            sensorValid = validateSensorReading(currentTemperature, reading.milliVolts);

            // 3. Ambil target setpoint terbaru
            float setpoint = getSystemSetpoint();

            // 4. Komputasi PID
            currentPidOutput = computePIDStep(currentTemperature, setpoint, sensorValid);

            // 5. Update data bersama (thread-safe)
            updateSystemSensorData(currentTemperature, reading, origVolt, unoADC, sensorValid);

            // 6. Serial telemetry log
            Serial.println("========================================");
            Serial.printf("Suhu Aktual    : %.2f C %s\n", currentTemperature, sensorValid ? "[VALID]" : "[INVALID]");
            Serial.printf("Target Setpoint: %.2f C\n", setpoint);
            Serial.printf("Output PID     : %.1f ms (Duty: %.1f%%)\n",
                          currentPidOutput, (currentPidOutput / PID_WINDOW_SIZE_MS) * 100.0);
            Serial.printf("ADC ESP32      : Raw %lu | %lu mV (Orig: %.1f mV)\n",
                          (unsigned long)reading.raw, (unsigned long)reading.milliVolts, origVolt);
            Serial.printf("Uno Eq ADC     : %.1f / 1023\n", unoADC);
        }

        // --- TIME PROPORTIONING CONTROL UNTUK SSR (LOOP 20 MS) ---
        bool isSafe = sensorValid && (currentTemperature < MAX_TEMPERATURE_CUTOFF);
        bool heaterOn = processTimeProportioning(now, windowStartTime, currentPidOutput, isSafe);

        updateSystemHeaterState(heaterOn, currentPidOutput);

        // Eksekusi periode 20 ms
        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(20));
    }
}

// =====================================================================
// 2. FREERTOS TASK: TOMBOL FISIK UP/DOWN (CORE 1)
// =====================================================================
static void ButtonTask(void *parameter) {
    bool prevUp = digitalRead(PIN_BUTTON_UP);
    bool prevDown = digitalRead(PIN_BUTTON_DOWN);
    bool stableUp = prevUp;
    bool stableDown = prevDown;

    unsigned long upChangeTime = millis();
    unsigned long downChangeTime = millis();

    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;) {
        unsigned long now = millis();
        bool currentUp = digitalRead(PIN_BUTTON_UP);
        bool currentDown = digitalRead(PIN_BUTTON_DOWN);

        // Tombol UP
        if (currentUp != prevUp) {
            prevUp = currentUp;
            upChangeTime = now;
        }
        if ((now - upChangeTime >= BUTTON_DEBOUNCE_MS) && (currentUp != stableUp)) {
            stableUp = currentUp;
            if (stableUp == HIGH) {
                float sp = getSystemSetpoint() + SETPOINT_STEP;
                updateSystemSetpoint(sp, true);
                Serial.printf("[BUTTON] UP Ditekan -> Setpoint: %.1f C\n", sp);
            }
        }

        // Tombol DOWN
        if (currentDown != prevDown) {
            prevDown = currentDown;
            downChangeTime = now;
        }
        if ((now - downChangeTime >= BUTTON_DEBOUNCE_MS) && (currentDown != stableDown)) {
            stableDown = currentDown;
            if (stableDown == HIGH) {
                float sp = getSystemSetpoint() - SETPOINT_STEP;
                updateSystemSetpoint(sp, true);
                Serial.printf("[BUTTON] DOWN Ditekan -> Setpoint: %.1f C\n", sp);
            }
        }

        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(10));
    }
}

// =====================================================================
// 3. FREERTOS TASK: DISPLAY LCD 16x2 I2C (CORE 0)
// =====================================================================
static void DisplayTask(void *parameter) {
    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;) {
        SystemState snapshot = getSystemStateSnapshot();
        updateDisplay(snapshot);

        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(LCD_UPDATE_MS));
    }
}

// =====================================================================
// 4. FREERTOS TASK: IOT WEB SERVER & DEFERRED STORAGE (CORE 0)
// =====================================================================
static void NetworkTask(void *parameter) {
    TickType_t lastWakeTime = xTaskGetTickCount();

    for (;;) {
        // Layani request HTTP dari browser
        handleWebInterface();

        // Periksa apakah ada commit tertunda ke NVS Storage
        processDeferredStorage();

        vTaskDelayUntil(&lastWakeTime, pdMS_TO_TICKS(10));
    }
}

// =====================================================================
// 5. SETUP SYSTEM
// =====================================================================
void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n\n========================================");
    Serial.println("  ESP32 TEMPERATURE CONTROL & IOT SYSTEM");
    Serial.println("  Author: Randall S. & Akira Kenji T.");
    Serial.println("========================================");

    // 1. Buat Mutex untuk sinkronisasi antar task
    g_stateMutex = xSemaphoreCreateMutex();
    if (g_stateMutex == nullptr) {
        Serial.println("[FATAL] Gagal membuat FreeRTOS Mutex!");
        while (true) { delay(1000); }
    }

    // 2. Inisialisasi NVS Flash & muat konfigurasi tersimpan
    initStorage();
    float savedSetpoint = loadStoredSetpoint(SETPOINT_DEFAULT);

    double kp = DEFAULT_KP;
    double ki = DEFAULT_KI;
    double kd = DEFAULT_KD;
    loadStoredPID(kp, ki, kd, DEFAULT_KP, DEFAULT_KI, DEFAULT_KD);

    // Simpan ke state awal
    updateSystemSetpoint(savedSetpoint, false);
    updateSystemPIDTunings(kp, ki, kd);

    // 3. Konfigurasi GPIO Tombol Fisik
    pinMode(PIN_BUTTON_UP, INPUT_PULLDOWN);
    pinMode(PIN_BUTTON_DOWN, INPUT_PULLDOWN);

    // 4. Inisialisasi Hardware Sub-sistem
    initActuator();
    initSensor();
    initDisplay();
    initPIDController(kp, ki, kd);

    // 5. Inisialisasi WiFi Access Point & Web Interface
    initWebInterface();

    // 6. Buat Task FreeRTOS pada Core yang sesuai
    // CORE 1: Kontrol Real-time Kritis (PID & Button)
    xTaskCreatePinnedToCore(
        ControlTask,
        "ControlTask",
        6144,
        nullptr,
        3,
        nullptr,
        1
    );

    xTaskCreatePinnedToCore(
        ButtonTask,
        "ButtonTask",
        3072,
        nullptr,
        2,
        nullptr,
        1
    );

    // CORE 0: Display & Networking/Web Server
    xTaskCreatePinnedToCore(
        DisplayTask,
        "DisplayTask",
        4096,
        nullptr,
        1,
        nullptr,
        0
    );

    xTaskCreatePinnedToCore(
        NetworkTask,
        "NetworkTask",
        6144,
        nullptr,
        1,
        nullptr,
        0
    );

    Serial.println("[SYSTEM] Semua FreeRTOS Tasks aktif. Sistem siap beroperasi!");
}

// =====================================================================
// 6. MAIN LOOP (IDLE)
// =====================================================================
void loop() {
    // Semua proses telah ditangani secara multitasking oleh FreeRTOS.
    vTaskDelay(pdMS_TO_TICKS(1000));
}
