#include <WiFi.h>
#include <MQTT.h>
#include <Wire.h>
#include <LCD_I2C.h>

// ================= WIFI & MQTT =================
const char ssid[] = "@JumboPlusIoT5GHz";
const char pass[] = "roboticstu";

const char broker[] = "test.mosquitto.org";
const char topic_angle[] = "yew/servo/angle";

WiFiClient net;
MQTTClient client;

// ================= LCD (I2C) =================
LCD_I2C lcd(0x27, 16, 2);

// ================= SERVO (PWM LEDC) =================
#define SERVO_PIN 18
const int pwmFreq = 50;
const int pwmResolution = 8;
const int minDuty = 5;
const int maxDuty = 29;

// ================= VARIABLES =================
int angles[] = {0, 90, 180};
int indexAngle = 0;
unsigned long lastSend = 0;

// ================= FUNCTIONS =================
void setServoAngle(int angle) {
  int duty = map(angle, 0, 180, minDuty, maxDuty);
  ledcWrite(SERVO_PIN, duty);
}

// ================= SETUP =================
void setup() {
  Serial.begin(9600);

  // LCD
  Wire.begin(21, 22);
  lcd.begin();
  lcd.backlight();

  // Servo PWM
  ledcAttach(SERVO_PIN, pwmFreq, pwmResolution);
  setServoAngle(0);

  // WiFi
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  // MQTT
  client.begin(broker, 1883, net);
  while (!client.connect("esp32-angle-demo")) delay(500);

  lcd.setCursor(0, 0);
  lcd.print("MQTT Servo Demo");
}

// ================= LOOP =================
void loop() {
  client.loop();

  // ส่งองศาทุก 2 วินาที
  if (millis() - lastSend > 2000) {
    lastSend = millis();

    int angle = angles[indexAngle];
    indexAngle = (indexAngle + 1) % 3;

    // ส่งไป MQTT
    client.publish(topic_angle, String(angle));

    // ควบคุม Servo
    setServoAngle(angle);

    // แสดงบน LCD
    lcd.setCursor(0, 1);
    lcd.print("Angle: ");
    lcd.print(angle);
    lcd.print(" deg   ");

    Serial.println("Send angle: " + String(angle));
  }
}
