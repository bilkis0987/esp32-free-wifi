#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <SPIFFS.h>

const byte DNS_PORT = 53;
const char* AP_SSID = "Free wifi";  // GANTI dengan nama WiFi 
const char* AP_PASS = NULL;                // NULL = tanpa password (open network)

DNSServer dnsServer;
WebServer server(80);

IPAddress apIP(192, 168, 4, 1);

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n🔥 Memulai Prank WiFi...");

  // Mount SPIFFS (buat baca file HTML dan MP3)
  if (!SPIFFS.begin(true)) {
    Serial.println("❌ SPIFFS Mount Failed!");
    return;
  }
  Serial.println("✅ SPIFFS mounted");

  // Setup Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

  if (AP_PASS == NULL) {
    WiFi.softAP(AP_SSID);
    Serial.println("✅ AP Mode: OPEN (tanpa password)");
  } else {
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.println("✅ AP Mode: WITH PASSWORD");
  }

  Serial.print("📡 AP SSID: ");
  Serial.println(AP_SSID);
  Serial.print("🌐 AP IP: ");
  Serial.println(WiFi.softAPIP());

  // Setup DNS Server (redirect semua request ke IP ESP32)
  dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
  dnsServer.start(DNS_PORT, "*", apIP);
  Serial.println("✅ DNS Server started");

  // Setup Web Server
  server.on("/", handleRoot);
  server.on("/index.html", handleRoot);
  server.on("/suara_prank.mp3", handleAudio);
  server.onNotFound(handleRoot);

  server.begin();
  Serial.println("✅ Web Server started");
  Serial.println("\n🔥 PRANK SIAP! Tunggu korban...");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();

  // Tampilkan jumlah client yang terhubung (opsional, buat monitoring)
  static int lastClientCount = 0;
  int currentClientCount = WiFi.softAPgetStationNum();

  if (currentClientCount != lastClientCount) {
    Serial.print("👥 Client terhubung: ");
    Serial.println(currentClientCount);
    lastClientCount = currentClientCount;
  }
}

// Fungsi buat handle halaman utama (index.html)
void handleRoot() {
  Serial.println("🌐 Serving index.html to " + server.client().remoteIP().toString());

  if (!SPIFFS.exists("/index.html")) {
    server.send(500, "text/plain", "File index.html tidak ditemukan di SPIFFS!");
    return;
  }

  File file = SPIFFS.open("/index.html", "r");
  server.streamFile(file, "text/html");
  file.close();
}

// Fungsi buat handle file audio
void handleAudio() {
  Serial.println("🔊 Serving audio to " + server.client().remoteIP().toString());

  if (!SPIFFS.exists("/suara_prank.mp3")) {
    server.send(404, "text/plain", "Audio file not found");
    return;
  }

  File file = SPIFFS.open("/suara_prank.mp3", "r");
  server.streamFile(file, "audio/mpeg");
  file.close();
}
