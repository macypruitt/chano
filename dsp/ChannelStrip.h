// chano 1 signal chain:
//   LOW CUT > HIGH CUT > EQ > COMPRESSOR > [ SATURATION > TAPE LIMITER ] > OUTPUT
// The bracketed part runs oversampled. The cut filters and the four EQ bands are
// continuous (real units below); every other control is a stepped switch and
// Params holds its position (index), exactly as on the panel.
#pragma once
#include <array>
#include "Compressor.h"
#include "Eq.h"
#include "Oversampler.h"
#include "Saturation.h"
#include "TapeLimiter.h"

namespace chano1 {

struct Params {
    // FILTER / EQ
    double lowCutHz = 0;   // 0 = OFF, else 20..500 Hz
    double highCutHz = 0;  // 0 = OFF, else 20k..2k Hz
    double lowDb = 0, lowMidDb = 0, highMidDb = 0, highDb = 0; // -15..+15 dB
    // COMPRESSOR
    int drive = 0;       // 0 +3 +6 +9 +12 dB
    int knee = 2;        // HARD FIRM TAPE SOFT
    int speed = 2;       // I II III IV V
    int release = 5;     // 1/4 1/2 1 2 4 AUTO
    int scFilter = 2;    // OFF 60 90 150 Hz
    int compMix = 3;     // 25 50 75 100 %
    // SATURATION
    int character = 1;   // CLEAN TAPE TUBE IRON
    int heat = 1;        // 0 25 50 75 100
    int satLowCut = 0;   // OFF 60 120 250 500 Hz
    int satHighCut = 0;  // OFF 12k 8k 5k 3k
    int oversample = 1;  // 1x 2x 4x 8x
    int satMix = 4;      // 0 25 50 75 100 %
    // TAPE LIMITER / OUTPUT
    int ceiling = 1;     // 0 -0.3 -1 -3 dBFS
    int softness = 2;    // HARD 1/2 TAPE SOFT
    int output = 2;      // -6 -3 0 +3 +6 dB
    bool bypass = false;
};

// Knob travel (0..1) to corner frequency for the two main cut filters. The
// first 2 % of travel is OFF; clockwise always cuts more.
constexpr double kCutOffZone = 0.02;
inline double lowCutHzFromPos(double pos)  { return pos < kCutOffZone ? 0.0 : 20.0 * std::pow(25.0, std::min(pos, 1.0)); }      // 20 Hz .. 500 Hz
inline double highCutHzFromPos(double pos) { return pos < kCutOffZone ? 0.0 : 20000.0 * std::pow(0.1, std::min(pos, 1.0)); }   // 20 kHz .. 2 kHz

struct MeterFrame {
    float inputPeak = 0, outputPeak = 0; // linear
    float gainReductionDb = 0;           // <= 0
    float shavedDb = 0;                  // >= 0, tape limiter
    bool clip = false;
};

class ChannelStrip {
public:
    void prepare(double sampleRate) {
        sr_ = sampleRate;
        lowCut_.prepare(sr_, Cut::HighPass, true, 1.3);   // 18 dB/oct, slight corner bump
        highCut_.prepare(sr_, Cut::LowPass, false, 0.7071); // 12 dB/oct
        eq_.prepare(sr_);
        comp_.prepare(sr_);
        os_.prepare();
        os_.setStages(1);
        prepareOversampled();
        out_.prepare(sr_, 30.0);
        byp_.prepare(sr_, 10.0);
        for (auto& d : dry_) d.fill(0.0);
        dryPos_ = 0;
    }
    int latencySamples() const { return os_.latency(); }

    void setParams(const Params& p) {
        static constexpr double driveDb[]   = { 0, 3, 6, 9, 12 };
        static constexpr double kneeW[]     = { 0, 6, 15, 30 };
        static constexpr double kneeSlope[] = { 0.0, 0.125, 0.25, 0.5 };
        static constexpr double attMs[]     = { 0.3, 1, 3, 10, 30 };
        static constexpr double relMs[]     = { 40, 80, 150, 300, 600 };
        static constexpr double relMult[]   = { 0.25, 0.5, 1, 2, 4, 1 };
        static constexpr double scHz[]      = { 0, 60, 90, 150 };
        static constexpr double compMix[]   = { 0.25, 0.5, 0.75, 1.0 };
        static constexpr double step5[]     = { 0, 0.25, 0.5, 0.75, 1.0 };
        static constexpr double satLcHz[]   = { 0, 60, 120, 250, 500 };
        static constexpr double satHcHz[]   = { 0, 12000, 8000, 5000, 3000 };
        static constexpr double ceilDb[]    = { 0, -0.3, -1, -3 };
        static constexpr double softDb[]    = { 0, 3, 6, 10 };
        static constexpr double outDb[]     = { -6, -3, 0, 3, 6 };

        int osStages = idx(p.oversample, 4);
        if (osStages != os_.stages()) { os_.setStages(osStages); prepareOversampled(); }

        lowCut_.set(p.lowCutHz <= 0.0 ? 0.0 : std::clamp(p.lowCutHz, 10.0, 1000.0));
        highCut_.set(p.highCutHz <= 0.0 ? 0.0 : std::clamp(p.highCutHz, 1000.0, 22000.0));
        eq_.setGainDb(0, p.lowDb);
        eq_.setGainDb(1, p.lowMidDb);
        eq_.setGainDb(2, p.highMidDb);
        eq_.setGainDb(3, p.highDb);

        int k = idx(p.knee, 4), s = idx(p.speed, 5), rl = idx(p.release, 6);
        comp_.setDriveDb(driveDb[idx(p.drive, 5)]);
        comp_.setKnee(kneeW[k], kneeSlope[k]);
        comp_.setTimes(attMs[s], relMs[s] * relMult[rl], rl == 5);
        comp_.setScFilter(scHz[idx(p.scFilter, 4)]);
        comp_.setMix(compMix[idx(p.compMix, 4)]);

        sat_.setCharacter(idx(p.character, 4));
        sat_.setHeat(step5[idx(p.heat, 5)]);
        sat_.setLowCut(satLcHz[idx(p.satLowCut, 5)]);
        sat_.setHighCut(satHcHz[idx(p.satHighCut, 5)]);
        sat_.setMix(step5[idx(p.satMix, 5)]);
        lim_.set(ceilDb[idx(p.ceiling, 4)], softDb[idx(p.softness, 4)]);

        out_.set(dbToGain(outDb[idx(p.output, 5)]));
        byp_.set(p.bypass ? 1.0 : 0.0);
    }

    // In-place. Pass right = nullptr for mono.
    MeterFrame process(float* left, float* right, int numSamples) {
        MeterFrame m;
        const int lat = os_.latency();
        for (int i = 0; i < numSamples; ++i) {
            double l = left[i], r = right ? right[i] : l;
            m.inputPeak = std::max(m.inputPeak, (float) std::max(std::abs(l), std::abs(r)));

            dryPos_ = (dryPos_ + 1) & 127;
            dry_[0][(size_t) dryPos_] = l; dry_[1][(size_t) dryPos_] = r;
            int rd = (dryPos_ - lat) & 127;
            double dl = dry_[0][(size_t) rd], dr = dry_[1][(size_t) rd];

            lowCut_.process(l, r);
            highCut_.process(l, r);
            eq_.process(l, r);
            comp_.process(l, r);
            os_.process(l, r, [this](double& a, double& b) {
                sat_.process(a, b);
                lim_.process(a, b);
            });
            double c = lim_.ceiling();           // decimation can overshoot slightly: clamp to the ceiling
            l = std::clamp(l, -c, c);
            r = std::clamp(r, -c, c);
            double g = out_.next();
            l *= g; r *= g;

            double b = byp_.next();
            l += b * (dl - l);
            r += b * (dr - r);

            m.outputPeak = std::max(m.outputPeak, (float) std::max(std::abs(l), std::abs(r)));
            left[i] = (float) l;
            if (right) right[i] = (float) r;
        }
        m.gainReductionDb = (float) comp_.takeGainReductionDb();
        m.shavedDb = (float) lim_.takeShavedDb();
        m.clip = lim_.takeClip();
        return m;
    }

private:
    static int idx(int v, int n) { return std::clamp(v, 0, n - 1); }
    void prepareOversampled() {
        double osr = sr_ * os_.factor();
        sat_.prepare(osr);
        lim_.prepare(osr);
    }

    double sr_ = 48000;
    Cut lowCut_, highCut_;
    Eq eq_;
    Compressor comp_;
    Oversampler os_;
    Saturation sat_;
    TapeLimiter lim_;
    Smoothed out_, byp_;
    std::array<std::array<double, 128>, 2> dry_ {};
    int dryPos_ = 0;
};

} // namespace chano1
