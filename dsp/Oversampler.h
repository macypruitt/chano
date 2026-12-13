// 1x / 2x / 4x / 8x oversampling with cascaded half-band FIR stages.
// Latency is the same for every factor (shorter settings are padded), so the
// host never sees the plugin's latency change when OVERSAMPLE is switched.
#pragma once
#include <array>
#include "Util.h"

namespace chano1 {

class HalfbandStage {
public:
    // taps must be 4j+3. padLow delays the output (at this stage's low rate).
    void design(int taps, int padLow) {
        n_ = taps; c_ = (taps - 1) / 2; k_ = (taps + 1) / 2; pad_ = padLow;
        const double beta = 6.76; // Kaiser, ~70 dB stop band
        double sum = 0.0;
        for (int i = 0; i < k_; ++i) {
            double off = 2 * i - c_;
            double t = 0.5 * off;
            double r = off / c_;
            double w = bessel(beta * std::sqrt(std::max(0.0, 1.0 - r * r))) / bessel(beta);
            he_[(size_t) i] = 0.5 * std::sin(kPi * t) / (kPi * t) * w;
            sum += he_[(size_t) i];
        }
        for (int i = 0; i < k_; ++i) he_[(size_t) i] *= 0.5 / sum;
        reset();
    }
    void reset() {
        for (auto& h : xh_) h.fill(0.0);
        for (auto& h : vh_) h.fill(0.0);
        for (auto& h : ph_) h.fill(0.0);
        xpos_ = vpos_ = ppos_ = 0;
    }
    int centre() const { return c_; }

    // One low-rate frame in, two high-rate frames out.
    void up(double l, double r, double& l0, double& l1, double& r0, double& r1) {
        xpos_ = (xpos_ + 1) & 63;
        xh_[0][(size_t) xpos_] = l;
        xh_[1][(size_t) xpos_] = r;
        double out[2];
        for (int ch = 0; ch < 2; ++ch) {
            double acc = 0.0;
            for (int i = 0; i < k_; ++i) acc += he_[(size_t) i] * xh_[(size_t) ch][(size_t) ((xpos_ - i) & 63)];
            out[ch] = 2.0 * acc;
        }
        l0 = out[0]; r0 = out[1];
        int d = (xpos_ - (c_ - 1) / 2) & 63;
        l1 = xh_[0][(size_t) d]; r1 = xh_[1][(size_t) d];
    }
    // First high-rate frame of the pair: produces the low-rate output frame.
    void downFirst(double l0, double r0, double& l, double& r) {
        vpos_ = (vpos_ + 1) & 127;
        vh_[0][(size_t) vpos_] = l0;
        vh_[1][(size_t) vpos_] = r0;
        double out[2];
        for (int ch = 0; ch < 2; ++ch) {
            const auto& v = vh_[(size_t) ch];
            double acc = 0.5 * v[(size_t) ((vpos_ - c_) & 127)];
            for (int i = 0; i < k_; ++i) acc += he_[(size_t) i] * v[(size_t) ((vpos_ - 2 * i) & 127)];
            out[ch] = acc;
        }
        if (pad_ > 0) {
            ppos_ = (ppos_ + 1) & 3;
            int rd = (ppos_ - pad_) & 3;
            double dl = ph_[0][(size_t) rd], dr = ph_[1][(size_t) rd];
            ph_[0][(size_t) ppos_] = out[0]; ph_[1][(size_t) ppos_] = out[1];
            out[0] = dl; out[1] = dr;
        }
        l = out[0]; r = out[1];
    }
    void downSecond(double l1, double r1) {
        vpos_ = (vpos_ + 1) & 127;
        vh_[0][(size_t) vpos_] = l1;
        vh_[1][(size_t) vpos_] = r1;
    }

private:
    static double bessel(double x) {
        double sum = 1.0, term = 1.0;
        for (int k = 1; k < 40; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
        return sum;
    }
    int n_ = 7, c_ = 3, k_ = 4, pad_ = 0;
    std::array<double, 48> he_ {};
    std::array<std::array<double, 64>, 2> xh_ {};
    std::array<std::array<double, 128>, 2> vh_ {};
    std::array<std::array<double, 4>, 2> ph_ {};
    int xpos_ = 0, vpos_ = 0, ppos_ = 0;
};

class Oversampler {
public:
    static constexpr int kMaxStages = 3;

    void prepare() {
        const int taps[kMaxStages] = { 95, 19, 11 };
        int acc = 0;
        lat_[0] = 0;
        for (int s = 0; s < kMaxStages; ++s) {
            int f = 1 << s, c = (taps[s] - 1) / 2;
            int pad = (f - c % f) % f;        // make each stage's delay a whole number of base samples
            st_[s].design(taps[s], pad);
            acc += (c + pad) / f;
            lat_[s + 1] = acc;
        }
        reset();
    }
    void reset() {
        for (auto& s : st_) s.reset();
        for (auto& d : dly_) d.fill(0.0);
        dpos_ = 0;
    }
    void setStages(int n) {
        n = std::clamp(n, 0, kMaxStages);
        if (n != stages_) { stages_ = n; reset(); }
    }
    int stages() const { return stages_; }
    int factor() const { return 1 << stages_; }
    int latency() const { return lat_[kMaxStages]; } // constant, in base-rate samples

    // f(double& l, double& r) is called factor() times per base-rate frame.
    template <class F>
    void process(double& l, double& r, F&& f) {
        run(0, l, r, f);
        int extra = lat_[kMaxStages] - lat_[stages_];
        if (extra > 0) {
            dpos_ = (dpos_ + 1) & 63;
            int rd = (dpos_ - extra) & 63;
            double dl = dly_[0][(size_t) rd], dr = dly_[1][(size_t) rd];
            dly_[0][(size_t) dpos_] = l; dly_[1][(size_t) dpos_] = r;
            l = dl; r = dr;
        }
    }

private:
    template <class F>
    void run(int s, double& l, double& r, F& f) {
        if (s == stages_) { f(l, r); return; }
        double l0, l1, r0, r1;
        st_[s].up(l, r, l0, l1, r0, r1);
        run(s + 1, l0, r0, f);
        st_[s].downFirst(l0, r0, l, r);
        run(s + 1, l1, r1, f);
        st_[s].downSecond(l1, r1);
    }
    HalfbandStage st_[kMaxStages];
    int lat_[kMaxStages + 1] = { 0, 0, 0, 0 };
    int stages_ = 1;
    std::array<std::array<double, 64>, 2> dly_ {};
    int dpos_ = 0;
};

} // namespace chano1
