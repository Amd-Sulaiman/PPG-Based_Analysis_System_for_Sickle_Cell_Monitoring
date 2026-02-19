#include <Wire.h>
#include "MAX30105.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>

#define SDA_PIN 6
#define SCL_PIN 7

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

#define RATE_SIZE 8          // number of RR intervals to average
#define PI_WINDOW 250        // window for Perfusion Index & SpO2 calculation

// Reasonable heart-rate limits
#define MIN_RR_MS 300        // max ~200 BPM
#define MAX_RR_MS 1500       // min ~40 BPM

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
MAX30105 particleSensor;

// ---- WiFi AP & WebServer ----
const char* ap_ssid = "SickleCellMonitor";
const char* ap_password = "sickle123";
WebServer server(80);

// ---- Buffers ----
long rrIntervals[RATE_SIZE] = {0};
byte rrIndex = 0;
byte numRR = 0;

long irWindow[PI_WINDOW] = {0};
long redWindow[PI_WINDOW] = {0};
byte piIndex = 0;

// ---- Timing & State ----
unsigned long lastPeakTime = 0;   // micros()
unsigned long lastSerialPrint = 0;

// ---- Measurements ----
float heartRate = 0;
float smoothedHR = 0;

float hrv = 0;
float smoothedHRV = 0;

float piValue = 0;
float piSmooth = 0;

float spo2 = 0;
float smoothedSpO2 = 0;

bool motionArtifact = false;
float prevHeartRate = 0;

// ---- Signal processing ----
float dcEstimate = 0.0;
float threshold = 200.0;
float prevSignal = 0.0;
bool rising = false;

uint8_t ledBrightness = 60;

// ==================================================
void setup()
{
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!particleSensor.begin(Wire, I2C_SPEED_FAST))
  {
    Serial.println("MAX30105 not found!");
    while (1);
  }

  // Standard settings for good PPG @ 100 Hz
  particleSensor.setup(
    ledBrightness,    // LED brightness
    4,                // sample averaging
    2,                // multi-LED mode (Red + IR)
    100,              // sample rate (Hz)
    411,              // pulse width
    4096              // ADC range
  );

  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
  {
    Serial.println("SSD1306 allocation failed!");
    while (1);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  // WiFi Access Point
  WiFi.softAP(ap_ssid, ap_password);
  Serial.print("WiFi AP started → SSID: ");
  Serial.println(ap_ssid);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

server.on("/", []() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0"/>
  <title>SCD Monitor</title>
  <meta http-equiv="refresh" content="3">
  <style>
    :root {
      --bg: #0f172a;
      --card-bg: rgba(30, 41, 59, 0.35);
      --border: rgba(255, 255, 255, 0.08);
      --text: #f1f5f9;
      --gray: #94a3b8;
      --green: #10b981;
      --red: #ef4444;
      --blue: #3b82f6;
      --yellow: #facc15;
    }
    body {
      margin: 0;
      font-family: system-ui, -apple-system, sans-serif;
      background: linear-gradient(135deg, #0f172a 0%, #1e293b 100%);
      color: var(--text);
      min-height: 100vh;
      background-attachment: fixed;
    }
    .container {
      max-width: 1200px;
      margin: 0 auto;
      padding: 1.5rem;
    }
    header {
      text-align: center;
      margin-bottom: 2.5rem;
    }
    h1 {
      font-size: 2.5rem;
      margin: 0;
    }
    h1 span {
      color: var(--blue);
    }
    .status-pill {
      display: inline-flex;
      align-items: center;
      gap: 0.75rem;
      padding: 0.75rem 1.5rem;
      border-radius: 9999px;
      background: rgba(30, 41, 59, 0.5);
      border: 1px solid var(--border);
      backdrop-filter: blur(8px);
      -webkit-backdrop-filter: blur(8px);
      box-shadow: 0 4px 30px rgba(0,0,0,0.3);
      margin: 1.5rem 0;
    }
    .dot {
      width: 12px;
      height: 12px;
      border-radius: 50%;
      animation: pulse 2s infinite;
    }
    @keyframes pulse {
      0%, 100% { opacity: 1; }
      50% { opacity: 0.4; }
    }
    .grid {
      display: grid;
      grid-template-columns: 1fr;
      gap: 1.25rem;
    }
    @media (min-width: 640px) { .grid { grid-template-columns: 1fr 1fr; } }
    @media (min-width: 1024px) { .grid { grid-template-columns: 1fr 1fr 1fr; } }
    .card {
      background: var(--card-bg);
      border: 1px solid var(--border);
      border-radius: 1rem;
      padding: 1.5rem;
      backdrop-filter: blur(10px);
      -webkit-backdrop-filter: blur(10px);
      box-shadow: 0 8px 32px rgba(0,0,0,0.35);
      transition: transform 0.2s ease;
    }
    .card:hover {
      transform: translateY(-6px);
    }
    .card-header {
      display: flex;
      justify-content: space-between;
      align-items: center;
      margin-bottom: 1rem;
    }
    .card-header h2 {
      margin: 0;
      font-size: 1.5rem;
    }
    .icon {
      font-size: 2rem;
      opacity: 0.8;
    }
    .value {
      font-size: 4.5rem;
      font-weight: bold;
      text-align: center;
      letter-spacing: -0.05em;
    }
    .unit {
      font-size: 2rem;
      font-weight: 600;
    }
    .label {
      text-align: center;
      color: var(--gray);
      margin-top: 0.5rem;
      font-size: 1.1rem;
    }
    .progress {
      height: 8px;
      background: rgba(255,255,255,0.1);
      border-radius: 9999px;
      margin-top: 1rem;
      overflow: hidden;
    }
    .bar {
      height: 100%;
      transition: width 0.4s ease;
    }
    footer {
      text-align: center;
      margin-top: 3rem;
      color: var(--gray);
      font-size: 0.9rem;
    }
  </style>
</head>
<body>

  <div class="container">

    <header>
      <h1><span>Sickle Cell</span> Monitor</h1>
      <p style="color:var(--gray); margin-top:0.5rem;">Real-time SCD parameters</p>
    </header>

    <div class="status-pill">
      <div class="dot" style="background: )rawliteral";

    html += motionArtifact ? "var(--red)" : "var(--green)";

    html += R"rawliteral(;"></div>
      <span style="font-weight:500; font-size:1.1rem;">
)rawliteral";

    html += motionArtifact ? "<span style=\"color:var(--red)\">MOTION ARTIFACT DETECTED</span>" 
                           : "<span style=\"color:var(--green)\">GOOD SIGNAL QUALITY</span>";

    html += R"rawliteral(
      </span>
    </div>

    <div class="grid">

      <!-- SpO2 -->
      <div class="card">
        <div class="card-header">
          <h2>SpO₂</h2>
          <span class="icon" style="color:var(--blue);">🫁</span>
        </div>
        <div style="text-align:center;">
          <div class="value">
)rawliteral";

    if (smoothedSpO2 >= 70 && smoothedSpO2 <= 100) {
      html += String((int)smoothedSpO2);
    } else {
      html += "--";
    }

    html += R"rawliteral(
          </div>
          <span class="unit">%</span>
          <div class="label">Oxygen Saturation</div>
        </div>
        <div class="progress">
          <div class="bar" style="width: )rawliteral" + 
          (smoothedSpO2 >= 70 && smoothedSpO2 <= 100 ? String((int)smoothedSpO2) : "0") + R"rawliteral(%; background: )rawliteral" +
          (smoothedSpO2 >= 95 ? "var(--green)" : (smoothedSpO2 >= 90 ? "var(--yellow)" : "var(--red)")) + R"rawliteral(;"></div>
        </div>
      </div>

      <!-- Heart Rate -->
      <div class="card">
        <div class="card-header">
          <h2>Heart Rate</h2>
          <span class="icon" style="color:var(--red);">❤️</span>
        </div>
        <div style="text-align:center;">
          <div class="value">
)rawliteral";

    if (smoothedHR > 40 && smoothedHR < 160) {
      html += String((int)smoothedHR);
    } else {
      html += "--";
    }

    html += R"rawliteral(
          </div>
          <span class="unit">BPM</span>
          <div class="label">Beats per minute</div>
        </div>
      </div>

      <!-- Perfusion Index -->
      <div class="card">
        <div class="card-header">
          <h2>Perfusion Index</h2>
          <span class="icon" style="color:var(--blue);">💧</span>
        </div>
        <div style="text-align:center;">
          <div class="value">)rawliteral" + String(piSmooth, 1) + R"rawliteral(</div>
          <span class="unit">%</span>
          <div class="label">Signal strength</div>
        </div>
      </div>

      <!-- HRV -->
      <div class="card" style="grid-column: 1 / -1; @media (min-width:1024px){grid-column:auto;}">
        <div class="card-header">
          <h2>HRV (RMSSD)</h2>
          <span class="icon" style="color:#a78bfa;">🧠</span>
        </div>
        <div style="text-align:center;">
          <div class="value">)rawliteral" + String(smoothedHRV, 0) + R"rawliteral(</div>
          <span class="unit">ms</span>
          <div class="label">Heart rate variability</div>
        </div>
      </div>

    </div>

    <footer>
      <p>Updated every 3 seconds • Sickle Cell Monitor</p>
      <p>Wi-Fi AP: <strong>SickleCellMonitor</strong> / sickle123</p>
    </footer>

  </div>

</body>
</html>
)rawliteral";

    server.send(200, "text/html", html);
});

  server.begin();
  Serial.println("Web server started on port 80");

  Serial.println("SCD Sickle Cell Monitor started");
}

// ==================================================
void loop()
{
  particleSensor.check();
  long redValue = particleSensor.getRed();
  long irValue = particleSensor.getIR();

  // ----- DC removal (slow) -----
  dcEstimate = 0.99 * dcEstimate + 0.01 * irValue;
  float acSignal = irValue - dcEstimate;

  // ----- Adaptive threshold -----
  threshold = 0.97 * threshold + 0.03 * fabs(acSignal);

  // ----- Peak detection with refractory -----
  bool beatDetected = false;

  if (acSignal > prevSignal) rising = true;

  if (rising && acSignal < prevSignal && prevSignal > threshold * 0.75)
  {
    unsigned long now = micros();
    unsigned long interval_us = now - lastPeakTime;

    if (interval_us >= (unsigned long)MIN_RR_MS * 1000UL &&
        interval_us <= (unsigned long)MAX_RR_MS * 1000UL)
    {
      unsigned long delta_ms = interval_us / 1000UL;

      rrIntervals[rrIndex] = delta_ms;
      rrIndex = (rrIndex + 1) % RATE_SIZE;
      if (numRR < RATE_SIZE) numRR++;

      lastPeakTime = now;
      beatDetected = true;
    }
    else if (interval_us > (unsigned long)MAX_RR_MS * 1000UL)
    {
      lastPeakTime = now;
    }

    rising = false;
  }
  prevSignal = acSignal;

  // ----- Heart Rate with outlier rejection -----
  if (numRR >= 4)
  {
    long sum = 0;
    byte valid = 0;
    for (byte i = 0; i < numRR; i++)
    {
      long rr = rrIntervals[i];
      if (rr >= MIN_RR_MS && rr <= MAX_RR_MS)
      {
        sum += rr;
        valid++;
      }
    }
    if (valid >= 3)
    {
      float avgRR = sum / (float)valid;
      heartRate = 60000.0 / avgRR;
    }
    else
      heartRate = 0;
  }
  else
    heartRate = 0;

  if (heartRate > 30 && heartRate < 200)
    smoothedHR = 0.75 * smoothedHR + 0.25 * heartRate;
  else
    smoothedHR = 0;

  // ----- Motion artifact detection (sudden HR jump) -----
  if (heartRate > 40 && heartRate < 200)
  {
    if (prevHeartRate > 40 && prevHeartRate < 200 && fabs(heartRate - prevHeartRate) > 25)
    {
      motionArtifact = true;
    }
    else
    {
      motionArtifact = false;
    }
    prevHeartRate = heartRate;
  }
  else
  {
    motionArtifact = (piSmooth < 0.8);   // also flag very poor perfusion
    prevHeartRate = 0;
  }

  // ----- HRV (RMSSD) -----
  if (numRR >= 5)
  {
    float sumSq = 0;
    byte validDiff = 0;
    for (byte i = 1; i < numRR; i++)
    {
      float diff = rrIntervals[i] - rrIntervals[i - 1];
      if (fabs(diff) < 350)
      {
        sumSq += diff * diff;
        validDiff++;
      }
    }
    if (validDiff > 0)
      hrv = sqrt(sumSq / validDiff);
    else
      hrv = 0;
  }
  else
    hrv = 0;

  if (hrv > 0)
    smoothedHRV = 0.65 * smoothedHRV + 0.35 * hrv;
  else
    smoothedHRV = 0;

  // ----- Perfusion Index + SpO2 (shared rolling window) -----
  irWindow[piIndex] = irValue;
  redWindow[piIndex] = redValue;
  piIndex = (piIndex + 1) % PI_WINDOW;

  // IR stats (PI)
  float dc = 0;
  for (int i = 0; i < PI_WINDOW; i++) dc += irWindow[i];
  dc /= PI_WINDOW;

  float acSq = 0;
  for (int i = 0; i < PI_WINDOW; i++)
  {
    float diff = irWindow[i] - dc;
    acSq += diff * diff;
  }
  float acRMS = sqrt(acSq / PI_WINDOW);

  piValue = (dc > 15000) ? (acRMS / dc) * 100.0 : 0.0;
  piSmooth = 0.95 * piSmooth + 0.05 * piValue;

  // Red stats + SpO2 calculation
  float redDc = 0;
  for (int i = 0; i < PI_WINDOW; i++) redDc += redWindow[i];
  redDc /= PI_WINDOW;

  float redAcSq = 0;
  for (int i = 0; i < PI_WINDOW; i++)
  {
    float diff = redWindow[i] - redDc;
    redAcSq += diff * diff;
  }
  float redAcRMS = sqrt(redAcSq / PI_WINDOW);

  if (dc > 15000 && redDc > 8000 && acRMS > 10 && redAcRMS > 10)
  {
    float R = (redAcRMS / redDc) / (acRMS / dc);
    spo2 = -45.060 * R * R + 30.354 * R + 94.845;
    if (spo2 > 100) spo2 = 100;
    if (spo2 < 70) spo2 = 70;
  }
  else
  {
    spo2 = 0;
  }

  if (spo2 >= 70 && spo2 <= 100)
    smoothedSpO2 = 0.92 * smoothedSpO2 + 0.08 * spo2;   // heavy smoothing for stable reading
  else
    smoothedSpO2 = 0;

  // ----- OLED: CRUCIAL INFORMATION ONLY (SpO2, HR, PI, motion status) -----
  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(22, 0);
  display.println("SCD MONITOR");

  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print("SpO2:");
  if (smoothedSpO2 >= 70 && smoothedSpO2 <= 100)
    display.print((int)smoothedSpO2);
  else
    display.print("--");
  display.print("%");

  display.setCursor(0, 34);
  display.print("HR:");
  if (smoothedHR > 40 && smoothedHR < 160)
    display.print((int)smoothedHR);
  else
    display.print("--");

  display.setTextSize(1.5);
  display.setCursor(0, 55);
  display.print("PI:");
  display.print(piSmooth, 1);
  display.print("%  ");
  display.print(motionArtifact ? "MOTION" : "GOOD");

  display.display();

  // ----- Serial (readable monitor + plotter friendly, throttled) -----
  if (millis() - lastSerialPrint > 200)   // 5 Hz update – clean & readable
  {
    // Human readable for Serial Monitor
    Serial.print("SpO2:");
    Serial.print(smoothedSpO2, 1);
    Serial.print("%  HR:");
    Serial.print(smoothedHR, 1);
    Serial.print("  PI:");
    Serial.print(piSmooth, 2);
    Serial.print("%  HRV:");
    Serial.print(smoothedHRV, 0);
    Serial.print("ms  Motion:");
    Serial.println(motionArtifact ? "YES" : "NO");

    // Clean tab-separated line for Arduino Serial Plotter (HR, SpO2, PI, HRV, Motion)
    Serial.print(smoothedHR, 1);
    Serial.print("\t");
    Serial.print(smoothedSpO2, 1);
    Serial.print("\t");
    Serial.print(piSmooth, 2);
    Serial.print("\t");
    Serial.print(smoothedHRV, 0);
    Serial.print("\t");
    Serial.println(motionArtifact ? "100" : "0");

    lastSerialPrint = millis();
  }

  // Web server
  server.handleClient();

  delay(10);        // matches 100 Hz sampling rate
}