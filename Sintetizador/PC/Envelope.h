#pragma once

// Envelope ADSR simples (evita cliques no início e no fim da nota)
struct Envelope {
    double attack  = 0.01;  // segundos
    double decay   = 0.10;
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
