#ifndef ENV_MONITOR_H
#define ENV_MONITOR_H

#include <Arduino.h>
#include <DHT.h>

class EnvMonitor {
private:
    uint8_t pinDHT;
    uint8_t pinMQ135;
    uint8_t pinRain;
    
    DHT dht;
    
    float temperature;
    float humidity;
    int airQuality;
    int rainLevel; 

public:
    EnvMonitor(uint8_t dhtPin, uint8_t mqPin, uint8_t rainPin);
    
    void init();
    void readSensors();
    
    float getTemperature();
    float getHumidity();
    int getAirQuality();
    int getRainLevel();
};

#endif