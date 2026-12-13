// TPT state-variable filter (Simper/Zavalishin form), a TPT one-pole, and the
// "Cut" filter used for LOW CUT / HIGH CUT (continuous on the main row,
// stepped on the saturation row).
#pragma once
#include "Util.h"

namespace chano1 {

inline double warp(double hz, double sr) {
    return std::tan(kPi * std::clamp(hz, 1.0, 0.49 * sr) / sr);
}

struct SvfCoefs {
    double a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0;

    void set(double g, double k, double M0, double M1, double M2) {
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
        m0 = M0; m1 = M1; m2 = M2;
    }
    void lowPass(double hz, double sr, double q) { set(warp(hz, sr), 1.0 / q, 0, 0, 1); }
    void highPass(double hz, double sr, double q) { double k = 1.0 / q; set(warp(hz, sr), k, 1, -k, -1); }
    void bell(double hz, double sr, double q, double db) {
        double A = std::pow(10.0, db / 40.0), k = 1.0 / (q * A);
        set(warp(hz, sr), k, 1, k * (A * A - 1), 0);
    }
    void lowShelf(double hz, double sr, double q, double db) {
        double A = std::pow(10.0, db / 40.0), k = 1.0 / q;
        set(warp(hz, sr) / std::sqrt(A), k, 1, k * (A - 1), A * A - 1);
    }
    void highShelf(double hz, double sr, double q, double db) {
        double A = std::pow(10.0, db / 40.0), k = 1.0 / q;
        set(warp(hz, sr) * std::sqrt(A), k, A * A, k * (1 - A) * A, 1 - A * A);
    }
};

struct SvfState {
    double s1 = 0, s2 = 0;
    void reset() { s1 = s2 = 0; }
    double tick(const SvfCoefs& c, double v0) {
        double v3 = v0 - s2;
        double v1 = c.a1 * s1 + c.a2 * v3;
        double v2 = s2 + c.a2 * s1 + c.a3 * v3;
        s1 = 2 * v1 - s1;
        s2 = 2 * v2 - s2;
        return c.m0 * v0 + c.m1 * v1 + c.m2 * v2;
    }
};

// TPT one-pole. lp() returns the low-pass; high-pass is x - lp(x).
struct OnePole {
    double G = 0, s = 0;
    void setG(double g) { G = g / (1.0 + g); }
    void set(double hz, double sr) { setG(warp(hz, sr)); }
    void reset() { s = 0; }
    double lp(double x) {
        double v = (x - s) * G, y = v + s;
        s = y + v;
        return y;
    }
};

// Cut filter. 0 Hz = OFF (crossfaded bypass). The corner frequency glides in
// log-frequency and the coefficients are recomputed every sample while it
// moves, so sweeps and steps are free of zipper noise and clicks.
class Cut {
public:
    enum Type { HighPass, LowPass };

    void prepare(double sr, Type type, bool thirdOrder, double q) {
        sr_ = sr; type_ = type; third_ = thirdOrder; q_ = q;
        freq_.prepare(sr, 40.0);
        mix_.prepare(sr, 20.0);
        reset();
    }
    void reset() {
        for (auto& s : sv_) s.reset();
        for (auto& o : op_) o.reset();
    }
    void set(double hz) {
        bool wasOff = mix_.value() <= 0.0 && !mix_.active();
        if (hz <= 0.0) { mix_.set(0.0); return; }
        if (wasOff) { reset(); freq_.snap(std::log2(hz)); update(hz); }
        else freq_.set(std::log2(hz));
        mix_.set(1.0);
    }
    void process(double& l, double& r) {
        if (mix_.value() <= 0.0 && !mix_.active()) return;
        if (freq_.active()) update(std::exp2(freq_.next()));
        double m = mix_.next();
        double y[2] = { l, r };
        for (int ch = 0; ch < 2; ++ch) {
            if (third_) {
                double lo = op_[ch].lp(y[ch]);
                y[ch] = type_ == HighPass ? y[ch] - lo : lo;
            }
            y[ch] = sv_[ch].tick(c_, y[ch]);
        }
        l += m * (y[0] - l);
        r += m * (y[1] - r);
    }

private:
    void update(double hz) {
        if (type_ == HighPass) c_.highPass(hz, sr_, q_); else c_.lowPass(hz, sr_, q_);
        double g = warp(hz, sr_);
        for (auto& o : op_) o.setG(g);
    }
    double sr_ = 48000, q_ = 0.7071;
    Type type_ = HighPass;
    bool third_ = false;
    Glide freq_, mix_;
    SvfCoefs c_;
    SvfState sv_[2];
    OnePole op_[2];
};

} // namespace chano1
