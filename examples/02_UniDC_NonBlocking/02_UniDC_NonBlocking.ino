/*
Author - Babatunde Tunasha
Unidirectional DC, blocking reads. REF pins to GND. Load returns to GND.
 One ADC read per loop() pass.
*/
#include <INA240.h>

INA240 ina;

void setup() {
    Serial.begin(115200);
    while (!Serial && millis() < 2000) {}

    if (!ina.beginDefault(A0, 0.0001f, INA240::GAIN_A3, 3.3f,
                          INA240::Mode::Unidirectional)) {
        Serial.println(F("beginDefault failed"));
        while (1) {}
    }

    delay(500);
    ina.calibrate(200);
    ina.startMeasurement(16);
    Serial.println(F("Sampling — non-blocking."));
}

void loop() {
    ina.update();

    if (ina.hasNewReading()) {
        static uint32_t last = 0;
        if (millis() - last >= 200) {
            last = millis();
            float amps = ina.getCurrentClamped();
            Serial.print(F("I=")); Serial.print(amps, 2); Serial.println(F(" A"));
        }
    }
}