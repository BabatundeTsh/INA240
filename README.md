INA240 Arduino Library
https://img.shields.io/badge/License-MIT-yellow.svg
https://img.shields.io/badge/Arduino-Compatible-00979D?logo=arduino&logoColor=white
https://img.shields.io/badge/PlatformIO-Ready-orange?logo=platformio&logoColor=white
https://img.shields.io/badge/Dynamic%20Memory-None-brightgreen

A compact, dependency-free Arduino library for TI's INA240 current-sense amplifier. Supports DC (unidirectional and bidirectional), AC RMS, and AC frequency measurement, with both blocking and non-blocking read paths and automatic ADC resolution configuration.

Table of Contents
Features

Hardware Requirements

Wiring

Installation

Quick Start

Configuration Reference

Choosing a Shunt Resistor

API Reference

Examples

AC Measurement Guide

Resolution, Accuracy, and Noise

Troubleshooting

Design Notes

License

Features
Feature	Details
DC current	Signed or clamped, blocking or non-blocking
Unidirectional mode	REF1/REF2 = GND — measures positive current only
Bidirectional mode	REF1/REF2 = mid-supply — signed current, ± range
AC RMS	True RMS of the AC component
AC amplitude	Half peak-to-peak of the AC component
AC frequency	Zero-crossing with hysteresis, period averaging
Auto ADC setup	beginDefault() sets resolution on ARM/RP2040/ESP32 automatically
No dynamic memory	Fixed-size state, no heap, no String
No delay() in non-blocking path	One analogRead() per update()
All four gain variants	A1 (20), A2 (50), A3 (100), A4 (200)
Any ADC resolution	10-bit AVR through 16-bit external ADC
Hardware Requirements
Required
An INA240 current-sense amplifier (any variant: A1, A2, A3, A4)

A shunt resistor (see Choosing a Shunt Resistor)

An Arduino-compatible MCU with at least one analog input

Optional but recommended
A 1.65 V reference for bidirectional mode (buffered divider, or a small LDO/ref IC)

A 3.3 V AREF source if using a 5 V board with a 3.3 V INA240

Kelvin (4-wire) shunt connections — essential above ~10 A

Decoupling capacitors on VS (100 nF + 1 µF) near the INA240

Supported boards (tested or known-compatible)
Family	ADC bits	Notes
Arduino Uno / Nano / Mega	10	Requires analogReference(EXTERNAL) if Vref ≠ 5 V
Arduino Due / Zero / MKR	12	beginDefault() sets resolution
Adafruit Metro M4 / Feather M4	12	ARM SAMD51
Raspberry Pi Pico / RP2040	12	Earle Philhower core
STM32 (Blue Pill, Black Pill, Nucleo)	12	STM32duino core
ESP32 / ESP32-S3	12	analogReadResolution(12) applied
Teensy 3.x / 4.x	10–16	Override INA240_ADC_RESOLUTION_SETTABLE before include
Wiring
Pinout reference
INA240 pin	Function	Connect to
VS	Supply	3.3 V or 5 V (2.7–5.5 V range)
GND	Ground	MCU GND
IN+	Shunt high side	Load-side of shunt
IN−	Shunt low side	Supply-side of shunt
OUT	Analog output	MCU analog pin (e.g. A0)
REF1	Reference 1	GND (unidirectional) or mid-supply (bidirectional)
REF2	Reference 2	Same as REF1
Unidirectional DC (REF1 = REF2 = GND)
text
        +V_load
           │
          ┌┴┐
          │ │  Shunt R
          └┬┘
           │
   IN+ ────┤
           │
  INA240   │  OUT ──► A0
           │
   IN− ────┤
           │
        +V_supply

  REF1 ──► GND
  REF2 ──► GND
  VS   ──► 3.3V
  GND  ──► GND
Bidirectional DC (REF1 = REF2 = Vcc/2 ≈ 1.65 V)
Same as above, but replace both REF pin connections with a buffered 1.65 V reference. A simple resistor divider works for bench tests; use a buffer op-amp or a precision reference for production.

text
  3.3V ──[10k]──┬──[10k]── GND
                │
              REF1, REF2
                │
              [100nF] to GND
[!IMPORTANT]
Bidirectional mode requires the reference to be stable. Noise on REF translates directly into current-measurement noise.

Installation
Arduino IDE (Library Manager method)
Copy the entire INA240/ folder into:

Windows: C:\Users\<you>\Documents\Arduino\libraries\INA240\

macOS: ~/Documents/Arduino/libraries/INA240/

Linux: ~/Arduino/libraries/INA240/

Restart the Arduino IDE (libraries are scanned at startup only).

Verify: Sketch → Include Library → INA240 should appear.

Manual / PlatformIO
Arduino IDE: Download the repo as a ZIP → Sketch → Include Library → Add .ZIP Library…

PlatformIO: Put INA240/ inside your project's lib/ folder, or add it as a git dependency in platformio.ini.

Expected folder layout
text
INA240/
├── library.properties
├── README.md
├── src/
│   ├── INA240.h
│   └── INA240.cpp
└── examples/
    ├── 01_UniDC_Blocking/
    ├── 02_UniDC_NonBlocking/
    ├── 03_BiDC_Blocking/
    ├── 04_BiDC_NonBlocking/
    ├── 05_AC_RMS/
    └── 06_AC_Frequency/
Quick Start
The smallest possible working sketch — bidirectional DC, blocking reads:

cpp
#include <INA240.h>

INA240 ina;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) {}

    // One call: sets ADC resolution and configures the sensor.
    if (!ina.beginDefault(A0, 0.0001f, INA240::GAIN_A3, 3.3f,
                          INA240::Mode::Bidirectional)) {
        Serial.println(F("beginDefault failed"));
        while (1) {}
    }

    // Calibrate with 0 A flowing.
    delay(500);
    ina.calibrate(200);
}

void loop() {
    float amps = ina.readAmps(16);   // signed
    Serial.print(amps, 2);
    Serial.println(F(" A"));
    delay(500);
}
For unidirectional DC, replace Mode::Bidirectional with Mode::Unidirectional, wire REF pins to GND, and use readAmpsClamped() instead of readAmps().

Configuration Reference
INA240::Config
Field	Type	Description
pin	uint8_t	Analog pin connected to INA240 OUT
shuntOhms	float	Shunt resistance in ohms (0.0001 = 0.1 mΩ)
gain	float	INA240 gain: GAIN_A1=20, GAIN_A2=50, GAIN_A3=100, GAIN_A4=200
vref	float	ADC reference voltage (3.3 or 5.0, or external AREF)
adcMax	uint16_t	ADC full-scale code (1023, 4095, 65535)
mode	Mode	Unidirectional or Bidirectional
INA240::ACConfig
Field	Type	Description
hysteresisA	float	Half of minimum peak-to-peak for crossing detection
minFreqHz	float	Lower frequency bound (periods outside are rejected)
maxFreqHz	float	Upper frequency bound
avgPeriods	uint8_t	Periods to average, 1..16
autoZero	bool	Track DC mean and remove it (required if load has bias)
dcTauSec	float	DC tracking time constant (only if autoZero)
feedFromUpdate	bool	true = update() feeds AC; false = call feedACSample()
Platform macros
Override before #include <INA240.h>:

cpp
#define INA240_DEFAULT_ADC_BITS 16        // For Teensy 4.x 16-bit ADC
#define INA240_ADC_RESOLUTION_SETTABLE 1  // If your core supports analogReadResolution
#include <INA240.h>
Choosing a Shunt Resistor
Formula
For a unidirectional (REF = GND) setup:

R
shunt
=
V
ref
−
V
headroom
Gain
×
I
max
⁡
R 
shunt
​
 = 
Gain×I 
max
​
 
V 
ref
​
 −V 
headroom
​
 
​
 
For a bidirectional setup with mid-supply REF:

R
shunt
=
V
ref
/
2
−
V
headroom
Gain
×
I
max
⁡
R 
shunt
​
 = 
Gain×I 
max
​
 
V 
ref
​
 /2−V 
headroom
​
 
​
 
Use V_headroom ≈ 0.2 V to stay clear of the INA240's output rails.

Common configurations
Gain	I_max	V_ref	Mode	R_shunt	P_shunt at I_max
100 (A3)	10 A	3.3 V	Bidi	1.45 mΩ	0.15 W
100 (A3)	120 A	3.3 V	Bidi	0.1 mΩ	1.44 W
100 (A3)	20 A	3.3 V	Uni	1.55 mΩ	0.62 W
50 (A2)	50 A	3.3 V	Bidi	0.58 mΩ	1.45 W
20 (A1)	5 A	5.0 V	Uni	24 mΩ	0.60 W
Shunt power dissipation
P
=
I
max
⁡
2
×
R
shunt
P=I 
max
2
​
 ×R 
shunt
​
 
[!TIP]
Always use a shunt rated for at least 2× the calculated power, and use a low-TCR type (≤ 50 ppm/°C) for stable readings. For high currents (> 20 A), use Kelvin/four-wire connections — otherwise trace resistance will dominate the reading.

API Reference
Configuration
Method	Returns	Description
begin(Config)	bool	Configure with struct. Returns false on invalid args.
begin(pin, R, gain, vref, adcMax, Mode)	bool	Configure with individual args.
begin(pin, R, gain, vref, adcMax, bool)	bool	Legacy overload (true = bidirectional).
beginDefault(pin, R, gain, vref=3.3, Mode=Bidi)	bool	Recommended. Auto-sets ADC resolution + calls begin().
configureADC(bits = DEFAULT_ADC_BITS)	void	Calls analogReadResolution(bits) on supported platforms.
isReady()	bool	True after successful begin().
config()	const Config&	Returns the active configuration.
mode()	Mode	Returns current mode.
Offset and calibration
Method	Returns	Description
calibrate(samples = 200)	bool	Measures zero-current offset. Must be called with no current flowing.
setOffsetCounts(counts)	bool	Restore offset from EEPROM/flash. Rejects out-of-range values.
offsetCounts()	int32_t	Current offset in ADC counts.
Scaling constants
Method	Returns	Description
ampsPerCount()	float	Amps per ADC LSB.
voltsPerCount()	float	Volts per ADC LSB.
maxCurrent()	float	Full-scale magnitude (positive, or ± for bidirectional).
ampsFromCounts(c)	float	Pure conversion.
voltsFromCounts(c)	float	Pure conversion.
Blocking reads
Method	Returns	Description
readRawCounts(samples = 16)	int32_t	Averaged raw ADC counts.
readAmps(samples = 16)	float	Signed current in amps.
readAmpsSigned(samples = 16)	float	Alias for readAmps().
readAmpsClamped(samples = 16)	float	Clamped to ≥ 0 in unidirectional mode.
Cost: Each samples iteration blocks for ~100 µs on AVR. readAmps(16) ≈ 1.6 ms.

Non-blocking sampler
Method	Returns	Description
startMeasurement(samples = 16)	void	Arm/restart the sampler. Safe to call anytime.
update()	bool	One ADC read. Returns true on the tick the window completes.
hasNewReading()	bool	One-shot flag; clears on call.
hasReading()	bool	true after the first window completes (stays true).
getCurrent()	float	Latest signed amps. NAN before first reading.
getCurrentClamped()	float	Latest clamped amps. NAN before first reading.
Cost: Each update() blocks ~100 µs (one analogRead()).

AC measurement
Method	Returns	Description
enableAC(ACConfig)	bool	Configure and enable AC analysis.
disableAC()	void	Disable; last stats remain readable.
acEnabled()	bool	AC analysis active?
resetAC()	void	Clear lock, periods, stats, DC tracking (keeps config).
resetACStats()	void	Clear amplitude/RMS only (keeps lock).
acLocked()	bool	Frequency lock achieved?
acActive()	bool	Signal currently present?
hasNewACLock()	bool	One-shot lock event.
getFrequencyHz()	float	Frequency in Hz. NAN if not locked.
getPeriodUs()	float	Averaged period in µs. NAN if not locked.
getACAmplitudeA()	float	Half peak-to-peak of AC component.
getACPeakA()	float	Alias for getACAmplitudeA().
getRMSA()	float	True RMS of AC component.
getDCMeanA()	float	Tracked DC mean (only meaningful if autoZero = true).
getACCrossings()	uint32_t	Total zero crossings since reset.
getACPeriodCount()	uint8_t	Periods currently averaged (0..avgPeriods).
feedACSample(rawCounts)	void	Feed a raw sample when feedFromUpdate = false.
Examples
Six runnable examples ship with the library. Open them via File → Examples → INA240.

#	Sketch	Mode	Reads	Demonstrates
01	01_UniDC_Blocking	Unidirectional	Blocking	Simplest positive-current sensor
02	02_UniDC_NonBlocking	Unidirectional	Non-blocking	One ADC read per loop()
03	03_BiDC_Blocking	Bidirectional	Blocking	Signed current, simplest
04	04_BiDC_NonBlocking	Bidirectional	Non-blocking	Signed current, non-blocking
05	05_AC_RMS	Bidirectional	Non-blocking	AC amplitude and RMS
06	06_AC_Frequency	Bidirectional	Non-blocking	AC frequency lock and report
Example 05 — AC RMS in 30 lines
cpp
#include <INA240.h>
INA240 ina;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) {}

    ina.beginDefault(A0, 0.0001f, INA240::GAIN_A3, 3.3f,
                     INA240::Mode::Bidirectional);
    delay(500);
    ina.calibrate(200);

    INA240::ACConfig ac;
    ac.hysteresisA    = 0.5f;
    ac.minFreqHz      = 20.0f;
    ac.maxFreqHz      = 500.0f;
    ac.avgPeriods     = 8;
    ac.autoZero       = true;
    ac.dcTauSec       = 0.5f;
    ac.feedFromUpdate = true;
    ina.enableAC(ac);

    ina.startMeasurement(32);
}

void loop() {
    ina.update();
    static uint32_t last = 0;
    if (millis() - last >= 250) {
        last = millis();
        Serial.print(F("peak=")); Serial.print(ina.getACAmplitudeA(), 2);
        Serial.print(F("A  rms=")); Serial.print(ina.getRMSA(), 2);
        Serial.println(F("A"));
    }
}
Non-blocking pattern (any DC example)
cpp
void setup() {
    // ...configure and calibrate...
    ina.startMeasurement(16);      // 16 reads per result window
}

void loop() {
    ina.update();                  // one analogRead() — always called
    if (ina.hasNewReading()) {     // true once per window
        float amps = ina.getCurrent();       // or getCurrentClamped()
        // ...use amps...
    }
    // Other work continues here — PWM, timers, etc.
}
AC Measurement Guide
When to use AC mode
Use AC mode when the current is a periodic waveform (mains sine, motor PWM, inverter output, transformer secondary). The library:

Tracks the DC mean with a time-based EMA (if autoZero = true).

Subtracts the mean to isolate the AC component.

Detects rising zero crossings with hysteresis.

Times the period between crossings, averages avgPeriods of them.

Accumulates min/max/RMS of the AC component.

Required hardware
Bidirectional mode is required. Unidirectional clips the negative half-cycle at the ADC's 0 V rail and produces wrong results.

REF pins at mid-supply (1.65 V for 3.3 V supply). Use a stable reference; noise on REF becomes apparent current noise.

Choosing hysteresisA
Set it to about 25–50 % of the expected peak amplitude. Too small → false crossings from noise. Too large → misses real crossings.

Signal peak	Recommended hysteresis
1 A	0.25–0.5 A
10 A	2–5 A
50 A	10–20 A
Choosing minFreqHz / maxFreqHz
Set the band tight around the expected frequency — the state machine rejects periods outside this band, which prevents false locks on harmonics or noise.

Signal	minFreqHz	maxFreqHz
50 Hz mains	45	55
60 Hz mains	55	65
Motor inverter	20	200
Small BLDC (high RPM)	200	2000
Choosing avgPeriods
More periods = smoother frequency but slower lock. Rules of thumb:

avgPeriods	Lock time at 50 Hz	Jitter at 50 Hz
1	20 ms	±0.5 Hz
4	80 ms	±0.1 Hz
8	160 ms	±0.05 Hz
16	320 ms	±0.02 Hz
When autoZero is required
Enable autoZero whenever the load carries a DC bias — for example, a half-bridge output with 50 % duty, or a transformer secondary with a DC offset. Without autoZero:

Crossings may never reach the low threshold → acLocked() never becomes true.

RMS will be biased by the DC component (not true RMS of the AC).

With autoZero, the library tracks the DC mean over dcTauSec and subtracts it. Set dcTauSec to at least 5× the signal period — for 50 Hz, use 0.1 s or more; 0.5 s is safe.

Driving the AC state machine externally
If your board has a dedicated fast ADC (e.g., ADS1115 at 860 SPS, or a timer-triggered sample loop), set feedFromUpdate = false and call:

cpp
ina.feedACSample(rawCountsFromYourAdc);   // int32_t, one sample per call
update() still works normally for the DC path — it just won't feed the AC state machine.

Resolution, Accuracy, and Noise
ADC LSB size vs current resolution
For a shunt of R and gain G, one ADC count is:

Δ
I
=
V
ref
2
bits
−
1
⋅
1
R
shunt
×
Gain
ΔI= 
2 
bits
 −1
V 
ref
​
 
​
 ⋅ 
R 
shunt
​
 ×Gain
1
​
 
Examples with R = 0.1 mΩ, G = 100, V_ref = 3.3 V:

ADC bits	ΔI per LSB
10	322 mA
12	81 mA
14	20 mA
16	5 mA
[!NOTE]
10-bit AVR boards cannot resolve currents below ~0.3 A with this shunt. For accurate low-current readings, use a 12-bit or external 16-bit ADC (ADS1115, ADS1118, MCP3421).

Noise reduction
Average more samples. Each readAmps(n) and update() window averages internally.

Slow down the sampler. Longer windows = better noise rejection.

Add a 100 nF capacitor from INA240 OUT to GND (matching your bandwidth needs).

Star-ground the shunt, INA240 GND, and ADC GND at a single point.

Keep REF stable in bidirectional mode.

Empirical noise floor
With a 12-bit ADC and 32-sample averaging, expect roughly:

Condition	Noise (peak-to-peak)
Bench supply, shielded leads	~50 mA
Bench supply, long unshielded leads	~200 mA
Motor drive nearby	~500 mA – 2 A
Troubleshooting
Symptom	Likely cause	Fix
beginDefault() returns false	shuntOhms, gain, or vref ≤ 0, or adcMax = 0	Verify all four arguments are positive
offsetCounts() far from mid-scale in bidirectional mode	REF pins not at 1.65 V	Check the reference divider; add a buffer
offsetCounts() far from 0 in unidirectional mode	REF pins not at GND, or INA240 offset (Vos)	Ground REF pins; recalibrate
readAmps() reads ~2× expected	Wrong gain variant	Check the A1/A2/A3/A4 suffix on the part
readAmps() reads ~10× expected	Wrong shunt value (e.g., 0.01 vs 0.001)	Verify the shunt's marking
getCurrent() returns NAN	First window not yet complete	Call update() samplesTarget times, or check hasReading()
acLocked() never becomes true	autoZero = false with DC bias, or hysteresisA too large	Enable autoZero or lower hysteresisA
Frequency reads ~half or ~2× expected	Missing crossings (hysteresis too large) or noise crossings (too small)	Adjust hysteresisA; verify signal peak-to-peak
Frequency jitters by several Hz	avgPeriods = 1	Raise avgPeriods to 4–8
Current spikes with PWM load	Sampling hits PWM transitions	Sample synchronously (see below)
All readings are ~0	INA240 OUT not connected, or wrong pin in beginDefault()	Check wiring and pin
Readings saturate near maxCurrent()	Shunt too large for the current range	Reduce shunt, or accept saturation
Sampling with PWM-driven loads
The INA240 output follows the PWM waveform. analogRead() samples at an arbitrary point, so readings will be noisy. Options:

Enable AC mode — autoZero tracks the mean, and RMS reflects the true AC content.

Synchronize sampling to PWM — trigger update() from a PWM-synced interrupt.

Add an RC low-pass filter on OUT — 1 kΩ + 100 nF gives ~1.6 kHz cutoff (good for motor frequencies). The filter shifts the frequency response — compensate if it matters.

Verifying your installation
After installing, open File → Examples → INA240 → 01_UniDC_Blocking. If it doesn't appear in the menu:

Confirm the library folder is named exactly INA240.

Confirm src/INA240.h, src/INA240.cpp, and library.properties exist.

Restart the IDE (libraries are scanned only at startup).

Design Notes
Architecture
No dynamic allocation. All state is a fixed struct per INA240 object (~250 bytes total).

No exceptions. All errors return bool or NAN.

No String in the library. Sketches use F() macros for flash strings.

No platform detection outside beginDefault(). Explicit begin() is platform-agnostic.

Threading and interrupts
[!WARNING]
The library is not ISR-safe. All methods use micros(), analogRead(), and float state. Call them from loop() (or a low-priority thread on RTOS platforms).

If you call feedACSample() from an ISR on ARM boards, verify that micros() is safe in interrupt context on your specific core (it is on SAMD, RP2040, and STM32).

Memory footprint
Component	Size
INA240 object (AVR)	~250 bytes
INA240 object (ARM)	~250 bytes
Code size (AVR)	~6 KB
Code size (ARM)	~12 KB
Float vs double
The library uses float (32-bit) everywhere except ampsSquareSum in the AC state machine, which uses double (64-bit on ARM, 32-bit on AVR). This avoids RMS drift on long-running sessions on ARM while staying compact on AVR.

License
MIT License.

text
Copyright (c) 2026 Babatunde Tsh

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
Questions, bugs, or feature requests? Open an issue. Contributions welcome — especially test reports from boards not listed in the Supported boards table.

