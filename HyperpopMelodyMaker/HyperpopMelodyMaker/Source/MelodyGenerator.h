#pragma once
#include <vector>
#include <random>
#include <algorithm>
#include <cmath>

// Generador de melodias hyperpop / hypertrap. Sin dependencias de JUCE.
// Tiempos en negras (quarter notes): 1 compas = 4.0, 1 paso de 1/16 = 0.25.

namespace hp
{
    static const char* const kNoteNames[12] = { "C", "C#", "D", "D#", "E", "F",
                                                "F#", "G", "G#", "A", "A#", "B" };

    struct ScaleDef { const char* name; std::vector<int> iv; };
    inline const std::vector<ScaleDef>& scales()
    {
        static const std::vector<ScaleDef> s = {
            { "Menor natural",     { 0, 2, 3, 5, 7, 8, 10 } },
            { "Menor armonica",    { 0, 2, 3, 5, 7, 8, 11 } },
            { "Frigia",            { 0, 1, 3, 5, 7, 8, 10 } },
            { "Dorica",            { 0, 2, 3, 5, 7, 9, 10 } },
            { "Lidia (brillante)", { 0, 2, 4, 6, 7, 9, 11 } },
            { "Mayor",             { 0, 2, 4, 5, 7, 9, 11 } },
            { "Pentatonica menor", { 0, 3, 5, 7, 10 } } };
        return s;
    }

    // lens: duraciones posibles en pasos de 1/16 | lenMult: staccato (<1) / legato (>1)
    // leap: prob. de salto grande | reps: repeticiones del stutter (3 = tresillo trap)
    struct StyleDef { const char* name; std::vector<int> lens; double lenMult, leap; int reps; double glitchMult; };
    inline const std::vector<StyleDef>& styles()
    {
        static const std::vector<StyleDef> s = {
            { "Hyperpop (arpegios brillantes)", { 1, 1, 1, 2 },    0.8, 0.25, 4, 0.6 },
            { "Hypertrap (campanas / lead)",    { 2, 2, 3, 4, 1 }, 0.9, 0.12, 3, 0.8 },
            { "Glitchcore (stutters)",          { 1, 1, 2 },       0.5, 0.30, 8, 1.2 } };
        return s;
    }

    struct Params
    {
        int style = 0, root = 9, scale = 0, octave = 5, bars = 4;
        double density = 0.7, glitch = 0.3, jumps = 0.2, variation = 0.3;
        bool doubleOctave = false;
        int seed = 1;
    };

    struct Note { double start, length; int pitch, vel; };

    inline int clampi (int x, int lo, int hi) { return std::max (lo, std::min (hi, x)); }
    inline double clampd (double x, double lo, double hi) { return std::max (lo, std::min (hi, x)); }

    inline std::vector<Note> generate (const Params& p)
    {
        std::mt19937 rng (p.seed > 0 ? (unsigned) p.seed : std::random_device{}());
        auto uni    = [&]() { return std::uniform_real_distribution<double> (0.0, 1.0) (rng); };
        auto chance = [&] (double x) { return uni() < x; };
        auto pick   = [&] (const std::vector<int>& v) { return v[(size_t) (uni() * (double) v.size()) % v.size()]; };
        auto range  = [&] (double a, double b) { return a + (b - a) * uni(); };

        const auto& st = styles()[(size_t) clampi (p.style, 0, (int) styles().size() - 1)];
        const auto& sc = scales()[(size_t) clampi (p.scale, 0, (int) scales().size() - 1)].iv;
        const int nEsc = (int) sc.size();
        const int base = 12 * p.octave + p.root;
        const int steps = 16;
        const double stepQ = 0.25;
        const double glitch = p.glitch * st.glitchMult;

        auto pitchOf = [&] (int d)
        {
            int o = (int) std::floor ((double) d / nEsc);
            int i = d - o * nEsc;
            return base + sc[(size_t) i] + 12 * o;
        };

        struct M { int step, deg, len; double vel; };

        auto makeMotif = [&]()
        {
            std::vector<M> m;
            int deg = pick ({ 0, 2, 4 });
            int s = 0;
            while (s < steps)
            {
                if (s == 0 || chance (p.density))
                {
                    if (s > 0)
                    {
                        if (chance (st.leap)) deg += pick ({ -4, -3, 3, 4, 7 });
                        else                  deg += pick ({ -2, -1, -1, 0, 1, 1, 2 });
                    }
                    deg = clampi (deg, -3, 9);
                    int ln = std::min (pick (st.lens), steps - s);
                    m.push_back ({ s, deg, ln, (s % 4 == 0) ? 0.92 : 0.72 });
                    s += ln;
                }
                else
                    ++s;
            }
            return m;
        };

        const auto motifA = makeMotif();
        const auto motifB = makeMotif();
        std::vector<Note> out;

        auto push = [&] (double t, double len, int pitch, double vel)
        {
            vel = clampd (vel, 0.2, 1.0);
            auto add = [&] (int pt, double v)
            {
                if (pt < 0 || pt > 127) return;
                out.push_back ({ t, len, pt, clampi ((int) std::lround (v * 127.0), 20, 127) });
            };
            add (pitch, vel);
            if (p.doubleOctave) add (pitch + 12, vel * 0.65);
        };

        for (int b = 0; b < p.bars; ++b)
        {
            std::vector<M> notes = (b % 4 == 2) ? motifB : motifA;

            if (b > 0)
                for (auto& n : notes)
                    if (chance (p.variation * 0.5)) n.deg += pick ({ -2, -1, 1, 2 });

            // fill ascendente al final de cada frase de 4 compases
            if (b % 4 == 3 || (b == p.bars - 1 && p.bars > 1))
            {
                std::vector<M> kept;
                for (auto n : notes)
                    if (n.step < steps - 4) { n.len = std::min (n.len, steps - 4 - n.step); kept.push_back (n); }
                notes = kept;
                int ini = pick ({ 0, 1, 2 });
                for (int i = 0; i < 4; ++i)
                    notes.push_back ({ steps - 4 + i, ini + i, 1, 0.8 + 0.05 * i });
            }

            const double t0 = b * 4.0;
            for (const auto& n : notes)
            {
                const double t = t0 + n.step * stepQ;
                const double total = n.len * stepQ;
                int pitch = pitchOf (n.deg);
                if (chance (p.jumps) && pitch + 12 <= 127) pitch += 12;
                const double v = clampd (n.vel + range (-0.08, 0.08), 0.3, 1.0);

                if (chance (glitch))
                {
                    const int reps = st.reps;
                    const double seg = total / reps;
                    for (int i = 0; i < reps; ++i)
                    {
                        double ramp = 0.55 + 0.45 * i / (double) std::max (1, reps - 1);
                        push (t + i * seg, seg * 0.9, pitch, v * ramp);
                    }
                }
                else
                    push (t, total * st.lenMult, pitch, v);
            }
        }

        std::sort (out.begin(), out.end(), [] (const Note& a, const Note& b) { return a.start < b.start; });
        return out;
    }
}
