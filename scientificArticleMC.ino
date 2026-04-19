#include <OneWire.h>
#include <DallasTemperature.h>

// ------------------------ константы ------------------------
#define readDelay 5000
const int oneWireBus = 22;

// ------------------------ DS18B20 ------------------------
OneWire oneWire(oneWireBus);
DallasTemperature sensors(&oneWire);

// ------------------------ Переменные ------------------------
unsigned long lastCheck = 0;

void setup() {
  Serial.begin(115200);

  // Инициализация DS18B20
  sensors.begin();
  lastCheck = millis();
}

void loop() {
  if (millis() - lastCheck >= readDelay) {
    lastCheck = millis();

    // --- Читаем температуру ---
    sensors.requestTemperatures();
    float tempC = sensors.getTempCByIndex(0);

    if (tempC == -127.0) {
      Serial.println("Датчик не найден");
      return;
    }
    Serial.print("Temp:");
    Serial.println(tempC);
    
  }
}