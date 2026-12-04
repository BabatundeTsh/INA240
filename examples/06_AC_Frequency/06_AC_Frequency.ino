/*

Author - Babatunde Tunasha

AC frequency measurement. Same AC state machine, 
focused on frequency lock and reporting. Range set for 45–65 Hz;
 tweak for mains, inverter, or motor range.
 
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
    ac.hysteresisA    = 0.5f;     // min ±0.5 A peak for detection
    ac.minFreqHz      = 45.0f;
    ac.maxFreqHz      = 65.0f;
    ac.avgPeriods     = 8;
    ac.autoZero       = true;
    ac.dcTauSec       = 0.5f;
    ac.feedFromUpdate = true;

    if (!ina.enableAC(ac)) {
        Serial.println(F("enableAC failed"));
        while (1) {}
    }

    ina.startMeasurement(16);
    Serial.println(F("Frequency measurement active."));
}

void loop() {
    ina.update();

    // Lock event
    if (ina.hasNewACLock()) {
        Serial.print(F("** lock acquired: "));
        Serial.print(ina.getFrequencyHz(), 2);
        Serial.println(F(" Hz"));
    }

    // Periodic report
    static uint32_t last = 0;
    if (millis() - last >= 500) {
        last = millis();

        float f = ina.getFrequencyHz();
        float p = ina.getPeriodUs();

        Serial.print(F("F="));
        if (isnan(f)) Serial.print(F("---"));
        else          Serial.print(f, 2);
        Serial.print(F("Hz  T="));
        if (isnan(p)) Serial.print(F("---"));
        else          Serial.print(p, 0);
        Serial.print(F("us  crossings="));
        Serial.print(ina.getACCrossings());
        Serial.print(F("  locked="));
        Serial.println(ina.acLocked() ? F("Y") : F("n"));
    }
}