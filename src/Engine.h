#pragma once
// All of the sound, and the list of controls. This is the file to change for a new effect.
// It must not use JUCE: the Ableton plugin, the draft page and the tests all share it.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace fx
{
struct Param
{
    const char* id;      // never change after release: saved sets rely on it
    const char* name;
    const char* unit;
    double min, max, initial;
    bool logarithmic;    // good for frequencies and times (min must be above 0)
    bool toggle;         // on/off button, min 0 and max 1
};

// The knobs and switches, in order. The plugin window and the draft page are built from this list.
enum { cutoff, mix, mono };
inline constexpr Param params[] {
    { "cutoff", "Cutoff", "Hz", 40.0, 18000.0, 18000.0, true,  false },
    { "mix",    "Mix",    "%",  0.0,  100.0,   100.0,   false, false },
    { "mono",   "Mono",   "",   0.0,  1.0,     0.0,     false, true  },
};
inline constexpr int numParams = (int) (sizeof (params) / sizeof (params[0]));

// How long sound can go on after the input stops, for the host.
inline constexpr double tailSeconds = 0.0;

// Glides towards its target, so moving a control does not click.
struct Smoothed
{
    double value = 0, target = 0, coeff = 1;
    void prepare (double sr, double ms) { coeff = 1.0 - std::exp (-1000.0 / (ms * sr)); value = target; }
    double next() { value += coeff * (target - value); return value; }
};

class Engine
{
public:
    Engine() { for (int i = 0; i < numParams; ++i) set (i, params[i].initial); }

    // Called before audio starts. The only place that may allocate memory.
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& c : control) c.prepare (sr, 20.0);
        reset();
    }

    void reset() { state.fill ({}); }

    // A control moved. Values are in the units of the list above.
    void set (int index, double value)
    {
        control[(size_t) index].target = index == cutoff ? std::log (value) : value;
    }

    // Host tempo, position in beats and whether it is playing. For tempo-synced effects.
    void setTransport (double /*bpm*/, double /*beat*/, bool /*playing*/) {}

    // Stereo, in place. For a mono track both pointers are the same.
    void process (float* left, float* right, int n)
    {
        const bool oneChannel = left == right;
        for (int i = 0; i < n; ++i)
        {
            const double hz = std::exp (control[cutoff].next());
            const double wet = control[mix].next() * 0.01;
            const double sum = control[mono].next();

            // Two-stage state-variable low-pass, steady while the cutoff moves.
            const double g = std::tan (3.14159265358979 * std::min (hz, 0.45 * sr) / sr);
            const double a1 = 1.0 / (1.0 + g * (g + 1.41421356)), a2 = g * a1, a3 = g * a2;

            const double in[2] { left[i], right[i] };
            double out[2];
            for (size_t c = 0; c < 2; ++c)
            {
                auto& s = state[c];
                const double v3 = in[c] - s.b, v1 = a1 * s.a + a2 * v3, v2 = s.b + a2 * s.a + a3 * v3;
                s.a = 2.0 * v1 - s.a;
                s.b = 2.0 * v2 - s.b;
                out[c] = in[c] + wet * (v2 - in[c]);
            }

            const double mid = 0.5 * (out[0] + out[1]);
            left[i] = (float) (out[0] + sum * (mid - out[0]));
            if (! oneChannel)
                right[i] = (float) (out[1] + sum * (mid - out[1]));
        }
    }

private:
    struct State { double a = 0, b = 0; };
    std::array<State, 2> state;
    std::array<Smoothed, numParams> control;
    double sr = 44100;
};
} // namespace fx
