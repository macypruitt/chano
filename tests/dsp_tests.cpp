// Dependency-free DSP tests. Build: g++ -std=c++20 -O2 -I. tests/dsp_tests.cpp -o dsp_tests
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "dsp/ChannelStrip.h"

using namespace chano1;

static int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; std::printf("  FAIL %s:%d  %s  -> ", __FILE__, __LINE__, #cond); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static const double SR = 48000.0;

static Params neutral() {
    Params p;
    p.character = 0;   // CLEAN
    p.heat = 0;
    p.ceiling = 0;     // 0 dBFS
    p.softness = 0;    // HARD: linear right up to the ceiling
    return p;
}

static std::vector<float> sine(double hz, double ampDb, int n) {
    std::vector<float> v((size_t) n);
    double a = dbToGain(ampDb);
    for (int i = 0; i < n; ++i) v[(size_t) i] = (float) (a * std::sin(2 * kPi * hz * i / SR));
    return v;
}

static std::vector<float> run(ChannelStrip& s, const Params& p, std::vector<float> in, MeterFrame* last = nullptr) {
    std::vector<float> r = in;
    s.setParams(p);
    for (size_t pos = 0; pos < in.size(); pos += 256) {
        int n = (int) std::min<size_t>(256, in.size() - pos);
        MeterFrame m = s.process(in.data() + pos, r.data() + pos, n);
        if (last) *last = m;
    }
    return in;
}

static double rms(const std::vector<float>& v, size_t from, size_t to) {
    double acc = 0;
    for (size_t i = from; i < to; ++i) acc += (double) v[i] * v[i];
    return std::sqrt(acc / (double) (to - from));
}

// Steady-state gain in dB of the strip for a sine.
static double gainDb(const Params& p, double hz, double ampDb, MeterFrame* m = nullptr) {
    ChannelStrip s; s.prepare(SR);
    auto in = sine(hz, ampDb, (int) SR * 2);
    auto out = run(s, p, in, m);
    return gainToDb(rms(out, in.size() / 2, in.size()) / rms(in, in.size() / 2, in.size()));
}

static void testLatencyAndNull() {
    std::printf("latency + null\n");
    for (int os = 0; os < 4; ++os) {
        Params p = neutral(); p.oversample = os;
        ChannelStrip s; s.prepare(SR);
        const int lat = s.latencySamples();
        CHECK(lat == 54, "latency %d", lat);

        std::vector<float> imp(2048, 0.0f); imp[100] = 0.03f;
        auto out = run(s, p, imp);
        size_t peak = 0;
        for (size_t i = 0; i < out.size(); ++i) if (std::abs(out[i]) > std::abs(out[peak])) peak = i;
        CHECK((int) peak == 100 + lat, "os %d: impulse peak at %zu, want %d", os, peak, 100 + lat);

        ChannelStrip s2; s2.prepare(SR);
        auto in = sine(1000.0, -30.0, 24000);
        auto y = run(s2, p, in);
        double err = 0, ref = 0;
        for (size_t i = 4000; i + (size_t) lat < in.size(); ++i) {
            double d = y[i + (size_t) lat] - in[i];
            err += d * d; ref += (double) in[i] * in[i];
        }
        double resDb = 10 * std::log10(err / ref + 1e-30);
        CHECK(resDb < (os == 0 ? -100.0 : -55.0), "os %d: null residual %.1f dB", os, resDb);
    }
}

static void testFilters() {
    std::printf("cuts + eq\n");
    Params p = neutral(); p.lowCutHz = 60;
    double g20 = gainDb(p, 20, -30), g60 = gainDb(p, 60, -30), g90 = gainDb(p, 90, -30), g1k = gainDb(p, 1000, -30);
    CHECK(g20 < -24 && g20 > -33, "low cut 60: 20 Hz %.2f dB", g20);
    CHECK(g60 < 0 && g60 > -4, "low cut 60: 60 Hz %.2f dB", g60);
    CHECK(g90 < 1.5, "low cut 60: bump at 90 Hz %.2f dB", g90);
    CHECK(std::abs(g1k) < 0.1, "low cut 60: 1 kHz %.2f dB", g1k);

    p = neutral(); p.highCutHz = 8000;
    double h8 = gainDb(p, 8000, -30), h16 = gainDb(p, 16000, -30), h1 = gainDb(p, 1000, -30);
    CHECK(std::abs(h8 + 3.0) < 0.5, "high cut 8k: 8 kHz %.2f dB", h8);
    CHECK(h16 < -11, "high cut 8k: 16 kHz %.2f dB", h16);
    CHECK(std::abs(h1) < 0.1, "high cut 8k: 1 kHz %.2f dB", h1);

    // Knob travel: OFF at the bottom, then 20..500 Hz and 20k..2k.
    CHECK(lowCutHzFromPos(0.0) == 0.0 && highCutHzFromPos(0.01) == 0.0, "cut off zone");
    CHECK(std::abs(lowCutHzFromPos(1.0) - 500.0) < 1e-6 && std::abs(lowCutHzFromPos(0.5) - 100.0) < 1e-6, "low cut travel");
    CHECK(std::abs(highCutHzFromPos(1.0) - 2000.0) < 1e-6 && std::abs(highCutHzFromPos(0.5) - 6324.555) < 0.01, "high cut travel");

    // Every band reaches +/-15 dB at its centre (shelves: well into the shelf) and leaves the far end alone.
    for (double db : { -15.0, -6.0, 3.0, 15.0 }) {
        p = neutral(); p.lowDb = db;
        CHECK(std::abs(gainDb(p, 20, -40) - db) < 0.7, "LOW %+.0f @20 Hz: %.2f", db, gainDb(p, 20, -40));
        CHECK(std::abs(gainDb(p, 5000, -40)) < 0.3, "LOW %+.0f @5 kHz: %.2f", db, gainDb(p, 5000, -40));
        p = neutral(); p.lowMidDb = db;
        CHECK(std::abs(gainDb(p, 400, -40) - db) < 0.2, "LOW MID %+.0f @400: %.2f", db, gainDb(p, 400, -40));
        CHECK(std::abs(gainDb(p, 40, -40)) < 1.0 && std::abs(gainDb(p, 6000, -40)) < 1.0, "LOW MID %+.0f stays local", db);
        p = neutral(); p.highMidDb = db;
        CHECK(std::abs(gainDb(p, 2500, -40) - db) < 0.2, "HIGH MID %+.0f @2.5k: %.2f", db, gainDb(p, 2500, -40));
        p = neutral(); p.highDb = db;
        CHECK(std::abs(gainDb(p, 20000, -40) - db) < 1.0, "HIGH %+.0f @20k: %.2f", db, gainDb(p, 20000, -40));
        CHECK(std::abs(gainDb(p, 200, -40)) < 0.3, "HIGH %+.0f @200: %.2f", db, gainDb(p, 200, -40));
    }
    // Out-of-range values are clamped, not trusted.
    p = neutral(); p.lowMidDb = 40;
    CHECK(std::abs(gainDb(p, 400, -40) - 15.0) < 0.2, "gain clamp: %.2f", gainDb(p, 400, -40));
}

static void testCompressor() {
    std::printf("compressor\n");
    Params p = neutral(); p.knee = 0; p.release = 2; p.scFilter = 0; // HARD, x1
    MeterFrame m;
    double g = gainDb(p, 1000, -6, &m);
    CHECK(m.gainReductionDb < -5 && m.gainReductionDb > -13, "hard knee, -6 dBFS in: GR %.2f dB", m.gainReductionDb);
    CHECK(g < -4, "hard knee: gain %.2f dB", g);
    CHECK(std::abs(gainDb(p, 1000, -30)) < 0.05, "below threshold stays unity: %.3f", gainDb(p, 1000, -30));

    p.knee = 3; // SOFT is gentler than HARD
    MeterFrame ms; gainDb(p, 1000, -6, &ms);
    CHECK(ms.gainReductionDb > m.gainReductionDb, "soft %.2f vs hard %.2f", ms.gainReductionDb, m.gainReductionDb);

    // Parallel mix: 25 % wet reduces less than 100 %.
    Params q = neutral(); q.knee = 0; q.compMix = 0;
    CHECK(gainDb(q, 1000, -6) > g + 1.0, "25 %% mix %.2f vs 100 %% %.2f", gainDb(q, 1000, -6), g);

    // Release: loud burst then quiet; GR recovers (fixed and AUTO).
    for (int rel : { 2, 5 }) {
        Params r = neutral(); r.knee = 0; r.release = rel;
        ChannelStrip s; s.prepare(SR);
        auto loud = sine(1000, -6, 24000);
        run(s, r, loud);
        MeterFrame after;
        auto quiet = sine(1000, -40, 96000);
        run(s, r, quiet, &after);
        CHECK(after.gainReductionDb > -0.5, "release %d: GR after 2 s = %.2f dB", rel, after.gainReductionDb);
    }
}

static void testSaturationAndLimiter() {
    std::printf("saturation + limiter\n");
    // MIX 0 %: character, heat and cuts must not matter.
    Params p = neutral(); p.character = 2; p.heat = 4; p.satLowCut = 3; p.satHighCut = 4; p.satMix = 0;
    CHECK(std::abs(gainDb(p, 1000, -30)) < 0.01, "sat mix 0: %.3f dB", gainDb(p, 1000, -30));

    // Each character changes the signal at high heat; CLEAN does not.
    for (int ch = 1; ch < 4; ++ch) {
        Params c = neutral(); c.character = ch; c.heat = 4; c.oversample = 2;
        ChannelStrip s; s.prepare(SR);
        auto in = sine(100, -26, 48000);
        auto out = run(s, c, in);
        double err = 0, ref = 0;
        int lat = s.latencySamples();
        for (size_t i = 24000; i + (size_t) lat < in.size(); ++i) { double d = out[i + (size_t) lat] - in[i]; err += d * d; ref += (double) in[i] * in[i]; }
        CHECK(10 * std::log10(err / ref) > -40, "character %d audible: %.1f dB", ch, 10 * std::log10(err / ref));
        for (float v : out) { CHECK(std::isfinite(v), "finite"); if (!std::isfinite(v)) break; }
    }

    // Limiter: hot input never exceeds the ceiling.
    for (int soft = 0; soft < 4; ++soft) for (int os = 0; os < 4; ++os) {
        Params l = neutral(); l.ceiling = 2; l.softness = soft; l.oversample = os; l.compMix = 0; l.knee = 3;
        ChannelStrip s; s.prepare(SR);
        MeterFrame m;
        auto in = sine(997, 6, 24000);
        auto out = run(s, l, in, &m);
        float peak = 0; for (size_t i = 0; i < out.size(); ++i) peak = std::max(peak, std::abs(out[i]));
        CHECK(gainToDb(peak) <= -1.0 + 0.001, "soft %d os %d: peak %.3f dBFS", soft, os, gainToDb(peak));
        CHECK(m.shavedDb > 0.1, "shaved meter %.2f", m.shavedDb);
    }
    // Below the knee the limiter is transparent (covered by the null test), and the clip flag is off.
    {
        Params l = neutral(); l.softness = 2;
        ChannelStrip s; s.prepare(SR);
        MeterFrame m; run(s, l, sine(1000, -30, 9600), &m);
        CHECK(!m.clip && m.shavedDb < 0.01, "quiet: clip %d shaved %.3f", (int) m.clip, m.shavedDb);
    }
}

static void testStepsDoNotClick() {
    std::printf("switch steps do not click\n");
    auto in = sine(100, -20, 48000);
    const double steady = dbToGain(-20) * 2 * kPi * 100 / SR;
    struct Step { const char* name; void (*apply)(Params&); };
    const Step steps[] = {
        { "low cut on",   [](Params& p) { p.lowCutHz = 120; } },
        { "high cut on",  [](Params& p) { p.highCutHz = 5000; } },
        { "low +15",      [](Params& p) { p.lowDb = 15; } },
        { "low mid -15",  [](Params& p) { p.lowMidDb = -15; } },
        { "drive +12",    [](Params& p) { p.drive = 4; } },
        { "character",    [](Params& p) { p.character = 2; p.heat = 3; } },
        { "sat cuts",     [](Params& p) { p.character = 1; p.satLowCut = 4; p.satHighCut = 4; } },
        { "ceiling -3",   [](Params& p) { p.ceiling = 3; } },
        { "output +6",    [](Params& p) { p.output = 4; } },
        { "bypass",       [](Params& p) { p.bypass = true; } },
    };
    for (const auto& st : steps) {
        ChannelStrip s; s.prepare(SR);
        Params p = neutral();
        std::vector<float> a(in.begin(), in.begin() + 24000), b(in.begin() + 24000, in.end());
        a = run(s, p, a);
        st.apply(p);
        b = run(s, p, b);
        double maxDelta = std::abs(b[0] - a.back());
        for (size_t i = 1; i < b.size(); ++i) maxDelta = std::max(maxDelta, (double) std::abs(b[i] - b[i - 1]));
        CHECK(maxDelta < 4.0 * steady, "%s: max delta %.5f (steady %.5f)", st.name, maxDelta, steady);
    }
}

// Turning the continuous knobs (cut filters, EQ gains) while audio plays must not
// crackle. A click is a step in the waveform; a smooth sweep is not. So: sweep each
// knob hard, with the host delivering new values only once per block, and compare
// the worst sample-to-sample jump in the *second difference* of the output against
// what a clean sine of the same peak level would give.
static void testSweepsDoNotCrackle() {
    std::printf("knob sweeps do not crackle\n");
    struct Knob { const char* name; void (*apply)(Params&, double); };   // x in 0..1
    const Knob knobs[] = {
        { "low cut",  [](Params& p, double x) { p.lowCutHz = lowCutHzFromPos(x); } },
        { "high cut", [](Params& p, double x) { p.highCutHz = highCutHzFromPos(x); } },
        { "low",      [](Params& p, double x) { p.lowDb = -15 + 30 * x; } },
        { "low mid",  [](Params& p, double x) { p.lowMidDb = -15 + 30 * x; } },
        { "high mid", [](Params& p, double x) { p.highMidDb = -15 + 30 * x; } },
        { "high",     [](Params& p, double x) { p.highDb = -15 + 30 * x; } },
        { "all six",  [](Params& p, double x) { p.lowCutHz = lowCutHzFromPos(x); p.highCutHz = highCutHzFromPos(1 - x);
                                                 p.lowDb = -15 + 30 * x; p.lowMidDb = 15 - 30 * x; p.highMidDb = -15 + 30 * x; p.highDb = 15 - 30 * x; } },
    };
    double worst = 0;
    for (double hz : { 50.0, 400.0, 2500.0 }) for (int block : { 32, 256, 2048 }) for (int mode = 0; mode < 2; ++mode) for (const auto& k : knobs) {
        ChannelStrip s; s.prepare(SR);
        Params p = neutral();
        const int n = (int) SR * 3;
        auto x = sine(hz, -30, n);
        unsigned seed = 7;
        float peak = 1e-9f; double d2max = 0; float y1 = 0, y2 = 0;
        for (int pos = 0; pos < n; pos += block) {
            double t = pos / SR, v;
            if (mode == 0) { double ph = std::fmod(t * 3.0, 1.0); v = ph < 0.5 ? 2 * ph : 2 - 2 * ph; }   // full sweep up and down, 3x a second
            else { seed = seed * 1664525u + 1013904223u; v = (seed >> 8) / 16777216.0; if ((seed >> 4) % 5 == 0) v = 0; } // random jumps, often to OFF / -15
            k.apply(p, v);
            s.setParams(p);
            int len = std::min(block, n - pos);
            s.process(x.data() + pos, nullptr, len);
            for (int i = 0; i < len; ++i) {
                float y = x[(size_t) (pos + i)];
                CHECK(std::isfinite(y), "finite");
                peak = std::max(peak, std::abs(y));
                if (pos + i > 1000) d2max = std::max(d2max, (double) std::abs(y - 2 * y1 + y2));
                y2 = y1; y1 = y;
            }
        }
        const double w = 2 * kPi * hz / SR;
        const double clean = w * w;              // second difference of a clean sine, relative to its peak
        const double got = d2max / peak;         // a hard click of the full signal height would be ~1
        worst = std::max(worst, got / clean);
        if (std::getenv("CHANO1_VERBOSE")) std::printf("    %-9s %5.0f Hz block %4d %s  %.5f (clean %.5f)\n", k.name, hz, block, mode ? "jumps" : "sweep", got, clean);
        CHECK(got < 4.0 * clean + 0.0003, "%s, %.0f Hz, block %d, %s: second difference %.5f of peak (clean sine %.5f)",
              k.name, hz, block, mode ? "jumps" : "sweep", got, clean);
    }
    std::printf("  roughest moment: %.1fx the curvature of a clean sine (limit 4x + 0.0003; a click is hundreds to thousands)\n", worst);
}

static void testRobustness() {
    std::printf("robustness\n");
    for (double sr : { 44100.0, 96000.0, 192000.0 }) {
        ChannelStrip s; s.prepare(sr);
        Params p; p.drive = 4; p.heat = 4; p.oversample = 3; p.lowCutHz = 500; p.highCutHz = 20000; p.lowDb = 15; p.lowMidDb = 15; p.highMidDb = 15; p.highDb = 15;
        std::vector<float> l(4096), r(4096);
        unsigned seed = 1;
        for (size_t i = 0; i < l.size(); ++i) { seed = seed * 1664525u + 1013904223u; l[i] = (float) ((seed >> 8) / 8388608.0 - 1.0) * 4.0f; r[i] = -l[i]; }
        s.setParams(p);
        s.process(l.data(), r.data(), (int) l.size());
        bool ok = true; for (float v : l) ok = ok && std::isfinite(v) && std::abs(v) <= 1.0f;
        CHECK(ok, "noise at %.0f Hz stays finite and under the ceiling", sr);
        std::vector<float> z(4096, 0.0f);
        s.process(z.data(), nullptr, (int) z.size()); // mono + silence
        CHECK(std::isfinite(z.back()), "silence");
    }
}

int main() {
    testLatencyAndNull();
    testFilters();
    testCompressor();
    testSaturationAndLimiter();
    testStepsDoNotClick();
    testSweepsDoNotCrackle();
    testRobustness();
    std::printf("\n%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
