#include "SolarTracker.h"

SolarTracker::SolarTracker(int ldrTL, int ldrTR, int ldrDL, int ldrDR, int servoH, int servoV) {
    pinLdrTopLeft = ldrTL;
    pinLdrTopRight = ldrTR;
    pinLdrDownLeft = ldrDL;
    pinLdrDownRight = ldrDR;
    pinServoHoriz = servoH;
    pinServoVert = servoV;
}

void SolarTracker::init() {
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    
    horizontalServo.setPeriodHertz(50);
    verticalServo.setPeriodHertz(50);
    
    horizontalServo.attach(pinServoHoriz, 500, 2400); 
    verticalServo.attach(pinServoVert, 500, 2400);

    horizontalServo.write(angleHoriz);
    verticalServo.write(angleVert);
}

int SolarTracker::track() {
    int lt = analogRead(pinLdrTopLeft);
    int rt = analogRead(pinLdrTopRight);
    int ld = analogRead(pinLdrDownLeft);
    int rd = analogRead(pinLdrDownRight);
    
    int dtime = 50; 
    int tol = 300;   
    
    int avt = (lt + rt) / 2;
    int avd = (ld + rd) / 2;
    int avl = (lt + ld) / 2;
    int avr = (rt + rd) / 2;

    int dvert = avt - avd;
    int dhoriz = avl - avr;
    
    if (abs(dvert) > tol) {
        if (avt > avd) {
            angleVert--;
            if (angleVert < 0) angleVert = 0; 
        } else {
            angleVert++;
            if (angleVert > 180) angleVert = 180;
        }
        verticalServo.write(angleVert);
    }
    
    if (abs(dhoriz) > tol) {
        if (avl > avr) {
            angleHoriz--;
            if (angleHoriz < 0) angleHoriz = 0;
        } else {
            angleHoriz++;
            if (angleHoriz > 180) angleHoriz = 180;
        }
        horizontalServo.write(angleHoriz);
    }
    
    return dtime; 
}