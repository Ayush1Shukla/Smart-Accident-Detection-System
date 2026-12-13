/*
  Smart Accident Detection - reference Arduino firmware
  Hardware: Arduino UNO + MPU6050 + NEO-6M GPS + buzzer + cancel button

  Libraries (Arduino IDE Library Manager):
    - Adafruit MPU6050
    - Adafruit Unified Sensor
    - TinyGPSPlus

  Wiring (verify your exact breakout boards before powering):
    MPU6050 SDA -> A4, SCL -> A5, GND -> GND, VCC per board specification
    NEO-6M TX -> D4 (Arduino SoftwareSerial RX)
    NEO-6M RX <- D3 (Arduino SoftwareSerial TX; level-shift if required)
    Buzzer + -> D8, - -> GND
    Cancel pushbutton between D7 and GND

  Serial protocol:
    ACCIDENT,latitude,longitude,acceleration_g,tilt_degrees
  This firmware is a clean reference implementation, NOT recovered original
  Arduino source. Calibrate thresholds and validate before any use.
*/
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>
#include <math.h>

Adafruit_MPU6050 mpu;
TinyGPSPlus gps;
SoftwareSerial gpsSerial(4, 3); // RX, TX

const byte BUZZER_PIN = 8;
const byte CANCEL_PIN = 7;
const float IMPACT_THRESHOLD_G = 2.5; // prototype starting value only
const float TILT_THRESHOLD_DEG = 60.0; // prototype starting value only
const unsigned long CANCEL_WINDOW_MS = 10000;

bool pending = false;
unsigned long eventStarted = 0;
float eventAccelG = 0;
float eventTiltDeg = 0;

void readGps() {
  while (gpsSerial.available()) gps.encode(gpsSerial.read());
}

void sendEvent() {
  double lat = 0.0, lon = 0.0;
  if (gps.location.isValid() && gps.location.age() < 5000) {
    lat = gps.location.lat();
    lon = gps.location.lng();
  }
  Serial.print("ACCIDENT,");
  Serial.print(lat, 6); Serial.print(",");
  Serial.print(lon, 6); Serial.print(",");
  Serial.print(eventAccelG, 2); Serial.print(",");
  Serial.println(eventTiltDeg, 1);
}

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(CANCEL_PIN, INPUT_PULLUP);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.begin(9600);
  gpsSerial.begin(9600);
  Wire.begin();

  if (!mpu.begin()) {
    Serial.println("ERROR,MPU6050_NOT_FOUND");
    while (true) {
      digitalWrite(BUZZER_PIN, HIGH); delay(150);
      digitalWrite(BUZZER_PIN, LOW); delay(850);
    }
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("READY");
}

void loop() {
  readGps();

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  const float mag = sqrt(a.acceleration.x * a.acceleration.x +
                         a.acceleration.y * a.acceleration.y +
                         a.acceleration.z * a.acceleration.z);
  const float accelG = mag / 9.80665;
  float zRatio = a.acceleration.z / (mag > 0.001 ? mag : 1.0);
  zRatio = constrain(zRatio, -1.0, 1.0);
  const float tiltDeg = acos(zRatio) * 180.0 / PI;

  const bool possibleAccident =
      (accelG >= IMPACT_THRESHOLD_G) || (tiltDeg >= TILT_THRESHOLD_DEG);

  if (!pending && possibleAccident) {
    pending = true;
    eventStarted = millis();
    eventAccelG = accelG;
    eventTiltDeg = tiltDeg;
    Serial.println("WARNING,POSSIBLE_ACCIDENT");
  }

  if (pending) {
    readGps();
    if (digitalRead(CANCEL_PIN) == LOW) {
      pending = false;
      digitalWrite(BUZZER_PIN, LOW);
      Serial.println("CANCELLED");
      delay(300);
    } else {
      digitalWrite(BUZZER_PIN, (millis() / 250) % 2 ? HIGH : LOW);
      if (millis() - eventStarted >= CANCEL_WINDOW_MS) {
        digitalWrite(BUZZER_PIN, LOW);
        sendEvent();
        pending = false;
        delay(1000);
      }
    }
  } else {
    digitalWrite(BUZZER_PIN, LOW);
  }
  delay(50);
}
