#include <SoftwareSerial.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Pins
#define DE_PIN 2
#define RE_PIN 3
#define SOIL_PIN A1
#define LDR_PIN A2

// LCD I2C
LiquidCrystal_I2C lcd(0x27, 20, 4);

// NPK Modbus commands
const byte nitro[] = {0x01, 0x03, 0x00, 0x1E, 0x00, 0x01, 0xE4, 0x0C};
const byte phosp[] = {0x01, 0x03, 0x00, 0x1F, 0x00, 0x01, 0xB5, 0xCC};
const byte potas[] = {0x01, 0x03, 0x00, 0x20, 0x00, 0x01, 0x85, 0xC0};

byte nitroValue = 0, phospValue = 0, potassValue = 0;
byte buffer[11];

bool isDaytime = true;
bool isSoilWet = false;

#define N_LOW 20
#define N_MEDIUM 40
#define P_LOW 15
#define P_MEDIUM 30
#define K_LOW 15
#define K_MEDIUM 30
#define SOIL_THRESHOLD 500 // Adjust for wet/dry value

SoftwareSerial RS485Serial(10, 11); // RX, TX

void setup() {
  Serial.begin(9600);
  RS485Serial.begin(9600);

  pinMode(DE_PIN, OUTPUT);
  pinMode(RE_PIN, OUTPUT);
  digitalWrite(DE_PIN, LOW);
  digitalWrite(RE_PIN, LOW);

  pinMode(SOIL_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("NPK + Soil + LDR");
  delay(2000);
}

void loop() {
  readNPK();
  checkDaylight();
  checkSoilMoisture();

  displayReadings();
  delay(3000);
  displayRecommendation();
  delay(4000);
}

void readNPK() {
  nitroValue = readSensor(nitro);
  delay(200);
  phospValue = readSensor(phosp);
  delay(200);
  potassValue = readSensor(potas);
  delay(200);
}

byte readSensor(const byte command[]) {
  digitalWrite(DE_PIN, HIGH);
  digitalWrite(RE_PIN, HIGH);
  delay(10);
  RS485Serial.write(command, 8);
  RS485Serial.flush();
  digitalWrite(DE_PIN, LOW);
  digitalWrite(RE_PIN, LOW);

  unsigned long start = millis();
  while (RS485Serial.available() < 7 && millis() - start < 500);

  if (RS485Serial.available() >= 7) {
    for (int i = 0; i < 7; i++) {
      buffer[i] = RS485Serial.read();
    }
    return buffer[4];
  }
  return 0;
}

void checkDaylight() {
  int ldrValue = analogRead(LDR_PIN);
  isDaytime = (ldrValue < 500);
}

void checkSoilMoisture() {
  int soilValue = analogRead(SOIL_PIN);
  isSoilWet = (soilValue > SOIL_THRESHOLD);
}

void displayReadings() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("N: "); lcd.print(nitroValue);
  lcd.print(" P: "); lcd.print(phospValue);
  lcd.setCursor(0, 1);
  lcd.print("K: "); lcd.print(potassValue);

  lcd.setCursor(0, 2);
  lcd.print("Soil: ");
  lcd.print(isSoilWet ? "Wet" : "Dry");

  lcd.setCursor(0, 3);
  lcd.print("Mode: ");
  lcd.print(isDaytime ? "Day" : "Night");

  Serial.println("===== Sensor Readings =====");
  Serial.print("Nitrogen: "); Serial.println(nitroValue);
  Serial.print("Phosphorus: "); Serial.println(phospValue);
  Serial.print("Potassium: "); Serial.println(potassValue);
  Serial.print("Soil Moisture: ");
  Serial.println(isSoilWet ? "Wet" : "Dry");
  Serial.print("Light: ");
  Serial.println(isDaytime ? "Day" : "Night");
  Serial.println("===========================");
}

void displayRecommendation() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Fertilizer Advice:");

  Serial.println("===== Recommendations =====");

  // Nitrogen
  lcd.setCursor(0, 1);
  if (nitroValue < N_LOW) {
    lcd.print("Add N (Urea)");
    Serial.println("Nitrogen: Add Urea or AN");
  } else if (nitroValue < N_MEDIUM) {
    lcd.print("Moderate N OK");
    Serial.println("Nitrogen: Moderate, monitor");
  } else {
    lcd.print("N Level Good");
    Serial.println("Nitrogen: Good");
  }

  // Phosphorus
  lcd.setCursor(0, 2);
  if (phospValue < P_LOW) {
    lcd.print("Add P (DAP)");
    Serial.println("Phosphorus: Add DAP or MAP");
  } else if (phospValue < P_MEDIUM) {
    lcd.print("Moderate P OK");
    Serial.println("Phosphorus: Moderate, monitor");
  } else {
    lcd.print("P Level Good");
    Serial.println("Phosphorus: Good");
  }

  // Potassium
  lcd.setCursor(0, 3);
  if (potassValue < K_LOW) {
    lcd.print("Add K (MOP)");
    Serial.println("Potassium: Add MOP or SOP");
  } else if (potassValue < K_MEDIUM) {
    lcd.print("Moderate K OK");
    Serial.println("Potassium: Moderate, monitor");
  } else {
    lcd.print("K Level Good");
    Serial.println("Potassium: Good");
  }

  Serial.println("============================");
}