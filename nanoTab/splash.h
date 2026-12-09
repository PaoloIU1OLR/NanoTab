// ============================================================================
//  splash.h  -  nanoTab  -  IU1OLR
//  Schermata di avvio disegnata in codice (nessun file immagine necessario):
//  sfondo con carta di Smith, curva SWR luminosa, titolo e barra di avanzamento.
// ============================================================================
#pragma once

static uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return cv.color565(r, g, b); }

// curva SWR stilizzata (y sullo schermo per una data x)
static int splCurveY(int x, int W, int H) {
  float c = W * 0.5f, w = W * 0.11f;
  float d = (x - c) / w;
  float v = 1.0f - expf(-d * d);                      // 0 al centro, 1 ai lati
  return (int)(H * 0.905f - v * H * 0.235f);
}

static int splW, splH;
static void splashBase() {
  int W = cv.width(), H = cv.height();
  splW = W; splH = H;
  // sfondo sfumato blu notte -> nero
  for (int y = 0; y < H; y++) {
    float t = (float)y / H;
    cv.drawFastHLine(0, y, W, rgb(6 + 10 * (1 - t), 12 + 18 * (1 - t), 28 + 30 * (1 - t)));
  }
  // griglia leggera
  for (int x = 0; x < W; x += 64) cv.drawFastVLine(x, 0, H, rgb(16, 26, 44));
  for (int y = 0; y < H; y += 64) cv.drawFastHLine(0, y, W, rgb(16, 26, 44));

  // grande carta di Smith a destra
  int r = (int)(H * 0.46f);
  smithGrid(cv, (int)(W * 0.76f), (int)(H * 0.42f), r, rgb(24, 52, 86), rgb(40, 92, 140));

  // curva SWR con alone luminoso
  for (int g = 9; g >= 1; g--) {
    uint16_t col = rgb(60 + 20 * (9 - g), 40 + 18 * (9 - g), 0);
    if (g <= 2) col = rgb(255, 230, 80);
    int px = 0, py = 0;
    for (int x = 0; x <= W; x += 4) {
      int y = splCurveY(x, W, H);
      if (x) { cv.drawLine(px, py - g, x, y - g, col); cv.drawLine(px, py + g, x, y + g, col); }
      px = x; py = y;
    }
  }
  { int px = 0, py = 0;
    for (int x = 0; x <= W; x += 2) { int y = splCurveY(x, W, H); if (x) cv.drawLine(px, py, x, y, rgb(255, 255, 220)); px = x; py = y; } }
  // marker di risonanza
  int mx = W / 2, my = splCurveY(mx, W, H);
  for (int k = 18; k > 0; k -= 3) cv.fillCircle(mx, my, k, rgb(255 - k * 8, 40, 40));
  cv.fillCircle(mx, my, 6, rgb(255, 240, 240));
  for (int y = (int)(H * 0.55f); y < my - 20; y += 10) cv.drawFastVLine(mx, y, 5, rgb(255, 80, 80));

  // simbolo antenna con onde
  int ax = (int)(W * 0.075f), ay = (int)(H * 0.20f);
  cv.fillTriangle(ax, ay - 10, ax - 22, ay + 70, ax + 22, ay + 70, rgb(0, 160, 200));
  cv.fillTriangle(ax, ay + 8, ax - 12, ay + 62, ax + 12, ay + 62, rgb(8, 20, 40));
  cv.fillCircle(ax, ay - 12, 7, rgb(255, 220, 0));
  for (int k = 0; k < 3; k++) {
    int rr = 22 + k * 16;
    uint16_t c = rgb(0, 216 - k * 50, 255 - k * 50);
    cv.fillArc(ax, ay - 12, rr, rr + 4, 300, 350, c);
    cv.fillArc(ax, ay - 12, rr, rr + 4, 190, 240, c);
  }

  // titolo
  int tx = (int)(W * 0.14f), ty = (int)(H * 0.30f);
  cv.setTextDatum(middle_left);
  cv.setFont(&fonts::FreeSansBold24pt7b);
  cv.setTextSize(2.2f);
  cv.setTextColor(rgb(255, 212, 0));
  cv.drawString("nano", tx, ty);
  int nw = cv.textWidth("nano");
  cv.setTextColor(rgb(0, 216, 255));
  cv.drawString("Tab", tx + nw, ty);
  cv.setTextSize(1);
  cv.setFont(&fonts::FreeSansBold18pt7b);
  cv.setTextColor(rgb(230, 233, 239));
  cv.drawString(TR("NanoVNA remoto per M5Stack Tab5", "Remote NanoVNA for M5Stack Tab5"), tx + 4, ty + 78);
  cv.setFont(&fonts::FreeSans12pt7b);
  cv.setTextColor(rgb(120, 200, 230));
  cv.drawString(TR("Misura e tara l'antenna da dove vuoi: smartphone, tablet o PC",
                 "Measure and tune your antenna from anywhere: phone, tablet or PC"), tx + 4, ty + 122);

  // firma
  cv.setTextDatum(bottom_right);
  cv.setFont(&fonts::FreeSansBold12pt7b);
  cv.setTextColor(rgb(255, 212, 0));
  cv.drawString("IU1OLR", W - 24, H - 14);
  cv.setFont(&fonts::FreeSans12pt7b);
  cv.setTextColor(rgb(139, 147, 163));
  cv.drawString(FW_VERSION "  ", W - 24 - cv.textWidth("IU1OLR") - 10, H - 14);
}

// barra di avanzamento + messaggio in basso a sinistra
static void splashStatus(const String &msg, int pct) {
  int W = splW, H = splH;
  int bx = 24, by = H - 44, bw = (int)(W * 0.36f), bh = 10;
  cv.fillRect(0, by - 34, bw + 60, 60, rgb(6, 12, 28));
  cv.fillRoundRect(bx, by, bw, bh, 5, rgb(30, 40, 60));
  cv.fillRoundRect(bx, by, bw * constrain(pct, 0, 100) / 100, bh, 5, rgb(0, 216, 255));
  cv.setFont(&fonts::FreeSans12pt7b);
  cv.setTextDatum(bottom_left);
  cv.setTextColor(rgb(200, 210, 225));
  cv.drawString(msg, bx, by - 8);
  cv.pushSprite(0, 0);
}

static void splashShow() {
  splashBase();
  splashStatus(TR("Avvio...", "Starting..."), 5);
}
