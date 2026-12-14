// ---------------------------------------------------------------
// Sintetizador / Teclado MIDI para Arduino Uno R3
// 12 botões (7 brancas + 5 pretas) | A0 = onda (ou modulação) | A1 = volume
//
// MODO SINTETIZADOR (modoMidi = false)
//   - Som no pino 9, monofônico, 4 formas de onda (como antes)
// MODO MIDI (modoMidi = true)
//   - Sem som local; envia Note On/Off pela Serial (115200 baud)
//   - Polifônico: cada botão é uma nota independente
//   - A1 -> CC7 (volume) | A0 -> CC1 (modulação)
//   - Use com Hairless MIDI<->Serial + loopMIDI para tocar no FL Studio
// ---------------------------------------------------------------
#include "Notas.h"
#include "Oscillator.h"

// ======================= CONFIGURAÇÃO ==========================
// >>> VARIÁVEL PRINCIPAL: true = teclado MIDI | false = sintetizador
bool modoMidi = true;

// Opcional: chave física para trocar de modo sem regravar o Arduino.
// Ligue uma chave entre PINO_CHAVE_MODO e GND (fechada = MIDI).
// Se USAR_CHAVE_MODO for true, ela substitui o valor de modoMidi.
constexpr bool    USAR_CHAVE_MODO = false;
constexpr uint8_t PINO_CHAVE_MODO = A3;

constexpr uint8_t       NOTA_MIDI_BASE = 60;      // 60 = C4 (Dó central). 48 = C3, 72 = C5
constexpr uint8_t       CANAL_MIDI     = 0;       // 0..15 (canal 1..16)
constexpr uint8_t       VELOCIDADE     = 100;     // 1..127
constexpr unsigned long BAUD_MIDI      = 115200;  // mesmo valor no Hairless MIDI
constexpr uint8_t       DEBOUNCE_MS    = 5;
// ===============================================================

constexpr uint8_t POT_ONDA   = A0;
constexpr uint8_t POT_VOLUME = A1;

// Lê os 12 botões com debounce. Bit i = 1 -> botão i pressionado.
uint16_t lerBotoes() {
  static uint16_t estavel = 0, brutoAnterior = 0;
  static unsigned long tMudanca = 0;

  uint16_t bruto = 0;
  for (uint8_t i = 0; i < NUM_NOTAS; ++i)
    if (digitalRead(PINOS_BOTOES[i]) == LOW) bruto |= (1u << i);

  if (bruto != brutoAnterior) {
    brutoAnterior = bruto;
    tMudanca = millis();
  } else if (bruto != estavel && millis() - tMudanca >= DEBOUNCE_MS) {
    estavel = bruto;
  }
  return estavel;
}

// Envia uma mensagem MIDI de 3 bytes
void enviarMidi(uint8_t status, uint8_t d1, uint8_t d2) {
  Serial.write(status | CANAL_MIDI);
  Serial.write(d1 & 0x7F);
  Serial.write(d2 & 0x7F);
}

// Desliga todas as notas no PC (evita nota presa ao trocar de modo)
void midiTudoDesligado() {
  enviarMidi(0xB0, 123, 0);  // CC 123 = All Notes Off
}

// ---------------- Modo sintetizador ----------------
void loopSintetizador(uint16_t botoes) {
  Oscillator::setWave(analogRead(POT_ONDA) >> 8);
  Oscillator::setVolume(analogRead(POT_VOLUME) >> 2);

  // Prioridade: menor índice pressionado
  int nota = -1;
  for (uint8_t i = 0; i < NUM_NOTAS; ++i)
    if (botoes & (1u << i)) { nota = i; break; }

  static int notaAnterior = -2;
  if (nota != notaAnterior) {
    Oscillator::setFrequency(nota >= 0 ? FREQUENCIAS[nota] : 0);
    notaAnterior = nota;
  }
}

// ---------------- Modo MIDI ----------------
uint16_t botoesAnteriores = 0;
uint8_t  ultimoVolume = 255, ultimaModulacao = 255;  // 255 força o 1º envio

void loopMidi(uint16_t botoes) {
  // Note On / Note Off para cada botão que mudou
  uint16_t mudou = botoes ^ botoesAnteriores;
  for (uint8_t i = 0; i < NUM_NOTAS; ++i) {
    if (!(mudou & (1u << i))) continue;
    if (botoes & (1u << i)) enviarMidi(0x90, NOTA_MIDI_BASE + i, VELOCIDADE);
    else                    enviarMidi(0x80, NOTA_MIDI_BASE + i, 0);
  }
  botoesAnteriores = botoes;

  // Potenciômetros -> Control Change (só envia quando o valor muda)
  uint8_t vol = analogRead(POT_VOLUME) >> 3;  // 0..127
  if (vol != ultimoVolume) { enviarMidi(0xB0, 7, vol); ultimoVolume = vol; }

  uint8_t mod = analogRead(POT_ONDA) >> 3;    // 0..127
  if (mod != ultimaModulacao) { enviarMidi(0xB0, 1, mod); ultimaModulacao = mod; }
}

// ---------------- Troca de modo ----------------
void aplicarModo(bool midi) {
  if (midi) {
    Oscillator::setFrequency(0);   // silencia o áudio local
    Oscillator::setVolume(0);
    botoesAnteriores = 0;
    ultimoVolume = ultimaModulacao = 255;
  } else {
    midiTudoDesligado();
  }
  modoMidi = midi;
}

void setup() {
  for (uint8_t i = 0; i < NUM_NOTAS; ++i)
    pinMode(PINOS_BOTOES[i], INPUT_PULLUP);
  if (USAR_CHAVE_MODO) pinMode(PINO_CHAVE_MODO, INPUT_PULLUP);

  Serial.begin(BAUD_MIDI);
  Oscillator::begin();

  bool inicial = USAR_CHAVE_MODO ? (digitalRead(PINO_CHAVE_MODO) == LOW) : modoMidi;
  aplicarModo(inicial);
}

void loop() {
  // Se houver chave física, ela define o modo em tempo real
  if (USAR_CHAVE_MODO) {
    bool desejado = (digitalRead(PINO_CHAVE_MODO) == LOW);
    if (desejado != modoMidi) aplicarModo(desejado);
  }

  uint16_t botoes = lerBotoes();
  if (modoMidi) loopMidi(botoes);
  else          loopSintetizador(botoes);
}
