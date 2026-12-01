#include "display.h"
#include "config.h"
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <cstdio>
#include <cstring>

static LiquidCrystal_I2C s_lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS);

static void printPaddedLine(uint8_t row, const char *text) {
    s_lcd.setCursor(0, row);
    s_lcd.print(text);

    int len = strlen(text);
    for (int i = len; i < LCD_COLS; i++) {
        s_lcd.print(' ');
    }
}

void initDisplay() {
    Wire.begin(PIN_LCD_SDA, PIN_LCD_SCL);
    s_lcd.init();
    s_lcd.backlight();
    s_lcd.clear();

    printPaddedLine(0, "ESP32 TEMP CTRL");
    printPaddedLine(1, "FreeRTOS & IoT");

    Serial.println("[DISPLAY] LCD 16x2 I2C diinisialisasi.");
}

void updateDisplay(const SystemState &state) {
    char line1[17];
    char line2[17];

    // Baris 1: Suhu Aktual dan Target Setpoint
    if (state.sensorValid) {
        snprintf(line1, sizeof(line1), "T:%.1f\xDF" "C SP:%.1f", state.temperature, state.setpoint);
    } else {
        snprintf(line1, sizeof(line1), "T:ERR   SP:%.1f", state.setpoint);
    }

    // Baris 2: Status Pemanas & Persentase Daya PID
    double dutyPercent = (state.pidOutput / static_cast<double>(PID_WINDOW_SIZE_MS)) * 100.0;
    dutyPercent = constrain(dutyPercent, 0.0, 100.0);

    snprintf(
        line2,
        sizeof(line2),
        "H:%s P:%3.0f%% AP",
        state.heaterState ? "ON " : "OFF",
        dutyPercent
    );

    printPaddedLine(0, line1);
    printPaddedLine(1, line2);
}
