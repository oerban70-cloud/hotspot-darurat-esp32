/*
 * Video YouTube (Short): https://youtube.com/shorts/jGYnJNBr2Gg
 * Video tutorial lengkap: https://www.youtube.com/watch?v=oe3oHG_YVDw
 * Channel: Sagalana — https://www.youtube.com/@sagalana8347
 */

/*
 * Hotspot Darurat ESP32 — jaringan WiFi LOKAL tanpa router
 * --------------------------------------------------------
 * Saat WiFi rumah mati, ESP32 ini memancarkan jaringan WiFi sendiri
 * (mode SoftAP). HP yang tersambung membuka halaman lokal di
 * 192.168.4.1: papan pesan keluarga + status jaringan.
 *
 * PENTING (jujur): ini BUKAN pengganti internet. Tanpa router/uplink,
 * hotspot ini hanya jaringan lokal — untuk kirim pesan antar-HP di
 * rumah yang sama, halaman info darurat, dan kontrol alat lokal.
 * Internet tetap butuh modem/router atau data seluler.
 *
 * Wiring:
 *   LED indikator : GPIO26 -> resistor 220 ohm -> anoda LED,
 *                   katoda LED -> GND
 *   Tombol AP     : GPIO27 -> tombol -> GND (pull-up internal,
 *                   tekan untuk nyala/mati hotspot)
 *   Catu          : USB 5 V (power bank / adaptor HP)
 *
 * Library: hanya bawaan core ESP32 (WiFi, WebServer, DNSServer).
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// ---------------- Konfigurasi (ubah di sini) ----------------
static const char *AP_SSID = "Sagalana-Darurat";   // nama WiFi yang muncul
static const char *AP_PASSWORD = "darurat123";     // minimal 8 karakter
static const int AP_CHANNEL = 6;                   // kanal 1/6/11 paling aman
static const int AP_MAX_CLIENTS = 4;               // bawaan core ESP32 = 4
static const uint8_t PIN_LED = 26;                 // LED indikator status
static const uint8_t PIN_BUTTON = 27;              // tombol nyala/mati AP
static const uint32_t DEBOUNCE_MS = 50;
static const uint32_t LED_BLINK_MS = 500;          // kedip saat menunggu HP
static const size_t MAX_MESSAGES = 8;              // pesan tersimpan di RAM

static const IPAddress AP_IP(192, 168, 4, 1);
static const IPAddress AP_GATEWAY(192, 168, 4, 1);
static const IPAddress AP_SUBNET(255, 255, 255, 0);
static const uint16_t DNS_PORT = 53;
static const uint16_t HTTP_PORT = 80;

// ---------------- Keadaan ----------------
static WebServer server(HTTP_PORT);
static DNSServer dnsServer;
static bool apRunning = false;
static String messages[MAX_MESSAGES];
static size_t messageCount = 0;
static uint32_t apStartedAtMs = 0;

// Escape teks dari pengguna sebelum ditampilkan di halaman web.
static String escapeHtml(const String &text) {
  String out;
  out.reserve(text.length());
  for (size_t i = 0; i < text.length(); i++) {
    char c = text[i];
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else if (c == '"') out += "&quot;";
    else out += c;
  }
  return out;
}

static String buildPage() {
  uint32_t uptimeSec = apRunning ? (millis() - apStartedAtMs) / 1000 : 0;
  String html;
  html.reserve(2600);
  html += "<!DOCTYPE html><html lang=\"id\"><head><meta charset=\"utf-8\">";
  html += "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">";
  html += "<title>Hotspot Darurat Sagalana</title>";
  html += "<style>body{font-family:sans-serif;margin:24px;background:#111;color:#eee}";
  html += "h1{font-size:24px}.card{background:#1d1d1d;border-radius:12px;padding:16px;margin:12px 0}";
  html += "input,button{font-size:17px;padding:10px;border-radius:8px;border:0}";
  html += "input{width:70%}button{background:#f5c518;font-weight:bold}</style></head><body>";
  html += "<h1>Hotspot Darurat Sagalana</h1>";
  html += "<div class=\"card\">Jaringan lokal tanpa internet.<br>";
  html += "HP tersambung: <b>" + String(WiFi.softAPgetStationNum()) + "</b> dari ";
  html += String(AP_MAX_CLIENTS) + "<br>Hotspot nyala: <b>" + String(uptimeSec);
  html += " detik</b><br>Alamat halaman ini: <b>192.168.4.1</b></div>";
  html += "<div class=\"card\"><b>Papan pesan keluarga</b>";
  if (messageCount == 0) {
    html += "<p>Belum ada pesan. Tulis pesan pertama di bawah.</p>";
  }
  for (size_t i = 0; i < messageCount; i++) {
    html += "<p>- " + escapeHtml(messages[i]) + "</p>";
  }
  html += "<form method=\"POST\" action=\"/kirim\">";
  html += "<input name=\"pesan\" maxlength=\"80\" placeholder=\"Tulis pesan singkat\"> ";
  html += "<button type=\"submit\">Kirim</button></form></div>";
  html += "<p>Pesan tersimpan di RAM ESP32 dan hilang saat alat dimatikan.</p>";
  html += "</body></html>";
  return html;
}

static void handleRoot() {
  server.send(200, "text/html; charset=utf-8", buildPage());
}

static void handleSend() {
  String text = server.arg("pesan");
  text.trim();
  if (text.length() > 0) {
    if (messageCount == MAX_MESSAGES) {
      // Geser pesan lama keluar, yang terbaru selalu masuk.
      for (size_t i = 1; i < MAX_MESSAGES; i++) messages[i - 1] = messages[i];
      messageCount = MAX_MESSAGES - 1;
    }
    messages[messageCount++] = text.substring(0, 80);
    Serial.print("[pesan] ");
    Serial.println(text);
  }
  server.sendHeader("Location", "/");
  server.send(303, "text/plain", "");
}

// Semua alamat lain diarahkan ke halaman utama (captive portal).
static void handleNotFound() {
  server.sendHeader("Location", "http://192.168.4.1/");
  server.send(302, "text/plain", "");
}

static bool startAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_GATEWAY, AP_SUBNET);
  bool ok = WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CLIENTS);
  if (!ok) {
    Serial.println("[AP] GAGAL start. Cek password minimal 8 karakter.");
    return false;
  }
  dnsServer.start(DNS_PORT, "*", AP_IP);
  apRunning = true;
  apStartedAtMs = millis();
  Serial.print("[AP] Nyala. SSID=");
  Serial.print(AP_SSID);
  Serial.print("  IP=");
  Serial.println(WiFi.softAPIP());
  return true;
}

static void stopAccessPoint() {
  dnsServer.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  apRunning = false;
  digitalWrite(PIN_LED, LOW);
  Serial.println("[AP] Mati (tombol ditekan). Tekan lagi untuk menyalakan.");
}

static void updateButton() {
  static bool lastReading = HIGH;
  static bool stableState = HIGH;
  static uint32_t changedAtMs = 0;
  bool reading = digitalRead(PIN_BUTTON);
  if (reading != lastReading) {
    lastReading = reading;
    changedAtMs = millis();
  }
  if (millis() - changedAtMs >= DEBOUNCE_MS && reading != stableState) {
    stableState = reading;
    if (stableState == LOW) {  // tombol ditekan (ke GND)
      if (apRunning) stopAccessPoint();
      else startAccessPoint();
    }
  }
}

static void updateLed() {
  if (!apRunning) {
    digitalWrite(PIN_LED, LOW);
    return;
  }
  if (WiFi.softAPgetStationNum() > 0) {
    digitalWrite(PIN_LED, HIGH);  // ada HP tersambung: LED menyala tetap
  } else {
    bool on = (millis() / LED_BLINK_MS) % 2 == 0;
    digitalWrite(PIN_LED, on ? HIGH : LOW);  // menunggu: LED berkedip
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  digitalWrite(PIN_LED, LOW);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/kirim", HTTP_POST, handleSend);
  server.onNotFound(handleNotFound);
  server.begin();

  startAccessPoint();
  Serial.println("Sambungkan HP ke WiFi Sagalana-Darurat, lalu buka 192.168.4.1");
}

void loop() {
  updateButton();
  updateLed();
  if (apRunning) {
    dnsServer.processNextRequest();
    server.handleClient();
  }
  delay(2);
}
