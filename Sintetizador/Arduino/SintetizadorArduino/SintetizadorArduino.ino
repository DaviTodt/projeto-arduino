// ---------------------------------------------------------------
// Sintetizador para Arduino Uno R3
// 12 botões (7 brancas + 5 pretas) | A0 = forma de onda | A1 = volume
// Saída de áudio: pino 9 -> amplificador ou piezo passivo
// ---------------------------------------------------------------
#include "Notas.h"
#include "Oscillator.h" 


constexpr uint8_t POT_ONDA   = A0;
constexpr uint8_t POT_VOLUME = A1;

// Retorna o índice do botão pressionado ou -1 se nenhum estiver
int lerBotao() {
  for (uint8_t i = 0; i < NUM_NOTAS; ++i)
    if (digitalRead(PINOS_BOTOES[i]) == LOW) return i;
  return -1;
}

void setup() {
  for (uint8_t i = 0; i < NUM_NOTAS; ++i)
    pinMode(PINOS_BOTOES[i], INPUT_PULLUP);

  Oscillator::begin();
}

void loop() {
  // Potenciômetro 1: 0..1023 -> 4 ondas (sine, square, saw, triangle)
  Oscillator::setWave(analogRead(POT_ONDA) >> 8);

  // Potenciômetro 2: 0..1023 -> volume 0..255
  Oscillator::setVolume(analogRead(POT_VOLUME) >> 2);

  // Só atualiza a frequência quando muda o botão pressionado
  static int notaAnterior = -2;
  int nota = lerBotao();
  if (nota != notaAnterior) {
    Oscillator::setFrequency(nota >= 0 ? FREQUENCIAS[nota] : 0);
    notaAnterior = nota;
  }

  delay(5);  // debounce simples
}
