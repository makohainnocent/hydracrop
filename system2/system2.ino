#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <HTTPClient.h>

#define SOIL_TEMP_PIN 32
#define LIGHT_SENSOR_PIN 27

OneWire oneWire(SOIL_TEMP_PIN);
DallasTemperature soilSensor(&oneWire);

#define DHTPIN 33
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

#define SOIL_MOISTURE_PIN 34
#define LED_PIN 25

const int DRY_VALUE = 2640;
const int WET_VALUE = 2332;

const char* WIFI_SSID = "Connectify-nara";
const char* WIFI_PASSWORD = "12345678";

const char* THINGSPEAK_API_KEY = "NVR5J6L7NMLH5W97";
const unsigned long THINGSPEAK_INTERVAL = 15000;

unsigned long lastThingSpeakUpdate = 0;

int readSoilMoisture() {
    int raw = analogRead(SOIL_MOISTURE_PIN);
    int moisture = map(raw, DRY_VALUE, WET_VALUE, 0, 100);
    moisture = constrain(moisture, 0, 100);
    return moisture;
}

void sendToThingSpeak(float soilMoisture, float soilTemp, float airTemp, float humidity, int light) {
    if (WiFi.status() != WL_CONNECTED) return;

    digitalWrite(LED_PIN, HIGH);
    HTTPClient http;
    String url = "https://api.thingspeak.com/update?api_key=";
    url += THINGSPEAK_API_KEY;
    url += "&field1=" + String(soilMoisture, 1);
    url += "&field2=" + String(soilTemp, 2);
    url += "&field6=" + String(light);
    url += "&field7=" + String(airTemp, 1);
    url += "&field8=" + String(humidity, 1);

    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
        Serial.printf("ThingSpeak update OK, code: %d\n", httpCode);
    } else {
        Serial.printf("ThingSpeak update failed: %s\n", http.errorToString(httpCode).c_str());
    }
    http.end();
    digitalWrite(LED_PIN, LOW);
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("HydraCrop system2 starting...");

    dht.begin();
    soilSensor.begin();
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.printf("Connecting to WiFi: %s\n", WIFI_SSID);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 40) {
        delay(500);
        Serial.print(".");
        attempts++;
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("WiFi connected, IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
        Serial.println("WiFi connection failed. Check SSID/password.");
    }

    lastThingSpeakUpdate = millis();
}

void loop() {
    static unsigned long lastSensorRead = 0;
    static float lastHumidity = 0;
    static float lastAirTemp = 0;
    static float lastSoilTemp = 0;
    static int lastMoisture = 0;
    static int lastLight = 0;
    static int lastRawMoisture = 0;
    static int lastRawLight = 0;

    if (millis() - lastSensorRead >= 2000) {
        lastSensorRead = millis();

        float humidity = dht.readHumidity();
        float temperature = dht.readTemperature();

        if (!isnan(humidity) && !isnan(temperature)) {
            lastHumidity = humidity;
            lastAirTemp = temperature;
        }

        soilSensor.requestTemperatures();
        float soilTemp = soilSensor.getTempCByIndex(0);
        if (soilTemp != DEVICE_DISCONNECTED_C) {
            lastSoilTemp = soilTemp;
        }

        lastRawMoisture = analogRead(SOIL_MOISTURE_PIN);
        lastMoisture = readSoilMoisture();
        lastRawLight = analogRead(LIGHT_SENSOR_PIN);
        lastLight = lastRawLight;

        Serial.printf("Raw Soil Moisture: %d, Moisture: %d%%, Raw Light: %d, Light: %d\n",
            lastRawMoisture, lastMoisture, lastRawLight, lastLight);
    }

    if (WiFi.status() == WL_CONNECTED) {
        if (millis() - lastThingSpeakUpdate >= THINGSPEAK_INTERVAL) {
            lastThingSpeakUpdate = millis();
            sendToThingSpeak(lastMoisture, lastSoilTemp, lastAirTemp, lastHumidity, lastLight);
        }
    }
}
