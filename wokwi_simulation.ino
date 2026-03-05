#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define BUZZER_PIN 26
#define HR_PIN 34

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_MPU6050 mpu;

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.println("Initializing...");
  display.display();
  delay(1000);

  if (!mpu.begin()) {
    display.println("MPU6050 Error!");
    display.display();
    while (1);
  }

  display.clearDisplay();
  display.println("System Ready!");
  display.display();
  delay(1000);
}

void loop() {

  int rawHR = analogRead(HR_PIN);
  int heartRate = map(rawHR, 0, 4095, 50, 150);

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float magnitude = sqrt(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );

  bool fallDetected = false;
  if (magnitude > 25) {
    fallDetected = true;
    digitalWrite(BUZZER_PIN, HIGH);
    delay(500);
    digitalWrite(BUZZER_PIN, LOW);
  }

  bool abnormal = false;
  if (heartRate < 50 || heartRate > 120) abnormal = true;

  if (abnormal) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(300);
    digitalWrite(BUZZER_PIN, LOW);
  }

  display.clearDisplay();
  display.setCursor(0, 0);

  display.print("HR:   ");
  display.print(heartRate);
  display.println(" bpm");

  display.print("Accel:");
  display.println(magnitude);

  if (fallDetected) {
    display.println("** FALL DETECTED **");
  } 
  else if (abnormal) {
    display.println("** ABNORMAL HR **");
  } 
  else {
    display.println("Status: Normal");
  }

  display.display();

  Serial.print("HR: "); Serial.print(heartRate);
  Serial.print(" | Accel: "); Serial.print(magnitude);
  Serial.print(" | Fall: "); Serial.println(fallDetected);

  delay(1000);
}