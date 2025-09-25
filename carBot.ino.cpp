#include <Servo.h>
#include <SoftwareSerial.h>

// === Pins ===
// L298N
#define ENA 6  // PWM pin for Motor A
#define ENB 5  // PWM pin for Motor B
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 10

// Relay
#define RELAY_PIN 12

// Servo
#define SERVO_PIN 11
Servo myServo;

// Bluetooth (TX=2, RX=3)
SoftwareSerial BT(2, 3); // RX, TX

// pH & TDS
#define PH_PIN  A0
#define TDS_PIN A1
#define TDS_SAMPLE_COUNT 30
#define TDS_SAMPLE_INTERVAL 20
#define TDS_VREF 5.0

float pHValue = 0.0;
float tdsValue = 0.0;

// Motor Speed
int motorSpeed = 150;

void setup() {
  Serial.begin(9600);
  BT.begin(9600); // Bluetooth terminal

  // Motor pins
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Relay
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  // Servo
  myServo.attach(SERVO_PIN);
  myServo.write(90); // Start position

  BT.println("System Ready. Awaiting Bluetooth commands...");
}

void loop() {
  if (BT.available()) {
    char cmd = BT.read();
    Serial.print("Command: "); Serial.println(cmd);

    switch (cmd) {
      case 'F': forward(); break;
      case 'B': backward(); break;
      case 'L': left(); break;
      case 'R': right(); break;
      case 'S': stopMotors(); break;
      case 'P': digitalWrite(RELAY_PIN, HIGH); BT.println("Relay ON"); break;
      case 'O': digitalWrite(RELAY_PIN, LOW); BT.println("Relay OFF"); break;
      case 'V': moveServo(); break;
      case 'T': readPH(); readTDS(); sendSensorData(); break;
    }
  }
}

// === Motor Control ===
void forward() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  BT.println("Moving Forward");
}

void backward() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  BT.println("Moving Backward");
}

void left() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  BT.println("Turning Left");
}

void right() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  BT.println("Turning Right");
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  BT.println("Motors Stopped");
}

// === Servo Function ===
void moveServo() {
  BT.println("Moving Servo: 90° → 180° → 90°");
  myServo.write(180);
  delay(1000);
  myServo.write(90);
}

// === pH Sensor ===
void readPH() {
  int raw = analogRead(PH_PIN);
  float voltage = raw * (5.0 / 1024.0);
  pHValue = 6.5 - ((2.5 - voltage) / 0.18); // Adjust based on your sensor
}

// === TDS Sensor ===
void readTDS() {
  float sum = 0;
  for (int i = 0; i < TDS_SAMPLE_COUNT; i++) {
    sum += analogRead(TDS_PIN);
    delay(TDS_SAMPLE_INTERVAL);
  }
  float avgVoltage = sum / TDS_SAMPLE_COUNT * TDS_VREF / 1024.0;
  float compVoltage = avgVoltage; // assume 25°C
  tdsValue = (133.42 * compVoltage * compVoltage * compVoltage
             - 255.86 * compVoltage * compVoltage
             + 857.39 * compVoltage) * 0.5;
}

// === Send Sensor Data ===
void sendSensorData() {
  BT.print("pH: ");
  BT.println(pHValue, 2);
  BT.print("TDS: ");
  BT.println(tdsValue, 2);
  BT.println("------------------------");
}