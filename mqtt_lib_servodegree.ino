#include <WiFi.h>
#include <MQTT.h>
#include <Wire.h>
#include <LCD_I2C.h>
#include <ESP32Servo.h>

// ================= WIFI & MQTT =================
const char ssid[] = "@JumboPlusIoT5GHz";
const char pass[] = "roboticstu";

const char broker[] = "test.mosquitto.org";
const char topic_angle[] = "yew/servo/angle";

WiFiClient net;
MQTTClient client;

// ================= LCD (I2C) =================
LCD_I2C lcd(0x27, 16, 2);

// ================= SERVO =================
Servo myServo;
#define SERVO_PIN 18

// ================= VARIABLES =================
int angles[] = {0, 90, 180};
int angleIndex = 0;
unsigned long lastUpdate = 0;

// ================= SETUP =================
void setup() {
  Serial.begin(9600);

  // ---------- I2C ----------
  Wire.begin(21, 22);
  lcd.begin();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("ESP32 Servo MQTT");

  // ---------- Servo ----------
  myServo.setPeriodHertz(50);     // 50Hz for servo
  myServo.attach(SERVO_PIN, 500, 2500); // min/max pulse width
  myServo.write(0);

  // ---------- WiFi ----------
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  // ---------- MQTT ----------
  client.begin(broker, 1883, net);
  while (!client.connect("esp32-servo-demo")) delay(500);
}

// ================= LOOP =================
void loop() {
  client.loop();

  // เปลี่ยนองศาทุก 2 วินาที
  if (millis() - lastUpdate > 2000) {
    lastUpdate = millis();

    int angle = angles[angleIndex];
    angleIndex = (angleIndex + 1) % 3;

    // ส่ง MQTT
    client.publish(topic_angle, String(angle));

    // หมุน Servo
    myServo.write(angle);

    // อัปเดต LCD
    lcd.setCursor(0, 1);
    lcd.print("Angle: ");
    lcd.print(angle);
    lcd.print(" deg   ");

    Serial.println("Angle sent: " + String(angle));
  }
}
