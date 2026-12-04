/*
Author - Babatunde Tunasha
AC amplitude and RMS. 
Feed a sinusoidal current through the shunt (signal generator + driver, 
or transformer secondary). Requires bidirectional mode
*/

#include <INA240.h>

INA240 ina;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) {}

    if (!ina.beginDefault(A0, 0.0001f, INA240::GAIN_A3, 3.3f,
                          INA240::Mode::Bidirectional)) {
        Serial.println(F("beginDefault failed"));
        while (1) {}
    }

    Serial.println(F("Calibrating with 0 A..."));
    delay(500);
    ina.calibrate(200);

    INA240::ACConfig ac;
    ac.hysteresisA    = 0.5f;    // detect 1 App minimum
    ac.minFreqHz      = 20.0f;
    ac.maxFreqHz      = 500.0f;
    ac.avgPeriods     = 8;
    ac.autoZero       = true;
    ac.dcTauSec       = 0.5f;
    ac.feedFromUpdate = true;

    if (!ina.enableAC(ac)) {
        Serial.println(F("enableAC failed"));
        while (1) {}
    }

    ina.startMeasurement(32);
    Serial.println(F("AC analysis active."));
}

void loop() {
    ina.update();

    static uint32_t last = 0;
    if (millis() - last >= 250) {
        last = millis();

        float amp = ina.getACAmplitudeA();
        float rms = ina.getRMSA();
        float dc  = ina.getDCMeanA();

        Serial.print(F("peak="));
        if (isnan(amp)) Serial.print(F("---")); else Serial.print(amp, 2);
        Serial.print(F("A  rms="));
        if (isnan(rms)) Serial.print(F("---")); else Serial.print(rms, 2);
        Serial.print(F("A  dc="));
        Serial.print(dc, 2);
        Serial.print(F("A  locked="));
        Serial.println(ina.acLocked() ? F("Y") : F("n"));
    }
}