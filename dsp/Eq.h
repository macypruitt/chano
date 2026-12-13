// Four fixed-frequency bands, each -15..+15 dB and continuously variable:
// LOW shelf, LOW MID bell, HIGH MID bell, HIGH shelf. Bells use proportional Q
// (narrower as gain grows). Gains are smoothed and the coefficients are
// recomputed every sample while they move, so turning a knob never zippers.
#pragma once
#include "Svf.h"

namespace chano1 {

class EqBand {
public:
    enum Type { LowShelf, Bell, HighShelf };

    void prepare(double sr, Type type, double hz) {
        sr_ = sr; type_ = type; hz_ = hz;
        gain_.prepare(sr, 30.0);
        dirty_ = true;
        for (auto& s : s_) s.reset();
    }
    void setGainDb(double db) { gain_.set(std::clamp(db, -15.0, 15.0)); }
    void process(double& l, double& r) {
        if (gain_.active() || dirty_) { update(gain_.next()); dirty_ = false; }
        l = s_[0].tick(c_, l);
        r = s_[1].tick(c_, r);
    }

private:
    void update(double db) {
        switch (type_) {
            case LowShelf:  c_.lowShelf(hz_, sr_, 0.6, db); break;
            case HighShelf: c_.highShelf(hz_, sr_, 0.6, db); break;
            case Bell:      c_.bell(hz_, sr_, bellQ(db), db); break;
        }
    }
    // Broad for small moves, tightening quickly up to 3 dB and then only gently:
    // Q 0.7 at 0 dB, 1.6 at 3 dB, 2.0 at 15 dB.
    static double bellQ(double db) {
        double a = std::abs(db);
        return 0.7 + 0.3 * std::min(a, 3.0) + (0.4 / 12.0) * std::max(a - 3.0, 0.0);
    }
    double sr_ = 48000, hz_ = 1000;
    Type type_ = Bell;
    Glide gain_;
    bool dirty_ = true;
    SvfCoefs c_;
    SvfState s_[2];
};

class Eq {
public:
    void prepare(double sr) {
        b_[0].prepare(sr, EqBand::LowShelf, 100.0);
        b_[1].prepare(sr, EqBand::Bell, 400.0);
        b_[2].prepare(sr, EqBand::Bell, 2500.0);
        b_[3].prepare(sr, EqBand::HighShelf, 10000.0);
    }
    void setGainDb(int band, double db) { b_[band].setGainDb(db); }
    void process(double& l, double& r) { for (auto& b : b_) b.process(l, r); }

private:
    EqBand b_[4];
};

} // namespace chano1
