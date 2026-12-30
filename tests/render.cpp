// render <in.f32> <out.f32> <controls.f32> <sampleRate> <block>
// Audio: interleaved stereo float32. Controls: one float32 per control, for every frame. Tempo is fixed at 120 BPM.
#include "../src/Engine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static std::vector<float> load (const char* path)
{
    std::vector<float> v;
    if (auto* f = std::fopen (path, "rb"))
    {
        std::fseek (f, 0, SEEK_END); v.resize ((size_t) std::ftell (f) / 4); std::rewind (f);
        if (std::fread (v.data(), 4, v.size(), f) != v.size()) v.clear();
        std::fclose (f);
    }
    return v;
}

int main (int argc, char** argv)
{
    if (argc == 2 && std::strcmp (argv[1], "params") == 0)
    {
        for (const auto& p : fx::params) std::printf ("%s\t%.17g\t%.17g\t%.17g\t%d\t%d\n", p.id, p.min, p.max, p.initial, p.logarithmic, p.toggle);
        std::printf ("%.17g\n", fx::tailSeconds);
        return 0;
    }
    if (argc < 6) return 2;
    auto x = load (argv[1]);
    const auto k = load (argv[3]);
    const double sr = std::atof (argv[4]);
    const int block = std::atoi (argv[5]), np = fx::numParams;
    const int n = (int) std::min (x.size() / 2, k.size() / (size_t) np);
    if (n == 0 || block < 1) return 3;

    fx::Engine e;
    for (int i = 0; i < np; ++i) e.set (i, k[(size_t) i]);
    e.prepare (sr);
    std::vector<float> l ((size_t) block), r ((size_t) block);
    const auto t0 = std::chrono::steady_clock::now();
    for (int p = 0; p < n; p += block)
    {
        const int m = std::min (block, n - p);
        for (int i = 0; i < m; ++i) { l[(size_t) i] = x[(size_t) (2 * (p + i))]; r[(size_t) i] = x[(size_t) (2 * (p + i) + 1)]; }
        for (int i = 0; i < np; ++i) e.set (i, k[(size_t) p * (size_t) np + (size_t) i]);
        e.setTransport (120.0, p / sr * 2.0, true);
        e.process (l.data(), r.data(), m);
        for (int i = 0; i < m; ++i) { x[(size_t) (2 * (p + i))] = l[(size_t) i]; x[(size_t) (2 * (p + i) + 1)] = r[(size_t) i]; }
    }
    std::printf ("%.6f\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (n / sr));
    auto* f = std::fopen (argv[2], "wb");
    std::fwrite (x.data(), 4, (size_t) n * 2, f);
    std::fclose (f);
}
