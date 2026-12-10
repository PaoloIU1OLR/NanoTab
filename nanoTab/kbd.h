// ============================================================================
//  kbd.h  -  nanoTab  -  IU1OLR
//  Tastiera fisica M5Stack "Tab5 Keyboard" (I2C G0/G1, indirizzo 0x6D) in modo HID.
//  Serve la libreria M5Unit-KEYBOARD: se non e' installata la tastiera viene
//  semplicemente esclusa e il resto compila lo stesso.
//
//  Tasti:  frecce SX/DX  cursore      frecce SU/GIU  banda prec./succ.
//          SPAZIO  RUN/HOLD            V  vista (SWR / R-X / Smith)
//          S  sweep singolo            C  centra sulla risonanza
//          +  zoom avanti  -  indietro R  ruota schermo (blocca il giroscopio)
//          A  rotazione automatica     ESC toglie il cursore / chiude il menu
//          M  apre/chiude il menu      TAB scheda successiva del menu
//          L  cambia lingua (italiano / english)
//          B  segnale acustico SWR acceso / spento
//          con la tastiera a schermo aperta (nome rete / password): si scrive direttamente
//          col tastierino aperto: cifre, punto, BACKSPACE, INVIO
// ============================================================================
#pragma once

// azioni definite nel file principale
static void actBand(int b);
static void actRun();
static void actSingle();
static void actZoom(bool in);
static void actCenter();

#if __has_include(<M5UnitUnifiedKEYBOARD.h>)
#define HAS_KBD 1
#include <M5UnitUnified.h>
#include <M5UnitUnifiedKEYBOARD.h>

static m5::unit::UnitUnified  kbUnits;
static m5::unit::UnitTab5Keyboard kbUnit;
static bool kbOk = false;
static uint8_t kbLastKey = 0;

static void kbdBegin() {
  Wire.end();
  Wire.begin(0, 1, kbUnit.component_config().clock);
  if (kbUnits.add(kbUnit, Wire) && kbUnits.begin()) {
    kbUnit.writeMode(m5::unit::tab5_keyboard::Mode::HID);
    kbOk = true;
  }
}

static void kbdKey(uint8_t kc, uint8_t mod) {
  char ch = m5::unit::tab5_keyboard::hidUsageToChar(kc, mod);
  if (txTarget) {                                         // nome rete / password in modifica
    if (kc == 0x2A) uiHandle(B_TXBS);
    else if (kc == 0x28) uiHandle(B_TXOK);
    else if (kc == 0x29) uiHandle(B_TXESC);
    else if (ch == ' ') uiHandle(B_TXSPACE);
    else if (ch > 32 && ch < 127) { txShift = false; uiHandle(B_TX + ch); }
    uiDirty = true;
    return;
  }
  if (kpTarget) {                                         // tastierino frequenza aperto
    if (ch >= '0' && ch <= '9') uiHandle(B_KEY + (ch - '0'));
    else if (ch == '.' || ch == ',') uiHandle(B_KDOT);
    else if (kc == 0x2A) uiHandle(B_KBS);
    else if (kc == 0x28) uiHandle(B_KOK);
    else if (kc == 0x29) uiHandle(B_KESC);
    return;
  }
  if (kc == 0x29 && uiMenu >= 0) { uiHandle(B_CLOSE); return; }
  if (kc == 0x2B && uiMenu >= 0) { uiHandle(B_TAB + (uiMenu + 1) % N_TABS); return; }
  if (ch == 'm' || ch == 'M') { uiHandle(B_MENU); return; }
  switch (kc) {
    case 0x4F: if (swLast.n) { uiCursor = (uiCursor < 0) ? an.iMin : min(uiCursor + 1, swLast.n - 1); } break;  // destra
    case 0x50: if (swLast.n) { uiCursor = (uiCursor < 0) ? an.iMin : max(uiCursor - 1, 0); } break;             // sinistra
    case 0x52: actBand(cfg.band <= 0 ? NBANDS - 1 : cfg.band - 1); break;                                     // su
    case 0x51: actBand(cfg.band < 0 || cfg.band >= NBANDS - 1 ? 0 : cfg.band + 1); break;                     // giu'
    case 0x29: uiCursor = -1; break;                                                                         // esc
    case 0x2C: actRun(); break;                                                                              // spazio
    default:
      switch (ch) {
        case 'v': case 'V': uiView = (uiView + 1) % 4; break;
        case 's': case 'S': actSingle(); break;
        case 'c': case 'C': actCenter(); break;
        case '+': case '=': actZoom(true); break;
        case '-': case '_': actZoom(false); break;
        case 'r': case 'R': uiAutoRot = false; uiApplyRotation(uiRot + 1); break;
        case 'a': case 'A': uiAutoRot = true; break;
        case 'l': case 'L': uiHandle(B_LANG); break;
        case 'b': case 'B': uiHandle(B_BEEP); break;
        default: return;
      }
  }
  uiDirty = true;
}

static void kbdLoop() {
  if (!kbOk) return;
  kbUnits.update();
  while (!kbUnit.empty()) {
    const auto evt = kbUnit.oldest();
    if (evt.type == m5::unit::tab5_keyboard::EventType::Hid) {
      uint8_t kc = evt.hid.keycode;
      if (kc && kc != kbLastKey) kbdKey(kc, evt.modifier);
      kbLastKey = kc;                      // il rilascio arriva come report vuoto (0)
    }
    kbUnit.discard();
  }
}
#else
#define HAS_KBD 0
static bool kbOk = false;
static void kbdBegin() {}
static void kbdLoop() {}
#endif
