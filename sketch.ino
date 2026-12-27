// ESP32 WiFi Temperature Monitoring System
#include <WiFi.h>
#include <HTTPClient.h>
#include <DHTesp.h>

// Wokwi's virtual WiFi. On real hardware, use your own name and password.
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// Optional: paste your ThingSpeak Write API Key to see online graphs
const char* API_KEY = "";

const int DHT_PIN = 15;

const unsigned long READ_INTERVAL = 2000;     // read every 2 s
const unsigned long UPLOAD_INTERVAL = 20000;  // upload every 20 s

DHTesp dht;
unsigned long lastRead = 0;
unsigned long lastUpload = 0;

void uploadData(float temperature, float humidity) {
  if (strlen(API_KEY) == 0) return;  // no key, so skip uploading

  HTTPClient http;
  String url = String("http://api.thingspeak.com/update?api_key=") + API_KEY +
               "&field1=" + String(temperature, 1) +
               "&field2=" + String(humidity, 1);
  http.begin(url);
  int code = http.GET();
  String reply = http.getString();

  if (code == 200 && reply != "0") {
    Serial.println("Uploaded to ThingSpeak, entry " + reply);
  } else {
    Serial.println("Upload failed, HTTP code " + String(code));
  }
  http.end();
}

void setup() {
  Serial.begin(115200);
  dht.setup(DHT_PIN, DHTesp::DHT22);

  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);  // only used while starting up
    Serial.print(".");
  }
  Serial.println("\nWiFi connected. IP address: " + WiFi.localIP().toString());
}

void loop() {
  unsigned long now = millis();
  if (now - lastRead < READ_INTERVAL) return;
  lastRead = now;

  TempAndHumidity data = dht.getTempAndHumidity();
  if (isnan(data.temperature) || isnan(data.humidity)) {
    Serial.println("Sensor read failed");
    return;
  }

  Serial.println("Temperature: " + String(data.temperature, 1) + " C | Humidity: " +
                 String(data.humidity, 1) + " % | WiFi: " +
                 (WiFi.status() == WL_CONNECTED ? "OK" : "LOST"));

  if (WiFi.status() == WL_CONNECTED && now - lastUpload >= UPLOAD_INTERVAL) {
    lastUpload = now;
    uploadData(data.temperature, data.humidity);
  }
}
