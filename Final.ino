#include <Wire.h>
#include "DHT.h"
#include <TM1637Display.h>
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>
#include "rgb_lcd.h"
#include <time.h>

// --- Déclarations constantes / Pins ---
#define DHT11Pin 3 
#define BaroPin 4 
#define CLK 4
#define DIO 5
#define SEALEVELPRESSURE_HPA (1013.25)
#define ledPin1 7

// --- Objets capteurs/afficheurs ---
DHT dht11(DHT11Pin, DHT11);
Adafruit_BME280 bme; // I2C par défaut
TM1637Display display = TM1637Display(CLK, DIO);
rgb_lcd lcd;

// --- Variables globales ---
String a, b, c;
int i = 0;

float humi = 0, temp = 0, pres = 0, alt = 0;

// --- Gestion LED ---
unsigned long previousLedMillis = 0;
int ledState = LOW;
int blinkInterval = 1000; // par défaut

// --- Gestion capteurs ---
unsigned long previousSensorMillis = 0;

// --- Gestion LCD ---
unsigned long previousDisplayMillis = 0;

// --- Horloge simulée HH:MM ---
const char* compile_time = __TIME__; // "HH:MM"
int heure_min[2] = {
  (compile_time[0] - '0') * 10 + (compile_time[1] - '0'), // heures
  (compile_time[3] - '0') * 10 + (compile_time[4] - '0')}; // {heure, minute}
unsigned long previousTimeMillis = 0;

// --- Setup ---
void setup() {
  Serial.begin(9600);
  dht11.begin();
  bme.begin(0x76);
  lcd.begin(16, 2);
  display.clear();
  display.setBrightness(7);
  pinMode(ledPin1, OUTPUT);
  pinMode(DHT11Pin, INPUT);
  pinMode(BaroPin, INPUT);

}

// --- LED clignotante ---
void handleLed() {
  unsigned long currentMillis = millis();
  if (currentMillis - previousLedMillis >= blinkInterval) {
    previousLedMillis = currentMillis;
    ledState = !ledState;
    digitalWrite(ledPin1, ledState);
  }
}

// --- Lecture capteurs ---
void readSensors() {
  unsigned long currentMillis = millis();
  if (currentMillis - previousSensorMillis >= 2000) { 
    previousSensorMillis = currentMillis;

    humi = dht11.readHumidity();
    temp = dht11.readTemperature();
    pres = bme.readPressure() / 100.0;
    alt = bme.readAltitude(SEALEVELPRESSURE_HPA);

    // Analyse conditions
    i = 0; // reset compteur pour LED
    if (temp > 25) { a = "Hot"; i++; }
    else if (temp >= 10 && temp <= 25) { a = "Mixed"; }
    else { a = "Cold"; i++; }

    if (humi > 70) { b = "Wet"; i++; }
    else { b = "Dry"; }

    if (pres > 1013) { c = "High"; }
    else { c = "Low"; i++; }
    
    if (i == 0) {
      lcd.setRGB(0, 255, 0);} 
    else if (i == 1) {
      lcd.setRGB(255, 255, 0);} 
    else if (i == 2) {
      lcd.setRGB(255, 128, 0);} 
    else {
      lcd.setRGB(255, 0, 0);}


    // Définir intervalle LED en fonction de i
    if (i == 0) blinkInterval = 4000;
    else if (i == 1) blinkInterval = 2000;
    else if (i == 2) blinkInterval = 1000;
    else blinkInterval = 500;

    Serial.print("Temp: "); Serial.print(temp);
    Serial.print(" °C, Hum: "); Serial.print(humi);
    Serial.print(" %, Pres: "); Serial.print(pres);
    Serial.println(" hPa");
  }
}

// --- Affichage LCD ---
void handleDisplay() {
  unsigned long currentMillis = millis();
  static int state = 0; // alterne entre affichages

  if (currentMillis - previousDisplayMillis >= 2000) { // toutes les 2s
    previousDisplayMillis = currentMillis;
    lcd.clear();

    switch (state) {
      case 0: // Affichage qualitatif
        lcd.setCursor(0, 0); lcd.print("Temp: "); lcd.print(temp, 1);
        lcd.setCursor(0, 1); lcd.print(a.c_str());
        lcd.setCursor(6, 1); lcd.print(b.c_str());
        lcd.setCursor(11, 1); lcd.print(c.c_str());
        display.showNumberDec((int)temp);
        break;

      case 1: // Humidité
        lcd.setCursor(0, 0); lcd.print("Humidity:");
        lcd.setCursor(0, 1); lcd.print(humi, 1);
        display.showNumberDec((int)humi);
        break;

      case 2: // Pression
        lcd.setCursor(0, 0); lcd.print("Pressure:");
        lcd.setCursor(0, 1); lcd.print(pres, 1);
        int hhmm = heure_min[0] * 100 + heure_min[1];
        display.showNumberDecEx(hhmm, 0b01000000, true);
        break;
    }

    state = (state + 1) % 3;
  }
}

// --- Horloge simulée HH:MM ---
void updateTime() {

  unsigned long currentMillis = millis();
  if (currentMillis - previousTimeMillis >= 60000) { // 1 minute
    previousTimeMillis = currentMillis;
    heure_min[1]++; // incrémente minute
    if (heure_min[1] >= 60) {
      heure_min[1] = 0;
      heure_min[0]++;
      if (heure_min[0] >= 24) heure_min[0] = 0;
    }
  }
}

/*void displayTime() {
  int hhmm = heure_min[0] * 100 + heure_min[1];
  display.showNumberDecEx(hhmm, 0b01000000, true); // affiche HH:MM
}*/

// --- Boucle principale ---
void loop() {
  readSensors();
  handleLed();
  updateTime();
  handleDisplay();
  //displayTime();
}
