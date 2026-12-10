// ============================================================================
//  ui.h  -  nanoTab  -  IU1OLR
//  Schermo del Tab5: grafici, letture, tasti di banda, menu completo.
//
//  v0.4.1 - reattivita':
//   * il touch e il giroscopio sono letti da un task separato ogni 8 ms e
//     messi in coda: nessun tocco va perso mentre lo schermo si ridisegna
//   * lo schermo e' diviso in 3 zone (barra alta, area centrale, tasti) e si
//     aggiorna solo quella che cambia
//   * griglie e carta di Smith sono disegnate una volta e tenute in memoria
//   * il tasto toccato si illumina subito; il cursore trascinato va a ~25 fps
//  Testi in italiano e inglese (lang.h).
//
//  v0.5 - scheda IMPOSTAZIONI nel menu: nome e password della rete creata
//  dal Tab5 (tastiera a schermo o Tab5 Keyboard), segnale acustico SWR
//  tipo sensore di parcheggio con soglie e volume impostabili.
// ============================================================================
#pragma once
#include "freertos/queue.h"

static M5Canvas cv(&M5.Display);     // tela dell'intero schermo
static M5Canvas bgc(&M5.Display);    // copia dello sfondo del grafico (griglie)

// ---------------------------------------------------------------- colori
#define C_BG     0x0000
#define C_BAR    0x10A2
#define C_GRID   0x2945
#define C_AXIS   0x6B4D
#define C_TXT    0xDEFB
#define C_DIM    0x8C71
#define C_TRACE  0xFFE0
#define C_TRACE2 0x07FF
#define C_REF    0x8C40
#define C_BAND   0x0186
#define C_MARK   0xF800
#define C_CUR    0x07E0
#define C_OK     0x07E0
#define C_BAD    0xF800
#define C_BTN    0x2124
#define C_BTNON  0x03EF
#define C_BTNOK  0x0420
#define C_BTNHIT 0x6D7F
#define C_MENU   0x0841

// ---------------------------------------------------------------- id dei tasti
enum {
  B_BAND = 100,
  B_RUN = 200, B_VIEW, B_MENU,
  B_TAB = 300, B_CLOSE = 399,
  B_ZIN = 400, B_ZOUT, B_CENTER, B_SHL, B_SHR, B_SINGLE, B_EDSTART, B_EDSTOP,
  B_PTS = 410,
  B_REFSTORE = 420, B_REFCLEAR,
  B_SETVIEW = 430,
  B_AUTOROT = 440, B_ROT90, B_LANG,
  B_SETSSID = 450, B_SETPASS, B_SETDEF, B_SETSAVE, B_BEEP, B_BFROMM, B_BFROMP, B_BCONTM, B_BCONTP, B_VOLM, B_VOLP,
  B_CAL = 500,
  B_SAVES1P = 600, B_SAVECSV, B_SHOT,
  B_KEY = 800,
  B_KDOT = 810, B_KBS, B_KOK, B_KESC,
  B_TX = 1000,                                   // tastiera a schermo: B_TX + carattere ASCII
  B_TXSHIFT = 1200, B_TXBS, B_TXOK, B_TXESC, B_TXSPACE
};
#define N_TABS 6

// ---------------------------------------------------------------- zone dello schermo
enum { RG_TOP = 1, RG_MAIN = 2, RG_BTN = 4, RG_ALL = 7 };
static uint8_t uiDirtyMask = RG_ALL;
static bool    uiDirty = true;         // compatibilita': "ridisegna tutto"

// ---------------------------------------------------------------- layout
static int SCR_W = 1280, SCR_H = 720;
static bool uiPortrait = false;
static int TOP_H = 56, GR_X, GR_Y, GR_W, GR_H, PN_X, PN_Y, PN_W, PN_H, BT_Y, BT_H, BT_ROWS;
static bool bgValid = false;
static void uiLayout() {
  SCR_W = M5.Display.width(); SCR_H = M5.Display.height();
  uiPortrait = SCR_H > SCR_W;
  GR_X = 0; GR_Y = TOP_H;
  if (!uiPortrait) {
    BT_ROWS = 1; BT_H = 84;
    GR_W = SCR_W - 350; GR_H = SCR_H - TOP_H - BT_H;
    PN_X = GR_W; PN_Y = GR_Y; PN_W = 350; PN_H = GR_H;
  } else {
    BT_ROWS = 2; BT_H = 160;
    GR_W = SCR_W; GR_H = 560;
    PN_X = 0; PN_Y = GR_Y + GR_H; PN_W = SCR_W; PN_H = SCR_H - BT_H - PN_Y;
  }
  BT_Y = SCR_H - BT_H;
  bgc.deleteSprite();
  bgc.setColorDepth(16);
  bgc.setPsram(true);
  bgc.createSprite(GR_W, GR_H);
  bgValid = false;
}

// ---------------------------------------------------------------- stato UI
static int  uiView = 0;            // 0 SWR, 1 Return loss, 2 R/X/|Z|, 3 Smith
static const char *VIEW_NAMES[] = {"SWR", "RL", "R / X", "SMITH"};
static int  uiCursor = -1;
static uint32_t uiShownId = 0xFFFFFFFF, uiLastStatus = 0, uiLastMain = 0;
static String uiNet = "", uiUrl = "", uiWifiQR = "";
static int  uiMenu = -1;
static int  kpTarget = 0;
static String kpBuf;
static String uiNote = "";
static uint16_t calDone = 0;
static bool sdOk = false;
static bool shotPending = false;
static bool dragging = false;
static Sweep swRef;
static bool  refValid = false;
static int  uiRot = 3;
static bool uiAutoRot = true;

static void (*uiOnBtn)(int) = nullptr;
static void (*uiOnFreq)(int, double) = nullptr;
static void (*uiOnShot)() = nullptr;
static void (*uiOnLang)() = nullptr;

// ---------------------------------------------------------------- impostazioni rete e bip
#define AP_SSID_DEF "nanoTab"
#define AP_PASS_DEF "nanovna73"
static String  apSsid = AP_SSID_DEF, apPass = AP_PASS_DEF;   // rete creata dal Tab5 (salvate)
static String  setSsid, setPass;                             // valori in modifica nella scheda
static int     txTarget = 0;                                 // tastiera a schermo: 1 nome rete, 2 password
static String  txBuf;
static bool    txShift = false;
static bool    beepOn = false;
static uint8_t beepVol = 6;      // 1..10
static uint8_t beepFrom = 30;    // SWR x10: sotto questo valore iniziano i bip (3.0)
static uint8_t beepCont = 12;    // SWR x10: sotto questo valore suono continuo (1.2)
static void (*uiOnNetSave)() = nullptr;    // salva nome/password e riavvia (file principale)
static void (*uiOnBeepSave)() = nullptr;   // salva bip, soglie e volume (file principale)

static const char *tabName(int i) {
  switch (i) {
    case 0: return "SWEEP";
    case 1: return TR("VISTA", "VIEW");
    case 2: return TR("CALIBRAZ.", "CALIBRATE");
    case 3: return "FILE";
    case 4: return "WIFI";
    default: return TR("IMPOSTAZ.", "SETTINGS");
  }
}

// ---------------------------------------------------------------- utilita'
static String fmtMHz(double hz, int dec) {
  char b[24]; snprintf(b, sizeof(b), "%.*f", dec, hz / 1e6); return String(b);
}
static int decFor(double span) {
  if (span >= 10e6) return 1;
  if (span >= 1e6)  return 2;
  if (span >= 100e3) return 3;
  return 4;
}

// invia allo schermo solo le righe y0..y0+h della tela
static void pushBand(int y0, int h) {
  if (y0 < 0) { h += y0; y0 = 0; }
  if (y0 + h > SCR_H) h = SCR_H - y0;
  if (h <= 0) return;
  uint16_t *buf = (uint16_t *)cv.getBuffer();
  if (!buf) { cv.pushSprite(0, 0); return; }
  M5.Display.pushImage(0, y0, SCR_W, h, (const lgfx::swap565_t *)(buf + (size_t)y0 * SCR_W));
}

// ---------------------------------------------------------------- registro tasti
struct UBtn { int16_t x, y, w, h; int id; uint8_t rg; uint16_t col; const lgfx::IFont *font; String label; };
static UBtn ubtn[96];
static int  nub = 0;
static uint8_t curRg = RG_MAIN;
static void btnClear(uint8_t rg) {
  int j = 0;
  for (int i = 0; i < nub; i++) if (ubtn[i].rg != rg) { if (j != i) ubtn[j] = ubtn[i]; j++; }
  nub = j;
}
static void btnPaint(int x, int y, int w, int h, uint16_t col, const String &t, const lgfx::IFont *font) {
  cv.fillRoundRect(x + 3, y + 3, w - 6, h - 6, 10, col);
  cv.setFont(font);
  cv.setTextColor(C_TXT);
  cv.setTextDatum(middle_center);
  cv.drawString(t, x + w / 2, y + h / 2);
}
static void btn(int x, int y, int w, int h, int id, const String &t, uint16_t col = C_BTN,
                const lgfx::IFont *font = &fonts::FreeSansBold12pt7b) {
  btnPaint(x, y, w, h, col, t, font);
  if (nub < 96) ubtn[nub++] = {(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, id, curRg, col, font, t};
}
static int btnHitIdx(int px, int py) {
  for (int i = nub - 1; i >= 0; i--)
    if (px >= ubtn[i].x && px < ubtn[i].x + ubtn[i].w && py >= ubtn[i].y && py < ubtn[i].y + ubtn[i].h) return i;
  return -1;
}
// illumina subito il tasto toccato (riscontro immediato)
static void btnFlash(int i) {
  const UBtn &b = ubtn[i];
  btnPaint(b.x, b.y, b.w, b.h, C_BTNHIT, b.label, b.font);
  pushBand(b.y, b.h);
}

// ---------------------------------------------------------------- barra alta
static void uiTop() {
  cv.fillRect(0, 0, SCR_W, TOP_H, C_BAR);
  cv.setFont(&fonts::FreeSansBold18pt7b);
  cv.setTextColor(C_TRACE);
  cv.setTextDatum(middle_left);
  cv.drawString("nano", 16, TOP_H / 2);
  cv.setTextColor(C_TRACE2);
  cv.drawString("Tab", 16 + cv.textWidth("nano"), TOP_H / 2);
  cv.setFont(&fonts::FreeSans12pt7b);
  cv.setTextColor(C_DIM);
  cv.drawString(FW_VERSION, 190, TOP_H / 2);
  int xm = uiPortrait ? 270 : 300;
  if (beepOn && !uiPortrait) {                // indicatore bip acceso (solo in orizzontale, in verticale manca lo spazio)
    int xb = 190 + cv.textWidth(FW_VERSION) + 12;
    cv.setFont(&fonts::FreeSansBold9pt7b); cv.setTextColor(C_OK);
    cv.drawString("BIP", xb, TOP_H / 2);
    cv.setFont(&fonts::FreeSans12pt7b);
  }
  cv.fillCircle(xm, TOP_H / 2, 9, vnaConnected ? C_OK : C_BAD);
  cv.setTextColor(C_TXT);
  String m = vnaMsg;
  if (vnaConnected && swLast.n && !uiPortrait) m += "   " + String(sweepMs) + " ms";
  if (uiPortrait && m.length() > 20) m = m.substring(0, 20);
  cv.drawString(m, xm + 18, TOP_H / 2);
  cv.setTextColor(C_TRACE2);
  cv.setTextDatum(middle_right);
  if (uiPortrait) cv.setFont(&fonts::FreeSans9pt7b);
  cv.drawString(uiNet, SCR_W - 12, TOP_H / 2);
}

// ---------------------------------------------------------------- grafici cartesiani
#define PL_L  (GR_X + 70)
#define PL_R  (GR_X + GR_W - 20)
#define PL_T  (GR_Y + 20)
#define PL_B  (GR_Y + GR_H - 46)

static int xOfF(double f, double f0, double f1) {
  if (f1 <= f0) return PL_L;
  return PL_L + (int)((f - f0) / (f1 - f0) * (PL_R - PL_L));
}
static int yOfV(float v, float v0, float v1) {
  if (v < v0) v = v0;
  if (v > v1) v = v1;
  return PL_B - (int)((v - v0) / (v1 - v0) * (PL_B - PL_T));
}
static float valOf(const Sweep &s, int i, int k) {
  if (k == 0) return swrOf(s.re[i], s.im[i]);
  if (k == 1) return -rlOf(s.re[i], s.im[i]);
  float R, X; zOf(s.re[i], s.im[i], R, X);
  if (k == 2) return R;
  if (k == 3) return X;
  return sqrtf(R * R + X * X);
}
static void plotSeries(const Sweep &s, int k, float v0, float v1, double f0, double f1, uint16_t col, bool ref) {
  int px = 0, py = 0;
  for (int i = 0; i < s.n; i++) {
    int x = xOfF(s.f[i], f0, f1), y = yOfV(valOf(s, i, k), v0, v1);
    if (i && (!ref || ((i / 3) & 1) == 0)) {
      cv.drawLine(px, py, x, y, col);
      if (!ref) cv.drawLine(px, py + 1, x, y + 1, col);
    }
    px = x; py = y;
  }
}
static void freqAxis(double f0, double f1) {
  int dec = decFor(f1 - f0);
  cv.setFont(&fonts::FreeSans9pt7b);
  cv.setTextColor(C_DIM);
  cv.setTextDatum(top_center);
  for (int k = 0; k <= 5; k++) {
    double f = f0 + (f1 - f0) * k / 5;
    int x = xOfF(f, f0, f1);
    cv.drawFastVLine(x, PL_T, PL_B - PL_T, C_GRID);
    cv.drawString(fmtMHz(f, dec), x, PL_B + 8);
  }
  cv.setTextDatum(top_right);
  cv.drawString("MHz", PL_R, PL_B + 26);
}
static void bandShade(double f0, double f1) {
  if (cfg.band < 0 || cfg.band >= NBANDS || !strcmp(BANDS[cfg.band].name, "HF")) return;
  int x0 = xOfF(max((double)BANDS[cfg.band].lo, f0), f0, f1);
  int x1 = xOfF(min((double)BANDS[cfg.band].hi, f1), f0, f1);
  if (x1 > x0) cv.fillRect(x0, PL_T, x1 - x0, PL_B - PL_T, C_BAND);
}
static void markerLine(int i, double f0, double f1, uint16_t col) {
  if (i < 0 || i >= swLast.n) return;
  int x = xOfF(swLast.f[i], f0, f1);
  for (int y = PL_T; y < PL_B; y += 6) cv.drawFastVLine(x, y, 3, col);
}
static void hGrid(const float *lv, int n, float v0, float v1, float strong, int dec) {
  cv.setFont(&fonts::FreeSans9pt7b);
  cv.setTextDatum(middle_right);
  for (int j = 0; j < n; j++) {
    int y = yOfV(lv[j], v0, v1);
    cv.drawFastHLine(PL_L, y, PL_R - PL_L, (lv[j] == strong) ? C_AXIS : C_GRID);
    cv.setTextColor(C_DIM);
    cv.drawString(String(lv[j], dec), PL_L - 8, y);
  }
}

// ---------------------------------------------------------------- Smith
static int smCx, smCy, smR;
static void smPt(float gr, float gi, int &x, int &y) { x = smCx + (int)(gr * smR); y = smCy - (int)(gi * smR); }
static void smZ(float r, float x, int &px, int &py) {
  float dr = (r + 1) * (r + 1) + x * x;
  smPt((r * r + x * x - 1) / dr, 2 * x / dr, px, py);
}
static void smithGrid(M5Canvas &c, int cx, int cy, int r, uint16_t grid, uint16_t axis) {
  smCx = cx; smCy = cy; smR = r;
  c.drawCircle(cx, cy, r, axis);
  c.drawFastHLine(cx - r, cy, 2 * r, grid);
  const float rs[] = {0.2f, 0.5f, 1.0f, 2.0f, 5.0f};
  for (float rr : rs) {
    int px = 0, py = 0;
    for (int k = 0; k <= 120; k++) {
      float x = tanf((k / 120.0f - 0.5f) * 3.1f) * 8;
      int qx, qy; smZ(rr, x, qx, qy);
      if (k) c.drawLine(px, py, qx, qy, rr == 1.0f ? axis : grid);
      px = qx; py = qy;
    }
  }
  for (float x : rs) for (int sg = -1; sg <= 1; sg += 2) {
    int px = 0, py = 0;
    for (int k = 0; k <= 80; k++) {
      float rr = powf(10, -2 + k * 4.0f / 80);
      int qx, qy; smZ(rr, sg * x, qx, qy);
      if (k) c.drawLine(px, py, qx, qy, grid);
      px = qx; py = qy;
    }
  }
}

// ---------------------------------------------------------------- sfondo del grafico in cache
struct GKey { int view, band, w, h; double f0, f1; float v0, v1; };
static GKey gk;
static bool gkEq(const GKey &a, const GKey &b) {
  return a.view == b.view && a.band == b.band && a.w == b.w && a.h == b.h &&
         a.f0 == b.f0 && a.f1 == b.f1 && a.v0 == b.v0 && a.v1 == b.v1;
}
static void bgCopy(bool save) {                    // save: tela -> cache, altrimenti cache -> tela
  uint16_t *s = (uint16_t *)cv.getBuffer(), *c = (uint16_t *)bgc.getBuffer();
  if (!s || !c) return;
  for (int y = 0; y < GR_H; y++) {
    uint16_t *row = s + (size_t)(GR_Y + y) * SCR_W + GR_X, *crow = c + (size_t)y * GR_W;
    if (save) memcpy(crow, row, GR_W * 2); else memcpy(row, crow, GR_W * 2);
  }
}

static void uiGraph() {
  const Sweep &s = swLast;
  double f0 = s.f[0], f1 = s.f[s.n - 1];
  bool ref = refValid && swRef.n > 1;
  float v0 = 0, v1 = 1, lv[24]; int nlv = 0; float strong = 0; int dec = 0;
  if (uiView == 0) { v0 = 1; v1 = 5; const float l[] = {1, 1.5f, 2, 3, 4, 5}; nlv = 6; memcpy(lv, l, sizeof(l)); strong = 2; dec = 1; }
  else if (uiView == 1) { v0 = -40; v1 = 0; const float l[] = {-40, -30, -20, -14, -10, -6, 0}; nlv = 7; memcpy(lv, l, sizeof(l)); strong = -10; }
  else if (uiView == 2) {
    float vmin = 0, vmax = 100;
    for (int pass = 0; pass < (ref ? 2 : 1); pass++) {
      const Sweep &q = pass ? swRef : s;
      for (int i = 0; i < q.n; i++) {
        float R = constrain(valOf(q, i, 2), -2000.0f, 2000.0f), X = constrain(valOf(q, i, 3), -2000.0f, 2000.0f);
        float Z = min(valOf(q, i, 4), 2000.0f);
        vmin = min(vmin, min(R, X)); vmax = max(vmax, max(R, max(X, Z)));
      }
    }
    const float stepTab[] = {10, 20, 25, 50, 100, 200, 250, 500, 1000};
    float step = 1000;
    for (float st : stepTab) if ((vmax - vmin) / st <= 8) { step = st; break; }
    v0 = floorf(vmin / step) * step; v1 = ceilf(vmax / step) * step;
    for (float v = v0; v <= v1 + 0.1f && nlv < 24; v += step) lv[nlv++] = v;
  }
  GKey k = {uiView, cfg.band, GR_W, GR_H, uiView == 3 ? 0.0 : f0, uiView == 3 ? 0.0 : f1, v0, v1};
  if (bgValid && gkEq(k, gk)) bgCopy(false);
  else {
    cv.fillRect(GR_X, GR_Y, GR_W, GR_H, C_BG);
    if (uiView == 3) smithGrid(cv, GR_X + GR_W / 2, GR_Y + GR_H / 2, min(GR_W, GR_H) / 2 - 24, C_GRID, C_AXIS);
    else { bandShade(f0, f1); hGrid(lv, nlv, v0, v1, strong, dec); freqAxis(f0, f1); }
    bgCopy(true); gk = k; bgValid = true;
  }
  if (uiView == 3) {                                       // carta di Smith
    smCx = GR_X + GR_W / 2; smCy = GR_Y + GR_H / 2; smR = min(GR_W, GR_H) / 2 - 24;
    auto trace = [](const Sweep &q, uint16_t col, bool isRef) {
      int px = 0, py = 0;
      for (int i = 0; i < q.n; i++) {
        int x, y; smPt(q.re[i], q.im[i], x, y);
        if (i && (!isRef || ((i / 3) & 1) == 0)) { cv.drawLine(px, py, x, y, col); if (!isRef) cv.drawLine(px + 1, py, x + 1, y, col); }
        px = x; py = y;
      }
    };
    if (ref) trace(swRef, C_REF, true);
    trace(s, C_TRACE, false);
    if (an.valid) { int x, y; smPt(s.re[an.iMin], s.im[an.iMin], x, y); cv.fillCircle(x, y, 7, C_MARK); }
    if (uiCursor >= 0 && uiCursor < s.n) { int x, y; smPt(s.re[uiCursor], s.im[uiCursor], x, y); cv.drawCircle(x, y, 9, C_CUR); cv.drawCircle(x, y, 10, C_CUR); }
    cv.setFont(&fonts::FreeSans9pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(top_left);
    cv.drawString(fmtMHz(f0, 3) + " - " + fmtMHz(f1, 3) + " MHz", GR_X + 16, GR_Y + 12);
    return;
  }
  if (uiView == 0)      { if (ref) plotSeries(swRef, 0, v0, v1, f0, f1, C_REF, true); plotSeries(s, 0, v0, v1, f0, f1, C_TRACE, false); }
  else if (uiView == 1) { if (ref) plotSeries(swRef, 1, v0, v1, f0, f1, C_REF, true); plotSeries(s, 1, v0, v1, f0, f1, C_TRACE, false); }
  else {
    if (ref) { plotSeries(swRef, 4, v0, v1, f0, f1, C_REF, true); plotSeries(swRef, 2, v0, v1, f0, f1, C_REF, true); }
    plotSeries(s, 4, v0, v1, f0, f1, C_TXT, false);
    plotSeries(s, 3, v0, v1, f0, f1, C_TRACE2, false);
    plotSeries(s, 2, v0, v1, f0, f1, C_TRACE, false);
  }
  if (an.valid) markerLine(an.iMin, f0, f1, C_MARK);
  if (uiCursor >= 0) markerLine(uiCursor, f0, f1, C_CUR);
  cv.setFont(&fonts::FreeSans9pt7b);
  cv.setTextDatum(top_left);
  if (uiView == 2) {
    cv.setTextColor(C_TRACE);  cv.drawString("R", PL_L + 6, PL_T + 4);
    cv.setTextColor(C_TRACE2); cv.drawString("X", PL_L + 30, PL_T + 4);
    cv.setTextColor(C_TXT);    cv.drawString("|Z|  (ohm)", PL_L + 54, PL_T + 4);
  } else {
    cv.setTextColor(C_TRACE);
    cv.drawString(uiView == 0 ? "SWR" : "S11 (dB)", PL_L + 6, PL_T + 4);
  }
  if (ref) { cv.setTextColor(C_REF); cv.setTextDatum(top_right); cv.drawString(TR("- - - riferimento", "- - - reference"), PL_R - 6, PL_T + 4); }
}

// ---------------------------------------------------------------- pannello letture
static int pnlCol = 0;
static void pnlRow(int &y, const char *lab, const String &val, uint16_t col, bool big = false) {
  int need = big ? 66 : 50;
  if (y + need > PN_Y + PN_H - 30 && uiPortrait && pnlCol == 0) { pnlCol = 1; y = PN_Y + 14; }
  int x = PN_X + 18 + pnlCol * (PN_W / 2);
  cv.setFont(&fonts::FreeSans9pt7b);
  cv.setTextColor(C_DIM); cv.setTextDatum(top_left);
  cv.drawString(lab, x, y);
  y += 20;
  cv.setFont(big ? &fonts::FreeSansBold24pt7b : &fonts::FreeSansBold12pt7b);
  cv.setTextColor(col);
  cv.drawString(val, x, y);
  y += big ? 46 : 30;
}
static void uiPanel() {
  pnlCol = 0;
  cv.fillRect(PN_X, PN_Y, PN_W, PN_H, C_MENU);
  if (uiPortrait) cv.drawFastHLine(PN_X, PN_Y, PN_W, C_GRID); else cv.drawFastVLine(PN_X, PN_Y, PN_H, C_GRID);
  int y = PN_Y + 14;
  if (!an.valid) {
    cv.setFont(&fonts::FreeSans12pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(top_left);
    cv.drawString(TR("Nessun dato", "No data"), PN_X + 18, y);
    return;
  }
  const Sweep &s = swLast;
  int dec = decFor(s.f[s.n - 1] - s.f[0]) + 1;
  pnlRow(y, TR("RISONANZA (SWR min)", "RESONANCE (min SWR)"), fmtMHz(an.fMin, dec) + " MHz", C_TRACE, true);
  uint16_t sc = an.swrMin <= 1.5f ? C_OK : (an.swrMin <= 2.0f ? C_TRACE : C_BAD);
  pnlRow(y, "SWR", String(an.swrMin, 2), sc, true);
  char b[64];
  snprintf(b, sizeof(b), "%.1f %c j%.1f ohm", an.R, an.X < 0 ? '-' : '+', fabsf(an.X));
  pnlRow(y, TR("IMPEDENZA", "IMPEDANCE"), b, C_TXT);
  snprintf(b, sizeof(b), "|Z| %.1f   RL %.1f dB", an.Z, an.RL);
  pnlRow(y, "", b, C_TXT);
  if (an.bw2) snprintf(b, sizeof(b), "%.1f kHz", (an.bw2hi - an.bw2lo) / 1e3); else strcpy(b, "-");
  pnlRow(y, TR("BANDA SWR < 2", "BANDWIDTH SWR < 2"), b, C_TXT);
  if (an.bw15) snprintf(b, sizeof(b), "%.1f kHz", (an.bw15hi - an.bw15lo) / 1e3); else strcpy(b, "-");
  pnlRow(y, TR("BANDA SWR < 1.5", "BANDWIDTH SWR < 1.5"), b, C_TXT);
  if (uiCursor >= 0 && uiCursor < s.n) {
    float R, X; zOf(s.re[uiCursor], s.im[uiCursor], R, X);
    snprintf(b, sizeof(b), "%s MHz  SWR %.2f", fmtMHz(s.f[uiCursor], dec).c_str(), swrOf(s.re[uiCursor], s.im[uiCursor]));
    pnlRow(y, TR("CURSORE", "CURSOR"), b, C_CUR);
    snprintf(b, sizeof(b), "%.1f %c j%.1f ohm", R, X < 0 ? '-' : '+', fabsf(X));
    pnlRow(y, "", b, C_CUR);
  }
  cv.setFont(&fonts::FreeSans9pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(bottom_left);
  snprintf(b, sizeof(b), TR("%d punti   sweep #%lu", "%d points   sweep #%lu"), s.n, (unsigned long)s.id);
  cv.drawString(b, PN_X + 18, PN_Y + PN_H - 8);
}

// ---------------------------------------------------------------- barra tasti in basso
#define NBTN (NBANDS + 3)
static void uiButtons() {
  cv.fillRect(0, BT_Y, SCR_W, BT_H, C_BG);
  int perRow = (NBTN + BT_ROWS - 1) / BT_ROWS;
  int w = SCR_W / perRow, h = BT_H / BT_ROWS;
  for (int i = 0; i < NBTN; i++) {
    int x = (i % perRow) * w, y = BT_Y + (i / perRow) * h;
    if (i < NBANDS) btn(x, y, w, h, B_BAND + i, BANDS[i].name, cfg.band == i ? C_BTNON : C_BTN);
    else if (i == NBANDS) btn(x, y, w, h, B_RUN, cfg.run ? "RUN" : "HOLD", cfg.run ? C_BTNON : C_BTN);
    else if (i == NBANDS + 1) btn(x, y, w, h, B_VIEW, VIEW_NAMES[uiView]);
    else btn(x, y, w, h, B_MENU, "MENU", uiMenu >= 0 ? C_BTNON : 0x6180);
  }
}

// ---------------------------------------------------------------- menu
static int MX, MY, MW, MH;
static void mText(int &y, const String &t, uint16_t col = C_TXT, const lgfx::IFont *f = &fonts::FreeSans12pt7b) {
  cv.setFont(f); cv.setTextColor(col); cv.setTextDatum(top_left);
  cv.drawString(t, MX + 20, y);
  y += (int)cv.fontHeight() + 8;
}
static int mRow(int y, int n, const int *ids, const String *labels, const uint16_t *cols, int h = 78) {
  int w = (MW - 24) / n;
  for (int i = 0; i < n; i++) btn(MX + 12 + i * w, y, w, h, ids[i], labels[i], cols ? cols[i] : C_BTN);
  return y + h + 4;
}

static void kpDraw(int y) {
  mText(y, kpTarget == 1 ? TR("Frequenza di INIZIO (MHz)", "START frequency (MHz)")
                         : TR("Frequenza di FINE (MHz)", "STOP frequency (MHz)"), C_DIM);
  cv.fillRoundRect(MX + 12, y, MW - 24, 70, 10, C_BG);
  cv.setFont(&fonts::FreeSansBold24pt7b); cv.setTextColor(C_TRACE); cv.setTextDatum(middle_left);
  cv.drawString(kpBuf + "_", MX + 30, y + 35);
  y += 80;
  const char *rows[4][4] = {{"7", "8", "9", "<"}, {"4", "5", "6", "."}, {"1", "2", "3", "0"}, {"", "", "", ""}};
  int w = (MW - 24) / 4, h = min(80, (MY + MH - y) / 4);
  for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) {
    const char *t = rows[r][c];
    int id = (t[0] >= '0' && t[0] <= '9') ? B_KEY + (t[0] - '0') : (t[0] == '.' ? B_KDOT : B_KBS);
    btn(MX + 12 + c * w, y + r * h, w, h, id, t, C_BTN, &fonts::FreeSansBold18pt7b);
  }
  btn(MX + 12, y + 3 * h, w * 2, h, B_KESC, TR("ANNULLA", "CANCEL"), C_BTN, &fonts::FreeSansBold18pt7b);
  btn(MX + 12 + 2 * w, y + 3 * h, w * 2, h, B_KOK, "OK", C_BTNOK, &fonts::FreeSansBold18pt7b);
}

static void menuSweep() {
  int y = MY + 10;
  if (kpTarget) { kpDraw(y); return; }
  int dec = decFor((double)cfg.stop - cfg.start) + 1;
  { int ids[] = {B_EDSTART, B_EDSTOP};
    String l[] = {String(TR("Inizio  ", "Start  ")) + fmtMHz(cfg.start, dec), String(TR("Fine  ", "Stop  ")) + fmtMHz(cfg.stop, dec)};
    y = mRow(y, 2, ids, l, nullptr); }
  { int ids[] = {B_ZIN, B_ZOUT, B_CENTER, B_SINGLE};
    String l[] = {"Zoom +", "Zoom -", TR("Centra", "Center"), TR("Singolo", "Single")};
    y = mRow(y, 4, ids, l, nullptr); }
  { int ids[] = {B_SHL, B_SHR, B_RUN};
    String l[] = {TR("<< Sposta", "<< Shift"), TR("Sposta >>", "Shift >>"), cfg.run ? "HOLD" : "RUN"};
    y = mRow(y, 3, ids, l, nullptr); }
  y += 6;
  mText(y, TR("Punti per sweep", "Points per sweep"), C_DIM, &fonts::FreeSans9pt7b);
  { static const int P[] = {51, 101, 201, 401, 801, 1001};
    int ids[6]; String l[6]; uint16_t c[6];
    for (int i = 0; i < 6; i++) { ids[i] = B_PTS + i; l[i] = String(P[i]); c[i] = cfg.points == P[i] ? C_BTNON : C_BTN; }
    y = mRow(y, 6, ids, l, c); }
}

static void menuView() {
  int y = MY + 10;
  if (refValid) mText(y, String(TR("Traccia memorizzata: ", "Stored trace: ")) + fmtMHz(swRef.f[0], 3) + " - " + fmtMHz(swRef.f[swRef.n - 1], 3) + " MHz", C_REF);
  else mText(y, TR("Nessuna traccia memorizzata", "No stored trace"), C_DIM);
  { int ids[] = {B_REFSTORE, B_REFCLEAR};
    String l[] = {TR("Memorizza traccia", "Store trace"), TR("Cancella traccia", "Clear trace")};
    y = mRow(y, 2, ids, l, nullptr); }
  y += 6;
  mText(y, TR("Grafico", "Chart"), C_DIM, &fonts::FreeSans9pt7b);
  { int ids[4]; String l[4]; uint16_t c[4];
    for (int i = 0; i < 4; i++) { ids[i] = B_SETVIEW + i; l[i] = VIEW_NAMES[i]; c[i] = uiView == i ? C_BTNON : C_BTN; }
    y = mRow(y, 4, ids, l, c); }
  y += 6;
  mText(y, TR("Schermo e lingua", "Screen and language"), C_DIM, &fonts::FreeSans9pt7b);
  { int ids[] = {B_AUTOROT, B_ROT90, B_LANG};
    String l[] = {uiAutoRot ? TR("Rotazione auto: SI", "Auto rotate: ON") : TR("Rotazione auto: NO", "Auto rotate: OFF"),
                  TR("Ruota 90 gradi", "Rotate 90 deg"), uiLang ? "Language: ENGLISH" : "Lingua: ITALIANO"};
    uint16_t c[] = {(uint16_t)(uiAutoRot ? C_BTNON : C_BTN), C_BTN, C_BTNON};
    y = mRow(y, 3, ids, l, c); }
}

static void menuCal() {
  int y = MY + 10;
  mText(y, TR("Collega ogni standard a CH0 (THRU tra CH0 e CH1) e premi il tasto.",
              "Connect each standard to CH0 (THRU between CH0 and CH1) and press the button."), C_DIM, &fonts::FreeSans9pt7b);
  mText(y, TR("Il passo 1 mette in HOLD le misure e imposta l'intervallo attuale sul NanoVNA.",
              "Step 1 puts measurements on HOLD and sets the current range on the NanoVNA."), C_DIM, &fonts::FreeSans9pt7b);
  auto col = [](int k) -> uint16_t { return (calDone >> k) & 1 ? C_BTNOK : C_BTN; };
  { int ids[] = {B_CAL + 0, B_CAL + 1};
    String l[] = {TR("1. Prepara", "1. Prepare"), "2. RESET"};
    uint16_t c[] = {col(0), col(1)};
    y = mRow(y, 2, ids, l, c); }
  { int ids[] = {B_CAL + 2, B_CAL + 3, B_CAL + 4, B_CAL + 5};
    String l[] = {"3. OPEN", "4. SHORT", "5. LOAD", "6. THRU"};
    uint16_t c[] = {col(2), col(3), col(4), col(5)};
    y = mRow(y, 4, ids, l, c); }
  { int ids[] = {B_CAL + 6, B_CAL + 7, B_CAL + 8};
    String l[] = {"7. DONE", TR("8. SALVA slot 0", "8. SAVE slot 0"), TR("Richiama slot 0", "Recall slot 0")};
    uint16_t c[] = {col(6), col(7), C_BTN};
    y = mRow(y, 3, ids, l, c); }
  y += 4;
  int maxLines = max(1, (MY + MH - y) / 20);
  int p = conBuf.length(), lines = 0;
  while (p > 1 && lines < maxLines) { p = conBuf.lastIndexOf('\n', p - 2); lines++; if (p < 0) { p = 0; break; } }
  String tail = conBuf.substring(p);
  cv.setFont(&fonts::FreeMono9pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(top_left);
  int start = 0;
  while (start < (int)tail.length() && y < MY + MH - 18) {
    int e = tail.indexOf('\n', start); if (e < 0) e = tail.length();
    String ln = tail.substring(start, e); ln.trim();
    if (ln.length()) { cv.drawString(ln, MX + 20, y); y += 20; }
    start = e + 1;
  }
}

static void menuFile() {
  int y = MY + 10;
  mText(y, sdOk ? TR("microSD pronta: i file vanno nella cartella /NANOTAB", "microSD ready: files are saved in /NANOTAB")
                : TR("microSD non trovata", "microSD not found"), sdOk ? C_OK : C_BAD);
  { int ids[] = {B_SAVES1P, B_SAVECSV, B_SHOT};
    String l[] = {TR("Salva .s1p", "Save .s1p"), TR("Salva .csv", "Save .csv"), TR("Foto schermo", "Screenshot")};
    y = mRow(y, 3, ids, l, nullptr); }
  y += 10;
  mText(y, TR(".s1p = Touchstone (si apre con NanoVNA-Saver, Sim-Smith, ecc.)", ".s1p = Touchstone (opens in NanoVNA-Saver, Sim-Smith, etc.)"), C_DIM, &fonts::FreeSans9pt7b);
  mText(y, TR(".csv = tabella per Excel: frequenza, SWR, R, X, return loss", ".csv = spreadsheet table: frequency, SWR, R, X, return loss"), C_DIM, &fonts::FreeSans9pt7b);
  mText(y, TR("Foto schermo = immagine .bmp della schermata (senza menu)", "Screenshot = .bmp image of the screen (without menu)"), C_DIM, &fonts::FreeSans9pt7b);
}

static void menuWifi() {
  int y = MY + 10;
  mText(y, uiNet, C_TRACE2, &fonts::FreeSansBold12pt7b);
  int qs = min(300, min(MH - 110, (MW - 60) / 2));
  int qy = y + 30;
  cv.setFont(&fonts::FreeSans12pt7b); cv.setTextDatum(top_center); cv.setTextColor(C_TXT);
  if (uiWifiQR.length()) {
    int x1 = MX + MW / 4 - qs / 2, x2 = MX + 3 * MW / 4 - qs / 2;
    cv.drawString(TR("1. Collegati alla rete", "1. Join the network"), x1 + qs / 2, y);
    cv.fillRect(x1 - 8, qy - 8, qs + 16, qs + 16, TFT_WHITE);
    cv.qrcode(uiWifiQR.c_str(), x1, qy, qs, 4);
    cv.drawString(TR("2. Apri la pagina", "2. Open the page"), x2 + qs / 2, y);
    cv.fillRect(x2 - 8, qy - 8, qs + 16, qs + 16, TFT_WHITE);
    cv.qrcode(uiUrl.c_str(), x2, qy, qs, 3);
  } else {
    int x = MX + MW / 2 - qs / 2;
    cv.drawString(TR("Inquadra con il telefono per aprire la pagina", "Scan with your phone to open the page"), MX + MW / 2, y);
    cv.fillRect(x - 8, qy - 8, qs + 16, qs + 16, TFT_WHITE);
    cv.qrcode(uiUrl.c_str(), x, qy, qs, 3);
  }
  cv.setFont(&fonts::FreeSans9pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(top_center);
  cv.drawString(uiUrl + TR("    -   la rete di casa si imposta dalla pagina web (WiFi)", "    -   set your home network from the web page (WiFi)"),
                MX + MW / 2, qy + qs + 16);
}

// tastiera a schermo per nome rete e password
static void txDraw(int y) {
  mText(y, txTarget == 1 ? TR("Nome della rete (1-31 caratteri)", "Network name (1-31 characters)")
                         : TR("Password (8-63 caratteri, vuota = rete aperta)", "Password (8-63 characters, empty = open network)"), C_DIM);
  cv.fillRoundRect(MX + 12, y, MW - 24, 60, 10, C_BG);
  cv.setFont(&fonts::FreeSansBold18pt7b); cv.setTextColor(C_TRACE); cv.setTextDatum(middle_left);
  cv.drawString(txBuf + "_", MX + 30, y + 30);
  y += 68;
  static const char *rows[4] = {"1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm_.@"};
  int w = (MW - 24) / 10, h = min(72, (MY + MH - y) / 5);
  for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) {
    char ch = rows[r][c];
    if (txShift) ch = (ch >= 'a' && ch <= 'z') ? ch - 32 : (ch == '-' ? '!' : ch == '_' ? '#' : ch == '.' ? ',' : ch == '@' ? '?' : ch);
    char t[2] = {ch, 0};
    btn(MX + 12 + c * w, y + r * h, w, h, B_TX + ch, t, C_BTN, &fonts::FreeSansBold12pt7b);
  }
  int yy = y + 4 * h, w5 = (MW - 24) / 5;
  btn(MX + 12,          yy, w5, h, B_TXSHIFT, txShift ? "abc" : "ABC", txShift ? C_BTNON : C_BTN, &fonts::FreeSansBold12pt7b);
  btn(MX + 12 + w5,     yy, w5, h, B_TXSPACE, TR("spazio", "space"), C_BTN, &fonts::FreeSansBold12pt7b);
  btn(MX + 12 + 2 * w5, yy, w5, h, B_TXBS, "<-", C_BTN, &fonts::FreeSansBold12pt7b);
  btn(MX + 12 + 3 * w5, yy, w5, h, B_TXESC, TR("ANNULLA", "CANCEL"), C_BTN, &fonts::FreeSansBold12pt7b);
  btn(MX + 12 + 4 * w5, yy, w5, h, B_TXOK, "OK", C_BTNOK, &fonts::FreeSansBold12pt7b);
}

static void menuSettings() {
  int y = MY + 10;
  if (txTarget) { txDraw(y); return; }
  bool changed = (setSsid != apSsid || setPass != apPass);
  mText(y, TR("Rete WiFi creata dal Tab5 (attiva quando la rete di casa non c'e')",
              "WiFi network created by the Tab5 (used when the home network is not available)"), C_DIM, &fonts::FreeSans9pt7b);
  { int ids[] = {B_SETSSID, B_SETPASS};
    String l[] = {String(TR("Nome: ", "Name: ")) + setSsid,
                  String("Password: ") + (setPass.length() ? setPass : String(TR("(aperta)", "(open)")))};
    y = mRow(y, 2, ids, l, nullptr, 70); }
  { int ids[] = {B_SETDEF, B_SETSAVE};
    String l[] = {TR("Predefiniti", "Defaults"), TR("Salva e riavvia", "Save and restart")};
    uint16_t c[] = {C_BTN, (uint16_t)(changed ? C_BTNOK : C_BTN)};
    y = mRow(y, 2, ids, l, c, 70); }
  y += 6;
  mText(y, TR("Segnale acustico SWR: bip sempre piu' fitti sotto la prima soglia, continuo sotto la seconda",
              "SWR beeper: faster beeps below the first threshold, continuous tone below the second"), C_DIM, &fonts::FreeSans9pt7b);
  { int ids[] = {B_BEEP, B_VOLM, 0, B_VOLP};
    String l[] = {beepOn ? TR("Bip: ACCESO", "Beep: ON") : TR("Bip: SPENTO", "Beep: OFF"), "-",
                  String("Volume ") + beepVol, "+"};
    uint16_t c[] = {(uint16_t)(beepOn ? C_BTNON : C_BTN), C_BTN, C_MENU, C_BTN};
    y = mRow(y, 4, ids, l, c, 70); }
  { int ids[] = {B_BFROMM, 0, B_BFROMP, B_BCONTM, 0, B_BCONTP};
    String l[] = {"-", String(TR("Bip sotto ", "Beep below ")) + String(beepFrom / 10.0f, 1), "+",
                  "-", String(TR("Continuo ", "Steady ")) + String(beepCont / 10.0f, 1), "+"};
    uint16_t c[] = {C_BTN, C_MENU, C_BTN, C_BTN, C_MENU, C_BTN};
    y = mRow(y, 6, ids, l, c, 70); }
}

static void uiMenuDraw() {
  int x0 = 0, y0 = GR_Y, w = SCR_W, h = BT_Y - GR_Y;
  cv.fillRect(x0, y0, w, h, C_MENU);
  int tw = (w - 90) / N_TABS;
  for (int i = 0; i < N_TABS; i++) btn(x0 + i * tw, y0, tw, 66, B_TAB + i, tabName(i), uiMenu == i ? C_BTNON : C_BTN,
                                  uiPortrait ? &fonts::FreeSansBold9pt7b : &fonts::FreeSansBold12pt7b);
  btn(x0 + w - 90, y0, 90, 66, B_CLOSE, "X", 0x8000);
  MX = x0; MY = y0 + 70; MW = w; MH = h - 70 - (uiNote.length() ? 34 : 0);
  switch (uiMenu) {
    case 0: menuSweep(); break;
    case 1: menuView(); break;
    case 2: menuCal(); break;
    case 3: menuFile(); break;
    case 4: menuWifi(); break;
    case 5: menuSettings(); break;
  }
  if (uiNote.length()) {
    cv.fillRect(x0, y0 + h - 34, w, 34, 0x18E3);
    cv.setFont(&fonts::FreeSans12pt7b); cv.setTextColor(C_TRACE); cv.setTextDatum(middle_center);
    cv.drawString(uiNote, w / 2, y0 + h - 17);
  }
}

// ---------------------------------------------------------------- disegno a zone
static void drawTop()  { uiTop(); pushBand(0, TOP_H); }
static void drawBtns() { btnClear(RG_BTN); curRg = RG_BTN; uiButtons(); pushBand(BT_Y, BT_H); }
static void drawMain() {
  btnClear(RG_MAIN); curRg = RG_MAIN;
  if (uiMenu >= 0) uiMenuDraw();
  else {
    if (swLast.n >= 2) uiGraph();
    else {
      cv.fillRect(GR_X, GR_Y, GR_W, GR_H, C_BG);
      cv.setFont(&fonts::FreeSans18pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(middle_center);
      cv.drawString(vnaConnected ? TR("Misura in corso...", "Measuring...")
                                 : TR("Collega il NanoVNA alla porta USB-A", "Connect the NanoVNA to the USB-A port"),
                    GR_X + GR_W / 2, GR_Y + GR_H / 2);
    }
    uiPanel();
  }
  pushBand(GR_Y, BT_Y - GR_Y);
  uiLastMain = millis();
  if (shotPending && uiMenu < 0) { shotPending = false; if (uiOnShot) uiOnShot(); }
}

// ---------------------------------------------------------------- input: task dedicato
struct TEv { uint8_t type; int16_t x, y; };      // 1 tocco, 2 trascinamento, 3 rilascio
static QueueHandle_t tq = nullptr;
static volatile float imuAx = 0, imuAy = 0, imuAz = 1;
static volatile bool  imuOk = false;

static void inputTask(void *) {
  int16_t lx = -1, ly = -1;
  uint32_t tImu = 0;
  for (;;) {
    M5.update();
    auto d = M5.Touch.getDetail();
    if (d.wasPressed()) {
      TEv e = {1, (int16_t)d.x, (int16_t)d.y}; xQueueSend(tq, &e, 0); lx = d.x; ly = d.y;
    } else if (d.isPressed() && (d.x != lx || d.y != ly)) {
      TEv e = {2, (int16_t)d.x, (int16_t)d.y}; xQueueSend(tq, &e, 0); lx = d.x; ly = d.y;
    }
    if (d.wasReleased()) { TEv e = {3, (int16_t)d.x, (int16_t)d.y}; xQueueSend(tq, &e, 0); lx = ly = -1; }
    if (millis() - tImu > 200) {
      tImu = millis();
      if (M5.Imu.isEnabled()) {
        float a, b, c;
        M5.Imu.update();
        if (M5.Imu.getAccel(&a, &b, &c)) { imuAx = a; imuAy = b; imuAz = c; imuOk = true; }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(8));
  }
}

// ---------------------------------------------------------------- rotazione
static int  rotCand = -1; static uint32_t rotSince = 0;
// Se lo schermo risulta capovolto, scambiare A e B
#define ROT_LAND_A 3
#define ROT_LAND_B 1
#define ROT_PORT_A 0
#define ROT_PORT_B 2
static void uiApplyRotation(int r) {
  uiRot = r & 3;
  M5.Display.setRotation(uiRot);
  cv.deleteSprite();
  uiLayout();
  cv.createSprite(SCR_W, SCR_H);
  btnClear(RG_MAIN); btnClear(RG_BTN);
  uiDirty = true;
}
static void uiRotationLoop() {
  if (!uiAutoRot || !imuOk) return;
  static uint32_t tLast = 0;
  if (millis() - tLast < 200) return;
  tLast = millis();
  float ax = imuAx, ay = imuAy, az = imuAz;
  if (fabsf(az) > 0.8f) { rotCand = -1; return; }
  int want;
  if (fabsf(ax) > fabsf(ay) + 0.25f)      want = (ax > 0) ? ROT_LAND_A : ROT_LAND_B;
  else if (fabsf(ay) > fabsf(ax) + 0.25f) want = (ay > 0) ? ROT_PORT_A : ROT_PORT_B;
  else { rotCand = -1; return; }
  if (want == uiRot || dragging) { rotCand = -1; return; }
  if (want != rotCand) { rotCand = want; rotSince = millis(); return; }
  if (millis() - rotSince > 700) { rotCand = -1; uiApplyRotation(want); }
}

// ---------------------------------------------------------------- segnale acustico SWR
//   SWR >= soglia bip        : silenzio
//   soglia bip .. continuo   : bip sempre piu' fitti e acuti (tipo sensore di parcheggio)
//   SWR < soglia continuo    : suono continuo
static float    bSwr = 99;
static uint32_t bSwrAt = 0, bLastId = 0, bLastBeep = 0;
static bool     bCont = false;
static void beepApplyVolume() { M5.Speaker.setVolume(beepVol * 25); }
static void beepTest() { beepApplyVolume(); M5.Speaker.tone(1400, 80); }
static void uiBeepTick() {
  if (swLast.id != bLastId) {
    bLastId = swLast.id;
    float m = 99;
    for (int i = 0; i < swLast.n; i++) { float v = swrOf(swLast.re[i], swLast.im[i]); if (v < m) m = v; }
    bSwr = m; bSwrAt = millis();
  }
  float sFrom = beepFrom / 10.0f, sCont = beepCont / 10.0f;
  bool active = beepOn && txTarget == 0 && vnaConnected && (millis() - bSwrAt) < 3000 && bSwr < sFrom;
  if (!active) { if (bCont) { M5.Speaker.stop(); bCont = false; } return; }
  if (bSwr < sCont) { if (!bCont) { M5.Speaker.tone(1900, UINT32_MAX); bCont = true; } return; }
  if (bCont) { M5.Speaker.stop(); bCont = false; }
  float t = constrain((sFrom - bSwr) / (sFrom - sCont), 0.0f, 1.0f);
  uint32_t period = 70 + (uint32_t)(830.0f * powf(1.0f - t, 1.6f));   // 900 .. 70 ms
  if (millis() - bLastBeep >= period) {
    bLastBeep = millis();
    M5.Speaker.tone(900 + 900 * t, period > 120 ? 60 : period / 2);
  }
}

// ---------------------------------------------------------------- azioni della UI
static void beepChanged() { if (uiOnBeepSave) uiOnBeepSave(); }

static void uiHandle(int id) {
  uiDirty = true;
  if (id >= B_TAB && id < B_TAB + N_TABS) {
    uiMenu = id - B_TAB; kpTarget = 0; txTarget = 0; uiNote = "";
    if (uiMenu == 5) { setSsid = apSsid; setPass = apPass; }
    return;
  }
  // tastiera a schermo
  if (id >= B_TX && id < B_TX + 128) {
    if (txBuf.length() < (txTarget == 1 ? 31u : 63u)) txBuf += (char)(id - B_TX);
    if (txShift) txShift = false;
    return;
  }
  switch (id) {
    case B_TXSHIFT: txShift = !txShift; return;
    case B_TXSPACE: if (txBuf.length() < (txTarget == 1 ? 31u : 63u)) txBuf += ' '; return;
    case B_TXBS:    if (txBuf.length()) txBuf.remove(txBuf.length() - 1); return;
    case B_TXESC:   txTarget = 0; return;
    case B_TXOK:
      if (txTarget == 1) {
        String t = txBuf; t.trim();
        if (t.length() < 1 || t.length() > 31) { uiNote = TR("Nome rete: da 1 a 31 caratteri", "Network name: 1 to 31 characters"); return; }
        setSsid = t;
      } else {
        if (txBuf.length() > 0 && (txBuf.length() < 8 || txBuf.length() > 63)) { uiNote = TR("Password: 8-63 caratteri oppure vuota", "Password: 8-63 characters or empty"); return; }
        setPass = txBuf;
      }
      txTarget = 0; uiNote = TR("Premi Salva e riavvia per usarla", "Press Save and restart to apply it"); return;
    case B_SETSSID: txTarget = 1; txBuf = setSsid; txShift = false; uiNote = ""; return;
    case B_SETPASS: txTarget = 2; txBuf = setPass; txShift = false; uiNote = ""; return;
    case B_SETDEF:
      setSsid = AP_SSID_DEF; setPass = AP_PASS_DEF; beepFrom = 30; beepCont = 12; beepChanged();
      uiNote = TR("Predefiniti pronti: premi Salva e riavvia", "Defaults ready: press Save and restart"); return;
    case B_SETSAVE:
      if (setSsid == apSsid && setPass == apPass) { uiNote = TR("Nessuna modifica alla rete", "No network changes"); return; }
      if (uiOnNetSave) uiOnNetSave();
      return;
    case B_BEEP:   beepOn = !beepOn; if (beepOn) beepTest(); beepChanged(); return;
    case B_VOLM:   beepVol = max(1, beepVol - 1); beepTest(); beepChanged(); return;
    case B_VOLP:   beepVol = min(10, beepVol + 1); beepTest(); beepChanged(); return;
    case B_BFROMM: if (beepFrom > 15) beepFrom--; if (beepCont >= beepFrom) beepCont = beepFrom - 1; beepChanged(); return;
    case B_BFROMP: if (beepFrom < 99) beepFrom++; beepChanged(); return;
    case B_BCONTM: if (beepCont > 10) beepCont--; beepChanged(); return;
    case B_BCONTP: if (beepCont + 1 < beepFrom) beepCont++; beepChanged(); return;
    case 0: return;                                   // etichette senza azione
  }
  switch (id) {
    case B_MENU:  uiMenu = (uiMenu >= 0) ? -1 : 0; kpTarget = 0; txTarget = 0; uiNote = ""; return;
    case B_CLOSE: uiMenu = -1; kpTarget = 0; txTarget = 0; uiNote = ""; return;
    case B_VIEW:  uiView = (uiView + 1) % 4; return;
    case B_EDSTART: kpTarget = 1; kpBuf = ""; return;
    case B_EDSTOP:  kpTarget = 2; kpBuf = ""; return;
    case B_KDOT: if (kpBuf.indexOf('.') < 0 && kpBuf.length() < 10) kpBuf += '.'; return;
    case B_KBS:  if (kpBuf.length()) kpBuf.remove(kpBuf.length() - 1); return;
    case B_KESC: kpTarget = 0; return;
    case B_KOK: {
      double mhz = atof(kpBuf.c_str());
      if (mhz > 0 && uiOnFreq) uiOnFreq(kpTarget, mhz * 1e6);
      kpTarget = 0; return;
    }
    case B_REFSTORE:
      if (swLast.n > 1) { memcpy(&swRef, &swLast, sizeof(Sweep)); refValid = true; uiNote = TR("Traccia memorizzata", "Trace stored"); }
      return;
    case B_REFCLEAR: refValid = false; uiNote = TR("Traccia cancellata", "Trace cleared"); return;
    case B_AUTOROT: uiAutoRot = !uiAutoRot; return;
    case B_ROT90: uiAutoRot = false; uiApplyRotation(uiRot + 1); return;
    case B_LANG: uiLang = uiLang ? 0 : 1; bgValid = false; if (uiOnLang) uiOnLang(); return;
    case B_SHOT:
      if (!sdOk) { uiNote = TR("microSD non trovata", "microSD not found"); return; }
      uiMenu = -1; shotPending = true; return;
  }
  if (id >= B_KEY && id < B_KEY + 10) { if (kpBuf.length() < 10) kpBuf += (char)('0' + id - B_KEY); return; }
  if (id >= B_SETVIEW && id < B_SETVIEW + 4) { uiView = id - B_SETVIEW; return; }
  if (id >= B_CAL && id < B_CAL + 9) { if (id - B_CAL == 1) calDone = 0; calDone |= 1 << (id - B_CAL); }
  if (uiOnBtn) uiOnBtn(id);
}

// ---------------------------------------------------------------- tocco
static void uiSetCursorX(int x) {
  if (x < PL_L || x > PL_R || swLast.n < 2) { uiCursor = -1; return; }
  double f = swLast.f[0] + (swLast.f[swLast.n - 1] - swLast.f[0]) * (double)(x - PL_L) / (PL_R - PL_L);
  int best = 0; double bd = 1e18;
  for (int i = 0; i < swLast.n; i++) { double d = fabs(swLast.f[i] - f); if (d < bd) { bd = d; best = i; } }
  uiCursor = best;
}
static bool inGraph(int x, int y) { return uiMenu < 0 && y > GR_Y && y < GR_Y + GR_H && x < GR_X + GR_W && swLast.n >= 2; }

static void uiTouch() {
  TEv e;
  bool moved = false; int mx = 0;
  while (xQueueReceive(tq, &e, 0) == pdTRUE) {
    if (e.type == 1) {
      int bi = btnHitIdx(e.x, e.y);
      if (bi >= 0) { int id = ubtn[bi].id; btnFlash(bi); uiHandle(id); dragging = false; continue; }
      if (inGraph(e.x, e.y)) {
        if (uiView == 3) { uiCursor = -1; uiDirtyMask |= RG_MAIN; }
        else { dragging = true; moved = true; mx = e.x; }
      }
    } else if (e.type == 2) {
      if (dragging) { moved = true; mx = e.x; }
    } else {
      if (dragging) { dragging = false; uiDirtyMask |= RG_MAIN; }
    }
  }
  if (moved) {
    int old = uiCursor; uiSetCursorX(mx);
    if (old != uiCursor) uiDirtyMask |= RG_MAIN;
  }
}

// ---------------------------------------------------------------- avvio e ciclo
static void uiBegin() {
  M5.Display.setRotation(uiRot);
  cv.setColorDepth(16);
  cv.setPsram(true);
  uiLayout();
  cv.createSprite(SCR_W, SCR_H);
}
// da chiamare quando la schermata di avvio e' finita
static void uiStartInput() {
  tq = xQueueCreate(64, sizeof(TEv));
  xTaskCreatePinnedToCore(inputTask, "input", 4096, nullptr, 4, nullptr, 0);
}

static void uiLoop() {
  uiRotationLoop();
  uiTouch();
  if (uiDirty) { uiDirty = false; uiDirtyMask = RG_ALL; }
  if (swLast.id != uiShownId) {
    uiShownId = swLast.id;
    if (uiCursor >= swLast.n) uiCursor = -1;
    uiDirtyMask |= RG_TOP;
    if (uiMenu < 0 || uiMenu == 2) uiDirtyMask |= RG_MAIN;
  }
  if (millis() - uiLastStatus > 1000) { uiLastStatus = millis(); uiDirtyMask |= RG_TOP; }
  // durante il trascinamento l'area centrale va al massimo a ~25 fotogrammi al secondo
  if ((uiDirtyMask & RG_MAIN) && dragging && millis() - uiLastMain < 40) {
    uint8_t m = uiDirtyMask & ~RG_MAIN;
    if (m & RG_TOP) drawTop();
    if (m & RG_BTN) drawBtns();
    uiDirtyMask &= RG_MAIN;
    return;
  }
  uint8_t m = uiDirtyMask; uiDirtyMask = 0;
  if (m & RG_TOP)  { uiLastStatus = millis(); drawTop(); }
  if (m & RG_MAIN) drawMain();
  if (m & RG_BTN)  drawBtns();
}
