// Saturation stage. CHARACTER picks the harmonic recipe; there are no user
// odd/even controls. LOW CUT / HIGH CUT act on the wet (saturated) path only,
// so the dry signal stays full-range under MIX. Runs at the oversampled rate.
#pragma once
#include "Svf.h"

namespace chano1 {

class Saturation {
public:
    enum Character { Clean, Tape, Tube, Iron };

    void prepare(double sr) {
        sr_ = sr;
        heat_.prepare(sr, 30.0);
        mix_.prepare(sr, 30.0);
        lowCut_.prepare(sr, Cut::HighPass, false, 0.7071);
        highCut_.prepare(sr, Cut::LowPass, false, 0.7071);
        double g1 = warp(4000.0, sr);
        for (int ch = 0; ch < 2; ++ch) {
            pre_[ch].setG(g1); pre_[ch].reset();
            de_[ch].setG(g1 / kEmph); de_[ch].reset();   // exact inverse of the pre-emphasis
            dc_[ch].set(10.0, sr); dc_[ch].reset();
            iron_[ch].set(150.0, sr); iron_[ch].reset();
            bump_[ch].reset();
        }
        bumpC_.bell(70.0, sr, 1.2, 1.0);                 // tape head bump, built into TAPE
        dirty_ = true; xf_ = 0.0; started_ = false;
        xfStep_ = 1.0 / (0.02 * sr);
    }
    void setCharacter(int c) {
        c = std::clamp(c, 0, 3);
        if (!started_) { cur_ = prev_ = c; started_ = true; return; }
        if (c != cur_) { prev_ = cur_; cur_ = c; xf_ = 1.0; }
    }
    void setHeat(double h) { heat_.set(h); }
    void setMix(double m) { mix_.set(m); }
    void setLowCut(double hz) { lowCut_.set(hz); }
    void setHighCut(double hz) { highCut_.set(hz); }

    void process(double& l, double& r) {
        if (heat_.active() || dirty_) {
            double db = 18.0 * heat_.next();
            g_ = dbToGain(db);
            comp_ = dbToGain(-0.75 * db);
            dirty_ = false;
        }
        double m = mix_.next();
        double wl = l, wr = r;
        lowCut_.process(wl, wr);
        double yl = shape(cur_, 0, wl), yr = shape(cur_, 1, wr);
        if (xf_ > 0.0) {
            yl += xf_ * (shape(prev_, 0, wl) - yl);
            yr += xf_ * (shape(prev_, 1, wr) - yr);
            xf_ -= xfStep_;
        }
        highCut_.process(yl, yr);
        l += m * (yl - l);
        r += m * (yr - r);
    }

private:
    static constexpr double kEmph = 1.5849;  // +4 dB: highs saturate first
    static constexpr double kBias = 0.25;    // tube asymmetry -> 2nd harmonic

    double shape(int type, int ch, double x) {
        switch (type) {
            case Tape: {
                x = bump_[ch].tick(bumpC_, x);
                double e = x + (kEmph - 1.0) * (x - pre_[ch].lp(x));
                double y = std::tanh(g_ * e) * comp_;
                return y + (1.0 / kEmph - 1.0) * (y - de_[ch].lp(y));
            }
            case Tube: {
                double tb = std::tanh(kBias);
                double y = (std::tanh(g_ * x + kBias) - tb) / (1.0 - tb * tb) * comp_;
                return y - dc_[ch].lp(y);
            }
            case Iron: {
                double lo = iron_[ch].lp(x);
                return x - lo + std::tanh(g_ * lo) * comp_;
            }
            default: return x;
        }
    }

    double sr_ = 96000;
    Smoothed heat_, mix_;
    Cut lowCut_, highCut_;
    OnePole pre_[2], de_[2], dc_[2], iron_[2];
    SvfCoefs bumpC_;
    SvfState bump_[2];
    double g_ = 1, comp_ = 1, xf_ = 0, xfStep_ = 0.001;
    int cur_ = Tape, prev_ = Tape;
    bool dirty_ = true, started_ = false;
};

} // namespace chano1
