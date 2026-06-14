#include <WiFi.h>
#include <PubSubClient.h>

// 1. Konfigurasi Wi-Fi Anda (Sudah Diperbarui)
const char* ssid = "ALVAKENZ";
const char* password = "alva_kenz";

// 2. Konfigurasi MQTT Broker Publik EMQX
const char* mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;

// Topik untuk komunikasi dengan MQTTX
const char* topic_publish = "kelasrobot/esp32/data";
const char* topic_subscribe = "kelasrobot/esp32/perintah";

WiFiClient espClient;
PubSubClient client(espClient);

// Variabel waktu (hitung detik tanpa delay)
unsigned long previousSeconds = 0;
const long intervalSeconds = 5; // Kirim data setiap 5 detik
int counter = 0;

void setup() {
  Serial.begin(115200);
  
  // Mengaktifkan LED built-in pada ESP32 (biasanya PIN 2)
  pinMode(2, OUTPUT); 
  
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback); // Fungsi untuk menerima data masuk
}

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Menghubungkan ke ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("Wi-Fi Terhubung!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

// Fungsi pembaca pesan jika ada data masuk dari MQTTX ke ESP32
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Pesan diterima di topik [");
  Serial.print(topic);
  Serial.print("]: ");
  
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  Serial.println(message);

  // Jika menerima pesan "ON", nyalakan LED di ESP32
  if (message == "ON") {
    digitalWrite(2, HIGH);
    Serial.println("Lampu dinyalakan!");
  } 
  // Jika menerima pesan "OFF", matikan LED di ESP32
  else if (message == "OFF") {
    digitalWrite(2, LOW);
    Serial.println("Lampu dimatikan!");
  }
}

// Fungsi untuk menghubungkan ulang jika koneksi MQTT terputus
void reconnect() {
  while (!client.connected()) {
    Serial.print("Mencoba koneksi MQTT...");
    // Buat Client ID acak agar tidak bentrok dengan user lain di broker publik
    String clientId = "ESP32Client-" + String(random(0, 0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("Terhubung ke MQTT Broker!");
      // Setelah berhasil konek ke broker, langsung subscribe ke topik perintah
      client.subscribe(topic_subscribe);
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      Serial.println(" Mencoba lagi dalam 5 detik...");
      delay(5000);
    }
  }
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop(); // Menjaga koneksi MQTT tetap hidup

  // Built-in loop berbasis detik (Non-blocking / Tanpa Delay)
  unsigned long currentSeconds = millis() / 1000;
  if (currentSeconds - previousSeconds >= intervalSeconds) {
    previousSeconds = currentSeconds;
    
    counter++;
    String payload = "Data Ke-" + String(counter);
    
    // ESP32 mengirim data ke MQTT Broker
    client.publish(topic_publish, payload.c_str());
    Serial.print("Mengirim data ke MQTTX: ");
    Serial.println(payload);
  }
}