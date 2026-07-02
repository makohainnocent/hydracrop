#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>
#include <WiFi.h>
#include <HTTPClient.h>

hd44780_I2Cexp lcd;

const int RELAY_PIN = 23;
const int LED_PIN = 2;

const char* WIFI_SSID = "Connectify-nara";
const char* WIFI_PASSWORD = "12345678";


const char* THINGSPEAK_READ_API_KEY = "5S597JOS30B2GWKE";
const char* THINGSPEAK_CHANNEL_ID = "3350278";

unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 15000;

float lastSoilTemp = 0;
int lastSoilMoisture = 0;
int lastLight = 0;
float lastAirTemp = 0;
float lastHumidity = 0;
int lastValveStatus = 0;
int lastDryValue = 0;
int lastWetValue = 0;
String lastMode = "Manual";

void displayData(float soilTemp, int soilMoisture, float humidity, float airTemp, int light, int valveStatus, int dryVal, int wetVal) {
    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("AT:"); lcd.print(airTemp, 0);
    lcd.print(" ST:"); lcd.print(soilTemp, 0);
    lcd.print(" SM:"); lcd.print(soilMoisture);

    lcd.setCursor(0, 1);
    lcd.print("H:"); lcd.print(humidity, 0);
    lcd.print(" L:"); lcd.print(light);
    lcd.print(" D:"); lcd.print(dryVal);
    lcd.print(" W:"); lcd.print(wetVal);
}

void openTap() {
  Serial.println("Opening valve...");
  digitalWrite(RELAY_PIN, HIGH);
  digitalWrite(LED_PIN, HIGH);
  Serial.println("Valve is OPEN");
}

void closeTap() {
  Serial.println("Closing valve...");
  digitalWrite(RELAY_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  Serial.println("Valve is CLOSED");
}

bool readField(const String& payload, int fieldNum, float& outVal) {
    String key = "\"field" + String(fieldNum) + "\":";
    int idx = payload.indexOf(key);
    if (idx >= 0) {
        int start = idx + key.length();
        if (payload.substring(start, start + 4) == "null") {
            return false;
        }
        if (payload.charAt(start) == '"') start++;
        int end = payload.indexOf(',', start);
        if (end < 0) end = payload.indexOf('}', start);
        if (end < 0) end = payload.length();
        String valStr = payload.substring(start, end);
        valStr.trim();
        outVal = valStr.toFloat();
        return true;
    }
    return false;
}

bool readFieldInt(const String& payload, int fieldNum, int& outVal) {
    String key = "\"field" + String(fieldNum) + "\":";
    int idx = payload.indexOf(key);
    if (idx >= 0) {
        int start = idx + key.length();
        if (payload.substring(start, start + 4) == "null") {
            return false;
        }
        if (payload.charAt(start) == '"') start++;
        int end = payload.indexOf(',', start);
        if (end < 0) end = payload.indexOf('}', start);
        if (end < 0) end = payload.length();
        String valStr = payload.substring(start, end);
        valStr.trim();
        outVal = valStr.toFloat();
        return true;
    }
    return false;
}

bool readThingSpeak() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected, status: " + String(WiFi.status()));
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("WiFi Lost");
        return false;
    }

    HTTPClient http;
    String url = "https://api.thingspeak.com/channels/";
    url += THINGSPEAK_CHANNEL_ID;
    url += "/feeds/last.json?api_key=";
    url += THINGSPEAK_READ_API_KEY;

    http.begin(url);
    int httpCode = http.GET();
    if (httpCode != 200) {
        Serial.printf("HTTP error: %d\n", httpCode);
        http.end();
        return false;
    }

    String payload = http.getString();
    http.end();

    Serial.println("ThingSpeak payload:");
    Serial.println(payload);

    readFieldInt(payload, 1, lastSoilMoisture);
    readField(payload, 2, lastSoilTemp);
    readFieldInt(payload, 3, lastValveStatus);
    readFieldInt(payload, 4, lastDryValue);
    readFieldInt(payload, 5, lastWetValue);
    readFieldInt(payload, 6, lastLight);
    readField(payload, 7, lastAirTemp);
    readField(payload, 8, lastHumidity);

    return true;
}

bool readThingSpeakStatus() {
    if (WiFi.status() != WL_CONNECTED) return false;

    HTTPClient http;
    String url = "https://api.thingspeak.com/channels/";
    url += THINGSPEAK_CHANNEL_ID;
    url += "/status/last.json?api_key=";
    url += THINGSPEAK_READ_API_KEY;

    http.begin(url);
    int httpCode = http.GET();
    if (httpCode != 200) {
        Serial.printf("Status HTTP error: %d\n", httpCode);
        http.end();
        return false;
    }

    String payload = http.getString();
    http.end();

    Serial.println("Status payload:");
    Serial.println(payload);

    String key = "\"status\":\"";
    int idx = payload.indexOf(key);
    if (idx >= 0) {
        int start = idx + key.length();
        int end = payload.indexOf("\"", start);
        if (end >= 0) {
            lastMode = payload.substring(start, end);
            Serial.printf("Mode: %s\n", lastMode.c_str());
            return true;
        }
    }
    return false;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    lcd.init();
    lcd.backlight();

    lcd.setCursor(0,0);
    lcd.print("HydraCrop");
    lcd.setCursor(0,1);
    lcd.print("Valve Control");
    delay(2000);

    pinMode(RELAY_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);
    closeTap();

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
        Serial.println("WiFi connection failed.");
    }

    lastRead = millis();
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected, attempting reconnect...");
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Reconnecting...");
        WiFi.disconnect();
        delay(100);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        delay(3000);
        if (WiFi.status() == WL_CONNECTED) {
            Serial.printf("Reconnected, IP: %s\n", WiFi.localIP().toString().c_str());
        }
        return;
    }

    if (millis() - lastRead >= READ_INTERVAL) {
        lastRead = millis();

        readThingSpeak();
        readThingSpeakStatus();

        Serial.printf("Mode: %s\n", lastMode.c_str());

        if (lastMode == "Auto") {
            if (lastSoilMoisture < lastDryValue) {
                openTap();
                lastValveStatus = 1;
            } else if (lastSoilMoisture > lastWetValue) {
                closeTap();
                lastValveStatus = 0;
            }
        } else {
            if (lastValveStatus == 1) {
                openTap();
            } else {
                closeTap();
            }
        }

        displayData(lastSoilTemp, lastSoilMoisture, lastHumidity, lastAirTemp, lastLight, lastValveStatus, lastDryValue, lastWetValue);
    }
}
