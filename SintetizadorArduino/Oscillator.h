#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------
// Oscilador para Arduino Uno R3
// Timer1 -> PWM de 62,5 kHz no pino 9 (saída de áudio)
// Timer2 -> interrupção de 31,25 kHz (taxa de amostragem)
// ---------------------------------------------------------------
enum Wave : uint8_t { SINE = 0, SQUARE, SAW, TRIANGLE };

class Oscillator {
public:
  static void begin();                    // configura os timers
  static void setFrequency(uint16_t hz);  // 0 = silêncio
  static void setWave(uint8_t w);         // 0..3
  static void setVolume(uint8_t v);       // 0..255
  static uint8_t nextSample();            // chamado pela interrupção

private:
  static volatile uint32_t phase_;
  static volatile uint32_t increment_;
  static volatile uint8_t  wave_;
  static volatile uint8_t  volume_;
};
