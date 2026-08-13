#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESP32Servo.h>

// Configure WiFi and UDP settings
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

WiFiUDP udp;
const int udpPort = 4210;
char packetBuffer[255];

// Assign servos to GPIO pins on ESP32
const int panServoPin = 13;
const int tiltServoPin = 14;

Servo panServo;
Servo tiltServo;

// Start at center position
float currentPanUs = 1500;
float currentTiltUs = 1500;

// Set max/min servo range in degrees
const int PAN_MIN_DEG = 20;
const int PAN_MAX_DEG = 160;
const int TILT_MIN_DEG = 20;
const int TILT_MAX_DEG = 160;

int panMinUs, panMaxUs, tiltMinUs, tiltMaxUs;

// Tuning Configurations: PID algorithm 
float Kp_pan = 0.16;
float Kd_pan = 0.93;

float Kp_tilt = 0.16;
float Kd_tilt = 0.93;

// Exponential Moving Average Filter Configuration (set alpha from 0.0 to 1.0)
float alpha = 0.3;

float smoothedErrorX = 0.0;
float smoothedErrorY = 0.0;

float prevSmoothedErrorX = 0.0;
float prevSmoothedErrorY = 0.0;


void calculateStepSize() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    int len = udp.read(packetBuffer, 255);
    if (len > 0) {
      packetBuffer[len] = 0;
    }
      String incomingData = String(packetBuffer);
      int commaIndex = incomingData.indexOf(',');

      if (commaIndex > 0) {
        // Extract X and Y raw errors
        int rawErrorX = incomingData.substring(0, commaIndex).toInt();
        int rawErrorY = incomingData.substring(commaIndex + 1).toInt();
        
        smoothedErrorX = (alpha * rawErrorX) + (1 - alpha) * smoothedErrorX;
        smoothedErrorY = (alpha * rawErrorY) + (1 - alpha) * smoothedErrorY;

        // Calculate derivative
        float derivativeX = smoothedErrorX - prevSmoothedErrorX;
        float derivativeY = smoothedErrorY - prevSmoothedErrorY;

        float panStep = (smoothedErrorX * Kp_pan) + (derivativeX * Kd_pan);
        float tiltStep = (smoothedErrorY * Kp_tilt) + (derivativeY * Kd_tilt);

        prevSmoothedErrorX = smoothedErrorX;
        prevSmoothedErrorY = smoothedErrorY;

        currentPanUs -= panStep;
        currentTiltUs += tiltStep;

        currentPanUs = constrain(currentPanUs, panMinUs, panMaxUs);
        currentTiltUs = constrain(currentTiltUs, tiltMinUs, tiltMaxUs);
    }
  }
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  Serial.print("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("Connected!");
  Serial.print("ESP32 IP Address: ");
  Serial.println(WiFi.localIP());

  udp.begin(udpPort);
  Serial.printf("Listening on UDP port %d\n", udpPort);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // Configure the pan and tilt servos
  panServo.setPeriodHertz(50);
  panServo.attach(panServoPin, 500, 2400);

  tiltServo.setPeriodHertz(50);
  tiltServo.attach(tiltServoPin, 500, 2400);

  // Convert servo limits into microseconds
  panMinUs = map(PAN_MIN_DEG, 0, 180, 500, 2400);
  panMaxUs = map(PAN_MAX_DEG, 0, 180, 500, 2400);
  tiltMinUs = map(TILT_MIN_DEG, 0, 180, 500, 2400);
  tiltMaxUs = map(TILT_MAX_DEG, 0, 180, 500, 2400);

  // Center servos
  panServo.writeMicroseconds(currentPanUs);
  tiltServo.writeMicroseconds(currentTiltUs);

  Serial.println("ESP32 ready. Waiting for Python coordinates...");
}

void loop() {
  // put your main code here, to run repeatedly:
  calculateStepSize();

  panServo.writeMicroseconds(currentPanUs);
  tiltServo.writeMicroseconds(currentTiltUs);

  delay(15);
}
