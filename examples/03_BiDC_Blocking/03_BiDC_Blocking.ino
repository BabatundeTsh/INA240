
/*
Author - Babatunde Tunasha
Bidirectional DC, blocking. REF pins at mid-supply (1.65 V). Signed current.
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

    Serial.println(F("Calibrating — 0 A must flow..."));
    delay(500);
    ina.calibrate(200);

    Serial.print(F("Offset=")); Serial.println(ina.offsetCounts());
    Serial.print(F("Full-scale=+/-"));
    Serial.print(ina.maxCurrent(), 1); Serial.println(F(" A"));
}

void loop() {
    float amps = ina.readAmps(16);          // signed
    Serial.print(F("I=")); Serial.print(amps, 2); Serial.println(F(" A"));
    delay(500);
}