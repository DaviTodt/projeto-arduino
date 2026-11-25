#include "Oscillator.h"
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/atomic.h>

constexpr uint8_t  AUDIO_PIN  = 9;
// 2^32 / 31250 Hz = 137438,95 -> incremento de fase por Hz
constexpr uint32_t PHASE_PER_HZ = 137439UL;

// Uma volta completa do seno em 64 passos (0..255)
static const uint8_t sineTable[64] PROGMEM = {
  128,140,152,165,176,188,198,208,218,226,234,240,245,250,253,255,
  255,255,253,250,245,240,234,226,218,208,198,188,176,165,152,140,
  128,115,103, 90, 79, 67, 57, 47, 37, 29, 21, 15, 10,  5,  2,  0,
    0,  0,  2,  5, 10, 15, 21, 29, 37, 47, 57, 67, 79, 90,103,115
};

volatile uint32_t Oscillator::phase_     = 0;
volatile uint32_t Oscillator::increment_ = 0;
volatile uint8_t  Oscillator::wave_      = SINE;
volatile uint8_t  Oscillator::volume_    = 0;

void Oscillator::begin() {
  pinMode(AUDIO_PIN, OUTPUT);

  // Timer1: Fast PWM 8 bits, sem prescaler (62,5 kHz) no OC1A (pino 9)
  TCCR1A = _BV(COM1A1) | _BV(WGM10);
  TCCR1B = _BV(WGM12) | _BV(CS10);
  OCR1A  = 128;  // silêncio (meio da escala)

  // Timer2: modo CTC, prescaler 8 -> 16 MHz / 8 / 64 = 31,25 kHz
  TCCR2A = _BV(WGM21);
  TCCR2B = _BV(CS21);
  OCR2A  = 63;
  TIMSK2 = _BV(OCIE2A);

  sei();
}

void Oscillator::setFrequency(uint16_t hz) {
  uint32_t inc = (uint32_t)hz * PHASE_PER_HZ;
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
    increment_ = inc;
    if (inc == 0) phase_ = 0;
  }
}

void Oscillator::setWave(uint8_t w)   { wave_ = w & 0x03; }
void Oscillator::setVolume(uint8_t v) { volume_ = v; }

uint8_t Oscillator::nextSample() {
  if (increment_ == 0) return 128;

  phase_ += increment_;
  uint8_t p = phase_ >> 24;  // fase em 8 bits (0..255)
  uint8_t s;

  switch (wave_) {
    case SINE:   s = pgm_read_byte(&sineTable[p >> 2]); break;
    case SQUARE: s = (p < 128) ? 255 : 0;               break;
    case SAW:    s = p;                                 break;
    default:     s = (p < 128) ? (p << 1) : ((255 - p) << 1); break; // TRIANGLE
  }

  // Aplica o volume em torno do centro (128)
  int16_t c = (int16_t)s - 128;
  return (uint8_t)(128 + ((c * volume_) >> 8));
}

// Interrupção da taxa de amostragem
ISR(TIMER2_COMPA_vect) {
  OCR1A = Oscillator::nextSample();
}
