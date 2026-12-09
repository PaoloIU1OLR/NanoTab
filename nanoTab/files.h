// ============================================================================
//  files.h  -  nanoTab  -  IU1OLR
//  Salvataggio su microSD del Tab5: Touchstone .s1p, .csv, foto schermo .bmp
//  I file vanno in /NANOTAB con un numero progressivo e l'intervallo misurato.
// ============================================================================
#pragma once
#include <SPI.h>
#include <SD.h>

#define SD_SPI_CS_PIN   42
#define SD_SPI_SCK_PIN  43
#define SD_SPI_MOSI_PIN 44
#define SD_SPI_MISO_PIN 39

static int fileCounter = 1;

static bool sdBegin() {
  SPI.begin(SD_SPI_SCK_PIN, SD_SPI_MISO_PIN, SD_SPI_MOSI_PIN, SD_SPI_CS_PIN);
  if (!SD.begin(SD_SPI_CS_PIN, SPI, 25000000)) return false;
  if (!SD.exists("/NANOTAB")) SD.mkdir("/NANOTAB");
  return true;
}

static String nextName(const char *ext) {
  char b[80];
  const Sweep &s = swLast;
  for (int tries = 0; tries < 1000; tries++) {
    snprintf(b, sizeof(b), "/NANOTAB/%04d_%.3f-%.3fMHz.%s", fileCounter++, s.f[0] / 1e6, s.f[s.n - 1] / 1e6, ext);
    if (!SD.exists(b)) break;
  }
  return String(b);
}

static String saveS1P() {
  if (!sdOk) return TR("microSD non trovata", "microSD not found");
  if (swLast.n < 2) return TR("Nessuna misura da salvare", "No measurement to save");
  String name = nextName("s1p");
  File f = SD.open(name, FILE_WRITE);
  if (!f) return TR("Errore di scrittura", "Write error");
  f.println("! nanoTab " FW_VERSION " - IU1OLR");
  f.println("# Hz S RI R 50");
  char b[64];
  for (int i = 0; i < swLast.n; i++) {
    snprintf(b, sizeof(b), "%.0f %.6f %.6f", swLast.f[i], swLast.re[i], swLast.im[i]);
    f.println(b);
  }
  f.close();
  return String(TR("Salvato ", "Saved ")) + name;
}

static String saveCSV() {
  if (!sdOk) return TR("microSD non trovata", "microSD not found");
  if (swLast.n < 2) return TR("Nessuna misura da salvare", "No measurement to save");
  String name = nextName("csv");
  File f = SD.open(name, FILE_WRITE);
  if (!f) return TR("Errore di scrittura", "Write error");
  f.println("freq_hz;re;im;swr;r_ohm;x_ohm;rl_db");
  char b[128];
  for (int i = 0; i < swLast.n; i++) {
    float R, X; zOf(swLast.re[i], swLast.im[i], R, X);
    snprintf(b, sizeof(b), "%.0f;%.6f;%.6f;%.3f;%.2f;%.2f;%.2f", swLast.f[i], swLast.re[i], swLast.im[i],
             swrOf(swLast.re[i], swLast.im[i]), R, X, rlOf(swLast.re[i], swLast.im[i]));
    f.println(b);
  }
  f.close();
  return String(TR("Salvato ", "Saved ")) + name;
}

// foto dello schermo dal buffer della tela (RGB565) -> BMP 24 bit
static String saveBMP() {
  if (!sdOk) return TR("microSD non trovata", "microSD not found");
  String name = nextName("bmp");
  int W = cv.width(), H = cv.height();
  uint16_t *buf = (uint16_t *)cv.getBuffer();
  if (!buf) return TR("Errore: schermo non disponibile", "Error: screen not available");
  File f = SD.open(name, FILE_WRITE);
  if (!f) return TR("Errore di scrittura", "Write error");
  uint32_t rowBytes = (W * 3 + 3) & ~3u, dataSize = rowBytes * H, fileSize = 54 + dataSize;
  uint8_t h[54] = {'B', 'M'};
  auto put32 = [&](int o, uint32_t v) { h[o] = v; h[o + 1] = v >> 8; h[o + 2] = v >> 16; h[o + 3] = v >> 24; };
  put32(2, fileSize); put32(10, 54); put32(14, 40); put32(18, W); put32(22, H);
  h[26] = 1; h[28] = 24; put32(34, dataSize);
  f.write(h, 54);
  uint8_t *row = (uint8_t *)malloc(rowBytes);
  if (!row) { f.close(); return TR("Memoria insufficiente", "Out of memory"); }
  memset(row, 0, rowBytes);
  for (int y = H - 1; y >= 0; y--) {                 // il BMP parte dal basso
    const uint16_t *p = buf + (size_t)y * W;
    for (int x = 0; x < W; x++) {
      uint16_t v = p[x];
      v = (uint16_t)((v >> 8) | (v << 8));            // la tela tiene i pixel con i byte invertiti
      uint8_t r = (v >> 11) & 0x1F, g = (v >> 5) & 0x3F, b = v & 0x1F;
      row[x * 3 + 0] = (b << 3) | (b >> 2);
      row[x * 3 + 1] = (g << 2) | (g >> 4);
      row[x * 3 + 2] = (r << 3) | (r >> 2);
    }
    f.write(row, rowBytes);
  }
  free(row);
  f.close();
  return String(TR("Salvato ", "Saved ")) + name;
}
