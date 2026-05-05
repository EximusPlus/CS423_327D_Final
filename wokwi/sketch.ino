#include <WiFi.h>
#include <PubSubClient.h>
#include <NewPing.h>

// --- การตั้งค่า Wi-Fi และ MQTT ---
const char* ssid     = "Wokwi-GUEST";
const char* password = "";
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;

// --- การตั้งค่าขาอุปกรณ์ ---
#define TRIGGER_PIN  5
#define ECHO_PIN     18
#define MAX_DISTANCE 400

// สร้าง Instance สำหรับอุปกรณ์
WiFiClient espClient;
PubSubClient client(espClient);
NewPing sonar(TRIGGER_PIN, ECHO_PIN, MAX_DISTANCE);

// ฟังก์ชันเชื่อมต่อ WiFi
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

// ฟังก์ชันเชื่อมต่อ MQTT
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // สร้าง Client ID แบบสุ่มเพื่อให้ไม่ซ้ำกับคนอื่นใน Broker สาธารณะ
    String clientId = "ESP32Client-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // อ่านค่าจาก Sensor
  int cm = sonar.ping_cm();
  
  if (cm > 0) {
    Serial.print("Distance: ");
    Serial.print(cm);
    Serial.println(" cm");

    // แปลงค่า int เป็น String เพื่อส่งผ่าน MQTT
    String payload = String(cm);
    
    // ส่งข้อมูลไปยัง Topic ที่กำหนด
    if (client.publish("water/level", payload.c_str())) {
      Serial.println("Published to MQTT successfully");
    } else {
      Serial.println("Failed to publish");
    }
  }

  delay(5000); // หน่วงเวลา 5 วินาทีต่อการส่ง 1 ครั้ง
}