#pragma once

#include <Arduino.h>

// =====================================================================
// 1. PIN CONFIGURATION
// =====================================================================
constexpr uint8_t PIN_ADC          = 34;
constexpr uint8_t PIN_LCD_SDA      = 21;
constexpr uint8_t PIN_LCD_SCL      = 22;
constexpr uint8_t PIN_BUTTON_UP    = 25;
constexpr uint8_t PIN_BUTTON_DOWN  = 26;
constexpr uint8_t PIN_RELAY        = 27;

// SSR Relay logic: HIGH = ON, LOW = OFF (Active HIGH)
constexpr bool RELAY_ACTIVE_LOW    = false;

// =====================================================================
// 2. SENSOR & CALIBRATION PARAMETERS
// =====================================================================
// Pembagi tegangan hardware 1:2 (V_in = V_ADC * 2)
constexpr float DIVIDER_SCALE            = 2.0f;

// Referensi kalibrasi matematis ekuivalen Arduino Uno (4.9 V)
constexpr float UNO_ADC_REFERENCE_MV     = 4900.0f;
constexpr float UNO_ADC_MAX              = 1023.0f;

// Exponential fitting curve: T = FIT_A * exp(FIT_B * ADC_uno)
constexpr float FIT_A                    = 22.2767f;
constexpr float FIT_B                    = 0.001818f;

// Batas tegangan aman maksimum pin ADC setelah voltage divider
constexpr uint32_t MAX_ADC_PIN_MV        = 2300;

// Parameter sampling sensor
constexpr uint8_t  SENSOR_SAMPLES        = 16;
constexpr uint32_t SENSOR_INTERVAL_MS    = 2000;

// =====================================================================
// 3. PID & ACTUATOR SETTINGS
// =====================================================================
constexpr double DEFAULT_KP              = 250.0;
constexpr double DEFAULT_KI              = 4.0;
constexpr double DEFAULT_KD              = 50.0;

// Jendela waktu Time Proportioning Control (ms)
constexpr unsigned long PID_WINDOW_SIZE_MS = 5000;
constexpr int PID_SAMPLE_TIME_MS          = 100;

// =====================================================================
// 4. TEMPERATURE & SAFETY LIMITS
// =====================================================================
constexpr float SETPOINT_DEFAULT         = 75.0f;
constexpr float SETPOINT_MIN             = 25.0f;
constexpr float SETPOINT_MAX             = 90.0f;
constexpr float SETPOINT_STEP            = 0.5f;

// Software over-temperature cutoff
constexpr float MAX_TEMPERATURE_CUTOFF   = 95.0f;

// =====================================================================
// 5. HARDWARE BUTTON & DEBOUNCE
// =====================================================================
constexpr unsigned long BUTTON_DEBOUNCE_MS     = 40;
constexpr unsigned long NVS_COMMIT_DELAY_MS    = 2000; // Commit ke Flash setelah tombol idle 2s

// =====================================================================
// 6. LCD 16x2 I2C SETTINGS
// =====================================================================
constexpr uint8_t LCD_I2C_ADDR           = 0x27;
constexpr uint8_t LCD_COLS               = 16;
constexpr uint8_t LCD_ROWS               = 2;
constexpr unsigned long LCD_UPDATE_MS    = 200;

// =====================================================================
// 7. WIFI & IOT WEB DASHBOARD
// =====================================================================
// Default Access Point (Mandiri tanpa router)
constexpr const char* WIFI_AP_SSID       = "ESP32-TempControl";
constexpr const char* WIFI_AP_PASS       = "12345678"; // Minimal 8 karakter WPA2-PSK
constexpr uint16_t    WEB_SERVER_PORT    = 80;
constexpr const char* MDNS_HOSTNAME      = "tempcontrol"; // Akses via http://tempcontrol.local
