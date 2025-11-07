
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2); // common I2C address; change to 0x3F if needed
Servo lidServo;

const int trigPin = 6;
const int echoPin = 7;
const int servoPin = 10;

const unsigned long OPEN_TIME_MS = 3000;   // how long lid stays open (ms)
const int OPEN_DISTANCE = 15;              // distance in cm that triggers opening
const int SERVO_OPEN_ANGLE = 90;           // angle for opened lid
const int SERVO_CLOSED_ANGLE = 0;          // angle for closed lid
const unsigned long MEASURE_INTERVAL_MS = 200; // measurement interval

unsigned long lastMeasure = 0;
bool lidOpen = false;
unsigned long lidOpenedAt = 0;

void setup() {
  Serial.begin(9600);
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print("Smart Trash V1");
  delay(1000);
  lcd.clear();

  lidServo.attach(servoPin);
  lidServo.write(SERVO_CLOSED_ANGLE); // start closed
}

void loop() {
  unsigned long now = millis();

  if (now - lastMeasure >= MEASURE_INTERVAL_MS) {
    lastMeasure = now;

    long distance = getDistanceCM();
    if (distance <= 0) {
      // reading failed
      lcd.setCursor(0,0);
      lcd.print("Distance: ---- cm");
      lcd.setCursor(0,1);
      lcd.print("Status: ReadErr   ");
      Serial.println("Read error");
    } else {
      // display distance
      lcd.setCursor(0,0);
      lcd.print("Distance: ");
      if (distance < 100) {
        lcd.print(distance);
        lcd.print(" cm   "); // padding to overwrite old digits
      } else {
        lcd.print(">99 cm");
      }

      // decide whether to open
      if (!lidOpen && distance > 0 && distance <= OPEN_DISTANCE) {
        openLid();
      }
  
      // update status line
      lcd.setCursor(0,1);
      if (lidOpen) {
        lcd.print("Status: OPEN       ");
      } else {
        lcd.print("Status: CLOSED     ");
      }
    }
  }

  // if lid is open, check time to auto-close
  if (lidOpen && (millis() - lidOpenedAt >= OPEN_TIME_MS)) {
    closeLid();
  }
}

// Measure distance using HC-SR04, returns distance in cm, or -1 on failure
long getDistanceCM() {
  // Clear trig
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // Send 10us pulse to trigger
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // Read echo pulse width
  unsigned long duration = pulseIn(echoPin, HIGH, 30000UL); // timeout 30 ms -> ~5m
  if (duration == 0) {
    return -1; // no pulse (timeout)
  }

  // speed of sound: 343 m/s => 29.1 microseconds per cm (round trip / 2)
  long distanceCm = duration / 58UL; // common formula: distance(cm) = duration / 58
  return distanceCm;
}

void openLid() {
  lidServo.write(SERVO_OPEN_ANGLE);
  lidOpen = true;
  lidOpenedAt = millis();
  Serial.println("Lid opened");
  lcd.setCursor(0,1);
  lcd.print("Status: OPEN       ");
}

void closeLid() {
  lidServo.write(SERVO_CLOSED_ANGLE);
  lidOpen = false;
  Serial.println("Lid closed");
  lcd.setCursor(0,1);
  lcd.print("Status: CLOSED     ");
}
