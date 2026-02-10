// ================= LIBRARIES =================
#include <WiFi.h>
#include <MQTT.h>
#include <Wire.h>
#include <RTClib.h>
#include <LCD_I2C.h>

// ================= WIFI & MQTT =================
const char ssid[] = "@JumboPlusIoT5GHz";
const char pass[] = "roboticstu";

const char mqtt_broker[] = "test.mosquitto.org";
const char mqtt_servo[]  = "yew/servo";
const char mqtt_client_id[] = "esp32-iot-class";
int MQTT_PORT = 1883;

WiFiClient net;
MQTTClient client;

// ================= I2C (RTC + LCD) =================
RTC_DS1307 rtc;
LCD_I2C lcd(0x27, 16, 2);

// ================= TIMER INTERRUPT =================
#define LED_TIMER 21
hw_timer_t *timer = NULL;

void IRAM_ATTR onTimer() {
  digitalWrite(LED_TIMER, !digitalRead(LED_TIMER));
}

// ================= PWM SERVO =================
#define SERVO_PIN 18
const int pwmFreq = 50;
const int pwmResolution = 8;
const int minDuty = 5;
const int maxDuty = 29;

// ================= FUNCTIONS =================
void setServoAngle(int angle) {
  int duty = map(angle, 0, 180, minDuty, maxDuty);
  ledcWrite(SERVO_PIN, duty);
}

// MQTT callback
void messageReceived(String &topic, String &payload) {
  if (topic == mqtt_servo) {
    int angle = payload.toInt();
    if (angle >= 0 && angle <= 180) {
      setServoAngle(angle);
      Serial.println("Servo angle: " + payload);
    }
  }
}

// ================= SETUP =================
void setup() {
  Serial.begin(9600);

  // ---------- GPIO ----------
  pinMode(LED_TIMER, OUTPUT);

  // ---------- I2C ----------
  Wire.begin(21, 22);   // SDA, SCL (ESP32)
  lcd.begin();
  lcd.backlight();

  rtc.begin();
  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  // ---------- TIMER INTERRUPT ----------
  timer = timerBegin(1000000);
  timerAttachInterrupt(timer, &onTimer);
  timerAlarmWrite(timer, 1000000, true, 0); // 1 sec
  timerAlarmEnable(timer);

  // ---------- PWM SERVO ----------
  ledcAttach(SERVO_PIN, pwmFreq, pwmResolution);
  setServoAngle(0);

  // ---------- WIFI + MQTT ----------
  WiFi.begin(ssid, pass);
  while (WiFi.status() != WL_CONNECTED) delay(500);

  client.begin(mqtt_broker, MQTT_PORT, net);
  client.onMessage(messageReceived);

  while (!client.connect(mqtt_client_id)) delay(500);
  client.subscribe(mqtt_servo);
}

// ================= LOOP =================
void loop() {
  client.loop();

  // ---------- RTC + LCD ----------
  static unsigned long lastLCD = 0;
  if (millis() - lastLCD > 1000) {
    lastLCD = millis();

    DateTime now = rtc.now();

    lcd.setCursor(0, 0);
    lcd.printf("%02d/%02d/%04d",
               now.day(), now.month(), now.year());

    lcd.setCursor(0, 1);
    lcd.printf("%02d:%02d:%02d",
               now.hour(), now.minute(), now.second());
  }
}
