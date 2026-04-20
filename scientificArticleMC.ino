#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <WiFi.h>

// ------------------------ константы ------------------------
#define readDelay 5000
#define CLIENT_ID "room-temp"
const String TEMP_TOPIC = "/sensors/" + String(CLIENT_ID);
const int oneWireBus = 22;

// ------------------------ настройки подключения ------------------------
const char *ssid = "ssid";          // ssid сети WI-FI 
const char *password = "password";  // пароль WI-FI сети

const char *mqtt_server = "server.ru";  // доменное имя или ip адресс брокера
const int mqtt_port = 12345;            // TLS порт брокера
const char *mqtt_user = "mqtt_user";    // логин в брокере
const char *mqtt_pass = "mqtt_pass";    // пароль в брокере

// ------------------------ DS18B20 ------------------------
OneWire oneWire(oneWireBus);
DallasTemperature sensors(&oneWire);

// ------------------------ Переменные ------------------------
unsigned long lastCheck = 0;
float currentTemp = 0.0;

// ------------------------ MQTT клиент ------------------------
WiFiClientSecure wclient;
PubSubClient client(mqtt_server, mqtt_port, wclient);


void setup() {
  Serial.begin(115200);

  WiFi.begin(ssid, password);
  unsigned long startAttemptTime = millis();
  const unsigned long timeout = 20000;  // 20 секунд на подключение

  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < timeout) {
    Serial.print(".");
    delay(500);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nFailed to connect to WiFi. Check credentials and signal.");
  }

  wclient.setInsecure();

  // Инициализация DS18B20
  sensors.begin();
  lastCheck = millis();

  Serial.println("Init complete");
}

void reconnect() {
  Serial.print("Attempting MQTT connection...");
  while (!client.connected()) {
    if (client.connect(CLIENT_ID, mqtt_user, mqtt_pass)) {
      Serial.println(" connected");
      // client.subscribe(TEMP_TOPIC.c_str());
    } else {
      Serial.print(" failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 5 seconds");
      delay(5000);
    }
  }
}

void readTemperature() {
  // --- Читаем температуру ---
  Serial.println("Read temperature");
  sensors.requestTemperatures();
  currentTemp = sensors.getTempCByIndex(0);
  Serial.print("Current temp: ");
  Serial.println(currentTemp);
}

void publisCurrentTemp() {
  client.publish(TEMP_TOPIC.c_str(), String(currentTemp).c_str());
}

void loop() {
  if (millis() - lastCheck >= readDelay) {
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.reconnect();
      delay(1000);
      return;
    }

    if (!client.connected()) reconnect();
    // client.loop();

    lastCheck = millis();
    readTemperature();

    if (currentTemp == -127.0) {
      Serial.println("Датчик не найден");
      return;
    }
    publisCurrentTemp();

    Serial.print("Temp:");
    Serial.println(currentTemp);
  }
}