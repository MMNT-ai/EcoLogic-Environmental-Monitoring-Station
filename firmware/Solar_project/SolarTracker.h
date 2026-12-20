#ifndef SOLAR_TRACKER_H
#define SOLAR_TRACKER_H

#include <Arduino.h>
#include <ESP32Servo.h>

class SolarTracker {
private:
    Servo horizontalServo;
    Servo verticalServo;
    
    int pinLdrTopLeft, pinLdrTopRight, pinLdrDownLeft, pinLdrDownRight;
    int pinServoHoriz, pinServoVert;

    int angleHoriz = 90;
    int angleVert = 90;

public:
    SolarTracker(int ldrTL, int ldrTR, int ldrDL, int ldrDR, int servoH, int servoV);
                 
    void init();
    int track();

    // --- Added Getters to fix the compilation error ---
    int getAngleHoriz() { return angleHoriz; }
    int getAngleVert() { return angleVert; }
};

#endif