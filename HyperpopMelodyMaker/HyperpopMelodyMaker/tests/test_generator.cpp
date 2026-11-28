#include "../Source/MelodyGenerator.h"
#include <cstdio>
int main()
{
    for (int st = 0; st < 3; ++st)
        for (int dbl = 0; dbl < 2; ++dbl)
        {
            hp::Params p; p.style = st; p.doubleOctave = dbl; p.seed = 42; p.bars = 8;
            auto n = hp::generate (p);
            int lo = 999, hi = -1; double end = 0;
            for (auto& x : n) { lo = std::min (lo, x.pitch); hi = std::max (hi, x.pitch); end = std::max (end, x.start + x.length); }
            std::printf ("style %d dbl %d: %zu notas, pitch %d-%d, fin %.2f / 32.0\n", st, dbl, n.size(), lo, hi, end);
        }
}
