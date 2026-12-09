/*
  nanoTab v0.3  -  IU1OLR
  NanoVNA-H comandato dal M5Stack Tab5 via USB (porta USB-A),
  con interfaccia grafica sul Tab5 e pagina web per smartphone / tablet / PC.

  File del progetto:
    nanoTab.ino  avvio, WiFi, server web, impostazioni
    vna.h        USB host + protocollo NanoVNA (sweep a segmenti fino a 1001 punti)
    calc.h       SWR, impedenza, return loss, banda passante, preset di banda
    ui.h         schermo Tab5 (orizzontale/verticale col giroscopio, touch)
    kbd.h        tastiera Tab5 Keyboard (opzionale, libreria M5Unit-KEYBOARD)
    web.h        pagina web

  Arduino IDE: scheda M5Tab5, core M5Stack 3.3.x, USB Mode "Hardware CDC",
  librerie M5Unified / M5GFX (+ M5Unit-KEYBOARD per la tastiera).

  WiFi: al primo avvio crea la rete "nanoTab" (password nanovna73):
  collegati e apri http://192.168.4.1 , poi da "WiFi" puoi inserire la rete di casa.
*/

#define FW_VERSION "v0.3"

#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

#include "vna.h"
#include "calc.h"
#include "ui.h"
#include "kbd.h"
#include "web.h"

// pin SDIO del modulo WiFi ESP32-C6 del Tab5
#define SDIO2_CLK GPIO_NUM_12
#define SDIO2_CMD GPIO_NUM_13
#define SDIO2_D0  GPIO_NUM_11
#define SDIO2_D1  GPIO_NUM_10
#define SDIO2_D2  GPIO_NUM_9
#define SDIO2_D3  GPIO_NUM_8
#define SDIO2_RST GPIO_NUM_15

#define AP_SSID "nanoTab"
#define AP_PASS "nanovna73"

static WebServer   server(80);
static Preferences prefs;
static uint32_t    analyzedId = 0;
static bool        saveCfgPending = false;
static uint32_t    saveCfgAt = 0;
static bool        apMode = false;

// ============================================================================
//  impostazioni
// ============================================================================
static void loadCfg() {
  prefs.begin("nanotab", true);
  cfg.start  = prefs.getUInt("start", cfg.start);
  cfg.stop   = prefs.getUInt("stop",  cfg.stop);
  cfg.points = prefs.getInt("points", cfg.points);
  cfg.band   = prefs.getInt("band",   cfg.band);
  cfg.run    = prefs.getBool("run",   true);
  uiView     = prefs.getInt("view",   0);
  prefs.end();
  if (cfg.stop <= cfg.start || cfg.start < 10000) { cfg.start = 6500000; cfg.stop = 7500000; }
  cfg.points = constrain(cfg.points, 11, VNA_MAXP);
}
static void saveCfgLater() { saveCfgPending = true; saveCfgAt = millis() + 2000; }   // evita scritture continue
static void saveCfgNow() {
  prefs.begin("nanotab", false);
  prefs.putUInt("start", cfg.start); prefs.putUInt("stop", cfg.stop);
  prefs.putInt("points", cfg.points); prefs.putInt("band", cfg.band);
  prefs.putBool("run", cfg.run); prefs.putInt("view", uiView);
  prefs.end();
  saveCfgPending = false;
}

// ============================================================================
//  azioni (tocco, tastiera, web)
// ============================================================================
static void setRange(uint32_t s, uint32_t e, int band) {
  if (s < 10000) s = 10000;
  if (e > 1500000000UL) e = 1500000000UL;
  if (e <= s + 1000) return;
  cfg.start = s; cfg.stop = e; cfg.band = band;
  cfgChanged = true; uiCursor = -1; uiDirty = true;
  saveCfgLater();
}
static void actBand(int b) {
  if (b < 0 || b >= NBANDS) return;
  uint32_t s, e; bandSpan(b, s, e);
  setRange(s, e, b);
}
static void actRun()    { cfg.run = !cfg.run; uiDirty = true; saveCfgLater(); }
static void actSingle() { singleReq = true; }
static void actZoom(bool in) {
  double c = ((double)cfg.start + cfg.stop) / 2, sp = ((double)cfg.stop - cfg.start) * (in ? 0.5 : 2.0);
  double s = c - sp / 2; if (s < 50000) s = 50000;
  setRange((uint32_t)s, (uint32_t)(s + sp), -1);
}
static void actCenter() {
  if (!an.valid) return;
  double sp = (double)cfg.stop - cfg.start, s = an.fMin - sp / 2; if (s < 50000) s = 50000;
  setRange((uint32_t)s, (uint32_t)(s + sp), -1);
}

// ============================================================================
//  WiFi
// ============================================================================
static void splash(const String &l2) {
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setTextDatum(middle_center);
  M5.Display.setFont(&fonts::FreeSansBold24pt7b);
  M5.Display.setTextColor(TFT_YELLOW);
  M5.Display.drawString("nanoTab " FW_VERSION, M5.Display.width() / 2, M5.Display.height() / 2 - 40);
  M5.Display.setFont(&fonts::FreeSans12pt7b);
  M5.Display.setTextColor(TFT_WHITE);
  M5.Display.drawString("NanoVNA per Tab5  -  IU1OLR", M5.Display.width() / 2, M5.Display.height() / 2 + 10);
  M5.Display.setTextColor(TFT_CYAN);
  M5.Display.drawString(l2, M5.Display.width() / 2, M5.Display.height() / 2 + 60);
}

static void wifiStart() {
  WiFi.setPins(SDIO2_CLK, SDIO2_CMD, SDIO2_D0, SDIO2_D1, SDIO2_D2, SDIO2_D3, SDIO2_RST);
  prefs.begin("nanotab", true);
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  prefs.end();
  if (ssid.length()) {
    splash("Collegamento a " + ssid + " ...");
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(), pass.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      apMode = false;
      uiNet = WiFi.localIP().toString() + "  (nanotab.local)";
      return;
    }
  }
  apMode = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, AP_PASS);
  uiNet = "WiFi " AP_SSID "  " + WiFi.softAPIP().toString();
}

// ============================================================================
//  server web
// ============================================================================
static String jsEsc(const String &s) {
  String o; o.reserve(s.length() + 8);
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  return o;
}

static void hStatus() {
  String j = "{";
  j += "\"conn\":" + String(vnaConnected ? "true" : "false");
  j += ",\"ver\":\"" + jsEsc(vnaVersion) + "\"";
  j += ",\"msg\":\"" + jsEsc(vnaMsg) + "\"";
  j += ",\"run\":" + String(cfg.run ? "true" : "false");
  j += ",\"start\":" + String(cfg.start) + ",\"stop\":" + String(cfg.stop);
  j += ",\"points\":" + String(cfg.points) + ",\"band\":" + String(cfg.band);
  j += ",\"id\":" + String(swLast.id) + ",\"ms\":" + String(sweepMs);
  j += ",\"net\":\"" + jsEsc(uiNet) + "\"";
  j += ",\"kbd\":" + String(kbOk ? "true" : "false");
  j += ",\"fw\":\"" FW_VERSION "\"}";
  server.send(200, "application/json", j);
}

static void hSweep() {
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  const Sweep &s = swLast;
  String c; c.reserve(2200);
  c = "{\"id\":" + String(s.id) + ",\"n\":" + String(s.n) + ",\"f\":[";
  char b[32];
  for (int i = 0; i < s.n; i++) {
    snprintf(b, sizeof(b), "%s%.0f", i ? "," : "", s.f[i]); c += b;
    if (c.length() > 2000) { server.sendContent(c); c = ""; }
  }
  c += "],\"re\":[";
  for (int i = 0; i < s.n; i++) {
    snprintf(b, sizeof(b), "%s%.6f", i ? "," : "", s.re[i]); c += b;
    if (c.length() > 2000) { server.sendContent(c); c = ""; }
  }
  c += "],\"im\":[";
  for (int i = 0; i < s.n; i++) {
    snprintf(b, sizeof(b), "%s%.6f", i ? "," : "", s.im[i]); c += b;
    if (c.length() > 2000) { server.sendContent(c); c = ""; }
  }
  c += "]}";
  server.sendContent(c);
  server.sendContent("");
}

static void hSet() {
  if (server.hasArg("points")) {
    int p = constrain(server.arg("points").toInt(), 11, VNA_MAXP);
    if (p != cfg.points) { cfg.points = p; cfgChanged = true; saveCfgLater(); }
  }
  if (server.hasArg("start") && server.hasArg("stop")) {
    int band = server.hasArg("band") ? server.arg("band").toInt() : -1;
    if (band >= NBANDS) band = -1;
    setRange(strtoul(server.arg("start").c_str(), nullptr, 10), strtoul(server.arg("stop").c_str(), nullptr, 10), band);
  }
  if (server.hasArg("run"))    { cfg.run = server.arg("run").toInt() != 0; saveCfgLater(); }
  if (server.hasArg("single")) singleReq = true;
  uiDirty = true;
  server.send(200, "application/json", "{\"ok\":true}");
}

static void hCmd() {
  String c = server.arg("c"); c.trim();
  bool ok = c.length() && queueRaw(c);
  server.send(200, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

static void hConsole() {
  uint32_t from = strtoul(server.arg("from").c_str(), nullptr, 10);
  uint32_t end = conBase + conBuf.length();
  if (from < conBase || from > end) from = conBase;
  String t = conBuf.substring(from - conBase);
  server.send(200, "application/json", "{\"t\":\"" + jsEsc(t) + "\",\"next\":" + String(end) + "}");
}

static void hWifiScan() {
  int n = WiFi.scanNetworks();
  String j = "[";
  for (int i = 0; i < n && i < 25; i++) {
    if (i) j += ",";
    j += "{\"ssid\":\"" + jsEsc(WiFi.SSID(i)) + "\",\"rssi\":" + String(WiFi.RSSI(i)) + "}";
  }
  j += "]";
  WiFi.scanDelete();
  server.send(200, "application/json", j);
}

static void hWifi() {
  prefs.begin("nanotab", false);
  if (server.hasArg("forget")) { prefs.remove("ssid"); prefs.remove("pass"); }
  else { prefs.putString("ssid", server.arg("ssid")); prefs.putString("pass", server.arg("pass")); }
  prefs.end();
  server.send(200, "application/json", "{\"ok\":true}");
  delay(500);
  ESP.restart();
}

static void webBegin() {
  server.on("/", []() { server.send(200, "text/html", WEB_PAGE); });
  server.on("/api/status",   hStatus);
  server.on("/api/sweep",    hSweep);
  server.on("/api/set",      hSet);
  server.on("/api/cmd",      hCmd);
  server.on("/api/console",  hConsole);
  server.on("/api/wifiscan", hWifiScan);
  server.on("/api/wifi",     hWifi);
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); });
  server.begin();
  MDNS.begin("nanotab");
  MDNS.addService("http", "tcp", 80);
}

// ============================================================================
void setup() {
  auto mc = M5.config();
  M5.begin(mc);
  Serial.begin(115200);
  M5.Display.setRotation(uiRot);
  M5.Display.setBrightness(200);
  splash("Avvio...");

  loadCfg();
  M5.Power.setExtOutput(true);
  if (!usbBegin()) vnaMsg = "Errore avvio USB host";
  kbdBegin();
  wifiStart();
  webBegin();

  uiOnBand = actBand;
  uiOnRun  = actRun;
  uiBegin();
  cfgChanged = true;
}

void loop() {
  M5.update();
  vnaLoop();
  if (swLast.id != analyzedId) { analyzedId = swLast.id; analyze(swLast); }
  server.handleClient();
  kbdLoop();
  uiLoop();
  if (saveCfgPending && (int32_t)(millis() - saveCfgAt) > 0) saveCfgNow();
  static int lastView = -1;
  if (uiView != lastView) { if (lastView >= 0) saveCfgLater(); lastView = uiView; }
  delay(2);
}
