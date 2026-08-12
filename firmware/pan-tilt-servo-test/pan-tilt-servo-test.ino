#include <ESP32Servo.h>
#include <math.h> // Required for the sin() function

const int PAN_PIN = 13;
const int TILT_PIN = 14;

Servo panServo;
Servo tiltServo;

// --- Range Configuration in Degrees ---
const int PAN_MIN_DEG = 20;
const int PAN_MAX_DEG = 160;

const int TILT_MIN_DEG = 20;
const int TILT_MAX_DEG = 160;

// Variables for our sine wave math
int panCenter, panAmplitude;
int tiltCenter, tiltAmplitude;

// --- Speed Control ---
// Defines exactly how long (in milliseconds) one full back-and-forth cycle takes.
// Increase this number to slow down the motion, decrease it to speed it up.
const float SWEEP_DURATION_MS = 3000.0; 

void setup() {
  Serial.begin(115200);
  
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
  
  panServo.setPeriodHertz(50);
  panServo.attach(PAN_PIN, 500, 2400);
  
  tiltServo.setPeriodHertz(50);
  tiltServo.attach(TILT_PIN, 500, 2400);
  
  // 1. Convert desired degrees to microsecond limits
  int panMinUS = map(PAN_MIN_DEG, 0, 180, 500, 2400);
  int panMaxUS = map(PAN_MAX_DEG, 0, 180, 500, 2400);
  
  int tiltMinUS = map(TILT_MIN_DEG, 0, 180, 500, 2400);
  int tiltMaxUS = map(TILT_MAX_DEG, 0, 180, 500, 2400);
  
  // 2. Calculate the center point and amplitude for the sine waves
  panCenter = (panMaxUS + panMinUS) / 2;
  panAmplitude = (panMaxUS - panMinUS) / 2;
  
  tiltCenter = (tiltMaxUS + tiltMinUS) / 2;
  tiltAmplitude = (tiltMaxUS - tiltMinUS) / 2;
  
  // Move to center before starting the wave
  panServo.writeMicroseconds(panCenter);
  tiltServo.writeMicroseconds(tiltCenter);
  delay(2000); 
}

void loop() {
  // Grab the current time from the ESP32's internal clock
  unsigned long currentMillis = millis();
  
  // Calculate the current phase of the sine wave (a value continuously looping through 0 to 2*PI)
  float phase = (currentMillis / SWEEP_DURATION_MS) * 2.0 * PI;
  
  // Generate a smooth multiplier between -1.0 and 1.0
  float sineValue = sin(phase);
  
  // Apply the multiplier to our range to get the exact microsecond position
  int pan_us = panCenter + (panAmplitude * sineValue);
  int tilt_us = tiltCenter + (tiltAmplitude * sineValue);
  
  // Command the servos
  panServo.writeMicroseconds(pan_us);
  tiltServo.writeMicroseconds(tilt_us);
  
  delay(18); 
}