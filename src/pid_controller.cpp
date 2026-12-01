#include "pid_controller.h"
#include "config.h"
#include <PID_v1.h>

static double s_pidInput    = 25.0;
static double s_pidOutput   = 0.0;
static double s_pidSetpoint = SETPOINT_DEFAULT;

static double s_kp = DEFAULT_KP;
static double s_ki = DEFAULT_KI;
static double s_kd = DEFAULT_KD;

static PID s_pidInstance(
    &s_pidInput,
    &s_pidOutput,
    &s_pidSetpoint,
    s_kp,
    s_ki,
    s_kd,
    DIRECT
);

static bool s_pidActive = false;

void initActuator() {
    pinMode(PIN_RELAY, OUTPUT);
    setRelay(false); // Pastikan relay padam saat startup
    Serial.println("[ACTUATOR] Pin Relay SSR diinisialisasi (State: OFF).");
}

void initPIDController(double kp, double ki, double kd) {
    s_kp = kp;
    s_ki = ki;
    s_kd = kd;

    s_pidInstance.SetTunings(s_kp, s_ki, s_kd);
    s_pidInstance.SetOutputLimits(0, PID_WINDOW_SIZE_MS);
    s_pidInstance.SetSampleTime(PID_SAMPLE_TIME_MS);
    s_pidInstance.SetMode(MANUAL);
    s_pidActive = false;

    Serial.printf("[PID] Controller diinisialisasi: Kp=%.2f, Ki=%.2f, Kd=%.2f, Window=%lu ms\n",
                  s_kp, s_ki, s_kd, PID_WINDOW_SIZE_MS);
}

void updatePIDParameters(double kp, double ki, double kd) {
    s_kp = kp;
    s_ki = ki;
    s_kd = kd;
    s_pidInstance.SetTunings(s_kp, s_ki, s_kd);
    Serial.printf("[PID] Parameter diperbarui: Kp=%.2f, Ki=%.2f, Kd=%.2f\n", s_kp, s_ki, s_kd);
}

double computePIDStep(float currentTemperature, float currentSetpoint, bool sensorValid) {
    if (sensorValid) {
        s_pidInput = currentTemperature;
        s_pidSetpoint = currentSetpoint;

        if (!s_pidActive) {
            s_pidInstance.SetMode(AUTOMATIC);
            s_pidActive = true;
        }

        s_pidInstance.Compute();
    } else {
        s_pidOutput = 0.0;
        if (s_pidActive) {
            s_pidInstance.SetMode(MANUAL);
            s_pidActive = false;
        }
    }

    // Proteksi software over-temperature
    if (currentTemperature >= MAX_TEMPERATURE_CUTOFF) {
        s_pidOutput = 0.0;
    }

    s_pidOutput = constrain(s_pidOutput, 0.0, static_cast<double>(PID_WINDOW_SIZE_MS));
    return s_pidOutput;
}

void setRelay(bool state) {
    if (RELAY_ACTIVE_LOW) {
        digitalWrite(PIN_RELAY, state ? LOW : HIGH);
    } else {
        digitalWrite(PIN_RELAY, state ? HIGH : LOW);
    }
}

bool processTimeProportioning(
    unsigned long currentMillis,
    unsigned long &windowStartTime,
    double pidOutputMs,
    bool isSafeToHeat
) {
    unsigned long elapsed = currentMillis - windowStartTime;

    // Geser jendela waktu jika sudah melewati ukuran window
    if (elapsed >= PID_WINDOW_SIZE_MS) {
        windowStartTime += (elapsed / PID_WINDOW_SIZE_MS) * PID_WINDOW_SIZE_MS;
        elapsed = currentMillis - windowStartTime;
    }

    bool heaterShouldBeOn = false;
    if (isSafeToHeat && (pidOutputMs > elapsed)) {
        heaterShouldBeOn = true;
    }

    setRelay(heaterShouldBeOn);
    return heaterShouldBeOn;
}
