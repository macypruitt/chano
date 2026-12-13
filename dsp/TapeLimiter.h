// Output soft clipper. Linear below the knee; inside the knee a tanh curve
// bends peaks toward the ceiling (C1-continuous at the knee). Gentle HF
// pre/de-emphasis makes fast transients round off first, like tape.
// Runs at the oversampled rate.
#pragma once
#include "Svf.h"

namespace chano1 {

class TapeLimiter {
public:
    void prepare(double sr) {
        ceil_.prepare(sr, 30.0);
        knee_.prepare(sr, 30.0);
        double g1 = warp(5000.0, sr);
        for (int ch = 0; ch < 2; ++ch) {
            pre_[ch].setG(g1); pre_[ch].reset();
            de_[ch].setG(g1 / kEmph); de_[ch].reset();
        }
        maxRatio_ = 1.0; clip_ = false;
    }
    void set(double ceilingDb, double softnessDb) {
        ceil_.set(dbToGain(ceilingDb));
        knee_.set(dbToGain(-softnessDb));
    }
    double ceiling() const { return ceil_.value(); }

    void process(double& l, double& r) {
        double c = ceil_.next(), k = c * knee_.next();
        l = tick(0, l, c, k);
        r = tick(1, r, c, k);
    }
    // dB currently being shaved off peaks (>= 0), since the last call.
    double takeShavedDb() { double v = gainToDb(maxRatio_); maxRatio_ = 1.0; return v; }
    // True if the pre-limiter signal went more than 1 dB over the ceiling.
    bool takeClip() { bool v = clip_; clip_ = false; return v; }

private:
    static constexpr double kEmph = 1.2589; // +2 dB

    double tick(int ch, double x, double c, double k) {
        double e = x + (kEmph - 1.0) * (x - pre_[ch].lp(x));
        double a = std::abs(e), y = e;
        if (a > k) {
            double span = c - k;
            double ya = span > 1e-9 ? k + span * std::tanh((a - k) / span) : c;
            y = std::copysign(ya, e);
            maxRatio_ = std::max(maxRatio_, a / ya);
            if (a > c * 1.122) clip_ = true;
        }
        double d = y + (1.0 / kEmph - 1.0) * (y - de_[ch].lp(y));
        return std::clamp(d, -c * 1.0116, c * 1.0116); // safety clip, ceiling + 0.1 dB
    }
    Smoothed ceil_, knee_;
    OnePole pre_[2], de_[2];
    double maxRatio_ = 1.0;
    bool clip_ = false;
};

} // namespace chano1
