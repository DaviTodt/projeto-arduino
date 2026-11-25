// Compilar: g++ -std=c++17 -O2 main.cpp -o synth
// Rodar:    .\synth.exe   |   .\synth.exe saw

#include <iostream>
#include <string>
#include <vector>
#include "Oscillator.h"
#include "Envelope.h"
#include "WavWriter.h"

// Renderiza uma nota e adiciona ao buffer
void renderNote(std::vector<float>& buf, Wave wave, int midiNote,
                double duration, double volume, const Envelope& env) {
    Oscillator osc(wave);
    osc.setFrequency(midiToFreq(midiNote));

    int total = static_cast<int>((duration + env.release) * SAMPLE_RATE);
    for (int i = 0; i < total; ++i) {
        double t = static_cast<double>(i) / SAMPLE_RATE;
        buf.push_back(static_cast<float>(osc.next() * env.level(t, duration) * volume));
    }
}

// Escala de Lá menor (A3 a A4) + arpejo
void generate(Wave wave) {
    Envelope env;
    std::vector<float> buffer;

    const int melody[] = {57, 59, 60, 62, 64, 65, 67, 69,
                          69, 64, 60, 57, 60, 64, 69};
    for (int note : melody)
        renderNote(buffer, wave, note, 0.30, 0.4, env);

    std::string file = std::string(waveName(wave)) + ".wav";
    if (writeWav(file, buffer)) std::cout << "Gerado: " << file << "\n";
    else std::cerr << "Erro ao gravar: " << file << "\n";
}

int main(int argc, char** argv) {
    const std::vector<Wave> all = {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle};

    if (argc > 1) {
        std::string arg = argv[1];
        for (Wave w : all)
            if (arg == waveName(w)) { generate(w); return 0; }
        std::cerr << "Onda desconhecida. Use: sine, square, saw ou triangle\n";
        return 1;
    }

    for (Wave w : all) generate(w);
    return 0;
}
