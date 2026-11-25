#pragma once
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#include "Oscillator.h"   // SAMPLE_RATE

// Grava um WAV mono de 16 bits
inline bool writeWav(const std::string& path, const std::vector<float>& samples) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;

    auto w32 = [&](uint32_t v) { f.write(reinterpret_cast<char*>(&v), 4); };
    auto w16 = [&](uint16_t v) { f.write(reinterpret_cast<char*>(&v), 2); };

    uint32_t dataSize = static_cast<uint32_t>(samples.size() * 2);
    f.write("RIFF", 4); w32(36 + dataSize);
    f.write("WAVE", 4);
    f.write("fmt ", 4); w32(16);
    w16(1);                 // PCM
    w16(1);                 // mono
    w32(SAMPLE_RATE);
    w32(SAMPLE_RATE * 2);   // byte rate
    w16(2);                 // block align
    w16(16);                // bits por amostra
    f.write("data", 4); w32(dataSize);

    for (float s : samples) {
        if (s > 1.0f)  s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        int16_t v = static_cast<int16_t>(s * 32767);
        f.write(reinterpret_cast<char*>(&v), 2);
    }
    return true;
}
