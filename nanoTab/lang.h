// ============================================================================
//  lang.h  -  nanoTab  -  IU1OLR
//  Lingua dell'interfaccia: 0 = italiano, 1 = english
//  TR("testo italiano", "english text") sceglie il testo giusto.
// ============================================================================
#pragma once
static uint8_t uiLang = 0;
#define TR(it, en) (uiLang ? (en) : (it))
