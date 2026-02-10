// Library: https://github.com/256dpi/arduino-mqtt
// สำหรับบอร์ด ESP32

#include <WiFi.h>
#include <MQTT.h>

const int en1 = 23;
const int input1 = 22;
const int input2 = 19 ;
// --- การตั้งค่า Wi-Fi ---
const char ssid[] = "@JumboPlusIoT5GHz";
const char pass[] = "roboticstu";

// --- การตั้งค่า MQTT ---
const char mqtt_broker[] = "test.mosquitto.org";
const char mqtt_motor[] = "yew/motor/status";
const char mqtt_motor_control[] = "yew/motor/control";
const char mqtt_ldr[] = "yew/ldr";
const char mqtt_led[] = "yew/led";
const char mqtt_client_id[] = "clientId-2yPgmOMWCw"; 
int MQTT_PORT = 1883;

WiFiClient net;
MQTTClient client;

unsigned long lastMillis = 0;
int ldrvalue = 0;

void connect() {
  Serial.print("Checking WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }

  Serial.print("\nConnecting to MQTT...");
  // วนลูปจนกว่าจะเชื่อมต่อ Broker สำเร็จ
  while (!client.connect(mqtt_client_id)) {
    Serial.print(".");
    delay(1000);
  }

  Serial.println("\nConnected!");

  // Subscribe หัวข้อที่ต้องการรับข้อมูลจาก Dashboard
  client.subscribe(mqtt_motor);
  client.subscribe(mqtt_motor_control);
  client.subscribe(mqtt_ldr);
  client.subscribe(mqtt_led);
}

// ฟังก์ชันที่จะทำงานเมื่อมีข้อความส่งมาจาก MQTT Broker (Callback)
void messageReceived(String &topic, String &payload) {
  Serial.println("Incoming: " + topic + " - " + payload);
  
  // ตัวอย่าง: ถ้าได้รับข้อความ "ON" ในหัวข้อที่ระบุ
  if (topic == mqtt_topic_motor) {
    if (payload == "ON") {
      // สั่งเปิดมอเตอร์
    }
  }
}

void setup() {
  Serial.begin(9600);
  WiFi.begin(ssid, pass);
  
  pinMode(en1, OUTPUT);
  pinMode(input1, OUTPUT);
  pinMode(input2, OUTPUT);
  client.begin(mqtt_broker, MQTT_PORT, net);
  
  // กำหนดฟังก์ชันสำหรับรับข้อความ
  client.onMessage(messageReceived);

  connect();
}

void loop() {
  client.loop();
  delay(10); // ช่วยเรื่องความเสถียรของ WiFi

  // เช็คการเชื่อมต่อ ถ้าหลุดให้เชื่อมต่อใหม่
  
  if (!client.connected()) {
    connect();
  }

  ldrvalue = analogRead(34); 
  
  
  // ส่งข้อมูล (Publish) ทุกๆ 2 วินาที (ใช้ millis แทน delay เพื่อไม่ให้บล็อก loop)
  if (millis() - lastMillis > 2000) {
    lastMillis = millis();
    client.publish(mqtt_topic, "LDR Value: " + String(ldrvalue));
  }
}