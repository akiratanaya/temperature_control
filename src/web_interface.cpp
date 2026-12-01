#include "web_interface.h"
#include "config.h"
#include "system_types.h"
#include "storage.h"
#include "pid_controller.h"

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <cstdio>

static WebServer s_server(WEB_SERVER_PORT);

// =====================================================================
// EMBEDDED WEB DASHBOARD (HTML5 + CSS3 + JS)
// =====================================================================
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP32 Temperature Control IoT</title>
  <style>
    :root {
      --bg: #0f172a;
      --card-bg: #1e293b;
      --text: #f8fafc;
      --text-muted: #94a3b8;
      --primary: #38bdf8;
      --primary-hover: #0284c7;
      --success: #22c55e;
      --danger: #ef4444;
      --warning: #f59e0b;
      --border: #334155;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
    body { background: var(--bg); color: var(--text); padding: 16px; min-height: 100vh; display: flex; flex-direction: column; align-items: center; }
    .container { width: 100%; max-width: 720px; }
    header { text-align: center; margin-bottom: 24px; padding-bottom: 12px; border-bottom: 1px solid var(--border); }
    header h1 { font-size: 1.6rem; color: var(--primary); margin-bottom: 4px; }
    header p { color: var(--text-muted); font-size: 0.85rem; }
    .grid { display: grid; grid-template-columns: 1fr 1fr; gap: 16px; margin-bottom: 16px; }
    @media (max-width: 560px) { .grid { grid-template-columns: 1fr; } }
    .card { background: var(--card-bg); border: 1px solid var(--border); border-radius: 12px; padding: 18px; box-shadow: 0 4px 6px -1px rgba(0,0,0,0.3); }
    .card h2 { font-size: 0.95rem; text-transform: uppercase; letter-spacing: 0.05em; color: var(--text-muted); margin-bottom: 8px; }
    .val-display { font-size: 2.2rem; font-weight: 700; color: var(--text); display: flex; align-items: baseline; gap: 6px; }
    .val-unit { font-size: 1.1rem; color: var(--text-muted); font-weight: normal; }
    .badge { display: inline-block; padding: 4px 10px; border-radius: 9999px; font-size: 0.75rem; font-weight: 600; text-transform: uppercase; margin-top: 8px; }
    .badge-on { background: rgba(239,68,68,0.2); color: var(--danger); border: 1px solid var(--danger); }
    .badge-off { background: rgba(148,163,184,0.15); color: var(--text-muted); border: 1px solid var(--border); }
    .badge-ok { background: rgba(34,197,94,0.2); color: var(--success); border: 1px solid var(--success); }
    .badge-err { background: rgba(239,68,68,0.2); color: var(--danger); border: 1px solid var(--danger); }
    .progress-bar-bg { background: #0f172a; height: 10px; border-radius: 9999px; overflow: hidden; margin-top: 10px; border: 1px solid var(--border); }
    .progress-bar { background: linear-gradient(90deg, #38bdf8, #ef4444); height: 100%; width: 0%; transition: width 0.3s; }
    .form-group { margin-top: 12px; }
    .form-row { display: flex; gap: 8px; align-items: center; margin-top: 6px; }
    input[type="number"] { background: #0f172a; border: 1px solid var(--border); color: var(--text); padding: 8px 12px; border-radius: 6px; font-size: 1rem; width: 100%; }
    input[type="number"]:focus { outline: none; border-color: var(--primary); }
    button { background: var(--primary); color: #0f172a; border: none; border-radius: 6px; padding: 9px 16px; font-weight: 600; font-size: 0.9rem; cursor: pointer; transition: background 0.2s; white-space: nowrap; }
    button:hover { background: var(--primary-hover); }
    .btn-step { background: var(--border); color: var(--text); padding: 8px 12px; font-size: 1.1rem; }
    .btn-step:hover { background: #475569; }
    .telemetry { font-family: monospace; font-size: 0.85rem; color: var(--text-muted); line-height: 1.6; }
    .notice { font-size: 0.75rem; color: var(--text-muted); margin-top: 6px; }
    footer { margin-top: auto; padding-top: 24px; text-align: center; font-size: 0.75rem; color: var(--text-muted); }
  </style>
</head>
<body>
  <div class="container">
    <header>
      <h1>Sistem Kendali Temperatur ESP32</h1>
      <p>FreeRTOS &bull; PID Tuning &bull; NVS Storage &bull; Web IoT</p>
    </header>

    <div class="grid">
      <!-- Card Suhu Terukur -->
      <div class="card">
        <h2>Suhu Aktual (NTC)</h2>
        <div class="val-display">
          <span id="temp-val">--.-</span>
          <span class="val-unit">&deg;C</span>
        </div>
        <span id="sensor-badge" class="badge badge-ok">SENSOR OK</span>
      </div>

      <!-- Card Pemanas SSR -->
      <div class="card">
        <h2>Pemanas (SSR Relay)</h2>
        <div class="val-display">
          <span id="heater-val">OFF</span>
          <span class="val-unit" id="duty-text">(0%)</span>
        </div>
        <div class="progress-bar-bg">
          <div id="duty-bar" class="progress-bar"></div>
        </div>
        <span id="heater-badge" class="badge badge-off">HEATER IDLE</span>
      </div>
    </div>

    <!-- Card Plot Respons Transien -->
    <div class="card" style="margin-bottom: 16px;">
      <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 10px; flex-wrap: wrap; gap: 8px;">
        <h2>Grafik Respons Transien (Suhu vs Setpoint)</h2>
        <div style="display: flex; gap: 12px; align-items: center;">
          <span style="display:flex; align-items:center; gap:5px; font-size:0.8rem; color:#38bdf8;">
            <span style="display:inline-block; width:12px; height:3px; background:#38bdf8; border-radius:2px;"></span> Suhu
          </span>
          <span style="display:flex; align-items:center; gap:5px; font-size:0.8rem; color:#f59e0b;">
            <span style="display:inline-block; width:12px; height:3px; background:#f59e0b; border-radius:2px;"></span> Setpoint
          </span>
          <button style="padding: 4px 10px; font-size: 0.75rem; background: #334155; color: #f8fafc;" onclick="clearPlotHistory()">Reset Plot</button>
        </div>
      </div>
      <div style="position: relative; width: 100%; height: 220px; background: #0b1120; border: 1px solid var(--border); border-radius: 8px; overflow: hidden;">
        <canvas id="plotCanvas" style="width: 100%; height: 100%; display: block;"></canvas>
      </div>
      <div style="display: flex; justify-content: space-between; font-size: 0.75rem; color: var(--text-muted); margin-top: 6px;">
        <span>Rentang Waktu: <span id="plot-points-count">0</span> detik terakhir</span>
        <span>Skala Y: <span id="plot-y-range">20 - 90 &deg;C</span></span>
      </div>
    </div>

    <!-- Card Kontrol Setpoint -->
    <div class="card" style="margin-bottom: 16px;">
      <h2>Pengaturan Setpoint (Tersimpan di Flash/EEPROM)</h2>
      <div class="val-display" style="margin-bottom: 8px;">
        <span id="setpoint-val">--.-</span>
        <span class="val-unit">&deg;C</span>
      </div>
      <div class="form-row">
        <button class="btn-step" onclick="stepSetpoint(-0.5)">- 0.5</button>
        <button class="btn-step" onclick="stepSetpoint(-2.0)">- 2.0</button>
        <input type="number" id="input-setpoint" step="0.5" min="25.0" max="90.0" value="75.0">
        <button class="btn-step" onclick="stepSetpoint(+0.5)">+ 0.5</button>
        <button class="btn-step" onclick="stepSetpoint(+2.0)">+ 2.0</button>
        <button onclick="submitSetpoint()">Terapkan</button>
      </div>
      <p class="notice">* Nilai setpoint otomatis tersimpan permanen ke NVS Storage ESP32.</p>
    </div>

    <!-- Card PID Tuning On-The-Fly -->
    <div class="card" style="margin-bottom: 16px;">
      <h2>PID Tuning On-the-Fly (NVS Persistent)</h2>
      <div style="display: grid; grid-template-columns: 1fr 1fr 1fr; gap: 10px; margin-top: 10px;">
        <div>
          <label style="font-size: 0.8rem; color: var(--text-muted);">Proportional (Kp)</label>
          <input type="number" id="input-kp" step="1.0" min="0" value="250.0">
        </div>
        <div>
          <label style="font-size: 0.8rem; color: var(--text-muted);">Integral (Ki)</label>
          <input type="number" id="input-ki" step="0.1" min="0" value="4.0">
        </div>
        <div>
          <label style="font-size: 0.8rem; color: var(--text-muted);">Derivative (Kd)</label>
          <input type="number" id="input-kd" step="1.0" min="0" value="50.0">
        </div>
      </div>
      <div style="margin-top: 12px; display: flex; justify-content: flex-end;">
        <button onclick="submitPID()">Terapkan & Simpan PID</button>
      </div>
      <p class="notice">* Parameter PID langsung aktif pada pengendali tanpa perlu compile ulang.</p>
    </div>

    <!-- Card Telemetri Sinyal Analog -->
    <div class="card">
      <h2>Telemetri Instrumentasi Analog</h2>
      <div class="telemetry" style="display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin-top: 8px;">
        <div>ADC Raw (12-bit) : <span id="tel-raw" style="color:var(--text);">--</span></div>
        <div>ADC Tegangan     : <span id="tel-mv" style="color:var(--text);">-- mV</span></div>
        <div>Tegangan Asli    : <span id="tel-orig" style="color:var(--text);">-- mV</span></div>
        <div>Uno Eq ADC (10b) : <span id="tel-uno" style="color:var(--text);">--</span></div>
        <div>PID Output       : <span id="tel-pid" style="color:var(--text);">-- ms</span></div>
        <div>Safety Cutoff    : <span style="color:var(--text);">95.0 &deg;C</span></div>
      </div>
    </div>

    <footer>
      Tugas Besar Sistem Mikroprosesor &bull; Randall Samiya S. (10224016) &amp; Akira Kenji T. (13224046)
    </footer>
  </div>

  <script>
    let currentSetpoint = 75.0;
    const historyData = [];
    const MAX_POINTS = 90; // Menampilkan riwayat 90 detik terakhir

    function clearPlotHistory() {
      historyData.length = 0;
      drawPlot();
    }

    function drawPlot() {
      const canvas = document.getElementById('plotCanvas');
      if (!canvas) return;
      const ctx = canvas.getContext('2d');
      const dpr = window.devicePixelRatio || 1;
      const rect = canvas.getBoundingClientRect();

      canvas.width = rect.width * dpr;
      canvas.height = rect.height * dpr;
      ctx.scale(dpr, dpr);

      const w = rect.width;
      const h = rect.height;
      const padLeft = 45;
      const padRight = 15;
      const padTop = 15;
      const padBottom = 20;
      const plotW = w - padLeft - padRight;
      const plotH = h - padTop - padBottom;

      // Bersihkan canvas
      ctx.fillStyle = '#0b1120';
      ctx.fillRect(0, 0, w, h);

      if (historyData.length === 0) {
        ctx.fillStyle = '#64748b';
        ctx.font = '12px sans-serif';
        ctx.textAlign = 'center';
        ctx.fillText('Menunggu data telemetri...', w / 2, h / 2);
        return;
      }

      // Tentukan batas min & max Y
      let minVal = 999;
      let maxVal = -999;
      for (let i = 0; i < historyData.length; i++) {
        const p = historyData[i];
        if (p.temp < minVal) minVal = p.temp;
        if (p.temp > maxVal) maxVal = p.temp;
        if (p.sp < minVal) minVal = p.sp;
        if (p.sp > maxVal) maxVal = p.sp;
      }

      // Beri batas margin
      let yMin = Math.floor((minVal - 2) / 5) * 5;
      let yMax = Math.ceil((maxVal + 2) / 5) * 5;
      if (yMax - yMin < 10) {
        yMin -= 5;
        yMax += 5;
      }
      yMin = Math.max(0, yMin);

      const yRangeEl = document.getElementById('plot-y-range');
      if (yRangeEl) yRangeEl.innerHTML = yMin + ' &mdash; ' + yMax + ' &deg;C';
      const ptsCountEl = document.getElementById('plot-points-count');
      if (ptsCountEl) ptsCountEl.innerText = historyData.length;

      // Grid horizontal & label Y
      const gridSteps = 4;
      ctx.lineWidth = 1;
      ctx.strokeStyle = '#1e293b';
      ctx.fillStyle = '#64748b';
      ctx.font = '10px monospace';
      ctx.textAlign = 'right';

      for (let i = 0; i <= gridSteps; i++) {
        const val = yMin + ((yMax - yMin) / gridSteps) * i;
        const yPos = padTop + plotH - ((val - yMin) / (yMax - yMin)) * plotH;

        ctx.beginPath();
        ctx.setLineDash([2, 4]);
        ctx.moveTo(padLeft, yPos);
        ctx.lineTo(w - padRight, yPos);
        ctx.stroke();

        ctx.fillText(val.toFixed(0) + '°C', padLeft - 6, yPos + 3);
      }

      const getX = (idx) => {
        if (historyData.length <= 1) return padLeft;
        return padLeft + (idx / (MAX_POINTS - 1)) * plotW;
      };
      const getY = (val) => {
        return padTop + plotH - ((val - yMin) / (yMax - yMin)) * plotH;
      };

      // 1. Gambar Garis Setpoint (Dashed Amber)
      ctx.beginPath();
      ctx.setLineDash([5, 4]);
      ctx.strokeStyle = '#f59e0b';
      ctx.lineWidth = 2;
      for (let i = 0; i < historyData.length; i++) {
        const x = getX(i);
        const y = getY(historyData[i].sp);
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }
      ctx.stroke();

      // 2. Gambar Kurva Suhu (Solid Cyan dengan Gradient Fill)
      if (historyData.length > 0) {
        // Shading area bawah
        ctx.beginPath();
        ctx.setLineDash([]);
        for (let i = 0; i < historyData.length; i++) {
          const x = getX(i);
          const y = getY(historyData[i].temp);
          if (i === 0) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.lineTo(getX(historyData.length - 1), padTop + plotH);
        ctx.lineTo(getX(0), padTop + plotH);
        ctx.closePath();
        const grad = ctx.createLinearGradient(0, padTop, 0, padTop + plotH);
        grad.addColorStop(0, 'rgba(56, 189, 248, 0.25)');
        grad.addColorStop(1, 'rgba(56, 189, 248, 0.0)');
        ctx.fillStyle = grad;
        ctx.fill();

        // Garis kurva utama
        ctx.beginPath();
        ctx.strokeStyle = '#38bdf8';
        ctx.lineWidth = 2.5;
        for (let i = 0; i < historyData.length; i++) {
          const x = getX(i);
          const y = getY(historyData[i].temp);
          if (i === 0) ctx.moveTo(x, y);
          else ctx.lineTo(x, y);
        }
        ctx.stroke();

        // Titik penunjuk live
        const lastIdx = historyData.length - 1;
        const lastX = getX(lastIdx);
        const lastY = getY(historyData[lastIdx].temp);
        ctx.beginPath();
        ctx.arc(lastX, lastY, 4, 0, Math.PI * 2);
        ctx.fillStyle = '#38bdf8';
        ctx.fill();
        ctx.strokeStyle = '#ffffff';
        ctx.lineWidth = 1.5;
        ctx.stroke();
      }
    }

    window.addEventListener('resize', drawPlot);

    async function fetchStatus() {
      try {
        const res = await fetch('/api/status');
        if (!res.ok) return;
        const data = await res.json();

        // Update Suhu Aktual
        if (data.sensorValid) {
          document.getElementById('temp-val').innerText = data.temperature.toFixed(1);
          document.getElementById('sensor-badge').className = 'badge badge-ok';
          document.getElementById('sensor-badge').innerText = 'SENSOR NORMAL';

          historyData.push({ temp: data.temperature, sp: data.setpoint });
          if (historyData.length > MAX_POINTS) historyData.shift();
          drawPlot();
        } else {
          document.getElementById('temp-val').innerText = 'ERR';
          document.getElementById('sensor-badge').className = 'badge badge-err';
          document.getElementById('sensor-badge').innerText = 'SENSOR ERROR';
        }

        // Update Setpoint
        currentSetpoint = data.setpoint;
        document.getElementById('setpoint-val').innerText = data.setpoint.toFixed(1);

        // Update Heater
        document.getElementById('heater-val').innerText = data.heater ? 'ON' : 'OFF';
        document.getElementById('duty-text').innerText = '(' + data.dutyPercent.toFixed(0) + '%)';
        document.getElementById('duty-bar').style.width = data.dutyPercent + '%';
        if (data.heater) {
          document.getElementById('heater-badge').className = 'badge badge-on';
          document.getElementById('heater-badge').innerText = 'HEATING ACTIVE';
        } else {
          document.getElementById('heater-badge').className = 'badge badge-off';
          document.getElementById('heater-badge').innerText = 'HEATER IDLE';
        }

        // Update Telemetri
        document.getElementById('tel-raw').innerText = data.adcRaw;
        document.getElementById('tel-mv').innerText = data.adcMilliVolts + ' mV';
        document.getElementById('tel-orig').innerText = data.originalMilliVolts.toFixed(1) + ' mV';
        document.getElementById('tel-uno').innerText = data.unoEquivalentADC.toFixed(1);
        document.getElementById('tel-pid').innerText = data.pidOutput.toFixed(0) + ' ms';

      } catch (err) {
        console.warn('Gagal menghubungi ESP32:', err);
      }
    }

    function stepSetpoint(delta) {
      const inp = document.getElementById('input-setpoint');
      let val = (parseFloat(inp.value) || currentSetpoint) + delta;
      val = Math.max(25.0, Math.min(90.0, val));
      inp.value = val.toFixed(1);
      submitSetpoint();
    }

    async function submitSetpoint() {
      const inp = document.getElementById('input-setpoint');
      const val = parseFloat(inp.value);
      if (isNaN(val)) return;

      try {
        await fetch('/api/setpoint?val=' + val.toFixed(2));
        fetchStatus();
      } catch (e) {
        alert('Gagal mengirim setpoint!');
      }
    }

    async function submitPID() {
      const kp = parseFloat(document.getElementById('input-kp').value);
      const ki = parseFloat(document.getElementById('input-ki').value);
      const kd = parseFloat(document.getElementById('input-kd').value);

      if (isNaN(kp) || isNaN(ki) || isNaN(kd)) {
        alert('Parameter PID harus berupa angka valid!');
        return;
      }

      try {
        const res = await fetch(`/api/pid?kp=${kp}&ki=${ki}&kd=${kd}`);
        if (res.ok) {
          alert('Parameter PID berhasil diperbarui dan disimpan!');
          fetchStatus();
        }
      } catch (e) {
        alert('Gagal mengirim parameter PID!');
      }
    }

    // Inisialisasi form input dari server saat pertama kali load
    async function initInputs() {
      try {
        const res = await fetch('/api/status');
        const data = await res.json();
        document.getElementById('input-setpoint').value = data.setpoint.toFixed(1);
        document.getElementById('input-kp').value = data.kp.toFixed(1);
        document.getElementById('input-ki').value = data.ki.toFixed(2);
        document.getElementById('input-kd').value = data.kd.toFixed(1);
      } catch (e) {}
    }

    drawPlot();
    initInputs();
    fetchStatus();
    setInterval(fetchStatus, 1000);
  </script>
</body>
</html>
)rawliteral";

// =====================================================================
// HTTP API ROUTE HANDLERS
// =====================================================================

static void handleRoot() {
    s_server.send_P(200, "text/html", INDEX_HTML);
}

static void handleApiStatus() {
    SystemState snap = getSystemStateSnapshot();

    double dutyPercent = (snap.pidOutput / static_cast<double>(PID_WINDOW_SIZE_MS)) * 100.0;
    dutyPercent = constrain(dutyPercent, 0.0, 100.0);

    char jsonBuffer[512];
    snprintf(
        jsonBuffer,
        sizeof(jsonBuffer),
        "{"
        "\"temperature\":%.2f,"
        "\"setpoint\":%.2f,"
        "\"heater\":%s,"
        "\"pidOutput\":%.1f,"
        "\"dutyPercent\":%.1f,"
        "\"kp\":%.2f,"
        "\"ki\":%.2f,"
        "\"kd\":%.2f,"
        "\"sensorValid\":%s,"
        "\"adcRaw\":%lu,"
        "\"adcMilliVolts\":%lu,"
        "\"originalMilliVolts\":%.2f,"
        "\"unoEquivalentADC\":%.2f"
        "}",
        snap.temperature,
        snap.setpoint,
        snap.heaterState ? "true" : "false",
        snap.pidOutput,
        dutyPercent,
        snap.kp,
        snap.ki,
        snap.kd,
        snap.sensorValid ? "true" : "false",
        static_cast<unsigned long>(snap.adcRaw),
        static_cast<unsigned long>(snap.adcMilliVolts),
        snap.originalMilliVolts,
        snap.unoEquivalentADC
    );

    s_server.send(200, "application/json", jsonBuffer);
}

static void handleApiSetpoint() {
    if (s_server.hasArg("val")) {
        float newSp = s_server.arg("val").toFloat();
        newSp = constrain(newSp, SETPOINT_MIN, SETPOINT_MAX);

        // Update setpoint di memori sistem & segera simpan ke NVS
        updateSystemSetpoint(newSp, true);
        saveStoredSetpoint(newSp);

        char resp[64];
        snprintf(resp, sizeof(resp), "{\"status\":\"ok\",\"setpoint\":%.2f}", newSp);
        s_server.send(200, "application/json", resp);
        return;
    }

    s_server.send(400, "application/json", "{\"error\":\"Missing val argument\"}");
}

static void handleApiPID() {
    if (s_server.hasArg("kp") && s_server.hasArg("ki") && s_server.hasArg("kd")) {
        double kp = s_server.arg("kp").toDouble();
        double ki = s_server.arg("ki").toDouble();
        double kd = s_server.arg("kd").toDouble();

        if (kp >= 0 && ki >= 0 && kd >= 0) {
            updatePIDParameters(kp, ki, kd);
            updateSystemPIDTunings(kp, ki, kd);
            saveStoredPID(kp, ki, kd);

            s_server.send(200, "application/json", "{\"status\":\"ok\"}");
            return;
        }
    }

    s_server.send(400, "application/json", "{\"error\":\"Invalid PID arguments\"}");
}

void initWebInterface() {
    // 1. Buat WiFi Access Point mandiri
    WiFi.mode(WIFI_AP);
    bool apStarted = WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);

    if (apStarted) {
        IPAddress ip = WiFi.softAPIP();
        Serial.printf("[WIFI] Access Point aktif! SSID: '%s', IP: %s\n", WIFI_AP_SSID, ip.toString().c_str());
    } else {
        Serial.println("[WIFI] Gagal mengaktifkan Access Point!");
    }

    // 2. Inisialisasi mDNS (http://tempcontrol.local)
    if (MDNS.begin(MDNS_HOSTNAME)) {
        Serial.printf("[mDNS] Responder aktif: http://%s.local\n", MDNS_HOSTNAME);
    }

    // 3. Setup rute HTTP server
    s_server.on("/", HTTP_GET, handleRoot);
    s_server.on("/api/status", HTTP_GET, handleApiStatus);
    s_server.on("/api/setpoint", HTTP_GET, handleApiSetpoint);
    s_server.on("/api/setpoint", HTTP_POST, handleApiSetpoint);
    s_server.on("/api/pid", HTTP_GET, handleApiPID);
    s_server.on("/api/pid", HTTP_POST, handleApiPID);

    s_server.begin();
    Serial.printf("[WEB] HTTP Server berjalan pada port %d.\n", WEB_SERVER_PORT);
}

void handleWebInterface() {
    s_server.handleClient();
}
