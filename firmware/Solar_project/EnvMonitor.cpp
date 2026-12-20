#include "EnvMonitor.h"

EnvMonitor::EnvMonitor(uint8_t dhtPin, uint8_t mqPin, uint8_t rainPin) 
    : pinDHT(dhtPin), pinMQ135(mqPin), pinRain(rainPin), dht(dhtPin, DHT11) {
    temperature = 0.0;
    humidity = 0.0;
    airQuality = 0;
    rainLevel = 0;
}

void EnvMonitor::init() {
    dht.begin();
    pinMode(pinMQ135, INPUT);
    pinMode(pinRain, INPUT);
}

void EnvMonitor::readSensors() {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    
    if (!isnan(t)) temperature = t;
    if (!isnan(h)) humidity = h;
    
    airQuality = analogRead(pinMQ135);
    rainLevel = analogRead(pinRain);
}

float EnvMonitor::getTemperature() { return temperature; }
float EnvMonitor::getHumidity() { return humidity; }
int EnvMonitor::getAirQuality() { return airQuality; }
int EnvMonitor::getRainLevel() { return rainLevel; }