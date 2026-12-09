// ============================================================================
//  ui.h  -  nanoTab  -  IU1OLR
//  Schermo del Tab5: grafici, letture, tasti di banda, menu completo
//  (sweep, traccia e vista, calibrazione, file su microSD, WiFi con QR code).
//  Orizzontale o verticale con il giroscopio.
// ============================================================================
#pragma once

static M5Canvas cv(&M5.Display);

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
#define C_MENU   0x0841

// ---------------------------------------------------------------- id dei tasti
enum {
  B_BAND = 100,                 // 100..113
  B_RUN = 200, B_VIEW, B_MENU,
  B_TAB = 300, B_CLOSE = 399,   // 300..304
  B_ZIN = 400, B_ZOUT, B_CENTER, B_SHL, B_SHR, B_SINGLE, B_EDSTART, B_EDSTOP,
  B_PTS = 410,                  // 410..415
  B_REFSTORE = 420, B_REFCLEAR,
  B_SETVIEW = 430,              // 430..433
  B_AUTOROT = 440, B_ROT90,
  B_CAL = 500,                  // 500..508
  B_SAVES1P = 600, B_SAVECSV, B_SHOT,
  B_KEY = 800,                  // 800..809 cifre
  B_KDOT = 810, B_KBS, B_KOK, B_KESC
};

// ---------------------------------------------------------------- layout
static int SCR_W = 1280, SCR_H = 720;
static bool uiPortrait = false;
static int TOP_H = 56, GR_X, GR_Y, GR_W, GR_H, PN_X, PN_Y, PN_W, PN_H, BT_Y, BT_H, BT_ROWS;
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
}

// ---------------------------------------------------------------- stato UI
static int  uiView = 0;            // 0 SWR, 1 Return loss, 2 R/X/|Z|, 3 Smith
static const char *VIEW_NAMES[] = {"SWR", "RL", "R / X", "SMITH"};
static int  uiCursor = -1;
static bool uiDirty = true;
static uint32_t uiShownId = 0xFFFFFFFF, uiLastStatus = 0;
static String uiNet = "";          // testo rete per la barra in alto
static String uiUrl = "";          // indirizzo della pagina web
static String uiWifiQR = "";       // QR per entrare nella rete (solo AP)
static int  uiMenu = -1;           // -1 chiuso, altrimenti scheda
static const char *TAB_NAMES[] = {"SWEEP", "TRACCIA", "CALIBRAZ.", "FILE", "WIFI"};
static int  kpTarget = 0;          // tastierino: 0 chiuso, 1 inizio, 2 fine
static String kpBuf;
static String uiNote = "";         // messaggio nel menu
static uint16_t calDone = 0;       // passi di calibrazione eseguiti
static bool sdOk = false;
static bool shotPending = false;

// traccia di riferimento (memorizzata sul Tab5)
static Sweep swRef;
static bool  refValid = false;

// rotazione
static int  uiRot = 3;
static bool uiAutoRot = true;

// callback verso il file principale
static void (*uiOnBtn)(int) = nullptr;
static void (*uiOnFreq)(int, double) = nullptr;
static void (*uiOnShot)() = nullptr;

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

// registro dei tasti disegnati: il tocco cerca qui
struct UBtn { int16_t x, y, w, h; int id; };
static UBtn ubtn[80];
static int  nub = 0;
static void btn(int x, int y, int w, int h, int id, const String &t, uint16_t col = C_BTN,
                const lgfx::IFont *font = &fonts::FreeSansBold12pt7b) {
  cv.fillRoundRect(x + 3, y + 3, w - 6, h - 6, 10, col);
  cv.setFont(font);
  cv.setTextColor(C_TXT);
  cv.setTextDatum(middle_center);
  cv.drawString(t, x + w / 2, y + h / 2);
  if (nub < 80) ubtn[nub++] = {(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, id};
}
static int btnHit(int px, int py) {
  for (int i = nub - 1; i >= 0; i--)
    if (px >= ubtn[i].x && px < ubtn[i].x + ubtn[i].w && py >= ubtn[i].y && py < ubtn[i].y + ubtn[i].h) return ubtn[i].id;
  return -1;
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

  cv.fillCircle(300, TOP_H / 2, 9, vnaConnected ? C_OK : C_BAD);
  cv.setTextColor(C_TXT);
  String m = vnaMsg;
  if (vnaConnected && swLast.n) m += "   " + String(sweepMs) + " ms";
  if (uiPortrait && m.length() > 30) m = m.substring(0, 30);
  cv.drawString(m, 318, TOP_H / 2);

  cv.setTextColor(C_TRACE2);
  if (!uiPortrait) { cv.setTextDatum(middle_right); cv.drawString(uiNet, SCR_W - 16, TOP_H / 2); }
  else { cv.setFont(&fonts::FreeSans9pt7b); cv.setTextDatum(top_right); cv.drawString(uiNet, SCR_W - 10, TOP_H + 4); }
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

// grandezza k del punto i: 0 SWR, 1 S11 dB, 2 R, 3 X, 4 |Z|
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

static void uiCartesian() {
  const Sweep &s = swLast;
  double f0 = s.f[0], f1 = s.f[s.n - 1];
  bool ref = refValid && swRef.n > 1;
  bandShade(f0, f1);
  if (uiView == 0) {
    const float lv[] = {1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f};
    hGrid(lv, 6, 1, 5, 2.0f, 1);
    freqAxis(f0, f1);
    if (ref) plotSeries(swRef, 0, 1, 5, f0, f1, C_REF, true);
    plotSeries(s, 0, 1, 5, f0, f1, C_TRACE, false);
  } else if (uiView == 1) {
    const float lv[] = {-40, -30, -20, -14, -10, -6, 0};
    hGrid(lv, 7, -40, 0, -10, 0);
    freqAxis(f0, f1);
    if (ref) plotSeries(swRef, 1, -40, 0, f0, f1, C_REF, true);
    plotSeries(s, 1, -40, 0, f0, f1, C_TRACE, false);
  } else {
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
    vmin = floorf(vmin / step) * step; vmax = ceilf(vmax / step) * step;
    float lv[24]; int n = 0;
    for (float v = vmin; v <= vmax + 0.1f && n < 24; v += step) lv[n++] = v;
    hGrid(lv, n, vmin, vmax, 0, 0);
    freqAxis(f0, f1);
    if (ref) { plotSeries(swRef, 4, vmin, vmax, f0, f1, C_REF, true); plotSeries(swRef, 2, vmin, vmax, f0, f1, C_REF, true); }
    plotSeries(s, 4, vmin, vmax, f0, f1, C_TXT, false);
    plotSeries(s, 3, vmin, vmax, f0, f1, C_TRACE2, false);
    plotSeries(s, 2, vmin, vmax, f0, f1, C_TRACE, false);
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
  if (ref) { cv.setTextColor(C_REF); cv.setTextDatum(top_right); cv.drawString("- - - riferimento", PL_R - 6, PL_T + 4); }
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
static void uiSmith() {
  smithGrid(cv, GR_X + GR_W / 2, GR_Y + GR_H / 2, min(GR_W, GR_H) / 2 - 24, C_GRID, C_AXIS);
  auto trace = [](const Sweep &s, uint16_t col, bool ref) {
    int px = 0, py = 0;
    for (int i = 0; i < s.n; i++) {
      int x, y; smPt(s.re[i], s.im[i], x, y);
      if (i && (!ref || ((i / 3) & 1) == 0)) { cv.drawLine(px, py, x, y, col); if (!ref) cv.drawLine(px + 1, py, x + 1, y, col); }
      px = x; py = y;
    }
  };
  if (refValid && swRef.n > 1) trace(swRef, C_REF, true);
  const Sweep &s = swLast;
  trace(s, C_TRACE, false);
  if (an.valid) { int x, y; smPt(s.re[an.iMin], s.im[an.iMin], x, y); cv.fillCircle(x, y, 7, C_MARK); }
  if (uiCursor >= 0 && uiCursor < s.n) { int x, y; smPt(s.re[uiCursor], s.im[uiCursor], x, y); cv.drawCircle(x, y, 9, C_CUR); cv.drawCircle(x, y, 10, C_CUR); }
  cv.setFont(&fonts::FreeSans9pt7b);
  cv.setTextColor(C_DIM); cv.setTextDatum(top_left);
  cv.drawString(fmtMHz(s.f[0], 3) + " - " + fmtMHz(s.f[s.n - 1], 3) + " MHz", GR_X + 16, GR_Y + 12);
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
    cv.drawString("Nessun dato", PN_X + 18, y);
    return;
  }
  const Sweep &s = swLast;
  int dec = decFor(s.f[s.n - 1] - s.f[0]) + 1;
  pnlRow(y, "RISONANZA (SWR min)", fmtMHz(an.fMin, dec) + " MHz", C_TRACE, true);
  uint16_t sc = an.swrMin <= 1.5f ? C_OK : (an.swrMin <= 2.0f ? C_TRACE : C_BAD);
  pnlRow(y, "SWR", String(an.swrMin, 2), sc, true);
  char b[64];
  snprintf(b, sizeof(b), "%.1f %c j%.1f ohm", an.R, an.X < 0 ? '-' : '+', fabsf(an.X));
  pnlRow(y, "IMPEDENZA", b, C_TXT);
  snprintf(b, sizeof(b), "|Z| %.1f   RL %.1f dB", an.Z, an.RL);
  pnlRow(y, "", b, C_TXT);
  if (an.bw2) snprintf(b, sizeof(b), "%.1f kHz", (an.bw2hi - an.bw2lo) / 1e3); else strcpy(b, "-");
  pnlRow(y, "BANDA SWR < 2", b, C_TXT);
  if (an.bw15) snprintf(b, sizeof(b), "%.1f kHz", (an.bw15hi - an.bw15lo) / 1e3); else strcpy(b, "-");
  pnlRow(y, "BANDA SWR < 1.5", b, C_TXT);
  if (uiCursor >= 0 && uiCursor < s.n) {
    float R, X; zOf(s.re[uiCursor], s.im[uiCursor], R, X);
    snprintf(b, sizeof(b), "%s MHz  SWR %.2f", fmtMHz(s.f[uiCursor], dec).c_str(), swrOf(s.re[uiCursor], s.im[uiCursor]));
    pnlRow(y, "CURSORE", b, C_CUR);
    snprintf(b, sizeof(b), "%.1f %c j%.1f ohm", R, X < 0 ? '-' : '+', fabsf(X));
    pnlRow(y, "", b, C_CUR);
  }
  cv.setFont(&fonts::FreeSans9pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(bottom_left);
  snprintf(b, sizeof(b), "%d punti   sweep #%lu", s.n, (unsigned long)s.id);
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
static int MX, MY, MW, MH;           // area contenuto del menu
static void mText(int &y, const String &t, uint16_t col = C_TXT, const lgfx::IFont *f = &fonts::FreeSans12pt7b) {
  cv.setFont(f); cv.setTextColor(col); cv.setTextDatum(top_left);
  cv.drawString(t, MX + 20, y);
  y += (int)cv.fontHeight() + 8;
}
// griglia di tasti: restituisce la y dopo la riga
static int mRow(int y, int n, const int *ids, const String *labels, const uint16_t *cols, int h = 78) {
  int w = (MW - 24) / n;
  for (int i = 0; i < n; i++) btn(MX + 12 + i * w, y, w, h, ids[i], labels[i], cols ? cols[i] : C_BTN);
  return y + h + 4;
}

static void kpDraw(int y) {
  mText(y, kpTarget == 1 ? "Frequenza di INIZIO (MHz)" : "Frequenza di FINE (MHz)", C_DIM);
  cv.fillRoundRect(MX + 12, y, MW - 24, 70, 10, C_BG);
  cv.setFont(&fonts::FreeSansBold24pt7b); cv.setTextColor(C_TRACE); cv.setTextDatum(middle_left);
  cv.drawString(kpBuf + "_", MX + 30, y + 35);
  y += 80;
  const char *rows[4][4] = {{"7", "8", "9", "<"}, {"4", "5", "6", "."}, {"1", "2", "3", "0"}, {"ANNULLA", "", "", "OK"}};
  int w = (MW - 24) / 4, h = min(80, (MY + MH - y) / 4);
  for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) {
    const char *t = rows[r][c];
    if (!*t) continue;
    int id;
    if (t[0] >= '0' && t[0] <= '9' && !t[1]) id = B_KEY + (t[0] - '0');
    else if (!strcmp(t, ".")) id = B_KDOT;
    else if (!strcmp(t, "<")) id = B_KBS;
    else if (!strcmp(t, "OK")) id = B_KOK;
    else id = B_KESC;
    int ww = (id == B_KESC || id == B_KOK) ? w * 2 - 0 : w;
    int xx = MX + 12 + c * w;
    if (id == B_KOK) xx = MX + 12 + 2 * w;
    btn(xx, y + r * h, ww, h, id, t, id == B_KOK ? C_BTNOK : C_BTN, &fonts::FreeSansBold18pt7b);
  }
}

static void menuSweep() {
  int y = MY + 10;
  if (kpTarget) { kpDraw(y); return; }
  int dec = decFor((double)cfg.stop - cfg.start) + 1;
  { int ids[] = {B_EDSTART, B_EDSTOP};
    String l[] = {"Inizio  " + fmtMHz(cfg.start, dec), "Fine  " + fmtMHz(cfg.stop, dec)};
    y = mRow(y, 2, ids, l, nullptr); }
  { int ids[] = {B_ZIN, B_ZOUT, B_CENTER, B_SINGLE};
    String l[] = {"Zoom +", "Zoom -", "Centra", "Singolo"};
    y = mRow(y, 4, ids, l, nullptr); }
  { int ids[] = {B_SHL, B_SHR, B_RUN};
    String l[] = {"<< Sposta", "Sposta >>", cfg.run ? "HOLD" : "RUN"};
    y = mRow(y, 3, ids, l, nullptr); }
  y += 6;
  mText(y, "Punti per sweep", C_DIM, &fonts::FreeSans9pt7b);
  { static const int P[] = {51, 101, 201, 401, 801, 1001};
    int ids[6]; String l[6]; uint16_t c[6];
    for (int i = 0; i < 6; i++) { ids[i] = B_PTS + i; l[i] = String(P[i]); c[i] = cfg.points == P[i] ? C_BTNON : C_BTN; }
    y = mRow(y, 6, ids, l, c); }
}

static void menuTrace() {
  int y = MY + 10;
  mText(y, refValid ? ("Traccia memorizzata: " + fmtMHz(swRef.f[0], 3) + " - " + fmtMHz(swRef.f[swRef.n - 1], 3) + " MHz")
                    : String("Nessuna traccia memorizzata"), refValid ? C_REF : C_DIM);
  { int ids[] = {B_REFSTORE, B_REFCLEAR};
    String l[] = {"Memorizza traccia", "Cancella traccia"};
    y = mRow(y, 2, ids, l, nullptr); }
  y += 6;
  mText(y, "Vista", C_DIM, &fonts::FreeSans9pt7b);
  { int ids[4]; String l[4]; uint16_t c[4];
    for (int i = 0; i < 4; i++) { ids[i] = B_SETVIEW + i; l[i] = VIEW_NAMES[i]; c[i] = uiView == i ? C_BTNON : C_BTN; }
    y = mRow(y, 4, ids, l, c); }
  y += 6;
  mText(y, "Schermo", C_DIM, &fonts::FreeSans9pt7b);
  { int ids[] = {B_AUTOROT, B_ROT90};
    String l[] = {uiAutoRot ? "Rotazione auto: SI" : "Rotazione auto: NO", "Ruota 90 gradi"};
    uint16_t c[] = {(uint16_t)(uiAutoRot ? C_BTNON : C_BTN), C_BTN};
    y = mRow(y, 2, ids, l, c); }
}

static void menuCal() {
  int y = MY + 10;
  mText(y, "Collega ogni standard a CH0 (THRU tra CH0 e CH1) e premi il tasto.", C_DIM, &fonts::FreeSans9pt7b);
  mText(y, "Il passo 1 mette in HOLD le misure e imposta l'intervallo attuale sul NanoVNA.", C_DIM, &fonts::FreeSans9pt7b);
  auto col = [](int k) -> uint16_t { return (calDone >> k) & 1 ? C_BTNOK : C_BTN; };
  { int ids[] = {B_CAL + 0, B_CAL + 1};
    String l[] = {"1. Prepara", "2. RESET"};
    uint16_t c[] = {col(0), col(1)};
    y = mRow(y, 2, ids, l, c); }
  { int ids[] = {B_CAL + 2, B_CAL + 3, B_CAL + 4, B_CAL + 5};
    String l[] = {"3. OPEN", "4. SHORT", "5. LOAD", "6. THRU"};
    uint16_t c[] = {col(2), col(3), col(4), col(5)};
    y = mRow(y, 4, ids, l, c); }
  { int ids[] = {B_CAL + 6, B_CAL + 7, B_CAL + 8};
    String l[] = {"7. DONE", "8. SALVA slot 0", "Richiama slot 0"};
    uint16_t c[] = {col(6), col(7), C_BTN};
    y = mRow(y, 3, ids, l, c); }
  // ultime righe della console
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
  mText(y, sdOk ? "microSD pronta: i file vanno nella cartella /NANOTAB" : "microSD non trovata", sdOk ? C_OK : C_BAD);
  { int ids[] = {B_SAVES1P, B_SAVECSV, B_SHOT};
    String l[] = {"Salva .s1p", "Salva .csv", "Foto schermo"};
    y = mRow(y, 3, ids, l, nullptr); }
  y += 10;
  mText(y, ".s1p = Touchstone (si apre con NanoVNA-Saver, Sim-Smith, ecc.)", C_DIM, &fonts::FreeSans9pt7b);
  mText(y, ".csv = tabella per Excel: frequenza, SWR, R, X, return loss", C_DIM, &fonts::FreeSans9pt7b);
  mText(y, "Foto schermo = immagine .bmp della schermata (senza menu)", C_DIM, &fonts::FreeSans9pt7b);
}

static void menuWifi() {
  int y = MY + 10;
  mText(y, uiNet, C_TRACE2, &fonts::FreeSansBold12pt7b);
  int qs = min(300, min(MH - 110, (MW - 60) / 2));
  int qy = y + 30;
  cv.setFont(&fonts::FreeSans12pt7b); cv.setTextDatum(top_center); cv.setTextColor(C_TXT);
  if (uiWifiQR.length()) {
    int x1 = MX + MW / 4 - qs / 2, x2 = MX + 3 * MW / 4 - qs / 2;
    cv.drawString("1. Collegati alla rete", x1 + qs / 2, y);
    cv.fillRect(x1 - 8, qy - 8, qs + 16, qs + 16, TFT_WHITE);
    cv.qrcode(uiWifiQR.c_str(), x1, qy, qs, 4);
    cv.drawString("2. Apri la pagina", x2 + qs / 2, y);
    cv.fillRect(x2 - 8, qy - 8, qs + 16, qs + 16, TFT_WHITE);
    cv.qrcode(uiUrl.c_str(), x2, qy, qs, 3);
  } else {
    int x = MX + MW / 2 - qs / 2;
    cv.drawString("Inquadra con il telefono per aprire la pagina", MX + MW / 2, y);
    cv.fillRect(x - 8, qy - 8, qs + 16, qs + 16, TFT_WHITE);
    cv.qrcode(uiUrl.c_str(), x, qy, qs, 3);
  }
  cv.setFont(&fonts::FreeSans9pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(top_center);
  cv.drawString(uiUrl + "    -   la rete di casa si imposta dalla pagina web (WiFi)", MX + MW / 2, qy + qs + 16);
}

static void uiMenuDraw() {
  int x0 = 0, y0 = GR_Y, w = SCR_W, h = BT_Y - GR_Y;
  cv.fillRect(x0, y0, w, h, C_MENU);
  int tw = (w - 90) / 5;
  for (int i = 0; i < 5; i++) btn(x0 + i * tw, y0, tw, 66, B_TAB + i, TAB_NAMES[i], uiMenu == i ? C_BTNON : C_BTN,
                                  uiPortrait ? &fonts::FreeSansBold9pt7b : &fonts::FreeSansBold12pt7b);
  btn(x0 + w - 90, y0, 90, 66, B_CLOSE, "X", 0x8000);
  MX = x0; MY = y0 + 70; MW = w; MH = h - 70 - (uiNote.length() ? 34 : 0);
  switch (uiMenu) {
    case 0: menuSweep(); break;
    case 1: menuTrace(); break;
    case 2: menuCal(); break;
    case 3: menuFile(); break;
    case 4: menuWifi(); break;
  }
  if (uiNote.length()) {
    cv.fillRect(x0, y0 + h - 34, w, 34, 0x18E3);
    cv.setFont(&fonts::FreeSans12pt7b); cv.setTextColor(C_TRACE); cv.setTextDatum(middle_center);
    cv.drawString(uiNote, w / 2, y0 + h - 17);
  }
}

// ---------------------------------------------------------------- disegno completo
static void uiDraw() {
  nub = 0;
  cv.fillScreen(C_BG);
  uiTop();
  if (uiMenu >= 0) uiMenuDraw();
  else {
    if (swLast.n >= 2) { if (uiView == 3) uiSmith(); else uiCartesian(); }
    else {
      cv.setFont(&fonts::FreeSans18pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(middle_center);
      cv.drawString(vnaConnected ? "Misura in corso..." : "Collega il NanoVNA alla porta USB-A",
                    GR_X + GR_W / 2, GR_Y + GR_H / 2);
    }
    uiPanel();
  }
  uiButtons();
  cv.pushSprite(0, 0);
  if (shotPending && uiMenu < 0) { shotPending = false; if (uiOnShot) uiOnShot(); }
}

// ---------------------------------------------------------------- rotazione con giroscopio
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
  uiDirty = true;
}
static void uiRotationLoop() {
  if (!uiAutoRot || !M5.Imu.isEnabled()) return;
  static uint32_t tLast = 0;
  if (millis() - tLast < 200) return;
  tLast = millis();
  float ax, ay, az;
  if (!M5.Imu.getAccel(&ax, &ay, &az)) return;
  if (fabsf(az) > 0.8f) { rotCand = -1; return; }
  int want;
  if (fabsf(ax) > fabsf(ay) + 0.25f)      want = (ax > 0) ? ROT_LAND_A : ROT_LAND_B;
  else if (fabsf(ay) > fabsf(ax) + 0.25f) want = (ay > 0) ? ROT_PORT_A : ROT_PORT_B;
  else { rotCand = -1; return; }
  if (want == uiRot) { rotCand = -1; return; }
  if (want != rotCand) { rotCand = want; rotSince = millis(); return; }
  if (millis() - rotSince > 700) { rotCand = -1; uiApplyRotation(want); }
}

// ---------------------------------------------------------------- azioni interne della UI
static void uiHandle(int id) {
  uiDirty = true;
  if (id >= B_TAB && id < B_TAB + 5) { uiMenu = id - B_TAB; kpTarget = 0; uiNote = ""; return; }
  switch (id) {
    case B_MENU:  uiMenu = (uiMenu >= 0) ? -1 : 0; kpTarget = 0; uiNote = ""; return;
    case B_CLOSE: uiMenu = -1; kpTarget = 0; uiNote = ""; return;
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
      if (swLast.n > 1) { memcpy(&swRef, &swLast, sizeof(Sweep)); refValid = true; uiNote = "Traccia memorizzata"; }
      return;
    case B_REFCLEAR: refValid = false; uiNote = "Traccia cancellata"; return;
    case B_AUTOROT: uiAutoRot = !uiAutoRot; return;
    case B_ROT90: uiAutoRot = false; uiApplyRotation(uiRot + 1); return;
    case B_SHOT:
      if (!sdOk) { uiNote = "microSD non trovata"; return; }
      uiMenu = -1; shotPending = true; return;
  }
  if (id >= B_KEY && id < B_KEY + 10) { if (kpBuf.length() < 10) kpBuf += (char)('0' + id - B_KEY); return; }
  if (id >= B_SETVIEW && id < B_SETVIEW + 4) { uiView = id - B_SETVIEW; return; }
  if (id >= B_CAL && id < B_CAL + 9) { if (id - B_CAL == 1) calDone = 0; calDone |= 1 << (id - B_CAL); }
  if (uiOnBtn) uiOnBtn(id);           // tutto il resto lo gestisce il file principale
}

// ---------------------------------------------------------------- tocco
static void uiSetCursorX(int x) {
  if (x < PL_L || x > PL_R || swLast.n < 2) { uiCursor = -1; return; }
  double f = swLast.f[0] + (swLast.f[swLast.n - 1] - swLast.f[0]) * (double)(x - PL_L) / (PL_R - PL_L);
  int best = 0; double bd = 1e18;
  for (int i = 0; i < swLast.n; i++) { double d = fabs(swLast.f[i] - f); if (d < bd) { bd = d; best = i; } }
  uiCursor = best;
}

static void uiTouch() {
  auto t = M5.Touch.getDetail();
  if (t.wasPressed()) {
    int id = btnHit(t.x, t.y);
    if (id >= 0) { uiHandle(id); return; }
  }
  if (uiMenu >= 0) return;
  if (!t.isPressed()) return;
  if (t.y > GR_Y && t.y < GR_Y + GR_H && t.x < GR_X + GR_W && swLast.n >= 2) {
    if (uiView == 3) { if (t.wasPressed()) { uiCursor = -1; uiDirty = true; } return; }
    int old = uiCursor; uiSetCursorX(t.x);
    if (old != uiCursor) uiDirty = true;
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

static void uiLoop() {
  uiRotationLoop();
  uiTouch();
  if (swLast.id != uiShownId) { uiShownId = swLast.id; if (uiCursor >= swLast.n) uiCursor = -1; if (uiMenu < 0 || uiMenu == 2) uiDirty = true; }
  if (millis() - uiLastStatus > 1000) { uiLastStatus = millis(); uiDirty = true; }
  if (uiDirty) { uiDirty = false; uiDraw(); }
}
