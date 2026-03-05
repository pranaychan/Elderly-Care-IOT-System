#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <MAX30100_PulseOximeter.h>
#include <WiFi.h>
#include <HTTPClient.h>

// =============================================
const char* ssid     = "Bhavya";
const char* password = "12345678";
const char* apiKey   = "L10S0J61EPVBG3PD";
// =============================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define REPORTING_PERIOD_MS 1000

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_MPU6050 mpu;
PulseOximeter pox;

float heartRate = 0;
float spO2 = 0;
uint32_t tsLastReport = 0;
unsigned long lastUploadTime = 0;
const unsigned long uploadInterval = 15000;

void onBeatDetected() {
  Serial.println("Beat!");
}

void sendToThingSpeak(float hr, float temp, float accel, int fall) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "http://api.thingspeak.com/update?api_key=";
    url += apiKey;
    url += "&field1=" + String(hr);
    url += "&field2=" + String(temp);
    url += "&field3=" + String(accel);
    url += "&field4=" + String(fall);
    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      Serial.println("ThingSpeak OK: " + String(httpCode));
    } else {
      Serial.println("ThingSpeak FAILED");
    }
    http.end();
  } else {
    Serial.println("WiFi not connected!");
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  delay(1000);

  // Init OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED Failed!");
    while (1);
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Starting...");
  display.display();
  Serial.println("OLED OK");

  // Connect WiFi
  display.println("Connecting WiFi...");
  display.display();
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected: " + WiFi.localIP().toString());
    display.println("WiFi Connected!");
    display.display();
  } else {
    Serial.println("\nWiFi Failed!");
    display.println("WiFi Failed!");
    display.display();
  }
  delay(1000);

  // Init MPU6050
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Init MPU6050...");
  display.display();
  if (!mpu.begin()) {
    Serial.println("MPU6050 Failed! Check wiring.");
    display.println("MPU6050 FAILED!");
    display.display();
    while (1);
  }
  Serial.println("MPU6050 OK");
  display.println("MPU6050 OK");
  display.display();
  delay(500);

  // Init MAX30100
  display.println("Init MAX30100...");
  display.display();
  if (!pox.begin()) {
    Serial.println("MAX30100 Failed! Check wiring.");
    display.println("MAX30100 FAILED!");
    display.display();
    while (1);
  }
  pox.setOnBeatDetectedCallback(onBeatDetected);
  Serial.println("MAX30100 OK");
  display.println("MAX30100 OK");
  display.display();
  delay(500);

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("System Ready!");
  display.display();
  delay(1000);
}

void loop() {
  // Must call update continuously
  pox.update();

  // Read HR and SpO2 every second
  if (millis() - tsLastReport > REPORTING_PERIOD_MS) {
    heartRate = pox.getHeartRate();
    spO2 = pox.getSpO2();
    tsLastReport = millis();
  }

  // Read MPU6050
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float magnitude = sqrt(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );

  // Fall Detection
  bool fallDetected = false;
  if (magnitude > 25) {
    fallDetected = true;
  }

  // Abnormal Vitals
  bool abnormal = false;
  if (heartRate > 0 && (heartRate < 50 || heartRate > 120)) abnormal = true;

  // Update OLED
  display.clearDisplay();
  display.setCursor(0, 0);

  if (WiFi.status() == WL_CONNECTED) {
    display.print("WiFi:OK ");
  } else {
    display.print("WiFi:-- ");
  }

  display.print("HR:");
  if (heartRate == 0) {
    display.println("---");
  } else {
    display.print((int)heartRate);
    display.println("bpm");
  }

  display.print("SpO2:");
  if (spO2 == 0) {
    display.println("---");
  } else {
    display.print((int)spO2);
    display.println("%");
  }

  display.print("Temp:");
  display.print(temp.temperature, 1);
  display.println("C");

  display.print("Accel:");
  display.println(magnitude, 2);

  if (fallDetected) {
    display.println("**FALL DETECTED**");
  } else if (abnormal) {
    display.println("**ABNORMAL VITAL**");
  } else {
    display.println("Status: Normal");
  }

  display.display();

  // Serial output
  Serial.print("HR: "); Serial.print(heartRate);
  Serial.print(" | SpO2: "); Serial.print(spO2);
  Serial.print(" | Temp: "); Serial.print(temp.temperature);
  Serial.print(" | Accel: "); Serial.print(magnitude);
  Serial.print(" | Fall: "); Serial.println(fallDetected);

  // Upload to ThingSpeak every 15 seconds
  if (millis() - lastUploadTime >= uploadInterval) {
    lastUploadTime = millis();
    sendToThingSpeak(heartRate, temp.temperature, magnitude, fallDetected ? 1 : 0);
  }

  delay(100);
}