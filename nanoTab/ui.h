// ============================================================================
//  ui.h  -  nanoTab  -  IU1OLR
//  Schermo del Tab5 (1280x720 orizzontale): grafici, letture, tasti di banda
// ============================================================================
#pragma once

static M5Canvas cv(&M5.Display);

// layout calcolato a seconda dell'orientamento (uiLayout)
static int SCR_W = 1280, SCR_H = 720;
static bool uiPortrait = false;
static int TOP_H = 56, GR_X, GR_Y, GR_W, GR_H, PN_X, PN_Y, PN_W, PN_H, BT_Y, BT_H, BT_ROWS;
static void uiLayout() {
  SCR_W = M5.Display.width(); SCR_H = M5.Display.height();
  uiPortrait = SCR_H > SCR_W;
  GR_X = 0; GR_Y = TOP_H;
  if (!uiPortrait) {                         // orizzontale 1280x720
    BT_ROWS = 1; BT_H = 84;
    GR_W = SCR_W - 350; GR_H = SCR_H - TOP_H - BT_H;
    PN_X = GR_W; PN_Y = GR_Y; PN_W = 350; PN_H = GR_H;
  } else {                                   // verticale 720x1280
    BT_ROWS = 2; BT_H = 160;
    GR_W = SCR_W; GR_H = 560;
    PN_X = 0; PN_Y = GR_Y + GR_H; PN_W = SCR_W; PN_H = SCR_H - BT_H - PN_Y;
  }
  BT_Y = SCR_H - BT_H;
}

// colori
#define C_BG     0x0000
#define C_BAR    0x10A2
#define C_GRID   0x2945
#define C_AXIS   0x6B4D
#define C_TXT    0xDEFB
#define C_DIM    0x8C71
#define C_TRACE  0xFFE0
#define C_TRACE2 0x07FF
#define C_TRACE3 0xF81F
#define C_BAND   0x0186
#define C_MARK   0xF800
#define C_CUR    0x07E0
#define C_OK     0x07E0
#define C_BAD    0xF800
#define C_BTN    0x2124
#define C_BTNON  0x03EF

static int  uiView = 0;            // 0 SWR, 1 R/X/|Z|, 2 Smith
static int  uiCursor = -1;         // punto selezionato col dito (-1 nessuno)
static bool uiDirty = true;
static uint32_t uiShownId = 0xFFFFFFFF, uiLastStatus = 0;
static String uiNet = "";          // testo rete per la barra in alto
static const char *VIEW_NAMES[] = {"SWR", "R / X", "SMITH"};

static String fmtMHz(double hz, int dec) {
  char b[24]; snprintf(b, sizeof(b), "%.*f", dec, hz / 1e6); return String(b);
}
static int decFor(double span) {
  if (span >= 10e6) return 1;
  if (span >= 1e6)  return 2;
  if (span >= 100e3) return 3;
  return 4;
}

// ---------------------------------------------------------------- barra alta
static void uiTop() {
  cv.fillRect(0, 0, SCR_W, TOP_H, C_BAR);
  cv.setFont(&fonts::FreeSansBold18pt7b);
  cv.setTextColor(C_TXT);
  cv.setTextDatum(middle_left);
  cv.drawString("nanoTab", 16, TOP_H / 2);
  cv.setFont(&fonts::FreeSans12pt7b);
  cv.setTextColor(C_DIM);
  cv.drawString(FW_VERSION, 190, TOP_H / 2);

  cv.fillCircle(300, TOP_H / 2, 9, vnaConnected ? C_OK : C_BAD);
  cv.setTextColor(C_TXT);
  String m = vnaMsg;
  if (vnaConnected && swLast.n) m += "   " + String(sweepMs) + " ms";
  if (uiPortrait && m.length() > 30) m = m.substring(0, 30);
  cv.drawString(m, 318, TOP_H / 2);

  cv.setTextDatum(middle_right);
  cv.setTextColor(C_TRACE2);
  if (!uiPortrait) cv.drawString(uiNet, SCR_W - 16, TOP_H / 2);
  else { cv.setFont(&fonts::FreeSans9pt7b); cv.setTextDatum(top_right); cv.drawString(uiNet, SCR_W - 10, TOP_H + 4); }
}

// ---------------------------------------------------------------- utilita' grafico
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

// ---------------------------------------------------------------- vista SWR
static void uiSwr() {
  const Sweep &s = swLast;
  double f0 = s.f[0], f1 = s.f[s.n - 1];
  const float V0 = 1.0f, V1 = 5.0f;
  bandShade(f0, f1);
  cv.setFont(&fonts::FreeSans9pt7b);
  cv.setTextDatum(middle_right);
  const float lv[] = {1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f};
  for (float v : lv) {
    int y = yOfV(v, V0, V1);
    cv.drawFastHLine(PL_L, y, PL_R - PL_L, (v == 2.0f) ? C_AXIS : C_GRID);
    cv.setTextColor(C_DIM);
    cv.drawString(String(v, 1), PL_L - 8, y);
  }
  freqAxis(f0, f1);
  int px = 0, py = 0;
  for (int i = 0; i < s.n; i++) {
    int x = xOfF(s.f[i], f0, f1), y = yOfV(swrOf(s.re[i], s.im[i]), V0, V1);
    if (i) { cv.drawLine(px, py, x, y, C_TRACE); cv.drawLine(px, py + 1, x, y + 1, C_TRACE); }
    px = x; py = y;
  }
  if (an.valid) markerLine(an.iMin, f0, f1, C_MARK);
  if (uiCursor >= 0) markerLine(uiCursor, f0, f1, C_CUR);
  cv.setTextDatum(top_left); cv.setTextColor(C_TRACE);
  cv.drawString("SWR", PL_L + 6, PL_T + 4);
}

// ---------------------------------------------------------------- vista R/X/|Z|
static void uiRX() {
  const Sweep &s = swLast;
  double f0 = s.f[0], f1 = s.f[s.n - 1];
  float vmin = 0, vmax = 100;
  for (int i = 0; i < s.n; i++) {
    float R, X; zOf(s.re[i], s.im[i], R, X);
    float Z = sqrtf(R * R + X * X);
    R = constrain(R, -2000.0f, 2000.0f); X = constrain(X, -2000.0f, 2000.0f); Z = min(Z, 2000.0f);
    vmin = min(vmin, min(R, X)); vmax = max(vmax, max(R, max(X, Z)));
  }
  float stepTab[] = {10, 20, 25, 50, 100, 200, 250, 500, 1000};
  float step = 1000;
  for (float st : stepTab) if ((vmax - vmin) / st <= 8) { step = st; break; }
  vmin = floorf(vmin / step) * step; vmax = ceilf(vmax / step) * step;
  bandShade(f0, f1);
  cv.setFont(&fonts::FreeSans9pt7b);
  cv.setTextDatum(middle_right);
  for (float v = vmin; v <= vmax + 0.1f; v += step) {
    int y = yOfV(v, vmin, vmax);
    cv.drawFastHLine(PL_L, y, PL_R - PL_L, (v == 0 || v == 50) ? C_AXIS : C_GRID);
    cv.setTextColor(C_DIM);
    cv.drawString(String((int)v), PL_L - 8, y);
  }
  freqAxis(f0, f1);
  int pr = 0, px2 = 0, pz = 0, pxp = 0;
  for (int i = 0; i < s.n; i++) {
    float R, X; zOf(s.re[i], s.im[i], R, X);
    float Z = sqrtf(R * R + X * X);
    int x = xOfF(s.f[i], f0, f1);
    int yr = yOfV(R, vmin, vmax), yx = yOfV(X, vmin, vmax), yz = yOfV(Z, vmin, vmax);
    if (i) {
      cv.drawLine(pxp, pz, x, yz, C_TXT);
      cv.drawLine(pxp, px2, x, yx, C_TRACE2);
      cv.drawLine(pxp, pr, x, yr, C_TRACE);
    }
    pxp = x; pr = yr; px2 = yx; pz = yz;
  }
  if (an.valid) markerLine(an.iMin, f0, f1, C_MARK);
  if (uiCursor >= 0) markerLine(uiCursor, f0, f1, C_CUR);
  cv.setTextDatum(top_left);
  cv.setTextColor(C_TRACE);  cv.drawString("R", PL_L + 6, PL_T + 4);
  cv.setTextColor(C_TRACE2); cv.drawString("X", PL_L + 30, PL_T + 4);
  cv.setTextColor(C_TXT);    cv.drawString("|Z|  (ohm)", PL_L + 54, PL_T + 4);
}

// ---------------------------------------------------------------- vista Smith
static int smCx, smCy, smR;
static void smPt(float gr, float gi, int &x, int &y) { x = smCx + (int)(gr * smR); y = smCy - (int)(gi * smR); }
static void smZ(float r, float x, int &px, int &py) {          // z normalizzata -> punto
  float dr = (r + 1) * (r + 1) + x * x;
  float gr = (r * r + x * x - 1) / dr, gi = 2 * x / dr;
  smPt(gr, gi, px, py);
}
static void uiSmith() {
  smCy = GR_Y + GR_H / 2; smCx = GR_X + GR_W / 2; smR = min(GR_W, GR_H) / 2 - 24;
  cv.drawCircle(smCx, smCy, smR, C_AXIS);
  cv.drawFastHLine(smCx - smR, smCy, 2 * smR, C_GRID);
  const float rs[] = {0.2f, 0.5f, 1.0f, 2.0f, 5.0f};
  for (float r : rs) {                         // cerchi a R costante
    int px = 0, py = 0;
    for (int k = 0; k <= 120; k++) {
      float x = tanf((k / 120.0f - 0.5f) * 3.1f) * 8;
      int qx, qy; smZ(r, x, qx, qy);
      if (k) cv.drawLine(px, py, qx, qy, r == 1.0f ? C_AXIS : C_GRID);
      px = qx; py = qy;
    }
  }
  const float xs[] = {0.2f, 0.5f, 1.0f, 2.0f, 5.0f};
  for (float x : xs) for (int sg = -1; sg <= 1; sg += 2) {   // archi a X costante
    int px = 0, py = 0;
    for (int k = 0; k <= 80; k++) {
      float r = powf(10, -2 + k * 4.0f / 80);
      int qx, qy; smZ(r, sg * x, qx, qy);
      if (k) cv.drawLine(px, py, qx, qy, C_GRID);
      px = qx; py = qy;
    }
  }
  const Sweep &s = swLast;
  int px = 0, py = 0;
  for (int i = 0; i < s.n; i++) {
    int x, y; smPt(s.re[i], s.im[i], x, y);
    if (i) { cv.drawLine(px, py, x, y, C_TRACE); cv.drawLine(px + 1, py, x + 1, y, C_TRACE); }
    px = x; py = y;
  }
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
  int x0 = PN_X;
  pnlCol = 0;
  cv.fillRect(PN_X, PN_Y, PN_W, PN_H, 0x0841);
  if (uiPortrait) cv.drawFastHLine(PN_X, PN_Y, PN_W, C_GRID); else cv.drawFastVLine(PN_X, PN_Y, PN_H, C_GRID);
  int y = PN_Y + 14;
  if (!an.valid) {
    cv.setFont(&fonts::FreeSans12pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(top_left);
    cv.drawString("Nessun dato", x0 + 18, y);
    return;
  }
  const Sweep &s = swLast;
  int dec = decFor(s.f[s.n - 1] - s.f[0]) + 1;
  pnlRow(y, "RISONANZA (SWR min)", fmtMHz(an.fMin, dec) + " MHz", C_TRACE, true);
  uint16_t sc = an.swrMin <= 1.5f ? C_OK : (an.swrMin <= 2.0f ? C_TRACE : C_BAD);
  pnlRow(y, "SWR", String(an.swrMin, 2), sc, true);
  char b[48];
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
  cv.drawString(b, x0 + 18, PN_Y + PN_H - 8);
}

// ---------------------------------------------------------------- tasti in basso
#define NBTN (NBANDS + 2)
static void btnRect(int i, int &x, int &y, int &w, int &h) {
  int perRow = (NBTN + BT_ROWS - 1) / BT_ROWS;
  int r = i / perRow, c = i % perRow;
  w = SCR_W / perRow; h = BT_H / BT_ROWS;
  x = c * w; y = BT_Y + r * h;
}
static int btnAt(int px, int py) {
  for (int i = 0; i < NBTN; i++) { int x, y, w, h; btnRect(i, x, y, w, h); if (px >= x && px < x + w && py >= y && py < y + h) return i; }
  return -1;
}
static void uiButtons() {
  cv.fillRect(0, BT_Y, SCR_W, BT_H, C_BG);
  cv.setFont(&fonts::FreeSansBold12pt7b);
  cv.setTextDatum(middle_center);
  for (int i = 0; i < NBTN; i++) {
    String t; bool on = false;
    if (i < NBANDS) { t = BANDS[i].name; on = (cfg.band == i); }
    else if (i == NBANDS) { t = cfg.run ? "RUN" : "HOLD"; on = cfg.run; }
    else { t = VIEW_NAMES[uiView]; }
    int x, y, w, h; btnRect(i, x, y, w, h);
    cv.fillRoundRect(x + 3, y + 6, w - 6, h - 12, 10, on ? C_BTNON : C_BTN);
    cv.setTextColor(C_TXT);
    cv.drawString(t, x + w / 2, y + h / 2);
  }
}

static void uiDraw() {
  cv.fillScreen(C_BG);
  uiTop();
  if (swLast.n >= 2) {
    if (uiView == 0) uiSwr(); else if (uiView == 1) uiRX(); else uiSmith();
  } else {
    cv.setFont(&fonts::FreeSans18pt7b); cv.setTextColor(C_DIM); cv.setTextDatum(middle_center);
    cv.drawString(vnaConnected ? "Misura in corso..." : "Collega il NanoVNA alla porta USB-A",
                  GR_X + GR_W / 2, GR_Y + GR_H / 2);
  }
  uiPanel();
  uiButtons();
  cv.pushSprite(0, 0);
}

// callback impostato dal main quando si sceglie una banda col dito
static void (*uiOnBand)(int) = nullptr;
static void (*uiOnRun)() = nullptr;

static void uiSetCursorX(int x) {
  if (x < PL_L || x > PL_R || swLast.n < 2) { uiCursor = -1; return; }
  double f = swLast.f[0] + (swLast.f[swLast.n - 1] - swLast.f[0]) * (double)(x - PL_L) / (PL_R - PL_L);
  int best = 0; double bd = 1e18;
  for (int i = 0; i < swLast.n; i++) { double d = fabs(swLast.f[i] - f); if (d < bd) { bd = d; best = i; } }
  uiCursor = best;
}

static void uiTouch() {
  auto t = M5.Touch.getDetail();
  if (!t.wasPressed() && !(t.isPressed() && t.y > GR_Y && t.y < GR_Y + GR_H)) return;
  int x = t.x, y = t.y;
  if (t.wasPressed() && y >= BT_Y) {
    int i = btnAt(x, y);
    if (i < 0) return;
    if (i < NBANDS) { if (uiOnBand) uiOnBand(i); }
    else if (i == NBANDS) { if (uiOnRun) uiOnRun(); }
    else uiView = (uiView + 1) % 3;
    uiDirty = true;
    return;
  }
  if (y > GR_Y && y < GR_Y + GR_H && x < GR_X + GR_W && swLast.n >= 2) {   // trascinando il dito il cursore segue
    if (uiView == 2) { if (t.wasPressed()) { uiCursor = -1; uiDirty = true; } return; }
    int old = uiCursor; uiSetCursorX(x);
    if (old != uiCursor) uiDirty = true;
  }
}

// ---------------------------------------------------------------- rotazione con giroscopio
static int  uiRot = 3;                 // rotazione attuale del display
static bool uiAutoRot = true;
static int  rotCand = -1; static uint32_t rotSince = 0;
// Se lo schermo risulta capovolto, invertire questi due valori
#define ROT_LAND_A 3
#define ROT_LAND_B 1
#define ROT_PORT_A 0
#define ROT_PORT_B 2
static void uiApplyRotation(int r) {
  uiRot = r;
  M5.Display.setRotation(r);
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
  if (fabsf(az) > 0.8f) { rotCand = -1; return; }        // appoggiato in piano: non cambia
  int want;
  if (fabsf(ax) > fabsf(ay) + 0.25f)      want = (ax > 0) ? ROT_LAND_A : ROT_LAND_B;
  else if (fabsf(ay) > fabsf(ax) + 0.25f) want = (ay > 0) ? ROT_PORT_A : ROT_PORT_B;
  else { rotCand = -1; return; }
  if (want == uiRot) { rotCand = -1; return; }
  if (want != rotCand) { rotCand = want; rotSince = millis(); return; }
  if (millis() - rotSince > 700) { rotCand = -1; uiApplyRotation(want); }
}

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
  if (swLast.id != uiShownId) { uiShownId = swLast.id; if (uiCursor >= swLast.n) uiCursor = -1; uiDirty = true; }
  if (millis() - uiLastStatus > 1000) { uiLastStatus = millis(); uiDirty = true; }
  if (uiDirty) { uiDirty = false; uiDraw(); }
}
