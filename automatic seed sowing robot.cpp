#include <Wire.h>
#include <Servo.h>
#include <EEPROM.h>
#include <SPI.h>
#include <SD.h>
#include <TinyGPS++.h>
#include <SoftwareSerial.h>

// Pin Definitions
const int irSensor = 12;           // Obstacle detection
const int soilMoisturePin = A0;    // Soil moisture sensor
const int seedMotorPin = 9;        // Servo/Stepper for seed dispensing
const int leftMotorPWM = 5;        // Left wheel
const int rightMotorPWM = 6;       // Right wheel
const int SD_CS = 10;              // SD card CS pin

// Servo for seed dispensing
Servo seedServo;

// GPS Setup
SoftwareSerial gpsSerial(4, 3); // RX, TX
TinyGPSPlus gps;

// Variables
int soilValue = 0;
int obstacle = 0;

void setup() {
  Serial.begin(9600);
  gpsSerial.begin(9600);
  
  pinMode(irSensor, INPUT);
  pinMode(soilMoisturePin, INPUT);
  pinMode(leftMotorPWM, OUTPUT);
  pinMode(rightMotorPWM, OUTPUT);

  seedServo.attach(seedMotorPin);
  seedServo.write(0); // initial position

  // SD Card Initialization
  if (!SD.begin(SD_CS)) {
    Serial.println("SD Card failed or not present");
  } else {
    Serial.println("SD Card initialized");
  }
  
  Serial.println("Seed Sowing Robot Initialized");
}

void loop() {
  // Read Sensors
  obstacle = digitalRead(irSensor);
  soilValue = analogRead(soilMoisturePin);

  // GPS Data (for logging or navigation)
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  // Obstacle Avoidance
  if (obstacle == HIGH) {
    stopMotors();
    Serial.println("Obstacle detected, stopping...");
    delay(1000);
  } else {
    moveForward(150); // speed value 0-255
  }

  // Soil Moisture Check
  if (soilValue > 500) { // dry soil threshold
    dispenseSeed();
    logData();
  }

  delay(1000); // main loop delay
}

// Function to move forward
void moveForward(int speed) {
  analogWrite(leftMotorPWM, speed);
  analogWrite(rightMotorPWM, speed);
  Serial.println("Moving Forward");
}

// Stop motors
void stopMotors() {
  analogWrite(leftMotorPWM, 0);
  analogWrite(rightMotorPWM, 0);
}

// Dispense seed
void dispenseSeed() {
  Serial.println("Dispensing Seed");
  seedServo.write(90);
  delay(500);
  seedServo.write(0);
}

// Log data to SD card
void logData() {
  File dataFile = SD.open("datalog.txt", FILE_WRITE);
  if (dataFile) {
    dataFile.print("Soil: "); dataFile.print(soilValue);
    if (gps.location.isValid()) {
      dataFile.print(", GPS: "); 
      dataFile.print(gps.location.lat(), 6); dataFile.print(","); 
      dataFile.print(gps.location.lng(), 6);
    }
    dataFile.println();
    dataFile.close();
  } else {
    Serial.println("Error opening datalog.txt");
  }
}
