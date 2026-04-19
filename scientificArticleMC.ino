#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>

// ------------------------ константы ------------------------
const int oneWireBus = 22;
#define readDelay 5000
#define serverIp "192.168.0.1" // ip адрес вашего сервера
#define serverPort "8080" // порт вашего сервера
#define serverPath "/api/v1/sensor/temperature" // эндпоинт для обращения
#define sensorCode "room-temp" // идентификационный код датчика

const char *ssid = "ssid"; // название Wi-Fi сети
const char *password = "pwd"; // пароль к Wi-Fi сети

// ------------------------ DS18B20 ------------------------
OneWire oneWire(oneWireBus);
DallasTemperature sensors(&oneWire);

// ------------------------ Переменные ------------------------
unsigned long lastCheck = 0;

// ------------------------ URL ------------------------
String serverUrl =
  String("http://") + serverIp + ":" + serverPort + serverPath;

void setup() {
  Serial.begin(115200);

  delay(5000);
  // подключаемся к Wi-Fi сети
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    WiFi.reconnect();
    Serial.println("Соединяемся с Wi-Fi..");
  }
  Serial.println("Wi-Fi подключен");
  Serial.println(serverUrl);

  // Инициализация DS18B20
  sensors.begin();
  lastCheck = millis();
}

void loop() {
  if (millis() - lastCheck >= readDelay) {
    lastCheck = millis();

    if (WiFi.status() != WL_CONNECTED) {
      WiFi.reconnect();
      delay(5000);
      return;
    }

    // --- Читаем температуру ---
    sensors.requestTemperatures();
    float tempC = sensors.getTempCByIndex(0);

    if (tempC == -127.0) {
      Serial.println("Датчик не найден");
      return;
    }

    // --- Формируем JSON ---
    JSONVar body;

    body["sensorCode"] = "room-temp";
    body["value"] = tempC;

    String jsonBody = JSON.stringify(body);

    Serial.println("POST body:");
    Serial.println(jsonBody);

    // --- Отправляем POST ---
    HTTPClient http;

    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");

    int httpCode = http.POST(jsonBody);

    Serial.print("HTTP code: ");
    Serial.println(httpCode);

    if (httpCode > 0) {
      String response = http.getString();

      Serial.println("Response:");
      Serial.println(response);
    } else {
      Serial.print("Ошибка POST: ");
      Serial.println(http.errorToString(httpCode));
    }

    http.end();
  }
}