
# PPG-Based_Analysis_System_for_Sickle_Cell_Monitoring
is an embedded IoT prototype designed to analyze pulse wave characteristics using photoplethysmography (PPG) for studying physiological patterns associated with Sickle Cell Disease. 

## 🎯 Objective
To create an affordable, accessible physiological monitoring prototype that can support research and early-risk indication studies in Sickle Cell Disease.
⚠️ This project is for research and educational purposes only. It is not a medical diagnostic device.

The system uses the ESP32-C6 Mini (WiFi 6 enabled) and MAX30102 pulse oximetry sensor to measure heart rate (HR), heart rate variability (HRV), perfusion index (PI), and infrared signal characteristics.

### Data is processed in real time and visualized via:
- 📟 0.96" OLED Display
- 🌐 Built-in WiFi Web Dashboard
- 📊 Live trend monitoring

The device is powered by a 4.2V Li-ion battery with integrated charging module, making it fully portable.
Data is displayed locally and remotely via a responsive web interface.

 ## 🚀 Features
- Real-time: Heart Rate (HR), Heart Rate Variability (HRV),Perfusion Index (PI), 
- Signal stability & baseline drift
- Infrared (IR) signal analysis
- Risk trend detection logic
- Battery powered portable design
Low-cost implementation

The device measures:

- ❤️ **Heart Rate (HR)**
- 🫁 **Blood Oxygen Saturation (SpO₂)**
- 💧 **Perfusion Index (PI)**
- 🧠 **Heart Rate Variability (HRV)**

# 📌 Project Goal

Sickle Cell Disease patients often experience:

- Reduced oxygen transport
- Blood flow irregularities
- Cardiovascular stress

The goal of this project is to develop a **low-cost portable physiological monitor** capable of:

- Continuous **oxygen saturation monitoring**
- Detecting **circulatory weakness**
- Observing **autonomic nervous system response (HRV)**
- Providing **wireless real-time monitoring**

This system helps in **early detection of hypoxia and circulatory stress**, which are critical during **Sickle Cell crises**.

---

# 🧠 System Architecture
```
Finger
│
▼
MAX30105 Optical Sensor
│
▼
Signal Processing (ESP32)
│
├── Heart Rate Detection
├── HRV Calculation
├── Perfusion Index
├── SpO₂ Estimation
│
▼
Data Output
├── OLED Display
└── WiFi Web Dashboard

```

---

# 🔬 Hardware Components

| Component | Purpose |
|----------|--------|
| ESP32 | Microcontroller + WiFi |
| MAX30105 | Optical pulse oximeter sensor |
| SSD1306 OLED | Local display |
| Finger Probe | Detects blood flow |
| Power Source | Battery or USB |

---

# ⚙️ How the System Works

The system uses **Photoplethysmography (PPG)**.

The **MAX30105 sensor emits Red and Infrared light** into the fingertip.

Blood absorbs light differently depending on:

- Oxygen saturation
- Blood volume changes

The reflected light is captured and processed to compute physiological parameters.

---

# 🫀 Heart Rate Detection

The heart pumps blood periodically, producing **pulsatile blood volume changes**.

This creates peaks in the **infrared PPG signal**.

### Peak Detection

The algorithm detects peaks using:

- Adaptive threshold
- Rising edge detection

if (rising && signal drops && peak > threshold)
detect heartbeat

### RR Interval

The time between two heartbeats:
RR = t(n) - t(n-1)

### Heart Rate
HR = 60000 / RR

Where:

- **RR** = interval in milliseconds
- **HR** = beats per minute

---

# 🧠 Heart Rate Variability (HRV)

HRV measures **variation between heartbeats** and reflects **autonomic nervous system activity**.

This system calculates **RMSSD (Root Mean Square of Successive Differences)**.

### RMSSD Formula
RMSSD = sqrt( (1/N) * Σ (RR_i - RR_(i-1))² )

Higher HRV generally indicates:

- Healthy cardiovascular function
- Good autonomic balance

Lower HRV may indicate:

- Stress
- Cardiovascular strain

---

# 💧 Perfusion Index (PI)

Perfusion Index measures **blood flow strength at the sensor site**.

It compares the pulsatile (AC) component of blood flow to the non-pulsatile (DC) component.

### Formula
PI = (AC / DC) × 100

Where:

- **AC** = pulsatile component
- **DC** = constant blood absorption

AC is computed using **RMS of the signal**.

AC_RMS = sqrt( (1/N) * Σ(x_i - μ)² )
Then:
PI = (AC_RMS / DC) × 100

Low PI may indicate:

- Weak circulation
- Vasoconstriction

---

# 🫁 Oxygen Saturation (SpO₂)

SpO₂ is calculated using the **ratio-of-ratios method**.

Two wavelengths are used:

- **Red (660 nm)**
- **Infrared (940 nm)**

### Ratio Calculation
R = (AC_red / DC_red) / (AC_IR / DC_IR)

### Empirical SpO₂ Model
SpO2 = -45.060R² + 30.354R + 94.845

The result is constrained between:
70% ≤ SpO₂ ≤ 100%

# 🖥 OLED Display

The OLED shows:
SCD MONITOR

SpO2 98%
HR 72

PI:2.3% OK

If no finger is detected:
PLACE
FINGER


---

# 🚨 Motion Artifact Detection

Movement can distort the optical signal.

Motion is detected when:
|HR_new − HR_previous| > 25 BPM

If detected:
motionArtifact = true

The dashboard then shows:
MOTION ARTIFACT DETECTED


---

# 📊 Physiological Signal Concept


```markdown
## Photoplethysmography (PPG) Signal

Blood Volume
   ▲
   │        /\        /\        /\
   │       /  \      /  \      /  \
   │______/    \____/    \____/    \____ Time

        ↑        ↑        ↑
      Heartbeat Heartbeat Heartbeat
```
The peaks correspond to cardiac cycles, allowing calculation of:
- Heart Rate
- HRV
- Perfusion Index
- SpO₂

---

# 🧮 Signal Processing Techniques

| Method | Purpose |
|------|------|
| DC Removal | Remove constant light absorption |
| RMS Calculation | Determine pulsatile amplitude |
| Adaptive Threshold | Reliable peak detection |
| Moving Average | Signal smoothing |
| Window Processing | Stable SpO₂ estimation |

---



# 📊 Features

✔ Real-time SpO₂ monitoring  
✔ Heart rate detection  
✔ Heart rate variability calculation  
✔ Perfusion index measurement  
✔ Motion artifact detection  
✔ OLED display output  
✔ WiFi-based monitoring dashboard  
✔ Portable IoT healthcare device

---

# 🔬 Potential Applications

- Sickle Cell patient monitoring
- Portable pulse oximeter
- Cardiovascular research
- Remote health monitoring
- Low-cost medical diagnostics

---

# 🚀 Future Improvements

- Cloud data logging
- Mobile app integration
- AI-based crisis prediction
- Continuous long-term monitoring
- Multi-patient dashboard

---

# 📜 License

This project is open-source and intended for **educational and research purposes**.
