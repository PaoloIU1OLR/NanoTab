/*
  nanoTab v0.5  -  IU1OLR
  NanoVNA-H comandato dal M5Stack Tab5 via USB (porta USB-A),
  con interfaccia grafica sul Tab5 e pagina web per smartphone / tablet / PC.

  File del progetto:
    nanoTab.ino  avvio, WiFi, server web, impostazioni
    vna.h        USB host + protocollo NanoVNA (sweep a segmenti fino a 1001 punti)
    lang.h       lingua dell'interfaccia (italiano / english)
    calc.h       SWR, impedenza, return loss, banda passante, preset di banda
    ui.h         schermo Tab5 (orizzontale/verticale col giroscopio, touch, menu)
    splash.h     schermata di avvio
    files.h      salvataggio su microSD (.s1p .csv .bmp)
    kbd.h        tastiera Tab5 Keyboard (opzionale, libreria M5Unit-KEYBOARD)
    web.h        pagina web

  Arduino IDE: scheda M5Tab5, core M5Stack 3.3.x, USB Mode "Hardware CDC",
  librerie M5Unified / M5GFX (+ M5Unit-KEYBOARD per la tastiera).

  WiFi: al primo avvio crea la rete "nanoTab" (password nanovna73), modificabili
  da MENU > IMPOSTAZ.; collegati e apri http://192.168.4.1 , poi da "WiFi"
  (pagina web) puoi inserire la rete di casa.
  Segnale acustico SWR: MENU > IMPOSTAZ. (o tasto B della Tab5 Keyboard).
*/

#define FW_VERSION "v0.5"

#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>

#include "vna.h"
#include "calc.h"
#include "ui.h"
#include "splash.h"
#include "files.h"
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
  uiLang     = prefs.getUChar("lang", 0);
  apSsid     = prefs.getString("apssid", AP_SSID_DEF);
  apPass     = prefs.getString("appass", AP_PASS_DEF);
  if (apSsid.length() == 0) apSsid = AP_SSID_DEF;
  beepOn     = prefs.getBool("beep", false);
  beepVol    = constrain(prefs.getUChar("vol", 6), 1, 10);
  beepFrom   = constrain(prefs.getUChar("bfrom", 30), 15, 99);
  beepCont   = constrain(prefs.getUChar("bcont", 12), 10, beepFrom - 1);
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
  prefs.putUChar("lang", uiLang);
  prefs.end();
  saveCfgPending = false;
}

// bip, soglie e volume: salvati subito
static void onBeepSave() {
  prefs.begin("nanotab", false);
  prefs.putBool("beep", beepOn); prefs.putUChar("vol", beepVol);
  prefs.putUChar("bfrom", beepFrom); prefs.putUChar("bcont", beepCont);
  prefs.end();
  beepApplyVolume();
}
// nome e password della rete del Tab5: salvati e riavvio
static void onNetSave() {
  prefs.begin("nanotab", false);
  prefs.putString("apssid", setSsid); prefs.putString("appass", setPass);
  prefs.end();
  if (saveCfgPending) saveCfgNow();
  M5.Display.fillScreen(TFT_BLACK);
  M5.Display.setFont(&fonts::FreeSansBold18pt7b);
  M5.Display.setTextColor(C_TRACE2);
  M5.Display.setTextDatum(middle_center);
  M5.Display.drawString(TR("Salvato - riavvio...", "Saved - restarting..."), M5.Display.width() / 2, M5.Display.height() / 2);
  delay(800);
  ESP.restart();
}

// testo per il QR della rete WiFi (caratteri speciali protetti)
static String qrEsc(const String &s) {
  String o;
  for (size_t i = 0; i < s.length(); i++) { char c = s[i]; if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"') o += '\\'; o += c; }
  return o;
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
static void actShift(bool right) {
  double sp = (double)cfg.stop - cfg.start, d = sp / 2 * (right ? 1 : -1);
  double s = cfg.start + d; if (s < 50000) s = 50000;
  setRange((uint32_t)s, (uint32_t)(s + sp), -1);
}
static void actCenter() {
  if (!an.valid) return;
  double sp = (double)cfg.stop - cfg.start, s = an.fMin - sp / 2; if (s < 50000) s = 50000;
  setRange((uint32_t)s, (uint32_t)(s + sp), -1);
}

// tasti dello schermo (quelli che non gestisce ui.h)
static void onBtn(int id) {
  static const int PTS[] = {51, 101, 201, 401, 801, 1001};
  static const char *CAL[] = {"", "cal reset", "cal open", "cal short", "cal load", "cal thru", "cal done", "save 0", "recall 0"};
  if (id >= B_BAND && id < B_BAND + NBANDS) { actBand(id - B_BAND); return; }
  if (id >= B_PTS && id < B_PTS + 6) { cfg.points = PTS[id - B_PTS]; cfgChanged = true; saveCfgLater(); return; }
  if (id >= B_CAL && id < B_CAL + 9) {
    int k = id - B_CAL;
    if (k == 0) {
      cfg.run = false;
      char c[64]; snprintf(c, sizeof(c), "sweep %lu %lu 101", (unsigned long)cfg.start, (unsigned long)cfg.stop);
      queueRaw(c);
      uiNote = TR("Misure in HOLD - intervallo impostato sul NanoVNA", "Measurements on HOLD - range set on the NanoVNA");
    } else {
      queueRaw(CAL[k]);
      uiNote = String(TR("Inviato: ", "Sent: ")) + CAL[k];
    }
    return;
  }
  switch (id) {
    case B_RUN:     actRun(); break;
    case B_ZIN:     actZoom(true); break;
    case B_ZOUT:    actZoom(false); break;
    case B_CENTER:  actCenter(); break;
    case B_SHL:     actShift(false); break;
    case B_SHR:     actShift(true); break;
    case B_SINGLE:  actSingle(); break;
    case B_SAVES1P: uiNote = saveS1P(); break;
    case B_SAVECSV: uiNote = saveCSV(); break;
  }
}

// frequenza scritta col tastierino (which: 1 inizio, 2 fine)
static void onFreq(int which, double hz) {
  double sp = (double)cfg.stop - cfg.start;
  double s = cfg.start, e = cfg.stop;
  if (which == 1) { s = hz; if (e <= s) e = s + sp; }
  else            { e = hz; if (e <= s) s = max(50000.0, e - sp); }
  setRange((uint32_t)s, (uint32_t)e, -1);
}

// foto schermo: salvata dopo che il menu si e' chiuso
static void onShot() {
  uiNote = saveBMP();
  uiMenu = 3;
  uiDirty = true;
}

// ============================================================================
//  WiFi
// ============================================================================
static void wifiStart() {
  WiFi.setPins(SDIO2_CLK, SDIO2_CMD, SDIO2_D0, SDIO2_D1, SDIO2_D2, SDIO2_D3, SDIO2_RST);
  prefs.begin("nanotab", true);
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  prefs.end();
  if (ssid.length()) {
    splashStatus(String(TR("Collegamento a ", "Connecting to ")) + ssid + " ...", 60);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(ssid.c_str(), pass.c_str());
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) delay(200);
    if (WiFi.status() == WL_CONNECTED) {
      apMode = false;
      uiNet = WiFi.localIP().toString() + "  (nanotab.local)";
      uiUrl = "http://" + WiFi.localIP().toString();
      uiWifiQR = "";
      return;
    }
  }
  apMode = true;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(apSsid.c_str(), apPass.length() ? apPass.c_str() : nullptr);
  uiNet = "WiFi " + apSsid + "  " + WiFi.softAPIP().toString();
  uiUrl = "http://" + WiFi.softAPIP().toString();
  uiWifiQR = apPass.length() ? "WIFI:T:WPA;S:" + qrEsc(apSsid) + ";P:" + qrEsc(apPass) + ";;"
                             : "WIFI:T:nopass;S:" + qrEsc(apSsid) + ";;";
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
  j += ",\"lang\":" + String(uiLang);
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
  if (server.hasArg("lang")) { uiLang = server.arg("lang").toInt() ? 1 : 0; bgValid = false; saveCfgLater(); }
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
static void onLang() { saveCfgLater(); }

void setup() {
  auto mc = M5.config();
  M5.begin(mc);
  Serial.begin(115200);
  M5.Display.setBrightness(200);
  loadCfg();
  vnaMsg = TR("In attesa del NanoVNA", "Waiting for NanoVNA");
  uiBegin();
  splashShow();

  splashStatus(TR("Lettura microSD...", "Reading microSD..."), 20);
  sdOk = sdBegin();
  M5.Power.setExtOutput(true);
  splashStatus(TR("Avvio USB host...", "Starting USB host..."), 35);
  if (!usbBegin()) vnaMsg = TR("Errore avvio USB host", "USB host start error");
  splashStatus(TR("Tastiera...", "Keyboard..."), 45);
  kbdBegin();
  splashStatus(TR("Avvio WiFi...", "Starting WiFi..."), 55);
  wifiStart();
  splashStatus(TR("Server web...", "Web server..."), 90);
  webBegin();

  uiOnBtn  = onBtn;
  uiOnFreq = onFreq;
  uiOnShot = onShot;
  uiOnLang = onLang;
  uiOnNetSave  = onNetSave;
  uiOnBeepSave = onBeepSave;
  beepApplyVolume();
  splashStatus(String(TR("Pronto  -  ", "Ready  -  ")) + uiUrl, 100);
  delay(1500);
  uiStartInput();                 // da qui il touch e' letto dal task dedicato
  cfgChanged = true;
  uiDirty = true;
}

void loop() {
  vnaLoop();
  if (swLast.id != analyzedId) { analyzedId = swLast.id; analyze(swLast); }
  server.handleClient();
  kbdLoop();
  uiLoop();
  uiBeepTick();
  if (saveCfgPending && (int32_t)(millis() - saveCfgAt) > 0) saveCfgNow();
  static int lastView = -1;
  if (uiView != lastView) { if (lastView >= 0) saveCfgLater(); lastView = uiView; }
  delay(2);
}
