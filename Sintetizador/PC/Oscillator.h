#pragma once
#include <cmath>

constexpr double PI = 3.14159265358979323846;
constexpr int SAMPLE_RATE = 44100;

enum class Wave { Sine, Square, Saw, Triangle };

// Oscilador: fase de 0 a 1 que avança a cada amostra
class Oscillator {
public:
    explicit Oscillator(Wave w = Wave::Sine) : wave_(w) {}

    void setFrequency(double hz) { increment_ = hz / SAMPLE_RATE; }
    void reset() { phase_ = 0.0; }

    double next() {
        double out = 0.0;
        switch (wave_) {
            case Wave::Sine:     out = std::sin(2.0 * PI * phase_); break;
            case Wave::Square:   out = (phase_ < 0.5) ? 1.0 : -1.0; break;
            case Wave::Saw:      out = 2.0 * phase_ - 1.0; break;
            case Wave::Triangle: out = 4.0 * std::fabs(phase_ - 0.5) - 1.0; break;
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

inline double midiToFreq(int note) {
    return 440.0 * std::pow(2.0, (note - 69) / 12.0);
}

inline const char* waveName(Wave w) {
    switch (w) {
        case Wave::Sine:     return "sine";
        case Wave::Square:   return "square";
        case Wave::Saw:      return "saw";
        case Wave::Triangle: return "triangle";
    }
    return "";
}
