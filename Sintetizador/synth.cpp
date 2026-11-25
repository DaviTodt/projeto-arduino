// Sintetizador simples em C++ (sem dependências externas)
// Gera arquivos WAV com as 4 ondas básicas: sine, square, saw e triangle.
//
// Compilar:  g++ -std=c++17 -O2 synth.cpp -o synth
// Rodar:     ./synth            (gera sine.wav, square.wav, saw.wav, triangle.wav)
//            ./synth saw        (gera só o saw.wav)

#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

constexpr double PI = 3.14159265358979323846;
constexpr int SAMPLE_RATE = 44100;

enum class Wave { Sine, Square, Saw, Triangle };

// ---------------------------------------------------------------
// Oscilador: usa uma fase de 0 a 1 que avança a cada amostra
// ---------------------------------------------------------------
class Oscillator {
public:
    explicit Oscillator(Wave w = Wave::Sine) : wave_(w) {}

    void setFrequency(double hz) { increment_ = hz / SAMPLE_RATE; }
    void reset() { phase_ = 0.0; }

    double next() {
        double out = 0.0;
        switch (wave_) {
            case Wave::Sine:
                out = std::sin(2.0 * PI * phase_);
                break;
            case Wave::Square:
                out = (phase_ < 0.5) ? 1.0 : -1.0;
                break;
            case Wave::Saw:
                out = 2.0 * phase_ - 1.0;
                break;
            case Wave::Triangle:
                out = 4.0 * std::fabs(phase_ - 0.5) - 1.0;
                break;
        }
        phase_ += increment_;
        if (phase_ >= 1.0) phase_ -= 1.0;
        return out;
    }

private:
    Wave wave_;
    double phase_ = 0.0;
    double increment_ = 0.0;
};

// ---------------------------------------------------------------
// Envelope ADSR simples (evita "cliques" no início e no fim da nota)
// ---------------------------------------------------------------
struct Envelope {
    double attack = 0.01;   // segundos
    double decay = 0.10;
    double sustain = 0.7;   // nível (0 a 1)
    double release = 0.15;

    // t = tempo desde o início da nota, dur = duração até soltar a tecla
    double level(double t, double dur) const {
        if (t < attack) return t / attack;
        if (t < attack + decay)
            return 1.0 - (1.0 - sustain) * ((t - attack) / decay);
        if (t < dur) return sustain;
        double r = (t - dur) / release;
        return r >= 1.0 ? 0.0 : sustain * (1.0 - r);
    }
};

// ---------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------
double midiToFreq(int note) { return 440.0 * std::pow(2.0, (note - 69) / 12.0); }

const char* waveName(Wave w) {
    switch (w) {
        case Wave::Sine:     return "sine";
        case Wave::Square:   return "square";
        case Wave::Saw:      return "saw";
        case Wave::Triangle: return "triangle";
    }
    return "";
}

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

// Grava um WAV mono 16 bits
void writeWav(const std::string& path, const std::vector<float>& samples) {
    std::ofstream f(path, std::ios::binary);
    auto w32 = [&](uint32_t v) { f.write(reinterpret_cast<char*>(&v), 4); };
    auto w16 = [&](uint16_t v) { f.write(reinterpret_cast<char*>(&v), 2); };

    uint32_t dataSize = static_cast<uint32_t>(samples.size() * 2);
    f.write("RIFF", 4); w32(36 + dataSize);
    f.write("WAVE", 4);
    f.write("fmt ", 4); w32(16);
    w16(1);                    // PCM
    w16(1);                    // mono
    w32(SAMPLE_RATE);
    w32(SAMPLE_RATE * 2);      // byte rate
    w16(2);                    // block align
    w16(16);                   // bits por amostra
    f.write("data", 4); w32(dataSize);

    for (float s : samples) {
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        int16_t v = static_cast<int16_t>(s * 32767);
        f.write(reinterpret_cast<char*>(&v), 2);
    }
}

// ---------------------------------------------------------------
// Programa principal: toca uma escala + arpejo de Lá menor
// ---------------------------------------------------------------
void generate(Wave wave) {
    Envelope env;
    std::vector<float> buffer;

    // Escala de Lá menor (A3 a A4) e depois um arpejo
    const int melody[] = {57, 59, 60, 62, 64, 65, 67, 69,   // escala
                          69, 64, 60, 57, 60, 64, 69};      // arpejo
    for (int note : melody)
        renderNote(buffer, wave, note, 0.30, 0.4, env);

    std::string file = std::string(waveName(wave)) + ".wav";
    writeWav(file, buffer);
    std::cout << "Gerado: " << file << "\n";
}

int main(int argc, char** argv) {
    const std::vector<Wave> all = {Wave::Sine, Wave::Square, Wave::Saw, Wave::Triangle};

    if (argc > 1) {
        std::string arg = argv[1];
        for (Wave w : all) {
            if (arg == waveName(w)) { generate(w); return 0; }
        }
        std::cerr << "Onda desconhecida. Use: sine, square, saw ou triangle\n";
        return 1;
    }

    for (Wave w : all) generate(w);
    return 0;
}
