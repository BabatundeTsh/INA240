
# INA240 Arduino Library 

[![Version](https://img.shields.io/badge/version-1.0.0-blue.svg)](https://github.com/your-username/INA240)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Author](https://img.shields.io/badge/author-Babatunde%20Tsh-purple.svg)](https://github.com/your-username)
[![Arduino](https://img.shields.io/badge/Arduino-MEGA%20%7C%20ESP32%20%7C%20STM32%20%7C%20RP2040-teal.svg)](https://www.arduino.cc)
[![Examples](https://img.shields.io/badge/examples-6-brightgreen.svg)](#-examples)

</div>

A compact, dependency-free Arduino library for Texas Instruments'
**INA240 current-sense amplifier**. Measure DC current in unidirectional
or bidirectional configurations, as well as AC RMS current and
frequency. The library provides both blocking and non-blocking read
paths, with automatic ADC-resolution configuration on supported
platforms.

## Table of Contents

-   [Features](#features)
-   [Hardware Requirements](#hardware-requirements)
-   [Supported Boards](#supported-boards)
-   [Wiring](#wiring)
-   [Installation](#installation)
-   [Quick Start](#quick-start)
-   [Configuration Reference](#configuration-reference)
-   [Choosing a Shunt Resistor](#choosing-a-shunt-resistor)
-   [API Reference](#api-reference)
-   [Examples](#examples)
-   [AC Measurement Guide](#ac-measurement-guide)
-   [Resolution, Accuracy, and Noise](#resolution-accuracy-and-noise)
-   [Troubleshooting](#troubleshooting)
-   [Design Notes](#design-notes)
-   [License](#license)

------------------------------------------------------------------------

## Features 

  -----------------------------------------------------------------------
  Feature                             Details
  ----------------------------------- -----------------------------------
  DC current                          Signed or clamped readings;
                                      blocking or non-blocking

  Unidirectional mode                 REF1/REF2 = GND; measures positive
                                      current only

  Bidirectional mode                  REF1/REF2 = mid-supply; signed
                                      current over a ± range

  AC RMS                              True RMS of the AC component

  AC amplitude                        Half peak-to-peak amplitude of the
                                      AC component

  AC frequency                        Zero-crossing detection with
                                      hysteresis and period averaging

  Automatic ADC setup                 `beginDefault()` configures ADC
                                      resolution on supported ARM, RP2040
                                      and ESP32 platforms

  No dynamic memory                   Fixed-size state; no heap
                                      allocation and no `String`

  Non-blocking sampling               No `delay()` in the non-blocking
                                      path; one `analogRead()` per
                                      `update()`

  All INA240 gain variants            A1 (20 V/V), A2 (50 V/V), A3 (100
                                      V/V), A4 (200 V/V)

  Flexible ADC resolution             Supports 10-bit AVR ADCs through
                                      16-bit external ADC configurations
  -----------------------------------------------------------------------

## Hardware Requirements

### Required

-   An INA240 current-sense amplifier (A1, A2, A3 or A4 variant).
-   A shunt resistor (see [Choosing a Shunt
    Resistor](#choosing-a-shunt-resistor)).
-   An Arduino-compatible microcontroller with at least one analog
    input.

### Optional but recommended

-   A stable 1.65 V reference for bidirectional operation (buffered
    divider or a small LDO/reference IC).
-   A 3.3 V AREF source when using a 5 V board with a 3.3 V INA240.
-   Kelvin (4-wire) shunt connections, especially above approximately 10
    A.
-   100 nF + 1 µF decoupling capacitors close to the INA240 VS pin.

## Supported Boards

The following boards are tested or known to be compatible:

  -------------------------------------------------------------------------------------
  Board / Family                      ADC Resolution Notes
  --------------------- ---------------------------- ----------------------------------
  Arduino Uno / Nano /                        10-bit Use `analogReference(EXTERNAL)` if
  Mega                                               Vref is not 5 V

  Arduino Due / Zero /                        12-bit `beginDefault()` sets the
  MKR                                                resolution

  Adafruit Metro M4 /                         12-bit ARM SAMD51
  Feather M4                                         

  Raspberry Pi Pico /                         12-bit Earle Philhower core
  RP2040                                             

  STM32 (Blue Pill,                           12-bit STM32duino core
  Black Pill, Nucleo)                                

  ESP32 / ESP32-S3                            12-bit `analogReadResolution(12)` is
                                                     applied

  Teensy 3.x / 4.x                        10--16-bit Override
                                                     `INA240_ADC_RESOLUTION_SETTABLE`
                                                     before including the library
  -------------------------------------------------------------------------------------

------------------------------------------------------------------------

## Wiring

### INA240 pinout

  -----------------------------------------------------------------------
  INA240 Pin              Function                Connection
  ----------------------- ----------------------- -----------------------
  VS                      Supply                  3.3 V or 5 V (operating
                                                  range: 2.7--5.5 V)

  GND                     Ground                  MCU GND

  IN+                     Shunt input, positive   Load-side of shunt

  IN−                     Shunt input, negative   Supply-side of shunt

  OUT                     Analog output           MCU analog input (for
                                                  example, A0)

  REF1                    Reference 1             GND (unidirectional) or
                                                  mid-supply
                                                  (bidirectional)

  REF2                    Reference 2             Same connection as REF1
  -----------------------------------------------------------------------

### Unidirectional DC

For unidirectional measurement, connect both REF pins to GND.

``` text
        +V_load
           |
          ┌┴┐
          │ │  Shunt R
          └┬┘
           |
   IN+ ────┤
           |
  INA240   │  OUT ──► A0
           |
   IN− ────┤
           |
        +V_supply

  REF1 ──► GND
  REF2 ──► GND
  VS   ──► 3.3V
  GND  ──► GND
```

### Bidirectional DC

For bidirectional measurement, connect REF1 and REF2 to a stable
mid-supply reference (approximately 1.65 V when VS is 3.3 V).

A simple resistor divider is suitable for bench testing. For production
designs, use a buffered divider or precision reference.

``` text
  3.3V ──[10k]──┬──[10k]── GND
                |
              REF1, REF2
                |
              [100nF] to GND
```

> **Important:** Bidirectional mode requires a stable reference. Noise
> on REF translates directly into current-measurement noise.

------------------------------------------------------------------------

## Installation

### Arduino IDE

1.  Copy the complete `INA240/` library folder into your Arduino
    libraries directory.

2.  Use the appropriate location for your operating system:

    **Windows**

    ``` text
    C:\Users\<you>\Documents\Arduino\libraries\INA240\
    ```

    **macOS**

    ``` text
    ~/Documents/Arduino/libraries/INA240/
    ```

    **Linux**

    ``` text
    ~/Arduino/libraries/INA240/
    ```

3.  Restart the Arduino IDE. Libraries are scanned when the IDE starts.

4.  Verify the installation under **Sketch → Include Library → INA240**.

### ZIP installation

Download the repository as a ZIP file, then select:

**Sketch → Include Library → Add .ZIP Library...**

### PlatformIO

Place the `INA240/` folder inside your project's `lib/` directory, or
add the repository as a Git dependency in `platformio.ini`.

### Expected folder structure

``` text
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
```

------------------------------------------------------------------------

## Quick Start

The following sketch demonstrates **bidirectional DC current
measurement** using blocking reads.

``` cpp
#include <INA240.h>

INA240 ina;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) {}

    // Configure the sensor and ADC resolution.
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
    float amps = ina.readAmps(16);   // Signed current
    Serial.print(amps, 2);
    Serial.println(F(" A"));
    delay(500);
}
```

### Unidirectional measurement

To use unidirectional mode:

1.  Replace `INA240::Mode::Bidirectional` with
    `INA240::Mode::Unidirectional`.
2.  Connect REF1 and REF2 to GND.
3.  Use `readAmpsClamped()` when you want readings clamped to zero or
    above.

------------------------------------------------------------------------

## Configuration Reference

### `INA240::Config`

  -----------------------------------------------------------------------
  Field                   Type                    Description
  ----------------------- ----------------------- -----------------------
  `pin`                   `uint8_t`               Analog pin connected to
                                                  INA240 OUT

  `shuntOhms`             `float`                 Shunt resistance in
                                                  ohms (for example,
                                                  `0.0001` = 0.1 mΩ)

  `gain`                  `float`                 INA240 gain:
                                                  `GAIN_A1=20`,
                                                  `GAIN_A2=50`,
                                                  `GAIN_A3=100`,
                                                  `GAIN_A4=200`

  `vref`                  `float`                 ADC reference voltage
                                                  (3.3 V, 5.0 V or
                                                  external AREF)

  `adcMax`                `uint16_t`              ADC full-scale code
                                                  (1023, 4095 or 65535)

  `mode`                  `Mode`                  `Unidirectional` or
                                                  `Bidirectional`
  -----------------------------------------------------------------------

### `INA240::ACConfig`

  -----------------------------------------------------------------------
  Field                   Type                    Description
  ----------------------- ----------------------- -----------------------
  `hysteresisA`           `float`                 Half of the minimum
                                                  peak-to-peak current
                                                  used for crossing
                                                  detection

  `minFreqHz`             `float`                 Lower frequency bound;
                                                  periods outside this
                                                  range are rejected

  `maxFreqHz`             `float`                 Upper frequency bound

  `avgPeriods`            `uint8_t`               Number of periods to
                                                  average (1--16)

  `autoZero`              `bool`                  Track and remove the DC
                                                  mean; required when the
                                                  load has DC bias

  `dcTauSec`              `float`                 DC-tracking time
                                                  constant, used when
                                                  `autoZero` is enabled

  `feedFromUpdate`        `bool`                  `true`: `update()`
                                                  feeds AC analysis;
                                                  `false`: call
                                                  `feedACSample()`
  -----------------------------------------------------------------------

### Platform macros

Define platform overrides **before** including `INA240.h`:

``` cpp
#define INA240_DEFAULT_ADC_BITS 16
#define INA240_ADC_RESOLUTION_SETTABLE 1
#include <INA240.h>
```

Use `INA240_DEFAULT_ADC_BITS` to select the default ADC resolution
(16-bit in this example). Set `INA240_ADC_RESOLUTION_SETTABLE` when the
selected core supports `analogReadResolution()`.

------------------------------------------------------------------------

## Choosing a Shunt Resistor

The shunt resistor determines the voltage developed for a given current.
Choose it so the INA240 output remains within the usable ADC range.

### Unidirectional configuration

For REF = GND:

\[ R\_{`\text{shunt}`{=tex}} =
`\frac{V_{\text{ref}} - V_{\text{headroom}}}`{=tex} {`\text{Gain}`{=tex}
`\times `{=tex}I\_{`\text{max}`{=tex}}} \]

### Bidirectional configuration

For a mid-supply REF:

\[ R\_{`\text{shunt}`{=tex}} =
`\frac{V_{\text{ref}}/2 - V_{\text{headroom}}}`{=tex}
{`\text{Gain}`{=tex} `\times `{=tex}I\_{`\text{max}`{=tex}}} \]

Use approximately:

\[ V\_{`\text{headroom}`{=tex}} `\approx 0.2`{=tex}`\text{ V}`{=tex} \]

This helps keep the INA240 output clear of its output rails.

### Example configurations

  ---------------------------------------------------------------------------------
          Gain      Maximum         Vref Mode                    Shunt  Shunt Power
                    Current                                 Resistance      at Imax
  ------------ ------------ ------------ ---------------- ------------ ------------
      100 (A3)         10 A        3.3 V Bidirectional         1.45 mΩ       0.15 W

      100 (A3)        120 A        3.3 V Bidirectional          0.1 mΩ       1.44 W

      100 (A3)         20 A        3.3 V Unidirectional        1.55 mΩ       0.62 W

       50 (A2)         50 A        3.3 V Bidirectional         0.58 mΩ       1.45 W

       20 (A1)          5 A        5.0 V Unidirectional          24 mΩ       0.60 W
  ---------------------------------------------------------------------------------

### Shunt power dissipation

Calculate the power dissipated by the shunt:

\[ P = I\_{`\text{max}`{=tex}}\^2
`\times `{=tex}R\_{`\text{shunt}`{=tex}} \]

> **Tip:** Select a shunt rated for at least 2× the calculated power.
> Use a low-TCR shunt (≤ 50 ppm/°C) for stable readings. For high
> currents (above 20 A), use Kelvin/four-wire connections; otherwise,
> PCB trace resistance can dominate the measurement.

------------------------------------------------------------------------

## API Reference

### Configuration

  ----------------------------------------------------------------------------------------------------------
  Method                                              Returns                 Description
  --------------------------------------------------- ----------------------- ------------------------------
  `begin(Config)`                                     `bool`                  Configure using a `Config`
                                                                              struct. Returns `false` for
                                                                              invalid arguments.

  `begin(pin, R, gain, vref, adcMax, Mode)`           `bool`                  Configure using individual
                                                                              arguments.

  `begin(pin, R, gain, vref, adcMax, bool)`           `bool`                  Legacy overload (`true` =
                                                                              bidirectional).

  `beginDefault(pin, R, gain, vref=3.3, Mode=Bidi)`   `bool`                  Recommended setup; configures
                                                                              ADC resolution and calls
                                                                              `begin()`.

  `configureADC(bits=DEFAULT_ADC_BITS)`               `void`                  Calls
                                                                              `analogReadResolution(bits)`
                                                                              on supported platforms.

  `isReady()`                                         `bool`                  Returns `true` after
                                                                              successful initialization.

  `config()`                                          `const Config&`         Returns the active
                                                                              configuration.

  `mode()`                                            `Mode`                  Returns the current
                                                                              measurement mode.
  ----------------------------------------------------------------------------------------------------------

### Offset and calibration

  ---------------------------------------------------------------------------
  Method                      Returns                 Description
  --------------------------- ----------------------- -----------------------
  `calibrate(samples=200)`    `bool`                  Measures zero-current
                                                      offset. Call with no
                                                      current flowing.

  `setOffsetCounts(counts)`   `bool`                  Restores an offset (for
                                                      example, from
                                                      EEPROM/flash); rejects
                                                      out-of-range values.

  `offsetCounts()`            `int32_t`               Returns the current
                                                      offset in ADC counts.
  ---------------------------------------------------------------------------

### Scaling constants and conversions

  -----------------------------------------------------------------------
  Method                  Returns                 Description
  ----------------------- ----------------------- -----------------------
  `ampsPerCount()`        `float`                 Amps per ADC LSB.

  `voltsPerCount()`       `float`                 Volts per ADC LSB.

  `maxCurrent()`          `float`                 Full-scale current
                                                  magnitude (positive, or
                                                  ± in bidirectional
                                                  mode).

  `ampsFromCounts(c)`     `float`                 Converts ADC counts to
                                                  amperes.

  `voltsFromCounts(c)`    `float`                 Converts ADC counts to
                                                  volts.
  -----------------------------------------------------------------------

### Blocking reads

  -------------------------------------------------------------------------------
  Method                          Returns                 Description
  ------------------------------- ----------------------- -----------------------
  `readRawCounts(samples=16)`     `int32_t`               Returns averaged raw
                                                          ADC counts.

  `readAmps(samples=16)`          `float`                 Returns signed current
                                                          in amperes.

  `readAmpsSigned(samples=16)`    `float`                 Alias for `readAmps()`.

  `readAmpsClamped(samples=16)`   `float`                 Clamps the result to ≥
                                                          0 in unidirectional
                                                          mode.
  -------------------------------------------------------------------------------

Each sample iteration blocks for approximately 100 µs on AVR. For
example, `readAmps(16)` takes approximately 1.6 ms.

### Non-blocking sampler

  --------------------------------------------------------------------------------
  Method                           Returns                 Description
  -------------------------------- ----------------------- -----------------------
  `startMeasurement(samples=16)`   `void`                  Arms or restarts the
                                                           sampler. Safe to call
                                                           at any time.

  `update()`                       `bool`                  Performs one ADC read;
                                                           returns `true` when a
                                                           measurement window
                                                           completes.

  `hasNewReading()`                `bool`                  One-shot flag; clears
                                                           when called.

  `hasReading()`                   `bool`                  Returns `true` after
                                                           the first window
                                                           completes and remains
                                                           true.

  `getCurrent()`                   `float`                 Latest signed current;
                                                           `NAN` before the first
                                                           reading.

  `getCurrentClamped()`            `float`                 Latest clamped current;
                                                           `NAN` before the first
                                                           reading.
  --------------------------------------------------------------------------------

Each `update()` call performs one `analogRead()` and takes approximately
100 µs.

### AC measurement

  -------------------------------------------------------------------------------
  Method                      Returns                 Description
  --------------------------- ----------------------- ---------------------------
  `enableAC(ACConfig)`        `bool`                  Configures and enables AC
                                                      analysis.

  `disableAC()`               `void`                  Disables AC analysis; the
                                                      last statistics remain
                                                      readable.

  `acEnabled()`               `bool`                  Indicates whether AC
                                                      analysis is enabled.

  `resetAC()`                 `void`                  Clears lock, periods,
                                                      statistics and DC tracking;
                                                      retains configuration.

  `resetACStats()`            `void`                  Clears amplitude/RMS
                                                      statistics; retains
                                                      frequency lock.

  `acLocked()`                `bool`                  Indicates whether frequency
                                                      lock has been achieved.

  `acActive()`                `bool`                  Indicates whether a signal
                                                      is currently present.

  `hasNewACLock()`            `bool`                  One-shot frequency-lock
                                                      event flag.

  `getFrequencyHz()`          `float`                 Frequency in Hz; `NAN` if
                                                      not locked.

  `getPeriodUs()`             `float`                 Averaged period in µs;
                                                      `NAN` if not locked.

  `getACAmplitudeA()`         `float`                 Half peak-to-peak amplitude
                                                      of the AC component.

  `getACPeakA()`              `float`                 Alias for
                                                      `getACAmplitudeA()`.

  `getRMSA()`                 `float`                 True RMS of the AC
                                                      component.

  `getDCMeanA()`              `float`                 Tracked DC mean; meaningful
                                                      when `autoZero = true`.

  `getACCrossings()`          `uint32_t`              Total zero crossings since
                                                      reset.

  `getACPeriodCount()`        `uint8_t`               Number of periods currently
                                                      averaged (0--`avgPeriods`).

  `feedACSample(rawCounts)`   `void`                  Feeds a raw ADC sample when
                                                      `feedFromUpdate = false`.
  -------------------------------------------------------------------------------

------------------------------------------------------------------------

## Examples

Six runnable examples are included. Open them from **File → Examples →
INA240** in the Arduino IDE.

  ---------------------------------------------------------------------------------------------
                 \# Example                  Mode             Read Method    Demonstrates
  ----------------- ------------------------ ---------------- -------------- ------------------
                 01 `01_UniDC_Blocking`      Unidirectional   Blocking       Basic
                                                                             positive-current
                                                                             measurement

                 02 `02_UniDC_NonBlocking`   Unidirectional   Non-blocking   One ADC read per
                                                                             `loop()`

                 03 `03_BiDC_Blocking`       Bidirectional    Blocking       Basic
                                                                             signed-current
                                                                             measurement

                 04 `04_BiDC_NonBlocking`    Bidirectional    Non-blocking   Signed,
                                                                             non-blocking
                                                                             measurement

                 05 `05_AC_RMS`              Bidirectional    Non-blocking   AC amplitude and
                                                                             RMS

                 06 `06_AC_Frequency`        Bidirectional    Non-blocking   AC frequency lock
                                                                             and reporting
  ---------------------------------------------------------------------------------------------

### Example 05 --- AC RMS

``` cpp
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

        Serial.print(F("peak="));
        Serial.print(ina.getACAmplitudeA(), 2);
        Serial.print(F("A  rms="));
        Serial.print(ina.getRMSA(), 2);
        Serial.println(F("A"));
    }
}
```

### Non-blocking pattern

Use this pattern in a DC measurement sketch when you want the rest of
the application to continue running while samples are collected.

``` cpp
void setup() {
    // Configure and calibrate the INA240 first.
    ina.startMeasurement(16);  // 16 samples per result window
}

void loop() {
    ina.update();               // One analogRead() per call

    if (ina.hasNewReading()) {
        float amps = ina.getCurrent();  // Or getCurrentClamped()
        // Process the measurement here.
    }

    // Other work continues: PWM, timers, communications, etc.
}
```

------------------------------------------------------------------------

## AC Measurement Guide

### When to use AC mode

Use AC mode for periodic current waveforms, such as mains sine waves,
motor PWM, inverter outputs and transformer secondaries.

The library:

1.  Tracks the DC mean using a time-based exponential moving average
    (EMA), when `autoZero = true`.
2.  Subtracts the mean to isolate the AC component.
3.  Detects rising zero crossings using hysteresis.
4.  Measures the period between crossings and averages the configured
    number of periods.
5.  Accumulates minimum, maximum and RMS values for the AC component.

### Required hardware and configuration

-   **Bidirectional mode is required.** In unidirectional mode, the
    negative half-cycle is clipped at the ADC's 0 V rail, producing
    incorrect AC measurements.
-   Connect REF1 and REF2 to a stable mid-supply reference (1.65 V for a
    3.3 V supply).
-   Keep the reference clean: noise on REF appears as
    current-measurement noise.

### Choosing `hysteresisA`

Set hysteresis to approximately 25--50% of the expected peak amplitude.

-   Too small: noise may cause false zero crossings.
-   Too large: genuine crossings may be missed.

    Expected Signal Peak   Suggested `hysteresisA`
  ---------------------- -------------------------
                     1 A               0.25--0.5 A
                    10 A                    2--5 A
                    50 A                  10--20 A

### Choosing `minFreqHz` and `maxFreqHz`

Set the frequency range close to the expected signal frequency. The
state machine rejects periods outside this range, helping prevent false
locks caused by harmonics or noise.

  Signal                    `minFreqHz`   `maxFreqHz`
  ----------------------- ------------- -------------
  50 Hz mains                        45            55
  60 Hz mains                        55            65
  Motor inverter                     20           200
  Small BLDC (high RPM)             200          2000

### Choosing `avgPeriods`

A higher period count generally gives smoother frequency readings but
takes longer to achieve lock.

    `avgPeriods`   Approx. Lock Time at 50 Hz   Approx. Jitter at 50 Hz
  -------------- ---------------------------- -------------------------
               1                        20 ms                   ±0.5 Hz
               4                        80 ms                   ±0.1 Hz
               8                       160 ms                  ±0.05 Hz
              16                       320 ms                  ±0.02 Hz

### When `autoZero` is required

Enable `autoZero` whenever the load has a DC bias, such as a half-bridge
output with 50% duty cycle or a transformer secondary with a DC offset.

Without `autoZero`:

-   Crossings may never reach the low threshold, so `acLocked()` may
    never become `true`.
-   RMS readings may include the DC component instead of representing
    only the AC component.

With `autoZero`, the library tracks the DC mean over `dcTauSec` and
subtracts it. Set `dcTauSec` to at least 5× the signal period. For a 50
Hz signal, use 0.1 s or more; 0.5 s is a safe example.

### Feeding the AC state machine externally

If your board uses a dedicated fast ADC (for example, an ADS1115 at 860
SPS) or a timer-triggered sampling loop, set `feedFromUpdate = false`
and call:

``` cpp
ina.feedACSample(rawCountsFromYourAdc);  // int32_t; one sample per call
```

`update()` continues to work for the DC measurement path, but it will
not feed samples to the AC state machine.

------------------------------------------------------------------------

## Resolution, Accuracy, and Noise

### ADC resolution versus current resolution

For shunt resistance (R\_{`\text{shunt}`{=tex}}), amplifier gain (G),
ADC reference voltage (V\_{`\text{ref}`{=tex}}), and ADC resolution (N),
the current represented by one ADC count is:

\[ `\Delta `{=tex}I = `\frac{V_{\text{ref}}}{2^N - 1}`{=tex}
`\times`{=tex} `\frac{1}{R_{\text{shunt}} \times G}`{=tex} \]

For a 0.1 mΩ shunt, gain of 100 V/V, and a 3.3 V ADC reference:

    ADC Resolution   Current per LSB
  ---------------- -----------------
            10-bit            322 mA
            12-bit             81 mA
            14-bit             20 mA
            16-bit              5 mA

> **Note:** A 10-bit AVR ADC cannot resolve currents below approximately
> 0.3 A with this shunt. For more accurate low-current readings,
> consider a 12-bit ADC or an external 16-bit ADC such as the ADS1115,
> ADS1118 or MCP3421.

### Noise reduction

-   Average more samples. `readAmps(n)` and the non-blocking measurement
    window perform internal averaging.
-   Slow down the sampler. Longer measurement windows generally improve
    noise rejection.
-   Add a 100 nF capacitor between INA240 OUT and GND, selected to suit
    the required bandwidth.
-   Use a star-ground arrangement for the shunt, INA240 GND and ADC GND.
-   Keep the REF voltage stable in bidirectional mode.

### Empirical noise floor

With a 12-bit ADC and 32-sample averaging, the following approximate
peak-to-peak noise levels may be expected:

  Test Condition                          Approx. Peak-to-Peak Noise
  ------------------------------------- ----------------------------
  Bench supply, shielded leads                               \~50 mA
  Bench supply, long unshielded leads                       \~200 mA
  Motor drive nearby                                   \~500 mA--2 A

------------------------------------------------------------------------

## Troubleshooting

  -----------------------------------------------------------------------
  Symptom                 Likely Cause            Suggested Fix
  ----------------------- ----------------------- -----------------------
  `beginDefault()`        `shuntOhms`, gain or    Verify that all
  returns `false`         `vref` is ≤ 0, or       configuration arguments
                          `adcMax` is 0           are valid and positive

  `offsetCounts()` is far REF pins are not at     Check the reference
  from mid-scale in       1.65 V                  divider and add a
  bidirectional mode                              buffer

  `offsetCounts()` is far REF pins are not at     Ground REF pins and
  from 0 in               GND, or INA240 input    recalibrate
  unidirectional mode     offset (`Vos`)          

  `readAmps()` reads      Incorrect gain variant  Check the A1/A2/A3/A4
  about 2× the expected                           suffix on the device
  value                                           

  `readAmps()` reads      Incorrect shunt value   Verify the shunt
  about 10× the expected  (for example, 0.01 vs   marking and configured
  value                   0.001)                  resistance

  `getCurrent()` returns  First measurement       Continue calling
  `NAN`                   window has not          `update()` until the
                          completed               window completes; check
                                                  `hasReading()`

  `acLocked()` never      `autoZero` is disabled  Enable `autoZero` or
  becomes `true`          with DC bias, or        reduce `hysteresisA`
                          hysteresis is too large 

  Frequency reads about   Missing crossings or    Adjust `hysteresisA`
  half or 2× expected     noise crossings         and verify signal
                                                  peak-to-peak amplitude

  Frequency jitters by    `avgPeriods = 1`        Increase `avgPeriods`
  several Hz                                      to 4--8

  Current spikes with a   Sampling coincides with Synchronize sampling to
  PWM load                PWM transitions         PWM (see below)

  All readings are        INA240 OUT is           Check the output wiring
  approximately zero      disconnected or the     and `beginDefault()`
                          wrong pin is configured pin

  Readings saturate near  Shunt is too large for  Reduce shunt resistance
  `maxCurrent()`          the current range       or account for
                                                  saturation
  -----------------------------------------------------------------------

### Sampling with PWM-driven loads

The INA240 output follows the PWM waveform. Since `analogRead()` samples
at an arbitrary point, readings may be noisy.

Possible approaches:

1.  **Enable AC mode.** `autoZero` tracks the mean, while RMS reports
    the AC content.
2.  **Synchronize sampling to PWM.** Trigger `update()` from a
    PWM-synchronized interrupt.
3.  **Add an RC low-pass filter to OUT.** A 1 kΩ resistor and 100 nF
    capacitor gives an approximate cutoff frequency of 1.6 kHz. This
    changes the frequency response, so compensate if the application
    requires it.

### Verifying your installation

After installation, open:

**File → Examples → INA240 → 01_UniDC_Blocking**

If the example does not appear:

-   Confirm that the library folder is named exactly `INA240`.
-   Confirm that `src/INA240.h`, `src/INA240.cpp` and
    `library.properties` exist.
-   Restart the Arduino IDE; libraries are scanned at startup.

------------------------------------------------------------------------

## Design Notes

### Architecture

-   No dynamic memory allocation. Each `INA240` object stores its state
    in a fixed-size structure (approximately 250 bytes).
-   No exceptions. Errors are reported using `bool` return values or
    `NAN`.
-   No `String` objects are used in the library. Sketches can use `F()`
    macros for flash-resident strings.
-   No platform detection occurs outside `beginDefault()`. The explicit
    `begin()` method is platform-agnostic.

### Threading and interrupts

> **Warning:** The library is **not ISR-safe**. Its methods use
> `micros()`, `analogRead()` and floating-point state. Call library
> methods from `loop()` or a low-priority RTOS thread.

If calling `feedACSample()` from an ISR on ARM boards, verify that
`micros()` is safe in interrupt context for your specific core. It is
reported as safe on SAMD, RP2040 and STM32 cores.

### Memory footprint

  Component               Approximate Size
  --------------------- ------------------
  INA240 object (AVR)            250 bytes
  INA240 object (ARM)            250 bytes
  Code size (AVR)                     6 KB
  Code size (ARM)                    12 KB

### Float versus double

The library uses `float` (32-bit) for calculations, except
`ampsSquareSum` in the AC state machine, which uses `double` (64-bit on
ARM and 32-bit on AVR). This helps avoid RMS drift during long-running
sessions on ARM while keeping the implementation compact on AVR.

------------------------------------------------------------------------

## License

This library is released under the **MIT License**.

``` text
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
THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR
OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE,
ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
OTHER DEALINGS IN THE SOFTWARE.
```

------------------------------------------------------------------------

## Support and Contributions

Questions, bug reports and feature requests are welcome. Please [open an
issue](../../issues).

Contributions are welcome, especially test reports from boards not yet
listed in the [Supported Boards](#supported-boards) section.
