#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define SOIL_TEMP_PIN 32

#define LIGHT_SENSOR_PIN 27

OneWire oneWire(SOIL_TEMP_PIN);
DallasTemperature soilSensor(&oneWire);

#define DHTPIN 33      // GPIO33
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

#define SOIL_MOISTURE_PIN 34

const int DRY_VALUE = 4095;
const int WET_VALUE = 2250;


int readSoilMoisture() {
    int raw = analogRead(SOIL_MOISTURE_PIN);

    int moisture = map(
        raw,
        DRY_VALUE,
        WET_VALUE,
        0,
        100
    );

    moisture = constrain(moisture, 0, 100);

    return moisture;
}


void setup() {
  Serial.begin(115200);

  Serial.println("Starting DHT22...");
  dht.begin();

  Serial.println("Starting soil temperature sensor...");
  soilSensor.begin();
}

void loop() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT22");
    delay(2000);
    return;
  }

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");
  Serial.println();

  delay(2000);

   soilSensor.requestTemperatures();

  float soilTemp = soilSensor.getTempCByIndex(0);

  if (soilTemp == DEVICE_DISCONNECTED_C) {
    Serial.println("Soil sensor not found!");
  } else {
    Serial.print("Soil Temperature: ");
    Serial.print(soilTemp);
    Serial.println(" °C");
  }


  int raw = analogRead(SOIL_MOISTURE_PIN);
    int moisture = readSoilMoisture();

    Serial.print("Raw: ");
    Serial.print(raw);

    Serial.print("  Moisture: ");
    Serial.print(moisture);
    Serial.println("%");

    delay(1000);


      int light = analogRead(LIGHT_SENSOR_PIN);

  Serial.print("Light level: ");
  Serial.println(light);

  delay(1000);

  
}
