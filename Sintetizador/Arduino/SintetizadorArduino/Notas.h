#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------
// Mapeamento dos 12 botões (oitava cromática C4..B4)
// 7 brancas: C D E F G A B  |  5 pretas: C# D# F# G# A#
// Cada botão vai ligado entre o pino e o GND (INPUT_PULLUP)
// O pino 9 fica de fora porque é a saída de áudio
// ---------------------------------------------------------------
constexpr uint8_t NUM_NOTAS = 12;

const uint8_t PINOS_BOTOES[NUM_NOTAS] = {
  2,   // C4   (branca)
  3,   // C#4  (preta)
  4,   // D4   (branca)
  5,   // D#4  (preta)
  6,   // E4   (branca)
  7,   // F4   (branca)
  8,   // F#4  (preta)
  10,  // G4   (branca)
  11,  // G#4  (preta)
  12,  // A4   (branca)  13,  // A#4  (preta)
  A2   // B4   (branca)
};

// Frequências em Hz
const uint16_t FREQUENCIAS[NUM_NOTAS] = {
  262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494
};
