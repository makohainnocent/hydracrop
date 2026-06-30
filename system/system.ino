/*
 * ESP32 Motorized Ball Valve
 * Relay on GPIO23
 */

#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h>

hd44780_I2Cexp lcd;




void displayData(
    float soilTemp,
    int soilMoisture,
    float humidity,
    float airTemp,
    int light)
{
    lcd.clear();

    // Row 1
    lcd.setCursor(0, 0);
    lcd.print("SoilT:");
    lcd.print(soilTemp, 1);
    lcd.print((char)223); // degree symbol
    lcd.print("C");

    // Row 2
    lcd.setCursor(0, 1);
    lcd.print("SoilM:");
    lcd.print(soilMoisture);
    lcd.print("%");

    // Row 3
    lcd.setCursor(0, 2);
    lcd.print("Air:");
    lcd.print(airTemp, 1);
    lcd.print((char)223);
    lcd.print("C ");

    // Row 4
    lcd.setCursor(0, 3);
    lcd.print("Hum:");
    lcd.print(humidity, 0);
    lcd.print("% L:");
    lcd.print(light);
}

const int RELAY_PIN = 23;
const int LED_PIN = 2;   // Change if your board uses a different LED pin

void openTap() {
  Serial.println("Opening valve...");
  
  digitalWrite(RELAY_PIN, HIGH);  // Relay ON
  digitalWrite(LED_PIN, HIGH);    // LED ON = valve OPEN
  
  Serial.println("Valve is OPEN");
}

void closeTap() {
  Serial.println("Closing valve...");
  
  digitalWrite(RELAY_PIN, LOW);   // Relay OFF
  digitalWrite(LED_PIN, LOW);     // LED OFF = valve CLOSED
  
  Serial.println("Valve is CLOSED");
}

void setup() {
   Serial.begin(115200);
   delay(1000);  // Give Serial Monitor time to connect


    lcd.init();
    lcd.backlight();

    lcd.setCursor(0,0);
    lcd.print("Smart Irrigation");
    lcd.setCursor(0,1);
    lcd.print("Starting...");
    delay(2000);


  

  Serial.println();
  Serial.println("ESP32 Motorized Ball Valve Starting...");
  Serial.println("Relay Pin: GPIO23");

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  closeTap();  // Start with valve closed
}

void loop() {
  openTap();
  Serial.println("Waiting 30 seconds...");
  delay(30000);

  closeTap();
  Serial.println("Waiting 30 seconds...");
  delay(30000);
}
