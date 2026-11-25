# 🎹 Sintetizador Arduino

Sintetizador monofônico com 12 teclas (uma oitava cromática), 4 formas de onda e controle de volume, construído com Arduino Uno R3.

## 📋 Sumário
- [Funcionalidades](#-funcionalidades)
- [Hardware](#-hardware)
- [Pinagem](#-pinagem)
- [Esquema de ligação](#-esquema-de-ligação)
- [Estrutura do código](#-estrutura-do-código)
- [Funcionamento](#-funcionamento)
- [Como compilar e enviar](#-como-compilar-e-enviar)
- [Solução de problemas](#-solução-de-problemas)
- [Status](#-status)

## ✨ Funcionalidades
- 12 botões: 7 teclas brancas + 5 pretas (Dó a Si)
- 4 formas de onda: **senoidal, quadrada, dente de serra e triangular**
- Volume ajustável por potenciômetro (0–255)
- Saída de áudio por PWM no pino 9
- Prioridade de nota: a tecla de menor índice pressionada é a que toca

## 🔧 Hardware

### Especificações do Arduino Uno R3
| Item | Valor |
|---|---|
| Microcontrolador | ATmega328P |
| Clock | 16 MHz |
| Tensão de operação | 5 V |
| Alimentação (jack) | 7–12 V |
| Pinos digitais | 14 (6 com PWM) |
| Entradas analógicas | 6 (ADC de 10 bits) |
| Flash | 32 KB (0,5 KB do bootloader) |
| SRAM | 2 KB |
| EEPROM | 1 KB |
| Corrente por pino | 20 mA (máx. 40 mA) |

### Lista de materiais
| Qtd | Componente | Observação |
|---|---|---|
| 1 | Arduino Uno R3 | Original ou clone CH340 |
| 12 | Push-buttons | Sem resistor (usa pull-up interno) |
| 2 | Potenciômetros 10 kΩ | Lineares |
| 1 | Piezo passivo **ou** alto-falante + amplificador | Ex.: PAM8403 |
| 1 | Resistor 100–220 Ω | Se ligar alto-falante direto |
| 1 | Capacitor 10 µF (opcional) | Desacoplamento DC na saída |
| — | Jumpers, protoboard/placa perfurada, case | |

## 📌 Pinagem
| Função | Pino |
|---|---|
| Saída de áudio | **D9** |
| Potenciômetro — forma de onda | **A0** |
| Potenciômetro — volume | **A1** |
| Botões (12) | ⚠️ conforme `PINOS_BOTOES` em `Notas.h` |

### Mapa das notas ⚠️ (confira com `Notas.h`)
| Índice | Nota | Tecla | Frequência (Hz) | Pino |
|---|---|---|---|---|
| 0 | C4 (Dó) | Branca | 261.63 | ⚠️ |
| 1 | C#4 | Preta | 277.18 | ⚠️ |
| 2 | D4 (Ré) | Branca | 293.66 | ⚠️ |
| 3 | D#4 | Preta | 311.13 | ⚠️ |
| 4 | E4 (Mi) | Branca | 329.63 | ⚠️ |
| 5 | F4 (Fá) | Branca | 349.23 | ⚠️ |
| 6 | F#4 | Preta | 369.99 | ⚠️ |
| 7 | G4 (Sol) | Branca | 392.00 | ⚠️ |
| 8 | G#4 | Preta | 415.30 | ⚠️ |
| 9 | A4 (Lá) | Branca | 440.00 | ⚠️ |
| 10 | A#4 | Preta | 466.16 | ⚠️ |
| 11 | B4 (Si) | Branca | 493.88 | ⚠️ |

## 🔌 Esquema de ligação
```
Botões:          Pino Dx ──[botão]── GND      (INPUT_PULLUP: solto=HIGH, pressionado=LOW)

Potenciômetros:  5V ──┐
                      [POT]── cursor → A0 / A1
                 GND ─┘

Áudio:           D9 ──[100–220 Ω]──(+) Piezo/Alto-falante (−)── GND
             ou  D9 ──> entrada do amplificador (PAM8403), GND comum
```
> 💡 Use um barramento de GND comum para todos os botões, potenciômetros e o áudio.

## 🗂 Estrutura do código
```
SintetizadorArduino/
├── SintetizadorArduino.ino   # Lógica principal: leitura de botões e potenciômetros
├── Notas.h                   # Pinos dos botões, NUM_NOTAS e tabela FREQUENCIAS
├── Oscillator.h              # Interface do oscilador
└── Oscillator.cpp            # Geração de áudio (tabelas de onda + PWM/timers)
```

### API do `Oscillator`
| Função | Descrição |
|---|---|
| `Oscillator::begin()` | Configura os timers e a saída PWM no pino 9 |
| `Oscillator::setWave(uint8_t w)` | Seleciona a onda: 0=senoidal, 1=quadrada, 2=dente de serra, 3=triangular |
| `Oscillator::setVolume(uint8_t v)` | Volume de 0 a 255 |
| `Oscillator::setFrequency(float f)` | Frequência em Hz (0 = silêncio) |

## ⚙️ Funcionamento
1. **`setup()`**: configura os 12 pinos como `INPUT_PULLUP` e inicializa o oscilador.
2. **`loop()`** (a cada ~5 ms):
   - Lê **A0** (0–1023) e faz `>> 8`, o que resulta em 0–3, o índice da forma de onda.
   - Lê **A1** (0–1023) e faz `>> 2`, o que resulta em 0–255, o volume.
   - `lerBotao()` varre os botões e devolve o índice do primeiro pressionado, ou `-1` se nenhum estiver.
   - A frequência só é atualizada quando a tecla muda (`notaAnterior`), o que evita reinicializações desnecessárias.
   - O `delay(5)` funciona como um debounce simples.
3. **Síntese de áudio** ⚠️: o oscilador usa síntese por tabela de onda (*wavetable*) com acumulador de fase. Um timer gera interrupções em taxa fixa, e a amostra calculada, já multiplicada pelo volume, é escrita no PWM do pino 9 (Timer1).

## 🚀 Como compilar e enviar
1. Instale a [Arduino IDE 2.x](https://www.arduino.cc/en/software).
2. Abra `SintetizadorArduino/SintetizadorArduino.ino`. As 4 abas abrem juntas.
3. Em **Select Board**, escolha **Arduino UNO** e a porta COM correspondente.
4. Clique em **✓ Verify** para compilar e depois em **→ Upload** (`Ctrl+U`).
5. Aguarde a mensagem **"Done uploading"**.

> Nenhuma biblioteca externa é necessária.

## 🛠 Solução de problemas
| Problema | Solução |
|---|---|
| Porta COM não aparece | Troque o cabo USB (alguns só carregam) ou instale o driver CH340 (clones) |
| `not in sync` / `programmer is not responding` | Confira a placa e a porta selecionadas |
| `Port busy` / `Access denied` | Feche o Serial Monitor ou outros programas que usem a porta |
| Nenhum som | Use um piezo **passivo** (o ativo não funciona) e confira o GND comum e o volume em A1 |
| Nota toca sozinha | Botão ligado errado: ele deve fechar com o **GND** |
| Chiado ou ruído | Use amplificador, capacitor de desacoplamento e cabos curtos |
| Forma de onda não muda | Confira se o cursor do potenciômetro está em A0 |

## 📈 Status
- [x] Código desenvolvido
- [x] Compilação e upload validados no Arduino Uno
- [ ] Montagem física na case
- [ ] Teste de cada botão e potenciômetro

## 👥 Autores
- Davi Todt
- Mateus
